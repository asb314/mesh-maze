// Los pasadizos bajos, y agacharse.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/discovery.h"
#include "core/low_passage.h"
#include "core/pilot.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false}; // quieto del todo, el reloj no arrancaría
constexpr PlayerInput kCrawl = {1, 0, false, true};

// Un pasillo recto hacia el este, con el inicio en una punta, la salida en la otra y un pasadizo bajo entre esas dos celdas.
Blueprint createCorridor(int from = 3, int to = 4, int length = 9) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	plan.gravity = true;
	plan.layout.exit = length - 1;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	for (int cell = from; cell <= to; ++cell) {
		plan.lows[cell] = true;
	}
	return plan;
}

void play(Session& session, double seconds, const PlayerInput& input = kStay) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step(input, kFrame);
	}
}

void lookEast(Session& session) {
	session.turn(std::numbers::pi / 2 - session.look().yaw, -session.look().pitch);
}

} // namespace

TEST_CASE("Agachado, los pies no se mueven, la cabeza baja y se va más despacio") {
	Session session(createCorridor(7, 7));
	lookEast(session);
	play(session, 0.5);
	const double feet = session.walker().feet();
	const double eye = session.position()[1];
	play(session, 0.5, {0.001, 0, false, true});
	CHECK(session.isCrouched());
	CHECK(session.walker().feet() == doctest::Approx(feet));
	CHECK(session.position()[1] < eye - 0.2);
	CHECK(session.bodyAt(1)[1] == doctest::Approx(0.5).epsilon(0.01)); // el dibujo sigue con los pies en el suelo

	const double before = session.position()[0];
	play(session, 1, kCrawl);
	const double crawled = session.position()[0] - before;
	play(session, 0.5); // se levanta
	CHECK_FALSE(session.isCrouched());
	CHECK(session.position()[1] == doctest::Approx(eye));
	const double from = session.position()[0];
	play(session, 1, {1, 0, false, false});
	CHECK(session.position()[0] - from == doctest::Approx(2 * crawled).epsilon(0.03));
}

TEST_CASE("Agachado no se salta") {
	Session session(createCorridor(7, 7));
	play(session, 0.5, {0.001, 0, false, true});
	double highest = 0;
	for (int frame = 0; frame < 60; ++frame) {
		session.step({0.001, 0, true, true}, kFrame);
		highest = std::max(highest, session.walker().feet());
	}
	CHECK(highest < 0.01);
}

TEST_CASE("Por un pasadizo bajo solo se pasa agachado, y dentro nadie se levanta") {
	Session session(createCorridor());
	lookEast(session);
	play(session, 4, {1, 0, false, false});
	CHECK(session.currentCell() == 2); // de pie, da en la pared que hay sobre la boca
	CHECK(session.position()[0] == doctest::Approx(3 - kWalkBody.side).epsilon(0.01));
	CHECK(session.isByLow());
	play(session, 1.2, kCrawl);
	REQUIRE(session.currentCell() == 3);
	play(session, 1); // suelta la tecla, pero no cabe de pie
	CHECK(session.isCrouched());
	CHECK_FALSE(session.isByLow());
	play(session, 1, {1, 0, true, false}); // ni salta
	CHECK(session.isCrouched());
	bool isInside = true;
	for (int frame = 0; frame < 600; ++frame) {
		session.step({1, 0, false, false}, kFrame);
		isInside = isInside && !hitsWall(session.walls(), session.position(), session.walker().body());
	}
	CHECK(isInside);
	CHECK(session.currentCell() > 4); // al salir se levanta solo, y sigue
	CHECK_FALSE(session.isCrouched());
}

TEST_CASE("Sin gravedad no hay pasadizos bajos") {
	Blueprint plan = createCorridor();
	plan.gravity = false;
	CHECK_FALSE(fitsLow(plan, 3));
	CHECK(Session(plan).walls().lows.empty());
}

TEST_CASE("Dentro no se ve ni se dispara por encima del techo, y desde lejos no se ve a quien está dentro") {
	const Blueprint plan = createCorridor();
	Maze maze = plan.layout;
	CHECK(canSee(maze, true, 1, 6, 8));
	CHECK(isInSight(maze, true, {1.5, 0.55, 0.5}, {6.5, 0.5, 0.5}));
	markLows(maze, plan);
	CHECK_FALSE(canSee(maze, true, 1, 6, 8)); // a través de él, nada
	CHECK_FALSE(canSee(maze, true, 1, 3, 8));
	CHECK(canSee(maze, true, 2, 3, 8)); // justo delante de la boca, sí
	CHECK(canSee(maze, true, 3, 4, 8)); // y dentro, entre dos que estén dentro
	CHECK(canSee(maze, true, 0, 2, 8));
	CHECK_FALSE(isInSight(maze, true, {1.5, 0.55, 0.5}, {6.5, 0.5, 0.5}));
	CHECK(isInSight(maze, true, {1.5, 0.28, 0.5}, {6.5, 0.28, 0.5})); // agachado, de lado a lado
	CHECK(isInSight(maze, true, {2.5, 0.55, 0.5}, {3.5, 0.2, 0.5}));

	const Vec3 east = {1, 0, 0};
	CHECK(traceShot(maze, true, {1.5, 0.55, 0.5}, east, {}).position[0] == doctest::Approx(3).epsilon(0.03));
	CHECK(traceShot(maze, true, {1.5, 0.28, 0.5}, east, {}).position[0] == doctest::Approx(9).epsilon(0.03));
	const Vec3 up = {0.8, 0.6, 0};
	CHECK(traceShot(maze, true, {3.1, 0.28, 0.5}, up, {}).position[1] == doctest::Approx(kLowHeight).epsilon(0.1));
}

