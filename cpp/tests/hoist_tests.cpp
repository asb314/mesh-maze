// Los montacargas.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/discovery.h"
#include "core/hoist.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false}; // quieto del todo, el reloj no arrancaría
constexpr PlayerInput kGoUp = {0, 0, true, false};
constexpr PlayerInput kGoDown = {0, 0, false, true};
constexpr PlayerInput kAhead = {1, 0, false, false};

// Una torre: en cada planta, un pasillo de cuatro celdas hacia el este. Por la segunda pasa el montacargas y en la cuarta hay escaleras.
Blueprint createTower(int floors = 4, int start = 0) {
	Blueprint plan = createEmptyBlueprint({4, floors, 2});
	plan.gravity = true;
	const Maze& maze = plan.layout;
	for (int floor = 0; floor < floors; ++floor) {
		for (int x = 0; x < 3; ++x) {
			setLink(plan.layout, maze.indexOf({x, floor, 0}), East, true);
		}
		if (floor + 1 < floors) {
			setLink(plan.layout, maze.indexOf({1, floor, 0}), Up, true);
			setLink(plan.layout, maze.indexOf({3, floor, 0}), Up, true);
			plan.hoists.push_back(maze.indexOf({1, floor, 0}));
		}
	}
	plan.layout.start = maze.indexOf({0, start, 0});
	plan.layout.exit = maze.indexOf({3, floors - 1, 1});
	setLink(plan.layout, plan.layout.exit, North, true);
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

void play(Session& session, double seconds, const PlayerInput& input = kStay) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step(input, kFrame);
	}
}

void look(Session& session, double yaw) {
	session.turn(yaw - session.look().yaw, -session.look().pitch);
}

const Hoist& hoistOf(const Session& session) {
	return session.hoists().at(0);
}

double feetOf(const Session& session) {
	return session.walker().feet();
}

} // namespace

TEST_CASE("Quien va encima lo manda: una planta por pulsación y, sin soltar, sigue") {
	Session session(createTower());
	Bot bot(session);
	REQUIRE(bot.goTo(1)); // en la planta de abajo ya está
	CHECK(session.isOnHoist());
	session.step(kGoUp, kFrame);
	bool isLevel = true;
	for (int frame = 0; frame < 240; ++frame) {
		session.step(kStay, kFrame);
		isLevel = isLevel && session.isOnHoist() && std::abs(feetOf(session) - hoistOf(session).height) < 0.01;
	}
	CHECK(isLevel);
	CHECK(hoistOf(session).height == 1);
	play(session, 4, kGoUp);
	CHECK(hoistOf(session).height == 3); // más arriba no hay nada
	CHECK(feetOf(session) == doctest::Approx(3).epsilon(0.01)); // y no salta
	CHECK_FALSE(session.isCrouched());
	play(session, 0.3, kGoDown);
	play(session, 0.1, kGoUp); // se arrepiente: da la vuelta
	play(session, 1);
	CHECK(hoistOf(session).height == 3);
	session.step(kGoDown, kFrame);
	play(session, 2);
	CHECK(hoistOf(session).height == 2);
	CHECK_FALSE(session.isCrouched());
	CHECK(session.timesCaught() == 0);
}

TEST_CASE("No viene solo: se llama con el botón, y sin llamarlo se cae por el hueco") {
	const Blueprint plan = createTower(4, 2);
	{
		Session session(plan);
		play(session, 3);
		CHECK(hoistOf(session).height == 0);
		REQUIRE(session.hoistHere() == 0);
		session.push();
		CHECK(session.hoistHere() == -1); // ya viene
		play(session, 2);
		CHECK(hoistOf(session).height == 2);
		CHECK(session.currentCell() == plan.layout.start);
		const std::vector<GameEvent> events = session.takeEvents();
		CHECK(std::count(events.begin(), events.end(), GameEvent::HoistCalled) == 1);
	}
	Session session(plan);
	look(session, std::numbers::pi / 2);
	play(session, 0.6, kAhead);
	play(session, 1);
	CHECK(session.isOnHoist()); // ha caído encima, dos plantas más abajo
	CHECK(feetOf(session) == doctest::Approx(0).epsilon(0.01));
	Bot bot(session);
	REQUIRE(bot.goTo(session.maze().indexOf({2, 3, 0})));
}

