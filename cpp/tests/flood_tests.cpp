#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/flood.h"
#include "core/hearing.h"
#include "core/session.h"
#include "core/water.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kStep = 1.0 / 120;

// Tres pasillos de cuatro celdas, uno encima de otro, con una escalera en una punta y la siguiente en la otra. Al dar el primer paso empieza a
// subir el agua hasta la planta de en medio.
Blueprint createTower(int seconds = 10) {
	Blueprint plan = createEmptyBlueprint({4, 3, 2});
	plan.gravity = true;
	const Maze& maze = plan.layout;
	for (int floor = 0; floor < 3; ++floor) {
		for (int x = 0; x < 3; ++x) {
			setLink(plan.layout, maze.indexOf({x, floor, 0}), East, true);
		}
	}
	setLink(plan.layout, maze.indexOf({3, 0, 0}), Up, true);
	setLink(plan.layout, maze.indexOf({0, 1, 0}), Up, true);
	plan.layout.start = maze.indexOf({0, 0, 0});
	plan.layout.exit = maze.indexOf({3, 2, 0});
	plan.triggers = {{.cause = Cause::Step, .cell = maze.indexOf({1, 0, 0}), .effect = Effect::Flood, .target = maze.indexOf({2, 1, 0}), .seconds = seconds}};
	return plan;
}

void wait(Session& session, double seconds) {
	for (double time = 0; time < seconds; time += kStep) {
		session.step({}, kStep);
	}
}

void walkTo(Session& session, int cell) {
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	for (double time = 0; time < 20 && session.currentCell() != cell; time += kStep) {
		session.step({.forward = 1}, kStep);
	}
	REQUIRE(session.currentCell() == cell);
}

Water waterIn(const Session& session, const Cell& cell) {
	return session.now().waters[session.layout().indexOf(cell)];
}

bool hasProblem(const Blueprint& plan, const std::string& part) {
	const std::vector<Problem> problems = checkBlueprint(plan);
	return std::any_of(problems.begin(), problems.end(), [&](const Problem& problem) { return problem.text.find(part) != std::string::npos; });
}

} // namespace

TEST_CASE("El agua llega a todo lo que está comunicado, desde abajo hasta la planta elegida") {
	Blueprint plan = createTower();
	const Maze& maze = plan.layout;
	const std::vector<std::vector<int>> floors = listFlood(plan, maze.indexOf({2, 1, 0}));
	REQUIRE(floors.size() == 2);
	CHECK(floors[0].size() == 4);
	CHECK(std::count(floors[0].begin(), floors[0].end(), maze.start) == 1); // también al inicio
	CHECK(floors[1].size() == 4);
	CHECK(listFlood(plan, maze.start).size() == 1); // hacia arriba no pasa
	CHECK(listFlood(plan, maze.exit).size() == 3);
	setLink(plan.layout, maze.indexOf({1, 0, 0}), East, false); // cortado, a ese lado solo llegaría por el otro
	CHECK(listFlood(plan, maze.indexOf({2, 1, 0}))[0].size() == 2);
	CHECK(checkBlueprint(createTower()).empty());
}

TEST_CASE("Al aire libre no se inunda, ni donde hay un ascensor") {
	Blueprint plan = createTower();
	const int middle = plan.layout.indexOf({2, 1, 0});
	plan.lifts = {plan.layout.indexOf({3, 0, 0})};
	CHECK_FALSE(fitsFlood(plan, plan.lifts[0]));
	CHECK_FALSE(fitsFlood(plan, plan.layout.indexOf({3, 1, 0}))); // a donde llega
	CHECK(fitsFlood(plan, middle));
	CHECK(listFlood(plan, middle).size() == 1); // no baja por él
	CHECK(hasProblem(plan, "wall of water"));
	plan.materials[middle] = Material::Field;
	CHECK_FALSE(fitsFlood(plan, middle));
	std::string error;
	CHECK_FALSE(readBlueprint(writeBlueprint(plan), error));
	CHECK_MESSAGE(error.find("the water can't reach") != std::string::npos, error);
}

