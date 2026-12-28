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

// ¿Está el laberinto como al empezar? Los objetos, en el de la partida, van siempre dichos.
bool isAsPlanned(const Session& session) {
	Blueprint now = session.now();
	now.props = session.blueprint().props;
	return now == session.blueprint();
}

// La misma torre al revés: se empieza arriba, y las dos plantas de abajo están llenas de agua. La trampilla para bajar está a la izquierda del
// inicio y, a la derecha, donde se vacía, un callejón.
Blueprint createSump(int seconds = 10) {
	Blueprint plan = createTower();
	const Maze& maze = plan.layout;
	setLink(plan.layout, maze.indexOf({2, 2, 0}), East, true);
	plan.layout.start = maze.indexOf({1, 2, 0});
	plan.layout.exit = maze.indexOf({0, 0, 0});
	for (int cell = 0; cell < maze.indexOf({0, 2, 0}); ++cell) {
		plan.waters[cell] = Water::Deep;
	}
	plan.triggers = {{.cause = Cause::Step, .cell = maze.indexOf({3, 2, 0}), .effect = Effect::Drain, .target = plan.layout.exit, .seconds = seconds}};
	return plan;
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
	CHECK(isAsPlanned(session));
	CHECK_FALSE(session.triggers()[0].isSprung);
	CHECK_FALSE(session.isInWater());
	CHECK(session.air() == 1);
	wait(session, 3);
	CHECK(isAsPlanned(session));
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

TEST_CASE("El agua que se saca es toda la que se junta con esa, desde la planta más alta") {
	Blueprint plan = createSump();
	const Maze& maze = plan.layout;
	const std::vector<std::vector<int>> floors = listDrain(plan, maze.exit);
	REQUIRE(floors.size() == 2);
	CHECK(maze.cellOf(floors[0][0])[1] == 1); // la de arriba, la primera
	CHECK(floors[0].size() == 4);
	CHECK(floors[1].size() == 4);
	CHECK(listDrain(plan, maze.indexOf({2, 1, 0})).size() == 1); // la de más abajo se queda
	setLink(plan.layout, maze.indexOf({1, 1, 0}), East, false); // las dos partes se juntan... por ningún sitio
	CHECK(listDrain(plan, maze.indexOf({0, 1, 0}))[0].size() == 2);
	CHECK(checkBlueprint(createSump()).empty());
	plan.waters.assign(plan.waters.size(), Water::None);
	CHECK_FALSE(fitsTrigger(plan, plan.triggers[0]));
}

TEST_CASE("El agua baja planta a planta, y ya no vuelve") {
	const Blueprint plan = createSump(10);
	Session session(plan);
	const Cell middle = {2, 1, 0};
	const Cell bottom = {2, 0, 0};
	session.takeEvents();
	walkTo(session, plan.triggers[0].cell);
	const std::vector<GameEvent> events = session.takeEvents();
	CHECK(std::count(events.begin(), events.end(), GameEvent::DrainStarted) == 1);
	wait(session, 5);
	CHECK(waterIn(session, middle) == Water::Deep);
	CHECK_FALSE(isSilent(hearCurrent(session))); // se la oye irse
	wait(session, 3);
	CHECK(waterIn(session, middle) == Water::Pond);
	CHECK(session.waterRise(plan.layout.indexOf(middle)) == doctest::Approx(0.2).epsilon(0.05));
	wait(session, 3);
	CHECK(waterIn(session, middle) == Water::None);
	CHECK(waterIn(session, bottom) == Water::Deep);
	wait(session, 10);
	CHECK_FALSE(session.now().hasWater());
	CHECK(session.blueprint() == plan);
	CHECK(Bot(session).goTo(plan.layout.exit)); // andando
	CHECK(session.air() == 1);
	CHECK(session.isFinished());
}

TEST_CASE("Donde se puede sacar el agua, el camino pasa antes por ahí; si no se puede llegar, se nada") {
	Blueprint plan = createSump(5);
	const int lever = plan.triggers[0].cell;
	{
		Session session(plan);
		const std::vector<int> way = session.wayOut();
		CHECK(std::count(way.begin(), way.end(), lever) == 1);
		CHECK(session.hintPath().back() == lever);
		walkTo(session, lever);
		CHECK(session.hintPath().back() == plan.layout.exit);
	}
	setLink(plan.layout, lever, West, false);
	{
		Session session(plan);
		CHECK(session.wayOut().size() == 10); // bajando por la trampilla y nadando
		CHECK(session.hintPath().back() == plan.layout.exit);
	}
	// Con dos que la sacan basta uno, el que esté más cerca.
	setLink(plan.layout, lever, West, true);
	plan.triggers.push_back(plan.triggers[0]);
	plan.triggers[1].cell = lever - 1;
	Session session(plan);
	CHECK(session.hintPath().back() == lever - 1);
	const std::vector<int> way = session.wayOut();
	CHECK(std::count(way.begin(), way.end(), lever) == 0);
}

TEST_CASE("El segundo que saca el agua empieza por donde aún la hay") {
	Blueprint plan = createSump(5);
	plan.triggers[0].target = plan.layout.indexOf({2, 1, 0}); // solo la planta de en medio
	plan.triggers.push_back({.cause = Cause::Step, .cell = plan.layout.indexOf({0, 2, 0}), .effect = Effect::Drain, .target = plan.layout.exit, .seconds = 5});
	Session session(plan);
	walkTo(session, plan.triggers[0].cell);
	wait(session, 12);
	CHECK(waterIn(session, {2, 1, 0}) == Water::None);
	CHECK(waterIn(session, {2, 0, 0}) == Water::Deep);
	REQUIRE(Bot(session).goTo(plan.triggers[1].cell));
	wait(session, 5.5);
	CHECK_FALSE(session.now().hasWater());
}

TEST_CASE("Un vigilante puede esperar bajo el agua si alguien la saca y lo llama") {
	Blueprint plan = createSump(5);
	const int home = plan.layout.indexOf({3, 0, 0});
	plan.guards = {{home}};
	CHECK(hasProblem(plan, "is under water"));
	plan.triggers.push_back({.cause = Cause::Step, .cell = plan.triggers[0].cell, .effect = Effect::Appear, .target = home});
	CHECK_FALSE(hasProblem(plan, "is under water"));
	Session session(plan);
	walkTo(session, plan.triggers[0].cell);
	wait(session, 5);
	CHECK(session.guards()[0].isAway());
	wait(session, 6);
	CHECK_FALSE(session.guards()[0].isAway()); // en cuanto se seca su sitio
}

TEST_CASE("Los vigilantes andan por donde ya no hay agua, y la corriente se para") {
	Blueprint plan = createSump(5);
	const int below = plan.layout.indexOf({0, 1, 0});
	plan.currents[below] = Up;
	Session session(plan);
	const int hatch = plan.layout.indexOf({0, 2, 0});
	CHECK_FALSE(session.roadsOf(GuardKind::Plain).hasLink(hatch, Down));
	CHECK(session.maze().currentAt(below) == Up);
	walkTo(session, plan.triggers[0].cell);
	wait(session, 6);
	CHECK(session.roadsOf(GuardKind::Plain).hasLink(hatch, Down));
	CHECK(session.maze().currentAt(below) == -1);
	CHECK(session.now().currents[below] == -1);
}

TEST_CASE("Lo que se ha vaciado se puede inundar después, y al volver al inicio queda vacío") {
	Blueprint plan = createSump(5);
	plan.triggers.push_back({.cause = Cause::Step, .cell = plan.layout.indexOf({2, 0, 0}), .effect = Effect::Flood, .target = plan.layout.indexOf({2, 1, 0}), .seconds = 5});
	Session session(plan);
	walkTo(session, plan.triggers[0].cell);
	wait(session, 11);
	CHECK_FALSE(session.now().hasWater());
	Bot bot(session);
	REQUIRE(bot.goTo(plan.triggers[1].cell));
	wait(session, 4);
	CHECK(session.isInWater());
	for (double time = 0; time < 60 && session.timesCaught() == 0; time += kStep) {
		session.step({}, kStep);
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK_FALSE(session.now().hasWater());
	CHECK(session.triggers()[0].isSprung);
	CHECK_FALSE(session.triggers()[1].isSprung);
}

TEST_CASE("Mucha agua seguida solo es un problema si no se saca antes") {
	Blueprint plan = createEmptyBlueprint({26, 1, 1});
	for (int cell = 0; cell + 1 < 26; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	plan.layout.start = 1;
	plan.layout.exit = 25;
	plan.gravity = false;
	std::fill(plan.waters.begin() + 3, plan.waters.begin() + 24, Water::Deep);
	CHECK(hasProblem(plan, "the air runs out"));
	plan.triggers = {{.cause = Cause::Step, .cell = 0, .effect = Effect::Drain, .target = 5, .seconds = 5}};
	CHECK_FALSE(hasProblem(plan, "the air runs out"));
	plan.triggers[0].cell = 24; // hay que pasar antes
	CHECK(hasProblem(plan, "the air runs out"));
}