TEST_CASE("Nunca aplasta: espera a que se quite quien esté debajo") {
	const Blueprint plan = createTower();
	const Maze& maze = plan.layout;
	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.goTo(maze.indexOf({1, 3, 0})));
	REQUIRE(bot.goTo(maze.indexOf({2, 3, 0})));
	REQUIRE(bot.goTo(maze.indexOf({3, 3, 0})));
	for (int floor = 2; floor >= 0; --floor) { // baja por las escaleras, y se mete en el hueco
		REQUIRE(bot.stepTo(maze.indexOf({3, floor, 0})));
	}
	REQUIRE(bot.stepTo(maze.indexOf({2, 0, 0})));
	look(session, -std::numbers::pi / 2);
	while (session.position()[0] > 1.5) {
		session.step(kAhead, kFrame);
	}
	REQUIRE(hoistOf(session).height == 3);
	REQUIRE(session.hoistHere() == 0);
	session.push();
	play(session, 6);
	CHECK(session.isUnderHoist());
	CHECK(hoistOf(session).height > 0.6);
	CHECK(hoistOf(session).height < 0.75);
	play(session, 0.3, {1, 0, true, false}); // tampoco lo atraviesa saltando
	CHECK_FALSE(hitsWall(session.walls(), session.position(), session.walker().body()));
	play(session, 1, kAhead);
	play(session, 2);
	CHECK(session.currentCell() == 0);
	CHECK(hoistOf(session).height == 0);
	CHECK(session.timesCaught() == 0);
}

TEST_CASE("La plataforma, a media altura, es una pared; y a quien pisa el borde lo lleva hacia el medio") {
	Session session(createTower());
	Bot bot(session);
	look(session, std::numbers::pi / 2);
	while (session.position()[0] < 1.05) { // aún pisa el pasillo
		session.step(kAhead, kFrame);
	}
	play(session, 3, kGoUp);
	CHECK(hoistOf(session).height == 3);
	CHECK(session.position()[0] > 1.17);

	Session other(createTower(4, 1));
	other.push();
	look(other, std::numbers::pi / 2);
	while (hoistOf(other).height < 0.5) {
		other.step(kStay, kFrame);
	}
	bool isOutside = true;
	while (hoistOf(other).isMoving()) { // sube hasta sus pies mientras empuja: ni entra ni se cae
		other.step(kAhead, kFrame);
		isOutside = isOutside && !hitsWall(other.walls(), other.position(), other.walker().body());
	}
	CHECK(isOutside);
}

TEST_CASE("Por el hueco se ve y se dispara, menos a través de la plataforma") {
	Session session(createTower());
	const Maze& walls = session.walls();
	const Vec3 low = {1.1, 0.5, 0.1}; // lejos de donde estaría una trampilla
	const Vec3 high = {1.1, 2.5, 0.1};
	CHECK(isInSight(walls, true, low, high));
	CHECK(traceShot(walls, true, low, {0, 1, 0}, {}).position[1] == doctest::Approx(4).epsilon(0.02));
	Maze moved = walls;
	moved.platforms.at(0).height = 1.4;
	CHECK_FALSE(isInSight(moved, true, low, high));
	CHECK_FALSE(isInSight(moved, true, high, low));
	CHECK(isInSight(moved, true, low, {1.1, 1.3, 0.1}));
	CHECK(traceShot(moved, true, low, {0, 1, 0}, {}).position[1] == doctest::Approx(1.4).epsilon(0.03));
	moved.platforms.at(0).height = 1; // parada en una planta: es el suelo
	CHECK_FALSE(isInSight(moved, true, high, low));
	CHECK(isInSight(moved, true, {0.5, 1.5, 0.5}, {2.5, 1.5, 0.5}));
}

TEST_CASE("Los vigilantes no cruzan el hueco, y el plano lo comprueba") {
	Blueprint plan = createTower(3);
	const Maze& maze = plan.layout;
	plan.guards = {{maze.indexOf({2, 0, 0}), Patrol::Random}, {maze.indexOf({2, 1, 0}), Patrol::Route, {maze.indexOf({0, 1, 0})}, GuardKind::Spider}};
	Session session(plan);
	bool isOutside = true;
	for (int frame = 0; frame < 120 * 20; ++frame) {
		session.step(kStay, kFrame);
		for (const Guard& guard : session.guards()) {
			isOutside = isOutside && !maze.isInShaft(maze.indexAt(guard.position())) && maze.cellOf(maze.indexAt(guard.position()))[0] >= 2;
		}
	}
	CHECK(isOutside);
	const std::vector<Problem> problems = checkBlueprint(plan);
	CHECK(std::any_of(problems.begin(), problems.end(), [&](const Problem& problem) { return problem.cell == maze.indexOf({0, 1, 0}); }));
}

