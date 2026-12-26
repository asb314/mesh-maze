// Dos ordenadores que juegan la misma partida, unidos por una red de mentira que tarda, se retrasa y pierde paquetes.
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

	Computer(const Blueprint& plan, int me) : session(plan, 2), link(me) { session.watch(me); }
};

struct Packet {
	double arrival = 0;
	int to = 0;
	Bytes bytes;
};

struct Report {
	bool isSame = true;	 // en todos los pasos que han dado las dos
	int steps = 0;		 // los que han dado
	int stalls = 0;		 // fotogramas parados, sin contar el primer rato
	int lead = 0;		 // con cuánto adelanto ha terminado la que más
	double bytes = 0;	 // por segundo, de cada una
	std::size_t biggest = 0;
};

// Juegan las dos a lo loco. La segunda empieza un poco más tarde.
Report playTogether(const Blueprint& plan, const Weather& weather, double seconds, const std::string& seed, double lateStart = 0.2) {
	Computer computers[] = {Computer(plan, 0), Computer(plan, 1)};
	computers[1].nextFrame = lateStart;
	computers[1].frame = 1.0 / 59.3; // no hay dos pantallas iguales
	std::vector<Packet> flying;
	std::vector<std::uint32_t> digests[2];
	Random random(seed);
	Report report;
	int early = 0;
	double sent = 0;
	while (std::max(computers[0].nextFrame, computers[1].nextFrame) < seconds) {
		const int who = computers[0].nextFrame <= computers[1].nextFrame ? 0 : 1;
		Computer& computer = computers[who];
		const double now = computer.nextFrame;
		for (const Packet& packet : flying) {
			if (packet.to == who && packet.arrival <= now) {
				CHECK(computer.link.read(packet.bytes));
			}
		}
		std::erase_if(flying, [&](const Packet& packet) { return packet.to == who && packet.arrival <= now; });

		if (random.next() < 0.05) {
			computer.input = {random.next() < 0.85 ? 1.0 : -0.5, 0, random.next() < 0.3, random.next() < 0.2, random.next() < 0.3};
			if (random.next() < 0.3) {
				computer.link.command({Order::Kind::Push});
				computer.link.command({Order::Kind::Weapon, 1});
			}
		}
		Look turn = {(random.next() - 0.5) * 0.1, (random.next() - 0.5) * 0.02};
		computer.link.command(turnOrder(turn));
		const int before = computer.link.steps();
		computer.link.advance(computer.session, stepOrder(computer.input), computer.frame);
		if (computer.link.steps() > before) {
			digests[who].resize(static_cast<std::size_t>(computer.link.steps()));
			digests[who].back() = digestOf(computer.session);
		}
		const Bytes bytes = computer.link.write();
		sent += static_cast<double>(bytes.size());
		report.biggest = std::max(report.biggest, bytes.size());
		if (random.next() >= weather.loss) {
			flying.push_back({now + weather.delay + weather.jitter * random.next(), 1 - who, bytes});
		}
		if (now < 6) {
			early = computers[0].link.stalls() + computers[1].link.stalls();
		}
		computer.nextFrame += computer.frame;
	}
	report.steps = std::min(computers[0].link.steps(), computers[1].link.steps());
	for (int step = 0; step < report.steps; ++step) {
		const std::uint32_t here = digests[0][step];
		const std::uint32_t there = digests[1][step];
		report.isSame = report.isSame && (here == 0 || there == 0 || here == there); // 0: en ese no se ha mirado
	}
	report.isSame = report.isSame && !computers[0].link.isBroken() && !computers[1].link.isBroken();
	report.stalls = computers[0].link.stalls() + computers[1].link.stalls() - early;
	report.lead = std::max(computers[0].link.lead(), computers[1].link.lead());
	report.bytes = sent / seconds / 2;
	return report;
}

} // namespace

