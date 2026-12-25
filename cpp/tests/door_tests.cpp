#include "bot.h"
#include "core/blueprint_text.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto de siete celdas con una puerta sin llave entre la tercera y la cuarta. La salida, aparte.
Blueprint corridorPlan() {
	Blueprint plan = createEmptyBlueprint({7, 1, 2});
	for (int x = 0; x < 6; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.doors = {{2, East}};
	return plan;
}

void wait(Session& session, double seconds) {
	for (double left = seconds; left > 0; left -= kFrame) {
		session.step({0.001, 0, false, false}, kFrame); // quieto del todo, el reloj no arrancaría
	}
}

} // namespace

TEST_CASE("Una puerta sin llave se abre al acercarse y se cierra al alejarse") {
	Session session(corridorPlan());
	Bot bot(session);
	REQUIRE(session.doors().size() == 1);
	const Door& door = session.doors()[0];
	CHECK_FALSE(session.walls().hasLink(2, East));
	CHECK(session.maze().hasLink(2, East)); // para buscar caminos cuenta como un paso

	REQUIRE(bot.goTo(1));
	CHECK_FALSE(door.isOpen);
	session.takeEvents();
	REQUIRE(bot.goTo(3)); // se pasa sin pararse
	CHECK(door.isOpen);
	const std::vector<GameEvent> events = session.takeEvents();
	CHECK(std::count(events.begin(), events.end(), GameEvent::DoorMoved) == 1);
	CHECK(session.hasCrossed(2, East));

	REQUIRE(bot.goTo(5));
	wait(session, 1.5);
	CHECK_FALSE(door.isOpen);
	CHECK(door.openness == 0);
	CHECK_FALSE(session.walls().hasLink(2, East));
	REQUIRE(bot.goTo(0)); // y se vuelve igual
}

TEST_CASE("Una puerta sin llave no se cierra encima de quien se queda a la vuelta de la esquina") {
	// Una sala de dos por dos, con la puerta entre las dos celdas de arriba y las de abajo abiertas.
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Blueprint plan = createEmptyBlueprint({2, 1, 3});
		plan.gravity = gravity;
		setLink(plan.layout, 0, East, true);
		setLink(plan.layout, 0, South, true);
		setLink(plan.layout, 1, South, true);
		setLink(plan.layout, 2, East, true);
		plan.doors = {{0, East}};
		Session session(plan);
		// Se acerca a la puerta y se va por el lado, pegado a la pared, hasta quedar en la esquina.
		const auto goTo = [&](double x, double z) {
			for (int frame = 0; frame < 600; ++frame) {
				const double dx = x - session.position()[0];
				const double dz = z - session.position()[2];
				if (std::hypot(dx, dz) < 0.02) {
					break;
				}
				session.turn(std::atan2(dx, -dz) - session.look().yaw, -session.look().pitch);
				session.step({std::min(1.0, std::hypot(dx, dz) / 0.03), 0, false, false}, kFrame);
			}
		};
		goTo(0.9, 0.5);
		goTo(0.9, 1.08);
		wait(session, 3);
		const Vec3 before = session.position();
		goTo(0.5, 1.5);
		CHECK(length(session.position() - before) > 0.3); // no se ha quedado atrapado
		wait(session, 1.5);
		CHECK_FALSE(session.doors()[0].isOpen);
	}
}

TEST_CASE("Cerrada tapa la vista de los vigilantes, que la abren al pasar") {
	Blueprint plan = corridorPlan();
	plan.layout.start = plan.layout.indexOf({0, 0, 1});
	setLink(plan.layout, plan.layout.start, North, true);
	plan.guards = {{6, Patrol::Still}};
	const auto isSeenAt = [&](bool hasDoor) {
		plan.doors = hasDoor ? std::vector<DoorPlan>{{2, East}} : std::vector<DoorPlan>{};
		Session session(plan);
		Bot(session).goTo(1);
		wait(session, 1);
		return session.isChased();
	};
	CHECK(isSeenAt(false));
	CHECK_FALSE(isSeenAt(true));

	// Uno de ronda la abre y la cierra él solo, y el jugador, cerca, la oye.
	plan.guards = {{4, Patrol::Route, {2}}};
	plan.doors = {{2, East}};
	Session session(plan);
	std::set<bool> states;
	int heard = 0;
	for (int frame = 0; frame < 30 / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
		states.insert(session.doors()[0].isOpen);
		const std::vector<GameEvent> events = session.takeEvents();
		heard += static_cast<int>(std::count(events.begin(), events.end(), GameEvent::DoorMoved));
	}
	CHECK(states.size() == 2);
	CHECK(heard > 2);
}

