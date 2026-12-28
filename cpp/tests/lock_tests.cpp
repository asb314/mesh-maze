#include "bot.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <iterator>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

Level freeLevel(int size, const std::string& seed, bool gravity, int guards, int doors) {
	return {"libre", "", "", size, seed, gravity, false, Material::Plain, size, guards, doors};
}

} // namespace

TEST_CASE("Las llaves salen siempre en orden: cada una antes de su puerta, y la salida tras la última") {
	for (int size = 3; size <= 12; ++size) {
		for (int doors = 1; doors <= kMaxDoors; ++doors) {
			for (const int guards : {0, 2}) {
				CAPTURE(size);
				CAPTURE(doors);
				CAPTURE(guards);
				const Session session(freeLevel(size, "prueba", false, guards, doors));
				REQUIRE(static_cast<int>(session.locks().size()) == doors);
				Maze maze = session.maze();
				for (const Lock& lock : session.locks()) {
					const int beyond = maze.neighborOf(lock.cell, lock.direction);
					const std::vector<int> steps = stepsFrom(maze, maze.start);
					CHECK(steps[lock.keyCell] < kUnreachable);
					CHECK(steps[lock.cell] < kUnreachable);
					CHECK(steps[beyond] == kUnreachable); // no hay rodeo, ni con los pasos de más
					CHECK(steps[maze.exit] == kUnreachable);
					CHECK(findPath(maze, maze.start, maze.exit).empty());
					setLink(maze, lock.cell, lock.direction, true);
				}
				// Con todas abiertas se llega a todas partes.
				for (const int steps : stepsFrom(maze, maze.start)) {
					REQUIRE(steps < kUnreachable);
				}
				CHECK(maze.links == session.layout().links);
				for (const Crystal& crystal : session.crystals()) {
					for (const Lock& lock : session.locks()) {
						CHECK(crystal.cell != lock.keyCell);
					}
				}
			}
		}
	}
}

TEST_CASE("Cualquier laberinto libre con puertas se puede terminar") {
	for (const bool gravity : {false, true}) {
		for (const char* seed : {"a", "b", "c", "d", "e", "f"}) {
			CAPTURE(seed);
			CAPTURE(gravity);
			Session session(freeLevel(4, seed, gravity, 0, 2));
			Bot bot(session);
			REQUIRE(bot.openDoors());
			REQUIRE(bot.goTo(session.maze().exit));
			CHECK(session.isFinished());
		}
	}
}

TEST_CASE("Sin la llave no se pasa: avisa una vez. Con ella, la puerta se abre y así se queda") {
	Session session(freeLevel(4, "puerta", false, 0, 1));
	const Lock& lock = session.locks()[0];
	const int beyond = session.maze().neighborOf(lock.cell, lock.direction);
	Bot bot(session);
	REQUIRE(bot.goTo(lock.cell));
	session.takeEvents();
	REQUIRE_FALSE(lock.hasKey);
	const auto push = [&] {
		const Vec3 way = centerOf(session.maze().cellOf(beyond)) - session.position();
		session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, 0);
		for (int frame = 0; frame < 60; ++frame) {
			session.step({axisOf(lock.direction) == 1 ? 0.0 : 1.0, 0, lock.direction == Up, lock.direction == Down}, kFrame);
		}
	};
	push();
	CHECK(session.currentCell() == lock.cell);
	CHECK(session.blockingLock() == 0);
	CHECK(session.takeEvents() == std::vector<GameEvent>{GameEvent::DoorBlocked});

	REQUIRE(bot.goTo(lock.keyCell));
	CHECK(lock.hasKey);
	CHECK(session.blockingLock() == -1);
	CHECK(session.takeEvents() == std::vector<GameEvent>{GameEvent::KeyTaken});
	REQUIRE(bot.goTo(lock.cell));
	push();
	CHECK(lock.isOpen);
	CHECK(session.currentCell() == beyond);
	CHECK(session.takeEvents()[0] == GameEvent::DoorOpened);
	session.step({}, 1);
	CHECK(lock.openness == 1);
	CHECK(session.maze().links == session.layout().links);
}

TEST_CASE("La pista lleva a la llave, luego a la puerta y al final a la salida") {
	Session session(freeLevel(5, "pista", false, 0, 1));
	const Lock& lock = session.locks()[0];
	Bot bot(session);
	CHECK(session.hintPath().back() == lock.keyCell);
	REQUIRE(bot.goTo(lock.keyCell));
	CHECK(session.hintPath().front() == lock.keyCell);
	CHECK(session.hintPath().back() == session.maze().neighborOf(lock.cell, lock.direction));
	REQUIRE(bot.openDoors());
	CHECK(session.hintPath().back() == session.maze().exit);
}

