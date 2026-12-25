#include "bot.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"

#include "doctest/doctest.h"

#include <algorithm>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto de esas celdas, con el inicio en una punta, la salida en la otra y una araña quieta.
Blueprint createCorridor(int spiderCell, int length = 9, Light light = Light::Lit) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	plan.layout.exit = length - 1;
	plan.lights.assign(plan.lights.size(), light);
	plan.characters = std::vector<CharacterPlan>{};
	plan.guards.push_back({spiderCell, Patrol::Still, {}, GuardKind::Spider});
	return plan;
}

// Anda hacia la salida (o de vuelta) esos segundos.
void run(Session& session, double seconds, double forward = 1) {
	for (double left = seconds; left > 0; left -= kFrame) {
		session.step({forward, 0, false, false}, kFrame);
	}
}

// Quieto, pero con el reloj en marcha.
void wait(Session& session, double seconds) { run(session, seconds, 0.001); }

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

} // namespace

TEST_CASE("Cada araña grande lleva cuatro pequeñas, y los vigilantes ninguna") {
	Blueprint plan = createCorridor(6);
	CHECK(Session(plan).spiderlings().size() == kBroodSize);
	CHECK(Session(plan).hasHearts());
	plan.guards.push_back({8, Patrol::Still});
	CHECK(Session(plan).spiderlings().size() == kBroodSize);
	plan.guards.erase(plan.guards.begin());
	CHECK_FALSE(Session(plan).hasHearts());
}

TEST_CASE("La picadura quita un corazón, y con el tercero se vuelve al principio") {
	Session session(createCorridor(4, 9));
	run(session, 0.8); // sale del inicio, a la vista
	int bites = 0;
	double lastBite = -9;
	while (session.timesCaught() == 0 && session.seconds() < 60) {
		const int before = session.hearts();
		session.step({0.001, 0, false, false}, kFrame);
		if (session.hearts() < before) {
			++bites;
			CHECK(session.seconds() - lastBite > 2); // entre una y otra da tiempo a escapar
			lastBite = session.seconds();
		}
	}
	CHECK(bites == kHearts - 1);
	CHECK(session.timesCaught() == 1);
	CHECK(session.currentCell() == session.maze().start);
	CHECK(session.hearts() == kHearts);
	CHECK(session.clingingCount() == 0);
	CHECK(countEvents(session, GameEvent::Bitten) == kHearts - 1);
	// Las pequeñas también vuelven al nido.
	for (const Spiderling& spiderling : session.spiderlings()) {
		CHECK(session.maze().indexAt(spiderling.position()) == 4);
	}
}

TEST_CASE("Un vigilante sigue atrapando a la primera") {
	Blueprint plan = createCorridor(4);
	plan.guards[0].kind = GuardKind::Plain;
	Session session(plan);
	run(session, 0.8);
	wait(session, 10);
	CHECK(session.timesCaught() == 1);
	CHECK(countEvents(session, GameEvent::Bitten) == 0);
}

TEST_CASE("En el inicio se cura") {
	Session session(createCorridor(4));
	run(session, 0.8);
	while (session.hearts() == kHearts && session.seconds() < 30) {
		wait(session, 0.1);
	}
	REQUIRE(session.hearts() == kHearts - 1);
	run(session, 3, -1);
	CHECK(session.currentCell() == session.maze().start);
	CHECK(session.hearts() == kHearts);
}

TEST_CASE("Las pequeñas solo molestan: se suben, frenan y se sueltan, pero no quitan vida") {
	// La madre, encerrada en la otra punta y lejos de la vista; las hijas ya vienen de camino.
	Session session(createCorridor(7, 12));
	run(session, 2.6); // hasta la celda 4, a tres de ellas
	int most = 0;
	int landed = 0;
	for (int i = 0; i < 100; ++i) {
		wait(session, 0.1);
		most = std::max(most, session.clingingCount());
		landed += countEvents(session, GameEvent::SpiderlingLanded);
		if (session.hearts() < kHearts || session.timesCaught() > 0) {
			break; // ha llegado la madre
		}
	}
	CHECK(most == kBroodSize);
	CHECK(landed >= kBroodSize);
}

TEST_CASE("Con arañas encima se va más despacio, y al soltarse, como siempre") {
	Blueprint plan = createCorridor(6, 24);
	const auto speedOf = [](Session& session) {
		const double before = session.position()[0];
		run(session, 0.25);
		return (session.position()[0] - before) / 0.25;
	};
	Session session(plan);
	run(session, 0.5);
	const double normal = speedOf(session);
	run(session, 1);
	while (session.clingingCount() < kBroodSize && session.seconds() < 20 && session.hearts() == kHearts) {
		wait(session, kFrame);
	}
	REQUIRE(session.clingingCount() == kBroodSize);
	const double slow = speedOf(session);
	CHECK(slow < 0.75 * normal);
	CHECK(slow > 0.6 * normal);
	// Con el modo dios, ni eso.
	Cheats cheats;
	cheats.set(Cheat::God, true);
	session.setCheats(cheats);
	CHECK(speedOf(session) == doctest::Approx(normal).epsilon(0.02));
	wait(session, 4.5);
	CHECK(session.clingingCount() < kBroodSize);
}

