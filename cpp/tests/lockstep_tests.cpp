// Varios ordenadores que juegan la misma partida, unidos por una red de mentira que tarda, se retrasa y pierde paquetes.
#include "core/arena.h"
#include "core/blueprint_text.h"
#include "core/level.h"
#include "core/random.h"
#include "net/lockstep.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

using namespace meshmaze;

namespace {

// Cómo va la red. Los tiempos, en segundos y solo de ida.
struct Weather {
	double delay = 0;
	double jitter = 0; // lo que puede tardar de más
	double loss = 0;   // de 0 a 1
};

struct Computer {
	Session session;
	Lockstep link;
	double nextFrame = 0;
	double frame = 1.0 / 60;
	PlayerInput input;
	Look turned; // todo lo que ha girado la cabeza quien juega ahí

	Computer(const Blueprint& plan, int me, int players, const PartyRules& rules) : session(plan, players, rules), link(me, players) { session.watch(me); }
};

struct Packet {
	double arrival = 0;
	int from = 0;
	int to = 0;
	Bytes bytes;
};

struct Report {
	bool isSame = true;	 // en todos los pasos que han dado todas
	int steps = 0;		 // los que han dado
	int stalls = 0;		 // fotogramas parados de la que más, sin contar el primer rato
	int lead = 0;		 // con cuánto adelanto ha terminado
	double bytes = 0;	 // por segundo, los que manda quien ha creado la partida
	double guestBytes = 0; // y los de otra cualquiera
	std::size_t biggest = 0;
	int falls = 0; // en un todos contra todos
};

struct Match {
	int players = 2;
	double lateStart = 0.2; // cada una empieza un poco más tarde que la anterior
	double leaveAt = 1e9;	// cuándo se va la última
	PartyRules rules = {};
};

// Juegan todas a lo loco.
Report playTogether(const Blueprint& plan, const Weather& weather, double seconds, const std::string& seed, const Match& match = {}) {
	constexpr double kScreens[] = {60, 59.3, 60.4, 143.7}; // no hay dos pantallas iguales
	std::vector<Computer> computers;
	for (int me = 0; me < match.players; ++me) {
		computers.emplace_back(plan, me, match.players, match.rules);
		computers.back().nextFrame = match.lateStart * me;
		computers.back().frame = 1 / kScreens[me];
	}
	std::vector<Packet> flying;
	std::vector<std::vector<std::uint32_t>> digests(computers.size());
	Random random(seed);
	Report report;
	std::vector<int> early(computers.size());
	std::vector<double> sent(computers.size());
	const auto isFirst = [](const Computer& one, const Computer& other) { return one.nextFrame < other.nextFrame; };
	while (true) {
		const auto next = std::min_element(computers.begin(), computers.end(), isFirst);
		const double now = next->nextFrame;
		const int who = static_cast<int>(next - computers.begin());
		if (now >= seconds) {
			break;
		}
		if (who == match.players - 1 && now >= match.leaveAt) {
			computers[0].link.drop(who);
			next->nextFrame = 1e9;
			continue;
		}
		Computer& computer = *next;
		for (const Packet& packet : flying) {
			if (packet.to == who && packet.arrival <= now) {
				CHECK(computer.link.read(packet.from, packet.bytes));
			}
		}
		std::erase_if(flying, [&](const Packet& packet) { return packet.to == who && packet.arrival <= now; });

		if (random.next() < 0.05) {
			computer.input = {random.next() < 0.85 ? 1.0 : -0.5, 0, random.next() < 0.3, random.next() < 0.2, random.next() < 0.3};
			if (random.next() < 0.3) {
				computer.link.command({Order::Kind::Push});
				computer.link.command({Order::Kind::Weapon, 1});
			}
			// Y lo demás que se puede hacer, por turnos: todo tiene que llegar bien.
			constexpr Order kOthers[] = {{Order::Kind::Mark}, {Order::Kind::Pick, 1}, {Order::Kind::Throw}, {Order::Kind::Pick, -1}, {Order::Kind::Flashlight}, {Order::Kind::Mask}, {Order::Kind::Goggles}, {Order::Kind::Weapon, -1}};
			computer.link.command(kOthers[static_cast<std::size_t>(computer.link.steps()) % std::size(kOthers)]);
		}
		Look turn = {(random.next() - 0.5) * 0.1, (random.next() - 0.5) * 0.02};
		computer.link.command(turnOrder(turn));
		const int before = computer.link.steps();
		computer.link.advance(computer.session, stepOrder(computer.input), computer.frame);
		if (computer.link.steps() > before) {
			digests[who].resize(static_cast<std::size_t>(computer.link.steps()));
			digests[who].back() = digestOf(computer.session);
		}
		for (int to = 0; to < match.players; ++to) {
			const bool isThere = computers[to].nextFrame < 1e9;
			if (to == who || (who != 0 && to != 0) || !isThere) { // todas hablan solo con la primera
				continue;
			}
			const Bytes bytes = computer.link.write(to);
			sent[who] += static_cast<double>(bytes.size());
			report.biggest = std::max(report.biggest, bytes.size());
			if (random.next() >= weather.loss) {
				flying.push_back({now + weather.delay + weather.jitter * random.next(), who, to, bytes});
			}
		}
		if (now < 6) {
			early[who] = computer.link.stalls();
		}
		computer.nextFrame += computer.frame;
	}
	report.steps = 1 << 30;
	for (std::size_t who = 0; who < computers.size(); ++who) {
		const Lockstep& link = computers[who].link;
		const bool hasLeft = computers[who].nextFrame >= 1e9;
		report.steps = hasLeft ? report.steps : std::min(report.steps, link.steps());
		report.stalls = hasLeft ? report.stalls : std::max(report.stalls, link.stalls() - early[who]);
		report.lead = std::max(report.lead, link.lead());
		for (int other = 0; other < match.players; ++other) {
			report.isSame = report.isSame && !link.isBroken(other);
		}
		for (std::size_t step = 0; step < std::min(digests[0].size(), digests[who].size()); ++step) {
			const std::uint32_t here = digests[0][step];
			const std::uint32_t there = digests[who][step];
			report.isSame = report.isSame && (here == 0 || there == 0 || here == there); // 0: en ese no se ha mirado
		}
	}
	for (int who = 0; who < match.players; ++who) {
		report.falls += computers[0].session.player(who).falls;
	}
	report.bytes = sent[0] / seconds;
	report.guestBytes = sent.back() / seconds;
	return report;
}

} // namespace