TEST_CASE("El agua sube planta a planta: primero se anda por ella y luego se nada") {
	const Blueprint plan = createTower(10);
	Session session(plan);
	wait(session, 5);
	CHECK(waterIn(session, {0, 0, 0}) == Water::None);
	session.takeEvents();
	walkTo(session, 1);
	const std::vector<GameEvent> events = session.takeEvents();
	CHECK(std::count(events.begin(), events.end(), GameEvent::FloodStarted) == 1);
	wait(session, 2);
	CHECK(waterIn(session, {3, 0, 0}) == Water::Pond);
	CHECK(session.waterRise(1) == doctest::Approx(0.2).epsilon(0.05));
	CHECK(session.isWading());
	CHECK_FALSE(session.isInWater());
	CHECK_FALSE(isSilent(hearCurrent(session))); // se la oye correr
	wait(session, 3);
	CHECK(waterIn(session, {3, 0, 0}) == Water::Deep);
	CHECK(session.isInWater());
	CHECK(session.air() < 1);
	CHECK(waterIn(session, {3, 1, 0}) == Water::None);
	wait(session, 7);
	CHECK(waterIn(session, {3, 1, 0}) == Water::Pond);
	CHECK(session.waterRise(1) == 1);
	wait(session, 10);
	CHECK(waterIn(session, {3, 1, 0}) == Water::Deep);
	CHECK(waterIn(session, {3, 2, 0}) == Water::None);
	CHECK(session.blueprint() == plan); // el plano no cambia: ni el récord ni lo que se guarda
	CHECK(session.timesCaught() == 0);
}

TEST_CASE("Quien se ahoga vuelve al inicio, el agua se va y todo empieza otra vez") {
	const Blueprint plan = createTower(5);
	Session session(plan);
	CHECK(session.hasHearts());
	walkTo(session, 1);
	for (double time = 0; time < 60 && session.timesCaught() == 0; time += kStep) {
		session.step({}, kStep);
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK(session.currentCell() == plan.layout.start);
	CHECK(session.now() == plan);
	CHECK_FALSE(session.triggers()[0].isSprung);
	CHECK_FALSE(session.isInWater());
	CHECK(session.air() == 1);
	wait(session, 3);
	CHECK(session.now() == plan);
	walkTo(session, 1);
	wait(session, 1);
	CHECK(waterIn(session, {1, 0, 0}) == Water::Pond);
}

TEST_CASE("Con el agua detrás, o por encima, se llega a la salida") {
	for (const int seconds : {5, 20}) {
		Session session(createTower(seconds));
		CHECK(Bot(session).goTo(session.maze().exit));
		CHECK(session.isFinished());
		CHECK(session.timesCaught() == 0);
	}
}

TEST_CASE("El agua se lleva a los vigilantes, y no vuelven mientras esté") {
	Blueprint plan = createTower(5);
	plan.guards = {{.cell = plan.layout.indexOf({3, 0, 0})}, {.cell = plan.layout.indexOf({2, 2, 0})}};
	plan.skill = Skill::Nightmare;
	Session session(plan);
	Cheats cheats;
	cheats.set(Cheat::God, true);
	session.setCheats(cheats);
	walkTo(session, 1);
	wait(session, 60);
	CHECK_FALSE(session.guards()[0].isAlive());
	CHECK(session.guards()[1].isAlive()); // a la última planta no llega
	CHECK(session.layout().cellOf(session.layout().indexAt(session.guards()[1].position()))[1] == 2); // ni él baja
}

TEST_CASE("El agua apaga el fuego y se lleva el gas y la niebla") {
	Blueprint plan = createTower(5);
	const int far = plan.layout.indexOf({2, 0, 0});
	plan.burning[far] = true;
	plan.foggy[far] = true;
	plan.gases[plan.layout.indexOf({3, 0, 0})] = Gas::Green;
	Session session(plan);
	walkTo(session, 1);
	wait(session, 1);
	CHECK_FALSE(session.now().burning[far]);
	CHECK(session.now().foggy[far]);
	wait(session, 3);
	CHECK_FALSE(session.now().foggy[far]);
	CHECK_FALSE(session.now().hasGas());
}

TEST_CASE("Sin gravedad no hay superficie: el agua llega de golpe") {
	Blueprint plan = createTower(10);
	plan.gravity = false;
	Session session(plan);
	Bot(session).stepTo(1);
	wait(session, 3);
	CHECK(waterIn(session, {1, 0, 0}) == Water::None);
	wait(session, 2);
	CHECK(waterIn(session, {1, 0, 0}) == Water::Deep);
	CHECK(session.isInWater());
}
