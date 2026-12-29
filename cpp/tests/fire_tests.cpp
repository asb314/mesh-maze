#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/fire.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto de ocho celdas, en el que quema el suelo de las que se digan.
Blueprint createCorridor(bool gravity, const std::vector<int>& burning) {
	Blueprint plan = createEmptyBlueprint({8, 1, 2});
	Maze& maze = plan.layout;
	maze.start = 0;
	maze.exit = 7;
	for (int x = 0; x < 7; ++x) {
		setLink(maze, x, East, true);
	}
	for (const int cell : burning) {
		plan.burning[cell] = true;
	}
	plan.gravity = gravity;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Lo cruza de punta a punta, sin pararse; con `jumps`, a saltos.
void cross(Session& session, bool jumps = false) {
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	for (int frame = 0; frame < 1200 && !session.isFinished(); ++frame) {
		session.step({1, 0, jumps, false}, kFrame);
	}
	CHECK(session.isFinished());
}

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

} // namespace

TEST_CASE("Una celda que quema se cruza sin pararse; dos seguidas quitan un corazón") {
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Session one(createCorridor(gravity, {2, 5}));
		CHECK(one.hasHearts());
		cross(one);
		CHECK(one.hearts() == kHearts);
		CHECK(countEvents(one, GameEvent::Burned) == 0);

		Session two(createCorridor(gravity, {3, 4}));
		cross(two);
		CHECK(two.hearts() == kHearts - 1);
		CHECK(countEvents(two, GameEvent::Burned) == 1);
	}
	CHECK_FALSE(Session(createCorridor(true, {})).hasHearts());
}

TEST_CASE("A saltos se pasa por encima de todas") {
	Session session(createCorridor(true, {2, 3, 4, 5}));
	cross(session, true);
	CHECK(session.hearts() == kHearts);
}

TEST_CASE("Quien se queda encima acaba en el inicio, curado; con el truco de dios, no se quema") {
	for (const bool isGod : {false, true}) {
		CAPTURE(isGod);
		Session session(createCorridor(true, {2}));
		Cheats cheats;
		cheats.set(Cheat::God, isGod);
		session.setCheats(cheats);
		REQUIRE(Bot(session).goTo(2));
		for (int frame = 0; frame < 60; ++frame) {
			session.step({}, kFrame);
		}
		CHECK((session.heat() > 0) == !isGod);
		for (int frame = 0; frame < 360; ++frame) {
			session.step({}, kFrame);
		}
		CHECK(session.timesCaught() == (isGod ? 0 : 1));
		CHECK(session.currentCell() == (isGod ? 2 : 0));
		CHECK(session.hearts() == kHearts);
		CHECK(session.heat() == 0);
	}
}

TEST_CASE("Al salir se enfría poco a poco") {
	Session session(createCorridor(true, {1}));
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	while (session.position()[0] < 2.05) {
		session.step({1, 0, false, false}, kFrame);
	}
	const double heat = session.heat();
	CHECK((heat > 0.4 && heat < 0.75));
	for (int frame = 0; frame < 60; ++frame) {
		session.step({}, kFrame);
	}
	CHECK(session.heat() == doctest::Approx(heat - 0.5 / kCoolSeconds));
}

TEST_CASE("El suelo que quema alumbra un poco, y los personajes no lo pisan") {
	Blueprint plan = createCorridor(true, {4});
	plan.lights.assign(plan.lights.size(), Light::Dark);
	CHECK(lightsOf(plan)[4] == Light::Dim);
	CHECK(lightsOf(plan)[3] == Light::Dark);
	CHECK_FALSE(fitsCharacter(plan, 4));
	const Maze ground = groundOf(plan, {CharacterKind::Robot, 2});
	CHECK(ground.hasLink(2, East));
	CHECK_FALSE(ground.hasLink(3, East));
}

TEST_CASE("El suelo que quema se guarda en el fichero, y solo si lo hay") {
	const Blueprint plan = createCorridor(true, {2, 5});
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("\nground 1\n..~..~..\n") != std::string::npos);
	std::string error;
	const auto copy = readBlueprint(text, error);
	REQUIRE(copy);
	CHECK(copy->burning == plan.burning);
	CHECK(writeBlueprint(*copy) == text);
	CHECK(writeBlueprint(createCorridor(true, {})).find("ground") == std::string::npos);
	std::string wrong = text;
	wrong.replace(wrong.find("\n..~"), 4, "\n~.~"); // en el inicio
	CHECK_FALSE(readBlueprint(wrong, error));
	CHECK(error.find("can't burn at the start") != std::string::npos);
}