TEST_CASE("La linterna espanta a las pequeñas, pero no a la madre") {
	Session session(createCorridor(7, 12));
	session.toggleFlashlight();
	run(session, 2.6);
	int landed = 0;
	for (int i = 0; i < 300 && session.hearts() == kHearts; ++i) {
		wait(session, 0.1);
		landed += countEvents(session, GameEvent::SpiderlingLanded);
	}
	CHECK(landed == 0);
	CHECK(session.hearts() == kHearts - 1); // la madre sí ha llegado
}

TEST_CASE("Las que lleva encima se sueltan al encender la linterna") {
	Session session(createCorridor(6, 24));
	run(session, 1.75);
	while (session.clingingCount() < kBroodSize && session.seconds() < 20 && session.hearts() == kHearts) {
		wait(session, kFrame);
	}
	REQUIRE(session.clingingCount() == kBroodSize);
	session.toggleFlashlight();
	wait(session, 1);
	CHECK(session.clingingCount() == 0);
}

TEST_CASE("A oscuras y con la linterna apagada no se lanzan hasta tener al jugador al lado") {
	Session session(createCorridor(7, 12, Light::Dark));
	run(session, 2.6);
	wait(session, 4);
	CHECK(session.clingingCount() == 0);
	CHECK_FALSE(session.isChased());
	CHECK(session.isHidden());
}

TEST_CASE("Las pequeñas no se separan de su madre ni atraviesan paredes") {
	Level level = campaignLevels()[0];
	level.size = 6;
	level.seed = "nido";
	for (const bool gravity : {false, true}) {
		level.gravity = gravity;
		level.spiders = 2;
		Session session(level);
		REQUIRE(session.guards().size() == 2);
		REQUIRE(session.spiderlings().size() == 2 * kBroodSize);
		session.step({1, 0, false, false}, kFrame); // arranca el reloj; el jugador se queda en el inicio
		std::vector<Vec3> before;
		for (const Spiderling& spiderling : session.spiderlings()) {
			before.push_back(spiderling.position());
		}
		double farthest = 0;
		for (int frame = 0; frame < 60 * 120; ++frame) {
			session.step({0.001, 0, false, false}, kFrame);
			for (std::size_t i = 0; i < before.size(); ++i) {
				const Vec3& now = session.spiderlings()[i].position();
				const int from = session.layout().indexAt(before[i]);
				const int to = session.layout().indexAt(now);
				REQUIRE((from == to || findPath(session.layout(), from, to).size() == 2));
				REQUIRE(length(now - before[i]) < 0.03);
				farthest = std::max(farthest, length(now - session.guards()[i / kBroodSize].position()));
				before[i] = now;
			}
		}
		CHECK(farthest < 1.5);
	}
}

TEST_CASE("Las arañas se escriben en el fichero, y sin ellas no cambia nada") {
	Blueprint plan = createCorridor(4);
	plan.guards.push_back({6, Patrol::Random});
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("\nspider 1: still\n") != std::string::npos);
	CHECK(text.find("\nguard 2: random\n") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(*read == plan);

	plan.guards[0].kind = GuardKind::Plain;
	CHECK(writeBlueprint(plan).find("spider") == std::string::npos);
	CHECK_FALSE(readBlueprint("mesh-maze 1\nspider 1: still\nfloor 1\n+---+---+\n|S    E |\n+   +   +\n|       |\n+---+---+\n", error));
	CHECK(error.find("not in the drawing") != std::string::npos);
}

TEST_CASE("En los laberintos al azar salen vigilantes y arañas, y se pueden terminar") {
	int spiders = 0;
	int guards = 0;
	for (int i = 0; i < 40; ++i) {
		const Level level = createRandomLevel(Difficulty::Hard, "nido" + std::to_string(i));
		spiders += level.spiders;
		guards += level.guards;
	}
	CHECK(spiders > 10);
	CHECK(guards > 10);
	Level level = createRandomLevel(Difficulty::Hard, "nido");
	level.guards = 0;
	level.doors = 0;
	for (int i = 0; i < 4; ++i) {
		level.seed = "nido" + std::to_string(i);
		level.gravity = i % 2 == 0;
		level.spiders = 1 + i % kMaxGuards;
		Session session(level);
		CHECK(static_cast<int>(session.guards().size()) >= level.spiders);
		CHECK(Bot(session).sneakTo(session.maze().exit));
		MESSAGE("arañas " << level.spiders << ": " << session.seconds() << " s, objetivo " << session.targetSeconds() << ", vuelve al inicio " << session.timesCaught());
	}
}