TEST_CASE("En una trampilla es una tapa: sostiene hasta que se pisa, y por debajo se abre al subir") {
	Blueprint plan = createEmptyBlueprint({2, 2, 2});
	Maze& maze = plan.layout;
	plan.gravity = true;
	maze.start = maze.indexOf({0, 1, 0});
	const int above = maze.indexOf({1, 1, 0});
	const int below = maze.indexOf({1, 0, 0});
	setLink(maze, maze.start, East, true);
	setLink(maze, below, Up, true);
	plan.doors = {{below, Up}};
	Session session(plan);
	Bot bot(session);
	wait(session, 1);
	CHECK_FALSE(session.doors()[0].isOpen);
	REQUIRE(bot.goTo(below)); // la pisa y cae
	CHECK(session.currentCell() == below);
	wait(session, 1.5);
	CHECK_FALSE(session.doors()[0].isOpen);
	REQUIRE(bot.goTo(above)); // trepa, y se le abre
	CHECK(session.currentCell() == above);
}

TEST_CASE("Las puertas sin llave se reparten por el laberinto, y siempre se puede terminar") {
	for (const bool gravity : {false, true}) {
		for (const int size : {4, 6}) {
			CAPTURE(gravity);
			CAPTURE(size);
			const Level level{"libre", "", "", size, "sueltas", gravity, false, Material::Mixed, 2, 0, 1, Lighting::Everywhere, 0, kMaxPlainDoors};
			const Blueprint plan = createBlueprint(level);
			CHECK(plan.doors == createBlueprint(level).doors);
			CHECK(plan.doors.size() >= (size == 6 ? 10u : 4u));
			const Maze& maze = plan.layout;
			std::set<int> cells;
			for (const DoorPlan& door : plan.doors) {
				const int beyond = maze.neighborOf(door.cell, door.direction);
				CHECK(maze.hasLink(door.cell, door.direction));
				CHECK(cells.insert(door.cell).second); // nunca dos en la misma celda
				CHECK(cells.insert(beyond).second);
				CHECK_FALSE(plan.locks[0].isAt(maze, door.cell, door.direction));
				for (const int end : {maze.start, maze.exit}) {
					CHECK((door.cell != end && beyond != end));
				}
			}
			Session session(plan);
			Bot bot(session);
			REQUIRE(bot.openDoors());
			for (const Crystal& crystal : session.crystals()) {
				REQUIRE(bot.goTo(crystal.cell));
			}
			REQUIRE(bot.goTo(maze.exit));
			CHECK(session.isFinished());
		}
	}
	CHECK(createBlueprint({"n", "", "", 5, "ninguna", false, false, Material::Plain, 2}).doors.empty());
}

TEST_CASE("En el texto son una D, en un lado o en una subida") {
	const std::string text = "mesh-maze 1\ngravity: yes\n\nfloor 1\n+---+---+\n|S  D  D|\n+---+---+\n|   |   |\n+---+---+\n"
							 "\nfloor 2\n+---+---+\n|   |   |\n+---+-D-+\n|   |E  |\n+---+---+\n";
	std::string error;
	const auto plan = readBlueprint(text, error);
	CAPTURE(error);
	REQUIRE(plan);
	const Maze& maze = plan->layout;
	CHECK(plan->doors == std::vector<DoorPlan>{{0, East}, {1, Up}, {maze.indexOf({1, 1, 0}), South}});
	const std::string written = writeBlueprint(*plan);
	CHECK(written.find("# D a door without a key") != std::string::npos);
	CHECK(readBlueprint(written, error) == plan);
	Session session(*plan);
	CHECK(Bot(session).goTo(maze.exit));
	CHECK(session.isFinished());
}
