#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/teleport.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Dos pasillos sin nada en medio, el de arriba con el inicio y el de abajo con la salida: S . . x / x . . E.
Blueprint createShores(bool gravity) {
	Blueprint plan = createEmptyBlueprint({4, 1, 2});
	Maze& maze = plan.layout;
	maze.start = 0;
	maze.exit = maze.indexOf({3, 0, 1});
	for (int x = 0; x < 3; ++x) {
		setLink(maze, maze.indexOf({x, 0, 0}), East, true);
		setLink(maze, maze.indexOf({x, 0, 1}), East, true);
	}
	plan.teleports[0] = {3, maze.indexOf({0, 0, 1})};
	plan.gravity = gravity;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

bool hasProblem(const Blueprint& plan, const char* text) {
	const std::vector<Problem> problems = checkBlueprint(plan);
	return std::any_of(problems.begin(), problems.end(), [&](const Problem& problem) { return problem.text.find(text) != std::string::npos; });
}

int countJumps(Session& session) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), GameEvent::Teleported));
}

} // namespace

TEST_CASE("Se entra en un teletransporte y se sale por el otro, y para volver hay que salir antes de la celda") {
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Session session(createShores(gravity));
		const Maze& maze = session.maze();
		const int beyond = maze.indexOf({0, 0, 1});
		CHECK(session.hintPath().size() == 8); // tres pasos, el salto y otros tres
		session.showHint();
		REQUIRE(Bot(session).goTo(2));
		for (int frame = 0; frame < 240 && session.currentCell() != beyond; ++frame) {
			session.step({1, 0, false, false}, kFrame);
			CHECK(length(session.positionAt(0.5) - session.position()) < 0.1); // no se le ve cruzar el laberinto
		}
		REQUIRE(session.currentCell() == beyond);
		CHECK(countJumps(session) == 1);
		CHECK(std::cos(session.look().yaw - std::numbers::pi / 2) > 0.99); // mira hacia el pasillo
		CHECK_FALSE(session.hasCrossed(3, East));
		CHECK(session.hasVisited(3));
		// Quieto, o moviéndose por la celda, no pasa nada.
		for (int frame = 0; frame < 240; ++frame) {
			session.step({frame < 20 ? 0.5 : 0.0, 0, false, false}, kFrame);
		}
		CHECK(session.currentCell() == beyond);
		CHECK(countJumps(session) == 0);
		// Al salir y volver a entrar, vuelve.
		REQUIRE(Bot(session).stepTo(beyond + 1));
		REQUIRE(Bot(session).stepTo(beyond));
		CHECK(session.currentCell() == 3);
		CHECK(countJumps(session) == 1);
		REQUIRE(Bot(session).sneakTo(maze.exit));
		CHECK(session.isFinished());
	}
}

TEST_CASE("También cayendo por una trampilla: aparece entero al otro lado, y sigue") {
	Blueprint plan = createEmptyBlueprint({3, 2, 2});
	Maze& maze = plan.layout;
	maze.start = maze.indexOf({0, 1, 0});
	maze.exit = maze.indexOf({2, 0, 1});
	const int above = maze.indexOf({1, 1, 0});
	const int below = maze.indexOf({1, 0, 0});
	setLink(maze, maze.start, East, true);
	setLink(maze, above, Down, true);
	setLink(maze, maze.indexOf({1, 0, 1}), East, true);
	plan.teleports[2] = {below, maze.indexOf({1, 0, 1})};
	plan.gravity = true;
	Session session(plan);
	REQUIRE(Bot(session).goTo(above));
	REQUIRE(Bot(session).stepTo(below));
	CHECK(session.currentCell() == plan.teleports[2].other);
	CHECK_FALSE(hitsWall(session.walls(), session.position(), kWalkBody));
	REQUIRE(Bot(session).goTo(maze.exit));
	CHECK(session.isFinished());
}

TEST_CASE("Los vigilantes no usan los teletransportes: sirven para darles esquinazo") {
	Blueprint plan = createShores(false);
	plan.guards = {{1, Patrol::Still}};
	Session session(plan);
	CHECK(session.layout().jumpFrom(3) == -1);
	CHECK(session.walls().jumpFrom(3) == -1);
	Bot(session).sneakTo(3);
	CHECK(findPath(session.layout(), 1, session.maze().indexOf({0, 0, 1})).empty());
}

