#include "bot.h"
#include "core/blueprint_text.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <numbers>
#include <string>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo de seis celdas: el inicio, la palanca, dos celdas, la puerta y dos más con la salida al fondo.
//     S  a  .  .  A  .  E
Blueprint corridor(bool gravity = true) {
	Blueprint plan = createEmptyBlueprint({7, 1, 2});
	plan.gravity = gravity;
	const auto at = [&](int x) { return plan.layout.indexOf({x, 0, 0}); };
	for (int x = 0; x < 6; ++x) {
		setLink(plan.layout, at(x), East, true);
	}
	plan.layout.start = at(0);
	plan.layout.exit = at(6);
	plan.locks[1] = {at(3), East, at(1), true, true};
	return plan;
}

void wait(Session& session, double seconds) {
	for (double left = seconds; left > 0; left -= kFrame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
}

int countOf(const std::vector<GameEvent>& events, GameEvent wanted) {
	return static_cast<int>(std::count(events.begin(), events.end(), wanted));
}

} // namespace

TEST_CASE("Una puerta con tiempo se abre con la palanca, cuenta los segundos y se vuelve a cerrar") {
	Session session(corridor());
	Bot bot(session);
	const Lock& lock = session.locks()[0];
	REQUIRE(lock.isTimed());
	CHECK(lock.farCell == session.maze().indexOf({4, 0, 0}));
	REQUIRE(bot.goTo(lock.keyCell));
	CHECK(session.closingLock() == nullptr);
	session.takeEvents();
	session.push();
	CHECK(lock.isOpen);
	CHECK(session.closingLock() == &lock);
	CHECK(lock.closeLeft == lock.openSeconds);
	wait(session, lock.openSeconds - 0.5);
	CHECK(lock.isOpen);
	CHECK(lock.openness == 1);
	wait(session, 1.5);
	CHECK_FALSE(lock.isOpen);
	CHECK_FALSE(lock.hasKey); // la palanca vuelve a su sitio
	CHECK(lock.openness == 0);
	CHECK(session.closingLock() == nullptr);
	CHECK_FALSE(session.maze().hasLink(lock.cell, lock.direction));
	CHECK_FALSE(session.walls().hasLink(lock.cell, lock.direction));
	CHECK(countOf(session.takeEvents(), GameEvent::DoorTick) == static_cast<int>(lock.openSeconds) - 1);
	// Y se puede volver a tirar de ella, también antes de que se cierre.
	CHECK(session.hintPath() == std::vector<int>{lock.keyCell});
	session.push();
	wait(session, 2);
	session.push();
	CHECK(lock.closeLeft == lock.openSeconds);
	REQUIRE(bot.goTo(session.maze().exit));
	CHECK(session.isFinished());
}

TEST_CASE("Una puerta con tiempo se abre sola por detrás, y no pilla a quien está en medio") {
	for (const bool gravity : {true, false}) {
		CAPTURE(gravity);
		Session session(corridor(gravity));
		Bot bot(session);
		const Lock& lock = session.locks()[0];
		const int front = session.maze().indexOf({3, 0, 0});
		REQUIRE(bot.goTo(lock.keyCell));
		session.push();
		REQUIRE(bot.goTo(lock.farCell)); // justo al otro lado: aún la toca
		wait(session, 2 * lock.openSeconds);
		CHECK_FALSE(session.closingLock()); // ya ha pasado: no sigue contando
		REQUIRE(bot.goTo(session.maze().indexOf({5, 0, 0})));
		wait(session, 2);
		CHECK_FALSE(lock.isOpen);
		// El camino de vuelta no pide la palanca.
		CHECK(findNextPath(session.maze(), session.locks(), session.currentCell(), session.maze().start).back() == front);
		REQUIRE(bot.sneakTo(session.maze().start));
		CHECK(session.currentCell() == session.maze().start);
		wait(session, 2);
		CHECK_FALSE(lock.isOpen);
	}
}

