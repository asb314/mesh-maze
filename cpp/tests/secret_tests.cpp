#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/secret.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo de cinco celdas: S . . | E, con una puerta secreta en la raya y otro camino, el largo, por detrás.
Blueprint createHall() {
	Blueprint plan = createEmptyBlueprint({5, 1, 2});
	Maze& maze = plan.layout;
	maze.start = 0;
	maze.exit = 4;
	for (int x = 0; x < 4; ++x) {
		setLink(maze, maze.indexOf({x, 0, 0}), East, true);
		setLink(maze, maze.indexOf({x, 0, 1}), East, true);
	}
	setLink(maze, 0, South, true);
	setLink(maze, 4, South, true);
	plan.doors = {{2, East, true}};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

void wait(Session& session, double seconds) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step({}, kFrame);
	}
}

bool happens(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return std::find(events.begin(), events.end(), event) != events.end();
}

void face(Session& session, double yaw, double pitch = 0) {
	session.turn(yaw - session.look().yaw, pitch - session.look().pitch);
}

constexpr double kEastYaw = std::numbers::pi / 2;

} // namespace

TEST_CASE("Una puerta secreta es una pared hasta que la empujan") {
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Blueprint plan = createHall();
		plan.gravity = gravity;
		Session session(plan);
		Bot bot(session);
		REQUIRE(session.secrets().size() == 1);
		CHECK(session.doors().empty());
		for (const Maze* maze : {&session.maze(), &session.walls(), &session.layout()}) {
			CHECK_FALSE(maze->hasLink(2, East));
		}
		CHECK(session.hintPath().size() == 7); // la pista da el rodeo: no la delata
		REQUIRE(bot.goTo(2));
		face(session, kEastYaw);
		for (int frame = 0; frame < 120; ++frame) {
			session.step({1, 0, false, false}, kFrame);
		}
		CHECK(session.currentCell() == 2); // chocar no es empujar
		CHECK(session.foundSecrets() == 0);

		session.takeEvents();
		session.push();
		CHECK(happens(session, GameEvent::SecretFound));
		CHECK(session.foundSecrets() == 1);
		wait(session, 0.3);
		CHECK(session.secrets()[0].openness > 0);
		CHECK_FALSE(session.walls().hasLink(2, East)); // aún no se cabe por debajo
		session.push();
		CHECK_FALSE(happens(session, GameEvent::SecretFound)); // ya está subiendo
		wait(session, 1.5);
		CHECK(session.secrets()[0].openness == 1);
		for (const Maze* maze : {&session.maze(), &session.walls(), &session.layout()}) {
			CHECK(maze->hasLink(2, East));
		}
		CHECK_FALSE(session.blueprint().layout.links == layoutWithoutSecrets(plan).links); // el plano no cambia
		CHECK(session.blueprint() == plan);
		CHECK(session.hintPath().size() == 3);
		CHECK(bot.goTo(4));
		CHECK(session.isFinished());
	}
}

TEST_CASE("Se empuja la pared que se tiene enfrente, se mire arriba o abajo") {
	Session session(createHall());
	Bot bot(session);
	REQUIRE(bot.goTo(2));
	const auto push = [&](double yaw, double pitch) {
		face(session, yaw, pitch);
		session.takeEvents();
		session.push();
		return session.takeEvents();
	};
	using Events = std::vector<GameEvent>;
	CHECK(push(0, 0) == Events{GameEvent::WallPushed});			   // al norte, la pared de fuera
	CHECK(push(std::numbers::pi, 0) == Events{GameEvent::WallPushed}); // al sur, una de dentro
	CHECK(push(-kEastYaw, 0).empty());							   // al oeste no hay pared
	CHECK(push(0.7, 0) == Events{GameEvent::WallPushed});			   // más al norte que al este
	CHECK(push(0.9, 1.2) == Events{GameEvent::SecretFound});		   // y al revés, mirando al techo
}

TEST_CASE("Una puerta secreta se abre igual desde el otro lado y ya no se cierra") {
	Blueprint plan = createHall();
	setLink(plan.layout, 3, South, true); // sin pasar por la salida
	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.goTo(3));
	REQUIRE(session.currentCell() == 3);
	face(session, -kEastYaw);
	session.push();
	CHECK(session.foundSecrets() == 1);
	wait(session, 30);
	CHECK(session.walls().hasLink(3, West));
}

TEST_CASE("Un vigilante no ve ni pasa por una puerta secreta cerrada, y abierta sí") {
	Blueprint plan = createHall();
	plan.layout.start = 1;
	plan.guards = {{4}};
	plan.layout.exit = plan.layout.indexOf({0, 0, 1});
	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.goTo(2));
	REQUIRE(session.currentCell() == 2);
	const Maze closed = session.walls();
	CHECK_FALSE(canSee(closed, false, 4, 2, kGuardSight));
	face(session, kEastYaw);
	session.push();
	wait(session, 1.5);
	CHECK(canSee(session.walls(), false, 4, 2, kGuardSight));
	// La zona por la que pasea se decide con ella cerrada.
	const std::vector<bool> zone = patrolZone(plan, plan.guards[0]);
	CHECK(zone[3]);
	CHECK_FALSE(zone[2]);
}