TEST_CASE("Para revisar un nivel cuentan los teletransportes, y a uno sin pareja no se le hace caso") {
	Blueprint plan = createShores(false);
	CHECK(checkBlueprint(plan).empty());
	plan.teleports[0].other = -1;
	CHECK(hasProblem(plan, "There is no way"));
	CHECK(hasProblem(plan, "The blue teleporter leads nowhere"));
	Session session(plan);
	Bot(session).goTo(3);
	CHECK(session.currentCell() == 3);
	CHECK(countJumps(session) == 0);

	// Un vigilante no llega a la otra orilla.
	plan = createShores(false);
	plan.guards = {{2, Patrol::Route, {plan.layout.indexOf({2, 0, 1})}}};
	CHECK(hasProblem(plan, "can't reach a stop"));
}

TEST_CASE("Los teletransportes se guardan en el fichero, y solo si los hay") {
	Blueprint plan = createShores(true);
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("|  x|") == std::string::npos);
	CHECK(text.find("# x y z teleporters") != std::string::npos);
	std::string error;
	const auto copy = readBlueprint(text, error);
	REQUIRE(copy);
	CHECK(copy->teleports == plan.teleports);
	CHECK(writeBlueprint(*copy) == text);
	plan.teleports = {};
	CHECK(writeBlueprint(plan).find("teleporters") == std::string::npos);

	const auto errorOf = [&](std::string drawing) {
		CHECK_FALSE(readBlueprint("mesh-maze 1\ngravity: yes\n" + drawing, error));
		return error;
	};
	CHECK(errorOf("floor 1\n+---+---+---+---+---+\n| S   x   x   x   E |\n+---+---+---+---+---+\n|                   |\n+---+---+---+---+---+\n").find("three times") != std::string::npos);
	const std::string row = "\n+---+---+\n|       |\n+---+---+\n";
	const std::string hatch = "floor 1\n+---+---+\n| S   ^ |" + row + "\nfloor 2\n+---+---+\n|     y |" + row;
	CHECK(errorOf(hatch).find("has no floor") != std::string::npos);
}

TEST_CASE("En el editor se ponen por parejas, se arrastran y se quitan") {
	Editor editor(createEmptyBlueprint({4, 2, 4}));
	const TeleportPlan& pair = editor.blueprint().teleports[1];
	const auto click = [&](int cell, bool isErasing = false) {
		editor.press({cell, -1}, isErasing);
		editor.release();
	};
	editor.tool = Tool::Hatch;
	editor.way = kTeleportWay + 1;
	click(5);
	CHECK(pair == TeleportPlan{5, -1});
	click(9);
	CHECK(pair == TeleportPlan{5, 9});
	click(9);
	CHECK(pair == TeleportPlan{5, 9});
	click(10); // ya están los dos: se va el primero
	CHECK(pair == TeleportPlan{9, 10});
	click(0); // encima del inicio no se puede
	CHECK(pair == TeleportPlan{9, 10});

	editor.press({9, -1}, false);
	editor.drag({13, -1});
	editor.drag({14, -1});
	editor.release();
	CHECK(pair == TeleportPlan{14, 10});
	CHECK(editor.undo() >= 0);
	CHECK(pair == TeleportPlan{9, 10});
	editor.redo();

	// Lo que se pone encima lo quita, y también abrirle una trampilla debajo, si hay gravedad.
	editor.tool = Tool::Crystal;
	click(14);
	CHECK(pair == TeleportPlan{-1, 10});
	editor.setGravity(true);
	editor.tool = Tool::Hatch;
	const int above = editor.blueprint().layout.indexOf({2, 1, 1});
	click(above);
	CHECK(pair == TeleportPlan{above, 10});
	editor.way = kLadderWay;
	click(editor.blueprint().layout.neighborOf(above, Down));
	CHECK(editor.blueprint().layout.hasLink(above, Down));
	CHECK(pair == TeleportPlan{-1, 10});
	click(10, true); // el botón derecho quita el que haya, sea cual sea la opción
	CHECK(pair == TeleportPlan{});
}

