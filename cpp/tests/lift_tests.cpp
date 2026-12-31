#include "bot.h"
#include "core/blueprint_text.h"
#include "core/lift.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Dos plantas de cuatro celdas en fila, unidas por un ascensor en la última. El inicio, abajo a la izquierda; la salida,
// encima de él.
Blueprint createShaft() {
	Blueprint plan = createEmptyBlueprint({4, 2, 2});
	Maze& maze = plan.layout;
	maze.start = maze.indexOf({0, 0, 0});
	maze.exit = maze.indexOf({0, 1, 0});
	for (int x = 0; x < 3; ++x) {
		setLink(maze, maze.indexOf({x, 0, 0}), East, true);
		setLink(maze, maze.indexOf({x, 1, 0}), East, true);
	}
	setLink(maze, maze.indexOf({3, 0, 0}), Up, true);
	plan.lifts = {maze.indexOf({3, 0, 0})};
	plan.gravity = true;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

double feetOf(const Session& session) {
	return session.position()[1] - kWalkBody.below;
}

void play(Session& session, double seconds, const PlayerInput& input = {}) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step(input, kFrame);
	}
}

// Anda en línea recta hasta ese punto.
void walkTo(Session& session, double x, double z) {
	for (int frame = 0; frame < 1200; ++frame) {
		const double dx = x - session.position()[0];
		const double dz = z - session.position()[2];
		const double left = std::hypot(dx, dz);
		if (left < 0.01) {
			return;
		}
		session.turn(std::atan2(dx, -dz) - session.look().yaw, 0);
		session.step({std::min(1.0, left / 0.03), 0, false, false}, kFrame);
	}
	FAIL("no ha llegado");
}

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

} // namespace

TEST_CASE("Quien se queda en un ascensor sube, y para bajar tiene que salir y volver a entrar") {
	Session session(createShaft());
	walkTo(session, 3 + kHatchCenter, kHatchCenter);
	CHECK(countEvents(session, GameEvent::LiftMoved) == 0);
	play(session, 0.3);
	CHECK(feetOf(session) < 0.05); // espera un momento antes de salir
	play(session, 0.7);
	CHECK((feetOf(session) > 0.3 && feetOf(session) < 0.8));
	play(session, 1.2);
	CHECK(feetOf(session) == doctest::Approx(1).epsilon(0.01));
	CHECK(session.currentCell() == session.maze().indexOf({3, 1, 0}));
	CHECK(countEvents(session, GameEvent::LiftMoved) == 1);
	play(session, 3);
	CHECK(feetOf(session) == doctest::Approx(1).epsilon(0.01)); // no se pone a bajar solo
	play(session, 0.02, {.up = true}); // ni saltando encima
	play(session, 3);
	CHECK(feetOf(session) == doctest::Approx(1).epsilon(0.01));

	walkTo(session, 2.5, 0.2);
	walkTo(session, 3 + kHatchCenter, kHatchCenter);
	play(session, 2.5);
	CHECK(feetOf(session) == doctest::Approx(0).epsilon(0.01));
	CHECK(session.currentCell() == session.maze().indexOf({3, 0, 0}));
	CHECK(session.hasCrossed(session.maze().indexOf({3, 0, 0}), Up));
}

TEST_CASE("Con las teclas de subir y bajar se le manda sin esperar, y no se salta mientras lleva a alguien") {
	Session session(createShaft());
	walkTo(session, 3 + kHatchCenter, kHatchCenter);
	play(session, 1.2, {.up = true});
	CHECK(session.lifts()[0].height == doctest::Approx(1));
	CHECK(feetOf(session) >= 1);
	play(session, 1.2, {.down = true});
	CHECK(session.lifts()[0].height == doctest::Approx(0));
	CHECK(feetOf(session) == doctest::Approx(0).epsilon(0.01));
}

TEST_CASE("En un ascensor, y volando, la tecla de bajar no es para agacharse") {
	Session session(createShaft());
	CHECK(session.canCrouch());
	walkTo(session, 3.5, 0.5);
	CHECK_FALSE(session.canCrouch());
	Blueprint plan = createShaft();
	plan.gravity = false;
	CHECK_FALSE(Session(plan).canCrouch());
}

TEST_CASE("Si el inicio tiene un ascensor, no se lleva a quien aún no se ha movido") {
	Blueprint plan = createShaft();
	plan.layout.start = plan.lifts[0];
	Session session(plan);
	play(session, 3);
	CHECK(session.currentCell() == plan.layout.start);
	CHECK(feetOf(session) < 0.1);
	CHECK(session.seconds() == 0);
	walkTo(session, 3 + kHatchCenter, kHatchCenter);
	play(session, 3);
	CHECK(feetOf(session) > 0.9);
}

TEST_CASE("El ascensor viene a la planta de quien se acerca") {
	Blueprint plan = createShaft();
	std::swap(plan.layout.start, plan.layout.exit); // ahora se empieza arriba
	Session session(plan);
	CHECK(session.lifts()[0].height == 0);
	play(session, 2, {0.001, 0, false, false});
	CHECK(session.lifts()[0].height == doctest::Approx(1)); // está a tres pasos
	walkTo(session, 3.2, 0.2);
	play(session, 1);
	CHECK(feetOf(session) == doctest::Approx(1).epsilon(0.01));
	REQUIRE(Bot(session).goTo(session.maze().exit));
	CHECK(session.isFinished());
}