TEST_CASE("Los secretos al azar son atajos que no hacen falta") {
	int placed = 0;
	for (const int size : {5, 7, 9}) {
		for (const bool gravity : {false, true}) {
			for (const int doors : {0, 2}) {
				Level level{"n", "", "", size, "secretos" + std::to_string(size), gravity, false, Material::Mixed, 3, 0, doors};
				const Blueprint before = createBlueprint(level);
				level.secrets = kMaxSecrets;
				const Blueprint plan = createBlueprint(level);
				CAPTURE(size);
				CAPTURE(doors);
				CHECK(plan == createBlueprint(level)); // siempre los mismos
				CHECK(layoutWithoutSecrets(plan) == before.layout);
				CHECK(plan.crystals == before.crystals);
				CHECK(plan.doors.size() <= static_cast<std::size_t>(kMaxSecrets));
				CHECK(checkBlueprint(plan).empty());
				placed += static_cast<int>(plan.doors.size());

				const Session session(plan); // con las puertas de color cerradas
				for (const DoorPlan& door : plan.doors) {
					const int beyond = plan.layout.neighborOf(door.cell, door.direction);
					CHECK(door.isSecret);
					CHECK(axisOf(door.direction) != 1);
					const int steps = stepsFrom(session.maze(), door.cell)[beyond];
					CHECK(steps >= 8);
					CHECK(steps < kUnreachable); // si no, se saltaría una puerta
					for (const int cell : {door.cell, beyond}) {
						CHECK(cell != plan.layout.start);
						CHECK(cell != plan.layout.exit);
					}
					for (const Prop& prop : propsOf(plan)) {
						CHECK_FALSE(plan.layout.joins(door.cell, door.direction, prop.cell, plan.layout.neighborOf(prop.cell, prop.wall)));
					}
				}
			}
		}
	}
	CHECK(placed >= 50); // casi siempre caben todos
}

TEST_CASE("El fichero de un nivel guarda los secretos") {
	Blueprint plan = createHall();
	plan.doors.push_back({plan.layout.indexOf({1, 0, 0}), South, true});
	setLink(plan.layout, 1, South, true);
	plan.doors.push_back({0, East});
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("# ? a secret door") != std::string::npos);
	CHECK(text.find("-?-") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	REQUIRE(copy);
	CHECK(copy->layout == plan.layout);
	CHECK(copy->doors.size() == 3);
	for (const DoorPlan& door : plan.doors) {
		CHECK(std::count(copy->doors.begin(), copy->doors.end(), door) == 1);
	}
	CHECK(writeBlueprint(*copy) == text);

	// Sin secretos, el fichero no los nombra.
	plan.doors = {{0, East}};
	CHECK(writeBlueprint(plan).find('?') == std::string::npos);
}

TEST_CASE("En un suelo no hay puertas secretas") {
	Blueprint plan = createEmptyBlueprint({2, 2, 2});
	setLink(plan.layout, 1, Up, true);
	std::string text = writeBlueprint(plan);
	text.replace(text.find("  ^"), 3, "  ?");
	std::string error;
	CHECK_FALSE(readBlueprint(text, error));
	CHECK(error.find("a secret door goes in a wall") != std::string::npos);
}

TEST_CASE("La revisión de un nivel avisa si hace falta un secreto para terminar") {
	const auto problemsOf = [](const Blueprint& plan) {
		std::vector<std::string> texts;
		for (const Problem& problem : checkBlueprint(plan)) {
			texts.push_back((problem.isSerious ? "! " : "") + problem.text);
		}
		return texts;
	};
	using Texts = std::vector<std::string>;
	Blueprint plan = createHall();
	CHECK(problemsOf(plan).empty());
	setLink(plan.layout, 0, South, false); // ya no hay otro camino
	CHECK(problemsOf(plan) == Texts{"! The only way to the exit is through a secret door or an ambush"});
	plan.doors.clear();
	CHECK(problemsOf(plan).empty());

	// Un cristal o la linterna sí pueden estar escondidos; una llave, solo si su puerta sobra.
	plan = createHall();
	setLink(plan.layout, 3, East, false);
	setLink(plan.layout, plan.layout.indexOf({3, 0, 1}), North, false);
	plan.crystals = {3};
	CHECK(problemsOf(plan).empty());
	plan.crystals.clear();
	plan.flashlight = 3;
	CHECK(problemsOf(plan).empty());
	plan.flashlight = -1;
	plan.locks[0] = {plan.layout.indexOf({2, 0, 1}), East, 3};
	CHECK(problemsOf(plan) == Texts{"! The violet ● key is behind a secret door or an ambush"});
	plan.locks[0] = {1, South, 3};
	setLink(plan.layout, 1, South, true);
	CHECK(problemsOf(plan).empty());
}