TEST_CASE("Los vigilantes no entran, y las arañas sí") {
	Blueprint plan = createCorridor(3, 4, 12);
	plan.guards = {{8, Patrol::Route, {1}}}; // su ronda pasaría por el pasadizo
	Session guarded(plan);
	plan.guards[0].kind = GuardKind::Spider;
	Session spidered(plan);
	double nearest = 12;
	double farthest = 12;
	for (int frame = 0; frame < 120 * 20; ++frame) {
		guarded.step({0.001, 0, false, false}, kFrame);
		spidered.step({0.001, 0, false, false}, kFrame);
		nearest = std::min(nearest, guarded.guards()[0].position()[0]);
		farthest = std::min(farthest, spidered.guards()[0].position()[0]);
	}
	CHECK(nearest > 5);
	CHECK(farthest < 2);

	const auto problems = checkBlueprint([&] { Blueprint other = plan; other.guards[0].kind = GuardKind::Plain; return other; }());
	CHECK(std::any_of(problems.begin(), problems.end(), [](const Problem& problem) { return problem.cell == 1; })); // no llega a esa parada
	const std::vector<bool> zone = patrolZone(plan, {8});
	CHECK(zone[6]);
	CHECK_FALSE(zone[4]);
	CHECK_FALSE(zone[2]);
}

TEST_CASE("Quien persigue al jugador se queda en la boca, y lo pierde") {
	Blueprint plan = createCorridor(5, 7, 14);
	plan.guards = {{11, Patrol::Still}};
	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.goTo(8));
	lookEast(session);
	play(session, 1.2); // lo ve
	REQUIRE(session.isChased());
	REQUIRE(bot.goTo(6));
	play(session, 8);
	CHECK_FALSE(session.isChased());
	CHECK(session.guards()[0].position()[0] > 8);
	CHECK(session.timesCaught() == 0);
}

TEST_CASE("Agachado se lo ve desde la mitad de lejos, y en un estanque no chapotea") {
	Blueprint plan = createCorridor(12, 12, 14);
	plan.guards = {{7, Patrol::Still}};
	const auto isSeen = [&](bool isDown) {
		Session session(plan);
		play(session, 0.5, {0.001, 0, false, isDown});
		Bot(session).goTo(2);
		play(session, 1.5, {0.001, 0, false, isDown});
		return session.isChased();
	};
	CHECK(isSeen(false));
	// Bot anda de pie, así que aquí va a mano: agachado desde el principio.
	Session session(plan);
	lookEast(session);
	while (session.position()[0] < 2.5) {
		session.step(kCrawl, kFrame);
	}
	play(session, 1.5, {0.001, 0, false, true});
	CHECK_FALSE(session.isChased());

	Blueprint pond = createCorridor(12, 12, 14);
	pond.guards = {{6, Patrol::Still}};
	pond.lights.assign(pond.lights.size(), Light::Dark); // no se ven: solo se oyen
	pond.waters[1] = pond.waters[2] = Water::Pond;
	for (const bool isDown : {false, true}) {
		Session wet(pond);
		lookEast(wet);
		play(wet, isDown ? 3 : 1.5, {1, 0, false, isDown});
		CHECK((wet.guards()[0].position()[0] < 6.4 || wet.guards()[0].isSearching()) == !isDown);
	}
}

TEST_CASE("El vuelo guiado pasa por debajo, y quien deja de volar dentro queda agachado") {
	Session session(createCorridor());
	Cheats cheats;
	cheats.set(Cheat::Flight, true);
	session.setCheats(cheats);
	bool hasLanded = false;
	for (int frame = 0; frame < 120 * 30 && !session.isFinished(); ++frame) {
		session.step({}, kFrame);
		REQUIRE_FALSE(hitsWall(session.walls(), session.position(), kFlyBody));
		if (session.currentCell() == 4 && !hasLanded) {
			hasLanded = true;
			Session other = session;
			other.setCheats({});
			play(other, 0.5);
			CHECK(other.isCrouched());
			CHECK_FALSE(hitsWall(other.walls(), other.position(), other.walker().body()));
			CHECK(other.walker().grounded);
		}
	}
	CHECK(hasLanded);
	CHECK(session.isFinished());
}