TEST_CASE("En una red de casa los dos ordenadores juegan la misma partida, sin pararse") {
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
	Lockstep here(0);
	Lockstep there(1);
	const double start = session.look().yaw;
	Look turn = {0.5, 0};
	here.command(turnOrder(turn));
	CHECK(here.pendingTurn().yaw == doctest::Approx(0.5));
	for (int frame = 0; frame < 20; ++frame) {
		here.advance(session, {}, 1.0 / 60);
		there.advance(other, {}, 1.0 / 60);
		CHECK(session.look().yaw + here.pendingTurn().yaw == doctest::Approx(start + 0.5)); // ni se pierde ni se cuenta dos veces
		REQUIRE(there.read(here.write()));
		REQUIRE(here.read(there.write()));
	}
	CHECK(here.pendingTurn().yaw == doctest::Approx(0));
	CHECK(session.look().yaw == doctest::Approx(start + 0.5));
	CHECK(other.player(0).look.yaw == session.look().yaw);
}

TEST_CASE("Sin noticias de la otra persona, la partida espera") {
	const Blueprint plan = createBlueprint(campaignLevels()[0]);
	Session session(plan, 2);
	Lockstep link(0);
	for (int frame = 0; frame < 60; ++frame) {
		link.advance(session, {}, 1.0 / 60);
	}
	CHECK(link.steps() == 0);
	CHECK(link.waited() == doctest::Approx(1).epsilon(0.05));
	CHECK(link.blend() <= 1);
	CHECK(session.position() == session.player(0).previous);
	CHECK(link.lead() == Lockstep::kFirstLead); // que aún no haya empezado no es culpa de la red
}

TEST_CASE("Si las dos partidas dejan de ser la misma, se nota enseguida") {
	const Blueprint plan = createBlueprint(campaignLevels()[0]);
	Session session(plan, 2);
	Session other(plan, 2);
	Lockstep here(0);
	Lockstep there(1);
	const auto play = [&](int frames) {
		for (int frame = 0; frame < frames; ++frame) {
			here.advance(session, stepOrder({1, 0, false, false}), 1.0 / 60);
			there.advance(other, {}, 1.0 / 60);
			there.read(here.write());
			here.read(there.write());
		}
	};
	play(120);
	CHECK_FALSE(here.isBroken());
	CHECK_FALSE(there.isBroken());
	other.watch(0);
	other.turn(1e-9, 0); // casi nada
	other.watch(1);
	play(120);
	CHECK(here.isBroken());
	CHECK(there.isBroken());
}

TEST_CASE("Lo que llega de la red se comprueba: ni trucos, ni números imposibles, ni bytes al azar") {
	const Blueprint plan = createBlueprint(campaignLevels()[0]);
	const auto isTaken = [&](const Order& order) {
		Session session(plan, 2);
		Lockstep here(0);
		Lockstep there(1);
		there.command(order);
		there.advance(session, {}, 0);
		return here.read(there.write());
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
		Lockstep here(0);
		Bytes bytes;
		if (i % 2 == 0) {
			Lockstep there(1);
			there.command({Order::Kind::Turn, 1234, 567});
			there.command({Order::Kind::Weapon, 2});
			there.advance(session, stepOrder({1, -0.5, true, false, true}), 0);
			bytes = there.write();
			bytes[static_cast<std::size_t>(random.below(static_cast<int>(bytes.size())))] = static_cast<std::uint8_t>(random.below(256));
		} else {
			bytes.resize(static_cast<std::size_t>(random.below(60)));
			std::generate(bytes.begin(), bytes.end(), [&] { return static_cast<std::uint8_t>(random.below(256)); });
		}
		refused += !here.read(bytes);
		if (i % 50 == 0) {
			here.advance(session, {}, 1);
			CHECK(std::isfinite(session.player(1).position[0]));
		}
	}
	CHECK(refused > 5000);
}

TEST_CASE("La partida de prueba sale siempre igual") {
	CHECK(digestOfRules() == digestOfRules());
}