TEST_CASE("En una red de casa dos ordenadores juegan la misma partida, sin pararse") {
	for (const int number : {0, 24, 60}) {
		CAPTURE(number);
		const Report report = playTogether(createBlueprint(campaignLevels()[number]), {.delay = 0.002, .jitter = 0.004}, 30, "home-" + std::to_string(number));
		CHECK(report.isSame);
		CHECK(report.steps > 120 * 28);
		CHECK(report.stalls <= 6);
		CHECK(report.lead <= 9);
		CHECK(report.bytes < 6000);
	}
}

TEST_CASE("Y tres, o cuatro") {
	const Blueprint plan = createBlueprint(campaignLevels()[30]);
	for (const int players : {3, 4}) {
		CAPTURE(players);
		const Report report = playTogether(plan, {.delay = 0.002, .jitter = 0.004}, 30, "home-" + std::to_string(players), {.players = players});
		CHECK(report.isSame);
		CHECK(report.steps > 120 * 28);
		CHECK(report.stalls <= 6);
		CHECK(report.lead <= 11); // lo de las demás da dos saltos
		CHECK(report.bytes < 6000 * players);
		CHECK(report.guestBytes < 10'000); // la última tiene una pantalla muy rápida
	}
}

TEST_CASE("Todos contra todos, también con mala red: las mismas caídas y los mismos puntos en todas partes") {
	const PartyRules rules = {.mode = PartyMode::Versus, .goal = 99, .round = 1};
	int falls = 0;
	for (const Arena& arena : listArenas()) {
		CAPTURE(arena.id);
		const Report report = playTogether(createArena(arena), {.delay = 0.02, .jitter = 0.02, .loss = 0.05}, 40, std::string("versus-") + arena.id, {.players = 4, .rules = rules});
		CHECK(report.isSame);
		CHECK(report.steps > 120 * 34);
		falls += report.falls;
	}
	CHECK(falls >= 5); // a lo loco, pero alguna hay
}

TEST_CASE("Si una se va, o se le corta la red, las demás siguen con la misma partida") {
	const Blueprint plan = createBlueprint(campaignLevels()[30]);
	for (const int players : {2, 3, 4}) {
		CAPTURE(players);
		const Report report = playTogether(plan, {.delay = 0.01, .jitter = 0.01, .loss = 0.05}, 30, "leave-" + std::to_string(players), {.players = players, .leaveAt = 12});
		CHECK(report.isSame);
		CHECK(report.steps > 120 * 27);
	}
}

TEST_CASE("Los paquetes perdidos no cambian la partida, y casi no se notan") {
	const Blueprint plan = createBlueprint(campaignLevels()[24]);
	for (const Weather& weather : {Weather{0.003, 0.01, 0.05}, Weather{0.02, 0.02, 0.1}, Weather{0.06, 0.03, 0.02}, Weather{0.01, 0.05, 0.3}}) {
		CAPTURE(weather.delay);
		CAPTURE(weather.loss);
		const Report report = playTogether(plan, weather, 40, "storm-" + std::to_string(weather.loss));
		CHECK(report.isSame);
		CHECK(report.steps > 120 * 34);
		CHECK(report.lead <= Lockstep::kMostLead);
		CHECK(report.biggest < 1200); // cabe en un solo paquete de la red
		const Report crowd = playTogether(plan, weather, 40, "crowd-" + std::to_string(weather.loss), {.players = 4});
		CHECK(crowd.isSame);
		CHECK(crowd.steps > 120 * 34);
		CHECK(crowd.biggest < 1200);
	}
}

TEST_CASE("El adelanto crece solo si la red va mal, y vuelve a bajar") {
	const Blueprint plan = createBlueprint(campaignLevels()[3]);
	const Report near = playTogether(plan, {.delay = 0.001}, 30, "near");
	const Report far = playTogether(plan, {.delay = 0.08}, 30, "far");
	CHECK(near.lead <= 7);
	CHECK(far.lead >= 10);
	CHECK(far.stalls < 40);
}

TEST_CASE("La vista gira al instante, aunque a la partida le llegue después") {
	const Blueprint plan = createBlueprint(campaignLevels()[0]);
	Session session(plan, 2);
	Session other(plan, 2);
	Lockstep here(0, 2);
	Lockstep there(1, 2);
	const double start = session.look().yaw;
	Look turn = {0.5, 0};
	here.command(turnOrder(turn));
	CHECK(here.pendingTurn().yaw == doctest::Approx(0.5));
	for (int frame = 0; frame < 20; ++frame) {
		here.advance(session, {}, 1.0 / 60);
		there.advance(other, {}, 1.0 / 60);
		CHECK(session.look().yaw + here.pendingTurn().yaw == doctest::Approx(start + 0.5)); // ni se pierde ni se cuenta dos veces
		REQUIRE(there.read(0, here.write(1)));
		REQUIRE(here.read(1, there.write(0)));
	}
	CHECK(here.pendingTurn().yaw == doctest::Approx(0));
	CHECK(session.look().yaw == doctest::Approx(start + 0.5));
	CHECK(other.player(0).look.yaw == session.look().yaw);
}

TEST_CASE("Sin noticias de la otra persona, la partida espera") {
	const Blueprint plan = createBlueprint(campaignLevels()[0]);
	Session session(plan, 2);
	Lockstep link(0, 2);
	for (int frame = 0; frame < 60; ++frame) {
		link.advance(session, {}, 1.0 / 60);
	}
	CHECK(link.steps() == 0);
	CHECK(link.waited() == doctest::Approx(1).epsilon(0.05));
	CHECK(link.missing() == 1);
	CHECK(link.blend() <= 1);
	CHECK(session.position() == session.player(0).previous);
	CHECK(link.lead() == Lockstep::kFirstLead); // que aún no haya empezado no es culpa de la red
}

TEST_CASE("Si las dos partidas dejan de ser la misma, se nota enseguida") {
	const Blueprint plan = createBlueprint(campaignLevels()[0]);
	Session session(plan, 2);
	Session other(plan, 2);
	Lockstep here(0, 2);
	Lockstep there(1, 2);
	const auto play = [&](int frames) {
		for (int frame = 0; frame < frames; ++frame) {
			here.advance(session, stepOrder({1, 0, false, false}), 1.0 / 60);
			there.advance(other, {}, 1.0 / 60);
			there.read(0, here.write(1));
			here.read(1, there.write(0));
		}
	};
	play(120);
	CHECK_FALSE(here.isBroken(1));
	CHECK_FALSE(there.isBroken(0));
	other.watch(0);
	other.turn(1e-9, 0); // casi nada
	other.watch(1);
	play(120);
	CHECK(here.isBroken(1));
	CHECK(there.isBroken(0));
}

TEST_CASE("Lo que llega de la red se comprueba: ni trucos, ni números imposibles, ni bytes al azar") {
	const Blueprint plan = createBlueprint(campaignLevels()[0]);
	const auto isTaken = [&](const Order& order) {
		Session session(plan, 2);
		Lockstep here(0, 2);
		Lockstep there(1, 2);
		there.command(order);
		there.advance(session, {}, 0);
		return here.read(1, there.write(0));
	};
	CHECK(isTaken({Order::Kind::Push}));
	CHECK(isTaken({Order::Kind::Turn, 1000, -1000}));
	CHECK_FALSE(isTaken({Order::Kind::Cheats, 1}));
	CHECK_FALSE(isTaken({Order::Kind::Weapon, 200}));
	CHECK_FALSE(isTaken({Order::Kind::Turn, 900'000'000, 0}));

	// Al azar, y también uno bueno con un byte cambiado: nunca se cuelga ni deja una partida imposible.
	Random random("garbage");
	int refused = 0;
	for (int i = 0; i < 20'000; ++i) {
		Session session(plan, 2);
		Lockstep here(0, 2);
		Bytes bytes;
		if (i % 2 == 0) {
			Lockstep there(1, 2);
			there.command({Order::Kind::Turn, 1234, 567});
			there.command({Order::Kind::Weapon, 2});
			there.advance(session, stepOrder({1, -0.5, true, false, true}), 0);
			bytes = there.write(0);
			bytes[static_cast<std::size_t>(random.below(static_cast<int>(bytes.size())))] = static_cast<std::uint8_t>(random.below(256));
		} else {
			bytes.resize(static_cast<std::size_t>(random.below(60)));
			std::generate(bytes.begin(), bytes.end(), [&] { return static_cast<std::uint8_t>(random.below(256)); });
		}
		refused += !here.read(1, bytes);
		if (i % 50 == 0) {
			here.advance(session, {}, 1);
			CHECK(std::isfinite(session.player(1).position[0]));
		}
	}
	CHECK(refused > 5000);
}

TEST_CASE("Que alguien se ha ido solo lo puede decir quien ha creado la partida, y todas saben a quién se espera") {
	const Blueprint plan = createBlueprint(campaignLevels()[0]);
	std::vector<Session> sessions(3, Session(plan, 3));
	std::vector<Lockstep> links = {Lockstep(0, 3), Lockstep(1, 3), Lockstep(2, 3)};
	const auto play = [&](std::vector<int> present) {
		for (int frame = 0; frame < 60; ++frame) {
			for (const int who : present) {
				links[who].advance(sessions[who], stepOrder({1, 0, false, false}), 1.0 / 60);
			}
			for (const int who : present) {
				if (who != 0) {
					REQUIRE(links[who].read(0, links[0].write(who)));
					REQUIRE(links[0].read(who, links[who].write(0)));
				}
			}
		}
	};
	play({0, 1, 2});
	CHECK(links[1].missing() == -1);
	play({0, 1}); // la tercera se queda callada
	const int stopped = links[1].steps();
	CHECK(links[0].missing() == 2);
	CHECK(links[1].missing() == 2);

	links[1].drop(2); // no es quien manda
	play({0, 1});
	CHECK(links[1].steps() == stopped);
	links[0].drop(2);
	play({0, 1});
	CHECK(links[1].steps() > stopped + 60);
	for (const int who : {0, 1}) {
		CHECK(sessions[who].player(2).isGone);
		CHECK_FALSE(sessions[who].player(1).isGone);
	}
	CHECK_FALSE(links[0].isBroken(1));
	CHECK(links[0].read(2, links[2].write(0))); // y si aún llega algo suyo, ya no cuenta
	CHECK(digestOf(sessions[0]) != 0);
}

TEST_CASE("Elegir lo que se lanza y hacer una marca les llega a las demás") {
	Blueprint plan = createBlueprint(campaignLevels()[0]);
	std::vector<Session> sessions(2, Session(plan, 2));
	std::vector<Lockstep> links = {Lockstep(0, 2), Lockstep(1, 2)};
	for (int frame = 0; frame < 60; ++frame) {
		if (frame % 20 == 10) {
			links[1].command({Order::Kind::Pick, frame == 10 ? 1 : -1});
			Look turn = {0.5, 0};
			links[1].command(turnOrder(turn));
			links[1].command({Order::Kind::Mark});
		}
		for (const int who : {0, 1}) {
			links[who].advance(sessions[who], stepOrder({}), 1.0 / 60);
		}
		REQUIRE(links[1].read(0, links[0].write(1)));
		REQUIRE(links[0].read(1, links[1].write(0)));
	}
	CHECK_FALSE(sessions[0].chalk().empty());
	CHECK(sessions[0].chalk() == sessions[1].chalk());
	CHECK(sessions[0].chalk()[0].owner == 1);
}

TEST_CASE("Que alguien mira por la mira, y que se quita las gafas, lo saben todas") {
	Blueprint plan = createBlueprint(campaignLevels()[0]);
	plan.items = {{ItemKind::NightVision, plan.layout.start}};
	std::vector<Session> sessions(2, Session(plan, 2));
	std::vector<Lockstep> links = {Lockstep(0, 2), Lockstep(1, 2)};
	for (int frame = 0; frame < 120; ++frame) {
		if (frame == 60) {
			links[1].command({Order::Kind::Goggles});
		}
		for (const int who : {0, 1}) {
			links[who].advance(sessions[who], stepOrder({.aim = who == 1}), 1.0 / 60);
		}
		REQUIRE(links[1].read(0, links[0].write(1)));
		REQUIRE(links[0].read(1, links[1].write(0)));
	}
	for (const Session& session : sessions) {
		CHECK_FALSE(session.player(0).isAiming);
		CHECK(session.player(1).isAiming);
		CHECK(session.player(0).areGogglesOn);
		CHECK_FALSE(session.player(1).areGogglesOn);
		CHECK(session.player(1).powerLeft[static_cast<int>(Power::NightVision)] > session.player(0).powerLeft[static_cast<int>(Power::NightVision)]);
	}
}

TEST_CASE("La partida de prueba sale siempre igual") {
	CHECK(digestOfRules() == digestOfRules());
}