TEST_CASE("Con las trampas de las llaves, una puerta con tiempo se abre siempre") {
	Session session(corridor());
	Cheats cheats;
	cheats.set(Cheat::Keys, true);
	session.setCheats(cheats);
	const Lock& lock = session.locks()[0];
	const int beyond = session.maze().neighborOf(lock.cell, lock.direction);
	for (int round = 0; round < 3; ++round) {
		REQUIRE(Bot(session).follow({{3, 0, 0}}));
		for (int frame = 0; frame < 240 && session.currentCell() != beyond; ++frame) {
			session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
			session.step({1, 0, false, false}, kFrame);
		}
		REQUIRE(session.currentCell() == beyond);
		REQUIRE(Bot(session).sneakTo(session.maze().start));
		wait(session, lock.openSeconds + 1);
		CHECK_FALSE(lock.isOpen);
	}
	CHECK(countOf(session.takeEvents(), GameEvent::KeyTaken) == 1);
}

TEST_CASE("Una palanca con tiempo se escribe en su línea, y las demás siguen como estaban") {
	Blueprint plan = corridor();
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("\nlevers: b\n") != std::string::npos);
	CHECK(text.find("\ntimed: b\n") != std::string::npos);
	std::string error;
	std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE(read);
	CHECK(read->locks == plan.locks);
	// Basta con la segunda: una con tiempo es siempre una palanca.
	std::string shorter = text;
	shorter.erase(shorter.find("levers: b\n"), 10);
	read = readBlueprint(shorter, error);
	REQUIRE(read);
	CHECK(read->locks == plan.locks);
	shorter.replace(shorter.find("timed: b"), 8, "timed: c");
	CHECK_FALSE(readBlueprint(shorter, error));
	plan.locks[1].isTimed = false;
	CHECK(writeBlueprint(plan).find("timed") == std::string::npos);
}

TEST_CASE("En cualquier laberinto da tiempo a ir de la palanca a su puerta, y se puede coger todo") {
	for (int seed = 0; seed < 10; ++seed) {
		CAPTURE(seed);
		const Level level = {.id = "libre", .name = "", .tip = "", .size = 4 + seed % 4, .seed = "reloj " + std::to_string(seed), .gravity = seed % 2 == 0, .crystals = 4, .doors = 3, .levers = 3, .timedLevers = 1 + seed % 3};
		Session session(level);
		Bot bot(session);
		for (const Lock& lock : session.locks()) {
			if (!lock.isTimed()) {
				if (!lock.isOpen) {
					REQUIRE(bot.sneakTo(lock.keyCell));
					session.push();
				}
				continue;
			}
			REQUIRE(bot.sneakTo(lock.keyCell));
			session.push();
			REQUIRE(bot.goTo(lock.farCell));
			REQUIRE(session.currentCell() == lock.farCell);
			CHECK(lock.closeLeft > 0.15 * lock.openSeconds); // y con algo de margen
		}
		for (const Crystal& crystal : session.crystals()) {
			REQUIRE(bot.sneakTo(crystal.cell)); // también los que han quedado atrás
			REQUIRE(crystal.taken);
		}
		REQUIRE(bot.sneakTo(session.maze().exit));
		CHECK(session.isFinished());
	}
}

TEST_CASE("El vuelo guiado también sale de un laberinto con puertas con tiempo") {
	for (int seed = 0; seed < 6; ++seed) {
		CAPTURE(seed);
		Session session({.id = "libre", .name = "", .tip = "", .size = 5, .seed = "piloto " + std::to_string(seed), .gravity = seed % 2 == 0, .doors = 3, .levers = 2, .timedLevers = 2});
		Cheats cheats;
		cheats.set(Cheat::Flight, true);
		session.setCheats(cheats);
		for (int frame = 0; frame < 120 * 120 && !session.isFinished(); ++frame) {
			session.step({}, kFrame);
		}
		CHECK(session.isFinished());
	}
}

TEST_CASE("Sin puertas con tiempo, un laberinto al azar sigue igual que antes") {
	Level level = {.id = "libre", .name = "", .tip = "", .size = 6, .seed = "igual", .doors = 3, .levers = 2};
	const Blueprint before = createBlueprint(level);
	level.timedLevers = 1;
	Blueprint after = createBlueprint(level);
	CHECK(std::count_if(after.locks.begin(), after.locks.end(), [](const LockPlan& lock) { return lock.isTimed; }) == 1);
	after.locks[0].isTimed = false;
	CHECK(before == after);
}