TEST_CASE("Al azar, unen callejones que están lejos, sin saltarse ninguna puerta, y siempre en los mismos sitios") {
	int placed = 0;
	for (int number = 0; number < 40; ++number) {
		CAPTURE(number);
		Level level = {"libre", "", "", 4 + number % 5, "salto" + std::to_string(number), number % 2 == 0};
		level.doors = number % 4;
		level.secrets = 2;
		level.teleports = kMaxTeleports;
		const Blueprint plan = createBlueprint(level);
		CHECK(createBlueprint(level).teleports == plan.teleports);
		const Maze open = layoutWithoutSecrets(plan);
		Maze closed = open;
		for (const LockPlan& lock : plan.locks) {
			if (lock.hasDoor()) {
				setLink(closed, lock.cell, lock.direction, false);
			}
		}
		std::set<int> cells;
		for (const TeleportPlan& pair : plan.teleports) {
			if (!pair.isWhole()) {
				CHECK(pair == TeleportPlan{});
				continue;
			}
			++placed;
			const int steps = stepsFrom(closed, pair.one)[pair.other];
			CHECK(steps >= 8);
			CHECK(steps < kUnreachable);
			for (const int cell : {pair.one, pair.other}) {
				CHECK(cells.insert(cell).second);
				CHECK(open.linkCount(cell) == 1); // nunca en medio del camino, delante de una puerta cerrada
				CHECK(fitsTeleport(plan, cell));
			}
		}
		std::string error;
		CHECK(readBlueprint(writeBlueprint(plan), error)); // cada cosa, en su celda
		Session session(plan);
		CHECK(session.hintPath().size() <= stepsFrom(plan.layout, 0).size());
		CHECK(checkBlueprint(plan).empty());
		REQUIRE(Bot(session).openDoors());
		REQUIRE(Bot(session).sneakTo(session.maze().exit));
	}
	CHECK(placed >= 90);
}

TEST_CASE("Por un teletransporte no se pasa de largo: a quien entra, se lo lleva") {
	// S . x . E, y la otra x en una celda sin ninguna salida: nunca se llega.
	Blueprint plan = createEmptyBlueprint({5, 1, 2});
	Maze& maze = plan.layout;
	maze.start = 0;
	maze.exit = 4;
	for (int x = 0; x < 4; ++x) {
		setLink(maze, x, East, true);
	}
	plan.teleports[0] = {2, 7};
	CHECK(hasProblem(plan, "There is no way from the start to the exit"));
	CHECK(hasProblem(plan, "The blue teleporter can leave the player shut in"));
	// Si se puede volver a entrar en la otra, se aparece en la de en medio, y ya se sigue.
	setLink(maze, 7, East, true);
	CHECK(checkBlueprint(plan).empty());
	Session session(plan);
	CHECK(session.hintPath() == std::vector<int>{0, 1, 2, 7, 8, 7, 2, 3, 4});
	REQUIRE(Bot(session).sneakTo(4));
	CHECK(session.isFinished());
}

TEST_CASE("Si las dos bocas dan a la misma celda, la pista lleva a la buena") {
	//  S . . x      Desde la celda 2 se entra en las dos. Entrando en la de abajo se sale por la de la derecha, y para
	//      x        pasar a la salida hay que aparecer en la de abajo.
	//      E
	Blueprint plan = createEmptyBlueprint({4, 1, 3});
	Maze& maze = plan.layout;
	maze.start = 0;
	const int low = maze.indexOf({2, 0, 1});
	maze.exit = maze.indexOf({2, 0, 2});
	for (int x = 0; x < 3; ++x) {
		setLink(maze, x, East, true);
	}
	setLink(maze, 2, South, true);
	setLink(maze, low, South, true);
	plan.teleports[1] = {3, low};
	Session session(plan);
	CHECK(session.hintPath() == std::vector<int>{0, 1, 2, 3, low, maze.exit});
	REQUIRE(Bot(session).goTo(maze.exit));
	CHECK(session.isFinished());
}

TEST_CASE("Una boca cuya única salida es una puerta cerrada puede dejar encerrado") {
	Blueprint plan = createShores(true);
	const int cell = plan.layout.indexOf({0, 0, 1});
	plan.locks[0] = {cell, East, 1};
	CHECK(hasProblem(plan, "The blue teleporter can leave the player shut in"));
	plan.locks[0] = {};
	plan.doors = {{cell, East}}; // una sin llave se abre sola
	CHECK_FALSE(hasProblem(plan, "The blue teleporter can leave the player shut in"));
}