TEST_CASE("Dentro solo cabe un cristal o una llave") {
	Blueprint plan = createCorridor(3, 3);
	CHECK(fitsLow(plan, 3));
	CHECK_FALSE(fitsLow(plan, plan.layout.start));
	CHECK_FALSE(fitsLow(plan, plan.layout.exit));
	CHECK_FALSE(fitsLow(plan, 10)); // ahí no hay ningún paso
	plan.crystals = {3};
	CHECK(fitsLow(plan, 3));
	const auto failsWith = [&](auto change) {
		Blueprint other = plan;
		change(other);
		return !fitsLow(other, 3);
	};
	CHECK(failsWith([](Blueprint& other) { other.items = {{ItemKind::Medikit, 3}}; }));
	CHECK(failsWith([](Blueprint& other) { other.waters[3] = Water::Pond; }));
	CHECK(failsWith([](Blueprint& other) { other.crushers[3] = true; }));
	CHECK(failsWith([](Blueprint& other) { other.guards = {{6, Patrol::Route, {3}}}; }));
	CHECK(failsWith([](Blueprint& other) { other.traps = {{0, East}}; })); // los clavos pasarían por ahí
	CHECK(failsWith([](Blueprint& other) { other.materials[3] = Material::Field; }));
	CHECK(failsWith([](Blueprint& other) { other.windows = {{3, South, true}}; }));
	CHECK_FALSE(failsWith([](Blueprint& other) { other.guards = {{3, Patrol::Still, {}, GuardKind::Spider}}; }));

	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.goTo(3));
	CHECK(session.takenCount() == 1);
	REQUIRE(bot.goTo(plan.layout.exit));
}

TEST_CASE("Se dibuja un techo por celda y una pared sobre cada boca") {
	const Blueprint plan = createCorridor();
	Maze maze = plan.layout;
	markLows(maze, plan);
	const std::vector<Panel> panels = listLowPanels(maze);
	CHECK(std::count_if(panels.begin(), panels.end(), [](const Panel& panel) { return panel.axis == 1; }) == 2);
	REQUIRE(panels.size() == 4);
	for (const Panel& panel : panels) {
		if (panel.axis == 1) {
			CHECK(panel.corner[1] + panel.shift == doctest::Approx(kLowHeight));
		} else {
			CHECK(panel.from[0] == kLowHeight);
			CHECK(std::abs(panel.shift) < 0.05);
		}
	}
}

TEST_CASE("Un pasadizo bajo se guarda en el fichero y se pone con el editor") {
	const Blueprint plan = createCorridor();
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(writeBlueprint(plan), error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->lows == plan.lows);
	CHECK(writeBlueprint(createCorridor(1, 0)).find("ceiling") == std::string::npos);
	Blueprint wrong = plan;
	wrong.items = {{ItemKind::Medikit, 3}};
	CHECK_FALSE(readBlueprint(writeBlueprint(wrong), error));

	Editor editor(createCorridor(1, 0));
	editor.tool = Tool::Hatch;
	editor.way = kLowWay;
	editor.press({4}, false);
	editor.drag({5});
	editor.release();
	CHECK(editor.blueprint().lows[4]);
	CHECK(editor.blueprint().lows[5]);
	editor.press({0}, false); // en el inicio, no
	editor.release();
	CHECK_FALSE(editor.blueprint().lows[0]);
	editor.press({5}, true);
	editor.release();
	CHECK_FALSE(editor.blueprint().lows[5]);
	CHECK(editor.undo() == 5);
	CHECK(editor.blueprint().lows[5]);
	editor.setGravity(false); // sin ella no se sostienen
	CHECK_FALSE(editor.blueprint().hasLows());
}

TEST_CASE("Al azar van por pasillos, lejos del inicio, y no estorban a nadie") {
	int count = 0;
	for (int number = 0; number < 24; ++number) {
		Level level = createRandomLevel(Difficulty::Extreme, "bajos" + std::to_string(number));
		level.gravity = true;
		level.lows = kMaxLows;
		const Blueprint plan = createBlueprint(level);
		const std::vector<int> steps = stepsFrom(layoutWithoutSecrets(plan), plan.layout.start);
		bool isRight = true;
		for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
			if (plan.lows[cell]) {
				++count;
				isRight = isRight && fitsLow(plan, cell) && steps[cell] >= 3 && plan.layout.linkCount(cell) == 2;
			}
		}
		for (const Prop& prop : propsOf(plan)) {
			isRight = isRight && !plan.lows[prop.cell];
		}
		CHECK(isRight);
		CHECK(isPlayable(plan));
		CHECK(createBlueprint(level).lows == plan.lows);
	}
	CHECK(count > 100);
}