TEST_CASE("En el editor se pinta arrastrando, y se apaga donde deja de caber") {
	Editor editor(createEmptyBlueprint({4, 2, 4}));
	const Blueprint& plan = editor.blueprint();
	const int row = plan.layout.indexOf({0, 1, 1});
	editor.tool = Tool::Hatch;
	editor.way = kFireWay;
	editor.press({row, -1}, false);
	editor.drag({row + 3, -1});
	editor.release();
	CHECK(std::count(plan.burning.begin(), plan.burning.end(), true) == 4);
	editor.press({row + 1, -1}, true);
	editor.release();
	CHECK_FALSE(plan.burning[row + 1]);
	CHECK(editor.undo() == row + 1);
	editor.press({plan.layout.start, -1}, false);
	editor.release();
	CHECK_FALSE(plan.burning[plan.layout.start]);
	// Volando, una trampilla deja la celda de arriba sin suelo. Con gravedad queda el borde.
	editor.way = kLadderWay;
	editor.press({plan.layout.neighborOf(row, Down), -1}, false);
	editor.release();
	CHECK_FALSE(plan.burning[row]);
	editor.undo();
	editor.setGravity(true);
	editor.press({plan.layout.neighborOf(row, Down), -1}, false);
	editor.release();
	CHECK(plan.burning[row]);
}

TEST_CASE("Al azar, las celdas que queman van sueltas, lejos del inicio, y se cruzan sin perder nada") {
	int placed = 0;
	for (int number = 0; number < 24; ++number) {
		CAPTURE(number);
		Level level = {"libre", "", "", 4 + number % 5, "quema" + std::to_string(number), number % 2 == 0};
		level.fires = 6;
		const Blueprint plan = createBlueprint(level);
		CHECK(createBlueprint(level).burning == plan.burning);
		const std::vector<int> steps = stepsFrom(plan.layout, plan.layout.start);
		for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
			if (!plan.burning[cell]) {
				continue;
			}
			++placed;
			CHECK(steps[cell] >= 3);
			CHECK_FALSE(plan.isTaken(cell));
			for (int direction = 0; direction < kDirectionCount; ++direction) {
				CHECK_FALSE((plan.layout.hasLink(cell, direction) && plan.burning[plan.layout.neighborOf(cell, direction)]));
			}
		}
		Session session(plan);
		REQUIRE(Bot(session).goTo(session.maze().exit));
		CHECK(session.hearts() == kHearts);
	}
	CHECK(placed >= 120);
}

TEST_CASE("Volando, más de cinco celdas seguidas que queman no se pueden cruzar, y el editor lo avisa") {
	const auto isWarned = [](const Blueprint& plan) {
		const std::vector<Problem> problems = checkBlueprint(plan);
		return std::any_of(problems.begin(), problems.end(), [](const Problem& problem) { return problem.text.find("too much burning floor") != std::string::npos; });
	};
	CHECK_FALSE(isWarned(createCorridor(false, {1, 2, 3, 4, 5})));
	Session five(createCorridor(false, {1, 2, 3, 4, 5}));
	cross(five);
	Blueprint plan = createCorridor(false, {1, 2, 3, 4, 5, 6});
	CHECK(isWarned(plan));
	Session six(plan);
	six.turn(std::numbers::pi / 2 - six.look().yaw, 0);
	for (int frame = 0; frame < 1200; ++frame) {
		six.step({1, 0, false, false}, kFrame);
	}
	CHECK_FALSE(six.isFinished());
	// Con un rodeo, no hay nada que avisar. Andando se puede saltar.
	for (int x = 0; x < 7; ++x) {
		setLink(plan.layout, 8 + x, East, true);
	}
	setLink(plan.layout, 0, South, true);
	setLink(plan.layout, 7, South, true);
	CHECK_FALSE(isWarned(plan));
	CHECK_FALSE(isWarned(createCorridor(true, {1, 2, 3, 4, 5, 6})));
}