TEST_CASE("El camino a la salida pasa por todas las llaves, celda a celda") {
	const Session session(freeLevel(6, "camino", false, 0, 3));
	const std::vector<int> way = findWayOut(session.maze(), session.locks(), -1);
	REQUIRE(way.size() > 1);
	CHECK(way.front() == session.maze().start);
	CHECK(way.back() == session.maze().exit);
	for (std::size_t i = 1; i < way.size(); ++i) {
		CHECK(findPath(session.layout(), way[i - 1], way[i]).size() == 2); // vecinas y sin pared en medio
	}
	for (const Lock& lock : session.locks()) {
		const auto key = std::find(way.begin(), way.end(), lock.keyCell);
		const auto door = std::adjacent_find(way.begin(), way.end(), [&](int from, int to) {
			return std::minmax(from, to) == std::minmax(lock.cell, session.maze().neighborOf(lock.cell, lock.direction));
		});
		CHECK(key < door); // primero la llave
		CHECK(door != way.end());
	}
	CHECK(findWayOut(createEmptyBlueprint({3, 1, 3}).layout, {}, -1).empty()); // todo son paredes
}

// Los pasos que da quien, en cada celda, da el primero que le dice la pista. -1 si no llega.
int followHint(const Blueprint& blueprint) {
	const Session session(blueprint);
	Maze maze = session.maze();
	std::vector<Lock> locks = session.locks();
	int cell = maze.start;
	int goal = session.goal();
	std::vector<int> people = blueprint.survivorCells();
	Arms arms = armsOf(blueprint);
	for (int steps = 0; steps < 10 * maze.cellCount(); ++steps) {
		if (cell == goal && goal == maze.exit) {
			return steps;
		}
		if (cell == goal) { // y ahora, a por la persona más cercana o, si no queda ninguna, a la salida
			std::erase(people, cell);
			goal = people.empty() ? maze.exit : findNearest(maze, locks, cell, people);
		}
		const std::vector<int> path = findNextPath(maze, locks, cell, goal, arms);
		if (path.empty()) {
			return -1;
		}
		if (path.size() > 1) {
			const bool isJump = maze.jumpFrom(cell) == path[1];
			cell = path[1];
			if (const int beyond = maze.jumpFrom(cell); beyond >= 0 && !isJump) {
				cell = beyond; // al entrar andando en un teletransporte, se lo lleva
				++steps;
			}
		}
		arms.isArmed = arms.isArmed || std::find(arms.cells.begin(), arms.cells.end(), cell) != arms.cells.end();
		for (Lock& lock : locks) {
			const bool isInSight = arms.isArmed && std::find(lock.aims.begin(), lock.aims.end(), cell) != lock.aims.end(); // de una diana
			lock.hasKey = lock.hasKey || isInSight || (lock.keyCell == cell && (!lock.isLever || path.back() == cell));
			if (!lock.isOpen && lock.hasKey && (lock.isLever || cell == lock.cell || cell == maze.neighborOf(lock.cell, lock.direction))) {
				lock.isOpen = true;
				setLink(maze, lock.cell, lock.direction, true);
			}
		}
	}
	return -1;
}

TEST_CASE("Quien sigue la pista paso a paso llega a la salida, sin dar vueltas") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		const Blueprint blueprint = createBlueprint(level);
		const Session session(blueprint);
		const int steps = followHint(blueprint);
		REQUIRE(steps > 0);
		CHECK(steps <= static_cast<int>(findWayOut(session.maze(), session.locks(), blueprint.idolCell(), blueprint.survivorCells(), armsOf(blueprint)).size()) + 4);
	}
}

TEST_CASE("Si hay dos puertas para salir, va a por la llave que da menos rodeo, y no cambia de idea") {
	// Un pasillo: la llave violeta está a 3 pasos al oeste y la naranja, a 2 al este. Cada puerta da a la salida por un lado.
	//     . V . . I . O        fila de abajo, con el inicio en medio
	//     v - - S - - o        la salida, en la de arriba, se alcanza por las dos puertas
	Blueprint plan = createEmptyBlueprint({7, 1, 2});
	Maze& maze = plan.layout;
	const auto at = [&](int x, int z) { return maze.indexOf({x, 0, z}); };
	for (int x = 0; x < 6; ++x) {
		setLink(maze, at(x, 0), East, true);
		setLink(maze, at(x, 1), East, true);
	}
	setLink(maze, at(1, 0), South, true); // tras la puerta violeta
	setLink(maze, at(5, 0), South, true); // y tras la naranja
	maze.start = at(3, 0);
	maze.exit = at(4, 1);
	plan.locks[0] = {at(1, 0), South, at(0, 0)};
	plan.locks[1] = {at(5, 0), South, at(6, 0)};
	const Session session(plan);
	// Por el este: 3 a la llave, 1 de vuelta, 1 por la puerta y 1 a la salida.
	CHECK(findNextPath(session.maze(), session.locks(), at(3, 0), maze.exit).back() == at(6, 0));
	CHECK(followHint(plan) == 6);
	maze.exit = at(1, 1);
	const Session other(plan);
	CHECK(findNextPath(other.maze(), other.locks(), at(3, 0), maze.exit).back() == at(0, 0));
	CHECK(followHint(plan) == 5);
}