TEST_CASE("El editor pone y quita puertas secretas") {
	Editor editor(createEmptyBlueprint({4, 2, 4}));
	const auto click = [&](const Spot& spot, bool isErasing = false) {
		editor.press(spot, isErasing);
		editor.release();
	};
	const auto doors = [&]() -> const std::vector<DoorPlan>& { return editor.blueprint().doors; };
	const Maze& maze = editor.blueprint().layout;
	const int cell = maze.indexOf({1, 0, 1});

	// Un objeto contra esa pared se quita: no puede subir con ella.
	editor.tool = Tool::Prop;
	editor.prop = PropKind::Picture;
	click({cell, East});
	const auto hasPicture = [&] {
		const std::vector<Prop> props = propsOf(editor.blueprint());
		return std::any_of(props.begin(), props.end(), [&](const Prop& prop) { return prop.cell == cell && prop.wall == East; });
	};
	REQUIRE(hasPicture());

	editor.tool = Tool::Lock;
	editor.lock = kSecretColor;
	click({cell, East});
	CHECK(doors() == std::vector<DoorPlan>{{cell, East, true}});
	CHECK(maze.hasLink(cell, East));
	CHECK_FALSE(hasPicture());
	click({maze.indexOf({2, 0, 1}), West}); // la misma, desde el otro lado
	CHECK(doors().size() == 1);
	click({cell, Up});
	click({cell, -1}); // no lleva llave
	CHECK(doors().size() == 1);

	// Se cambia por otra y al revés.
	editor.lock = kNoColor;
	click({cell, East});
	CHECK(doors() == std::vector<DoorPlan>{{cell, East}});
	editor.lock = kSecretColor;
	click({cell, East});
	CHECK(doors() == std::vector<DoorPlan>{{cell, East, true}});
	editor.undo();
	CHECK_FALSE(doors()[0].isSecret);
	editor.redo();

	// Al quitarla queda la pared que parecía. Con otra puerta, el paso sigue abierto.
	click({cell, East}, true);
	CHECK(doors().empty());
	CHECK_FALSE(maze.hasLink(cell, East));
	editor.lock = kNoColor;
	click({cell, East});
	click({cell, East}, true);
	CHECK(doors().empty());
	CHECK(maze.hasLink(cell, East));
	editor.lock = kSecretColor;
	click({cell, East});

	// Sobrevive a los pasillos nuevos y a crecer; al cerrar el paso, se va.
	editor.shufflePassages("otros");
	CHECK(doors().size() == 1);
	CHECK(maze.hasLink(cell, East));
	editor.resize({5, 2, 4});
	const int moved = maze.indexOf({1, 0, 1});
	CHECK(doors() == std::vector<DoorPlan>{{moved, East, true}});
	editor.tool = Tool::Passage;
	click({moved, East}, true);
	CHECK(doors().empty());

	editor.tool = Tool::Lock;
	editor.lock = kNoColor;
	editor.chooseNextOption();
	CHECK(editor.lock == kSecretColor);
	editor.chooseNextOption();
	CHECK(editor.lock == kCrackColor);
	editor.chooseNextOption();
	CHECK(editor.lock == kAmbushColor);
	editor.chooseNextOption();
	CHECK(editor.lock == kGlassColor);
	editor.chooseNextOption();
	CHECK(editor.lock == kOpeningColor);
	editor.chooseNextOption();
	CHECK(editor.lock == kLowWallColor);
	editor.chooseNextOption();
	CHECK(editor.lock == kTrapColor);
	editor.chooseNextOption();
	CHECK(editor.lock == 0);
}

TEST_CASE("La mansión: por dentro de las paredes se llega a todo sin ver al vigilante") {
	const std::vector<Level>& levels = campaignLevels();
	const auto level = std::find_if(levels.begin(), levels.end(), [](const Level& other) { return other.id == "h13"; });
	REQUIRE(level != levels.end());
	Session session(*level);
	Bot bot(session);
	const Maze& maze = session.maze();
	REQUIRE(session.secrets().size() == 4);
	const std::size_t hidden = std::count_if(session.crystals().begin(), session.crystals().end(), [&](const Crystal& crystal) {
		return stepsFrom(maze, maze.start)[crystal.cell] == kUnreachable;
	});
	CHECK(hidden == 2);
	const auto pushAt = [&](const Cell& cell, double yaw) {
		REQUIRE(bot.goTo(maze.indexOf(cell)));
		REQUIRE(session.currentCell() == maze.indexOf(cell));
		face(session, yaw);
		const int before = session.foundSecrets();
		session.push();
		CHECK(session.foundSecrets() == before + 1);
		wait(session, 1.4);
	};
	pushAt({1, 0, 3}, kEastYaw);
	REQUIRE(bot.goTo(maze.indexOf({3, 1, 3})));
	CHECK(session.takenCount() == 1);
	pushAt({4, 1, 3}, 0);
	REQUIRE(bot.goTo(maze.exit));
	CHECK(session.isFinished());
	CHECK(session.timesCaught() == 0);
	CHECK(session.seconds() < session.targetSeconds());
}