TEST_CASE("El vuelo guiado pasa por el hueco") {
	Session session(createTower());
	Cheats cheats;
	cheats.set(Cheat::Flight, true);
	session.setCheats(cheats);
	play(session, 40, {});
	CHECK(session.isFinished());
}

TEST_CASE("En su hueco no cabe nada más, y abajo hace falta una salida") {
	const Blueprint plan = createTower(3);
	const Maze& maze = plan.layout;
	const std::vector<HoistShaft> shafts = listShafts(plan);
	REQUIRE(shafts.size() == 1);
	CHECK(shafts[0].cell == 1);
	CHECK(shafts[0].floors == 2);
	CHECK(fitsShaft(plan, shafts[0]));
	const auto failsWith = [&](auto change) {
		Blueprint other = plan;
		change(other);
		return !fitsShaft(other, shafts[0]);
	};
	const int top = maze.indexOf({1, 2, 0});
	CHECK(failsWith([](Blueprint& other) { other.gravity = false; }));
	CHECK(failsWith([&](Blueprint& other) { other.layout.start = top; }));
	CHECK(failsWith([&](Blueprint& other) { other.items = {{ItemKind::Medikit, top}}; }));
	CHECK(failsWith([&](Blueprint& other) { other.guards = {{2, Patrol::Route, {1}}}; }));
	CHECK(failsWith([&](Blueprint& other) { other.traps = {{maze.indexOf({0, 1, 0}), East}}; })); // sus clavos cruzarían el hueco
	CHECK(failsWith([](Blueprint& other) { setLink(other.layout, 1, East, false); setLink(other.layout, 1, West, false); }));
	CHECK(failsWith([&](Blueprint& other) { other.doors = {doorAt(maze, 1, Up)}; }));
	CHECK_FALSE(failsWith([&](Blueprint& other) { other.crystals = {top}; }));
	CHECK_FALSE(failsWith([&](Blueprint& other) { other.doors = {doorAt(maze, 1, East)}; }));
	CHECK(failsWith([&](Blueprint& other) { other.doors = {doorAt(maze, 1, East), doorAt(maze, 1, West)}; })); // quien cayera no podría salir

	Blueprint taken = plan;
	taken.crystals = {top};
	Session session(taken);
	Bot bot(session);
	REQUIRE(bot.goTo(top));
	CHECK(session.takenCount() == 1);
	REQUIRE(bot.goTo(maze.exit));
	CHECK(session.isFinished());
}

TEST_CASE("Un montacargas se guarda en el fichero y se pone con el editor") {
	const Blueprint plan = createTower();
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(writeBlueprint(plan), error);
	REQUIRE_MESSAGE(read, error);
	CHECK(writeBlueprint(*read) == writeBlueprint(plan));
	CHECK(listShafts(*read).at(0).floors == 3);
	Blueprint wrong = plan;
	wrong.items = {{ItemKind::Medikit, 1}};
	CHECK_FALSE(readBlueprint(writeBlueprint(wrong), error));

	Blueprint plain = plan;
	plain.hoists.clear(); // escaleras
	Editor editor(plain);
	const Maze& maze = plain.layout;
	editor.tool = Tool::Hatch;
	editor.way = kHoistWay;
	editor.press({maze.indexOf({1, 1, 0})}, false);
	editor.release();
	CHECK(editor.blueprint().hoists == plan.hoists); // las de encima y las de debajo, también
	editor.press({maze.indexOf({1, 2, 0})}, true); // quita la de arriba
	editor.release();
	CHECK(editor.blueprint().hoists.size() == 2);
	CHECK_FALSE(editor.blueprint().layout.hasLink(maze.indexOf({1, 2, 0}), Up));
	editor.setGravity(false);
	CHECK(editor.blueprint().hoists.empty());
	CHECK(editor.blueprint().layout.hasLink(1, Up)); // el paso sigue
}

TEST_CASE("Al azar van donde caben, y se puede terminar") {
	int count = 0;
	int tall = 0;
	for (int number = 0; number < 24; ++number) {
		CAPTURE(number);
		Level level = createRandomLevel(Difficulty::Hard, "obra" + std::to_string(number));
		level.gravity = true;
		level.hoists = kMaxHoists;
		const Blueprint plan = createBlueprint(level);
		for (const HoistShaft& shaft : listShafts(plan)) {
			CHECK(fitsShaft(plan, shaft));
			++count;
			tall += shaft.floors > 1;
		}
		CHECK(isPlayable(plan));
		CHECK(createBlueprint(level).hoists == plan.hoists);
	}
	MESSAGE("montacargas: ", count, ", de varias plantas: ", tall);
	CHECK(count > 24);
}