TEST_CASE("Una puerta cerrada tapa la vista de los vigilantes, pero no les corta el paso") {
	Session session(freeLevel(6, "vigilada", false, kMaxGuards, 1));
	const Lock& lock = session.locks()[0];
	const int beyond = session.maze().neighborOf(lock.cell, lock.direction);
	CHECK_FALSE(canSee(session.maze(), false, lock.cell, beyond));
	CHECK(canSee(session.layout(), false, lock.cell, beyond));

	const std::vector<int> steps = stepsFrom(session.maze(), session.maze().start);
	std::set<bool> sides[kMaxGuards]; // a qué lado de la puerta ha estado cada uno
	for (int frame = 0; frame < 120 / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
		for (int i = 0; i < kMaxGuards; ++i) {
			sides[i].insert(steps[session.maze().indexAt(session.guards()[i].position())] == kUnreachable);
		}
	}
	CHECK(std::any_of(std::begin(sides), std::end(sides), [](const std::set<bool>& both) { return both.size() == 2; }));
	CHECK_FALSE(lock.isOpen);
}

TEST_CASE("Una palanca abre su puerta desde lejos, y solo si se tira de ella") {
	Level level = freeLevel(5, "palanca", true, 0, 2);
	level.levers = 2;
	Session session(level);
	Bot bot(session);
	const Lock& lock = session.locks()[0];
	REQUIRE(lock.isLever);
	CHECK(session.leverHere() == -1);
	CHECK(session.hintPath().back() == lock.keyCell);
	const std::vector<int> way = findWayOut(session.maze(), session.locks(), -1);
	REQUIRE_FALSE(way.empty());
	CHECK(std::find(way.begin(), way.end(), lock.keyCell) != way.end());

	REQUIRE(bot.goTo(lock.keyCell));
	CHECK(session.leverHere() == 0);
	CHECK_FALSE(lock.hasKey); // pasar por encima no basta
	CHECK(session.maze().indexAt(session.leverPosition(0)) == lock.keyCell);
	session.takeEvents();
	session.push();
	CHECK(lock.isOpen);
	CHECK(session.maze().hasLink(lock.cell, lock.direction));
	CHECK(session.walls().hasLink(lock.cell, lock.direction));
	CHECK(session.takeEvents() == std::vector<GameEvent>{GameEvent::LeverPulled});
	CHECK(session.lastLever() == 0); // también después, cuando ya no está en su celda
	CHECK(session.hintPath().back() == session.locks()[1].keyCell);
	session.push(); // ya no hace nada: empuja la pared, si hay
	const std::vector<GameEvent> events = session.takeEvents();
	CHECK(std::count(events.begin(), events.end(), GameEvent::LeverPulled) == 0);

	REQUIRE(bot.openDoors());
	REQUIRE(bot.goTo(session.maze().exit));
	CHECK(session.isFinished());
}

TEST_CASE("Mezclando llaves y palancas, cualquier laberinto se puede terminar") {
	for (const char* seed : {"a", "b", "c", "d"}) {
		CAPTURE(seed);
		Level level = freeLevel(5, seed, seed[0] % 2 == 0, 0, 3);
		level.levers = seed[0] - 'a';
		Session session(level);
		CHECK(std::count_if(session.locks().begin(), session.locks().end(), [](const Lock& lock) { return lock.isLever; }) == level.levers);
		Bot bot(session);
		REQUIRE(bot.openDoors());
		REQUIRE(bot.sneakTo(session.maze().exit));
		CHECK(session.isFinished());
	}
}

TEST_CASE("Si empieza junto a dos puertas, no avisa hasta que se mueve, y pide la primera llave") {
	const std::vector<Level>& levels = campaignLevels();
	Session session(*std::find_if(levels.begin(), levels.end(), [](const Level& level) { return level.id == "h06"; }));
	session.step({}, 1.0 / 120);
	CHECK(session.blockingLock() == -1);
	CHECK(session.takeEvents().empty());
	session.step({0.001, 0, false, false}, 1.0 / 120);
	CHECK(session.blockingLock() == 0); // la violeta: la naranja está detrás de ella
	CHECK(session.takeEvents() == std::vector<GameEvent>{GameEvent::DoorBlocked});
}