TEST_CASE("A quien va en el borde lo pone en el medio, para que quepa por la trampilla") {
	for (const double x : {kHatchFrom + 0.02, kHatchTo - 0.2}) {
		CAPTURE(x);
		Session session(createShaft());
		walkTo(session, 3 + x, kHatchCenter);
		for (int frame = 0; frame < 360; ++frame) {
			session.step({}, kFrame);
			REQUIRE_FALSE(hitsWall(session.walls(), session.position(), kWalkBody));
		}
		CHECK(feetOf(session) == doctest::Approx(1).epsilon(0.01));
	}
}

TEST_CASE("Quien se cae por el hueco aterriza en el ascensor, y a quien está debajo no lo aplasta") {
	Session session(createShaft());
	walkTo(session, 3 + kHatchCenter, kHatchCenter);
	while (session.lifts()[0].height < 0.05) { // nada más salir, se baja andando
		session.step({}, kFrame);
	}
	walkTo(session, 2.5, 0.5);
	play(session, 1.5);
	CHECK(feetOf(session) < 0.05);
	CHECK(session.lifts()[0].height == doctest::Approx(0)); // vuelve a por él

	// Desde arriba no hay forma de caer más allá de la plataforma.
	Walker walker;
	walker.position = {3 + kHatchCenter, 1.8, kHatchCenter};
	for (int frame = 0; frame < 240; ++frame) {
		walker = stepWalk(session.walls(), walker, 0, 0, false, false, kFrame, 0.6);
	}
	CHECK(walker.position[1] - kWalkBody.below == doctest::Approx(0.6).epsilon(0.01));
	CHECK(walker.grounded);
}

TEST_CASE("Sin gravedad, un ascensor es un paso como los demás") {
	Blueprint plan = createShaft();
	plan.gravity = false;
	Session session(plan);
	CHECK(session.lifts().empty());
	REQUIRE(Bot(session).goTo(session.maze().exit));
	CHECK(session.isFinished());
}

TEST_CASE("Los ascensores se guardan en el fichero, y sin suelo debajo no se admiten") {
	const Blueprint plan = createShaft();
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("L|") != std::string::npos);
	CHECK(text.find("# L like ^") != std::string::npos);
	std::string error;
	const auto copy = readBlueprint(text, error);
	REQUIRE(copy);
	CHECK(copy->lifts == plan.lifts);
	CHECK(copy->layout == plan.layout);
	CHECK(writeBlueprint(*copy) == text);

	const std::string row = "\n+---+---+\n|       |\n+---+---+\n";
	const std::string twice = "mesh-maze 1\nfloor 1\n+---+---+\n| S   L |" + row + "\nfloor 2\n+---+---+\n|     L |" + row + "\nfloor 3\n+---+---+\n| E     |" + row;
	CHECK_FALSE(readBlueprint(twice, error));
	CHECK(error.find("has no floor") != std::string::npos);
	CHECK_FALSE(readBlueprint("mesh-maze 1\nfloor 1\n+---+---+\n| S L|E |" + row, error)); // no hay a dónde subir
}

TEST_CASE("En el editor, un ascensor abre la subida, sustituye a la escalera y desaparece con una puerta") {
	Editor editor(createEmptyBlueprint({3, 4, 3}));
	const Blueprint& plan = editor.blueprint();
	const auto click = [&](int cell, bool isErasing = false) {
		editor.press({cell, -1}, isErasing);
		editor.release();
	};
	const int cell = plan.layout.indexOf({1, 0, 1});
	const int above = plan.layout.neighborOf(cell, Up);
	editor.tool = Tool::Hatch;
	editor.way = kLiftWay;
	click(cell);
	CHECK(plan.layout.hasLink(cell, Up));
	CHECK(plan.lifts == std::vector<int>{cell});
	click(above); // debajo ya hay una trampilla: ahí, una escalera
	CHECK(plan.lifts == std::vector<int>{cell});
	CHECK(plan.layout.hasLink(above, Up));
	editor.way = kLadderWay;
	click(cell);
	CHECK(plan.lifts.empty());
	CHECK(plan.layout.hasLink(cell, Up));
	CHECK(editor.undo() == cell);
	CHECK(plan.lifts == std::vector<int>{cell});
	click(cell, true);
	CHECK(plan.lifts.empty());
	CHECK_FALSE(plan.layout.hasLink(cell, Up));

	editor.way = kLiftWay;
	click(cell);
	editor.tool = Tool::Lock;
	editor.lock = kNoColor;
	editor.press({cell, Up}, false);
	editor.release();
	CHECK(plan.lifts.empty());
	CHECK(plan.findDoor(cell, Up));
}

TEST_CASE("Al azar, los ascensores van donde caben, y el laberinto se puede terminar") {
	int placed = 0;
	for (int number = 0; number < 24; ++number) {
		CAPTURE(number);
		Level level = {"libre", "", "", 4 + number % 4, "sube" + std::to_string(number), true};
		level.doors = number % 3;
		level.lifts = 4;
		const Blueprint plan = createBlueprint(level);
		CHECK(createBlueprint(level).lifts == plan.lifts);
		for (const int cell : plan.lifts) {
			CHECK(fitsLift(plan, cell));
			++placed;
		}
		Session session(plan);
		REQUIRE(Bot(session).openDoors());
		REQUIRE(Bot(session).sneakTo(session.maze().exit));
	}
	CHECK(placed >= 80);
}
