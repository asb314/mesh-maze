#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/water.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un sifón: arriba, dos pasillos separados; se baja por la tercera celda, se bucea por abajo y se sube por otra. Cada piso tiene
// `length` celdas de largo.
Blueprint createSiphon(bool gravity, int length = 8) {
	Blueprint plan = createEmptyBlueprint({length, 2, 2});
	Maze& maze = plan.layout;
	const auto indexOf = [&](int x, int y) { return maze.indexOf({x, y, 0}); };
	const int last = length - 3;
	for (int x = 0; x < length - 1; ++x) {
		setLink(maze, indexOf(x, 1), East, x < 2 || x >= last);
		setLink(maze, indexOf(x, 0), East, x >= 2 && x < last);
	}
	for (const int x : {2, last}) {
		setLink(maze, indexOf(x, 0), Up, true);
	}
	for (int x = 2; x <= last; ++x) {
		plan.waters[indexOf(x, 0)] = Water::Deep;
	}
	maze.start = indexOf(0, 1);
	maze.exit = indexOf(length - 1, 1);
	plan.gravity = gravity;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

int countEvents(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

void wait(Session& session, double seconds) {
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step({}, kFrame);
	}
}

} // namespace

TEST_CASE("Un sifón se pasa buceando, con gravedad y sin ella") {
	for (const bool gravity : {true, false}) {
		CAPTURE(gravity);
		const Blueprint plan = createSiphon(gravity);
		CHECK(checkBlueprint(plan).empty());
		Session session(plan);
		CHECK(session.hasHearts()); // aunque no haya nada más que haga daño
		REQUIRE(Bot(session).goTo(plan.layout.exit));
		CHECK(session.isFinished());
		CHECK(session.hearts() == kHearts);
		const std::vector<GameEvent> events = session.takeEvents();
		CHECK(countEvents(events, GameEvent::Splashed) == 1);
		CHECK(countEvents(events, GameEvent::Surfaced) == 1);
		CHECK(countEvents(events, GameEvent::Drowning) == 0);
	}
}

TEST_CASE("Bajo el agua no se cae: se queda donde está") {
	const Blueprint plan = createSiphon(true);
	Session session(plan);
	REQUIRE(Bot(session).goTo(plan.layout.indexOf({3, 0, 0})));
	REQUIRE(session.isInWater());
	const Vec3 place = session.position();
	wait(session, 1);
	CHECK(session.position() == place);
	// Nada hacia donde mira, también hacia arriba, y no atraviesa el techo.
	session.turn(0, 1);
	for (int frame = 0; frame < 240; ++frame) {
		session.step({0, 0, true, false}, kFrame);
	}
	CHECK(session.position()[1] > place[1] + 0.2);
	CHECK(session.isInWater());
}

TEST_CASE("Recién caído al agua se hunde un poco, y ya puede nadar hacia los lados") {
	const Blueprint plan = createSiphon(true);
	Session session(plan);
	REQUIRE(Bot(session).goTo(plan.layout.indexOf({1, 1, 0})));
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	for (int frame = 0; frame < 480 && !session.isInWater(); ++frame) {
		const double across = kHatchCenter - session.position()[2]; // va en diagonal: hacia la trampilla y hacia su centro
		session.step({1, std::clamp(across * 10, -1.0, 1.0), false, false}, kFrame);
	}
	REQUIRE(session.isInWater());
	for (int frame = 0; frame < 360; ++frame) {
		session.step({1, 0, false, false}, kFrame);
	}
	CHECK(session.currentCell() == plan.layout.indexOf({5, 0, 0}));
	CHECK(session.isInWater());
}

TEST_CASE("Sin aire se pierde un corazón cada poco, y fuera se recupera") {
	const Blueprint plan = createSiphon(true);
	Session session(plan);
	CHECK(session.air() == 1);
	REQUIRE(Bot(session).goTo(plan.layout.indexOf({2, 0, 0})));
	const double start = session.air();
	wait(session, kAirSeconds * start - 0.5);
	CHECK(session.air() > 0);
	CHECK(session.hearts() == kHearts);
	wait(session, 0.6 + kDrownSeconds);
	CHECK(session.air() == 0);
	CHECK(session.hearts() == kHearts - 1);
	CHECK(countEvents(session.takeEvents(), GameEvent::Drowning) == 1);

	SUBCASE("Al salir a la superficie, respira") {
		REQUIRE(Bot(session).goTo(plan.layout.indexOf({1, 1, 0})));
		CHECK_FALSE(session.isInWater());
		wait(session, kGaspSeconds);
		CHECK(session.air() == 1);
	}
	SUBCASE("Si se queda, acaba en el inicio, curado y con aire") {
		wait(session, kDrownSeconds * (kHearts - 1) + 0.1);
		CHECK(countEvents(session.takeEvents(), GameEvent::Drowned) == 1);
		CHECK(session.currentCell() == plan.layout.start);
		CHECK(session.hearts() == kHearts);
		CHECK(session.air() == 1);
	}
}

TEST_CASE("Con el traje o con el truco de dios no falta el aire") {
	Blueprint plan = createSiphon(true);
	plan.items = {{ItemKind::Suit, plan.layout.indexOf({1, 1, 0})}};
	Session withSuit(plan);
	REQUIRE(Bot(withSuit).goTo(plan.layout.indexOf({3, 0, 0})));
	CHECK(withSuit.hasPower(Power::Suit));
	wait(withSuit, 5);
	CHECK(withSuit.air() == 1);

	Session session(createSiphon(true));
	Cheats cheats;
	cheats.set(Cheat::God, true);
	session.setCheats(cheats);
	REQUIRE(Bot(session).goTo(plan.layout.indexOf({3, 0, 0})));
	wait(session, kAirSeconds + kDrownSeconds + 1);
	CHECK(session.hearts() == kHearts);
}

TEST_CASE("Un vigilante no se mete en el agua ni ve al que está dentro") {
	Blueprint plan = createSiphon(true, 12);
	const int bank = plan.layout.indexOf({9, 1, 0}); // al otro lado del sifón, encima de la salida del agua
	plan.guards = {{plan.layout.indexOf({10, 1, 0}), Patrol::Still}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(plan.layout.indexOf({9, 0, 0})));
	CHECK(session.isHidden());
	wait(session, 2);
	CHECK_FALSE(session.isChased());
	// Asoma, lo ve, y al volver a meterse no lo sigue.
	for (int frame = 0; frame < 1200 && !session.isChased(); ++frame) {
		session.step({0, 0, true, false}, kFrame);
	}
	REQUIRE(session.isChased());
	CHECK(session.currentCell() == bank);
	for (int frame = 0; frame < 240 && !session.isInWater(); ++frame) {
		session.step({0, 0, false, true}, kFrame);
	}
	REQUIRE(session.isInWater());
	for (int frame = 0; frame < 6 / kFrame; ++frame) {
		session.step({0, 0, false, true}, kFrame);
		CHECK_FALSE(isDeep(plan.waters[plan.layout.indexAt(session.guards()[0].position())]));
	}
	CHECK(session.timesCaught() == 0);
	CHECK_FALSE(session.isChased());
}

TEST_CASE("El agua se escribe y se lee, y no puede estar en el inicio") {
	Blueprint plan = createSiphon(true);
	std::string error;
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("\nwater 1\n") != std::string::npos);
	const auto copy = readBlueprint(text, error);
	REQUIRE(copy);
	CHECK(copy->waters == plan.waters);
	CHECK(writeBlueprint(*copy) == text);
	CHECK(writeBlueprint(createEmptyBlueprint({3, 1, 3})).find("water") == std::string::npos);

	plan.waters[plan.layout.start] = Water::Deep;
	CHECK_FALSE(readBlueprint(writeBlueprint(plan), error));
	CHECK(error.find("water") != std::string::npos);
}

TEST_CASE("Avisa de por dónde se saldría el agua, del vigilante mojado y de cuando no llega el aire") {
	const auto complains = [](const Blueprint& plan, const char* text) {
		const std::vector<Problem> problems = checkBlueprint(plan);
		return std::any_of(problems.begin(), problems.end(), [&](const Problem& problem) { return problem.text.find(text) != std::string::npos; });
	};
	for (const bool gravity : {true, false}) {
		Blueprint plan = createSiphon(gravity);
		CHECK_FALSE(complains(plan, "run out of here"));
		plan.waters[plan.layout.indexOf({3, 0, 0})] = Water::None;
		CHECK(complains(plan, "run out of here") == gravity); // sin ella se queda donde está
	}
	Blueprint wet = createSiphon(true);
	wet.guards = {{wet.layout.indexOf({4, 0, 0})}};
	CHECK(complains(wet, "under water"));

	CHECK_FALSE(complains(createSiphon(true, 20), "air runs out"));
	Blueprint tooLong = createSiphon(true, 24);
	CHECK(complains(tooLong, "air runs out"));
	tooLong.items = {{ItemKind::Suit, tooLong.layout.indexOf({1, 1, 0})}};
	CHECK_FALSE(complains(tooLong, "air runs out"));
}

TEST_CASE("El tramo más largo que se da por bueno se cruza sin perder ningún corazón") {
	for (const bool gravity : {true, false}) {
		CAPTURE(gravity);
		const Blueprint plan = createSiphon(gravity, kMostSwum + 4);
		REQUIRE(std::count(plan.waters.begin(), plan.waters.end(), Water::Deep) == kMostSwum);
		Session session(plan);
		REQUIRE(Bot(session).goTo(plan.layout.exit));
		CHECK(session.hearts() == kHearts);
	}
}

TEST_CASE("En la campaña hay agua en la cisterna, los jardines, la mina, el embalse, el foso del castillo, el barranco, el puerto, el cenote, el búnker, la acería, la catedral, el transatlántico, la mina inundada, el hospital, la fortaleza y el hotel, y en ningún otro nivel") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.id);
		const Blueprint plan = createBlueprint(level);
		CHECK(plan.hasWater() == (level.id == "h36" || level.id == "h39" || level.id == "h41" || level.id == "h49" || level.id == "h52" || level.id == "h55" || level.id == "h58" || level.id == "h59" || level.id == "h61" || level.id == "h64" || level.id == "h66" || level.id == "h69" || level.id == "h70" || level.id == "h73" || level.id == "h74" || level.id == "h76" || level.id == "h78" || level.id == "h80" || level.id == "n23"));
		CHECK(plan.hasToxicWater() == (level.id == "h39" || level.id == "h59" || level.id == "h69" || level.id == "n23"));
		CHECK(findSpill(plan) < 0);
	}
}

TEST_CASE("Los laberintos aleatorios inundan rincones de los que no se sale el agua") {
	int pools = 0;
	for (int number = 0; number < 12; ++number) {
		Level level;
		level.size = 5;
		level.gravity = true;
		level.seed = "agua-" + std::to_string(number);
		level.guards = 3;
		level.doors = 2;
		level.crystals = 3;
		level.weapons = 2;
		const Blueprint dry = createBlueprint(level);
		CHECK_FALSE(dry.hasWater());
		level.pools = 3;
		const Blueprint plan = createBlueprint(level);
		pools += plan.hasWater();
		CHECK(createBlueprint(level).waters == plan.waters);
		CHECK(findSpill(plan) < 0);
		CHECK(checkBlueprint(plan).empty());
		CHECK_FALSE(isDeep(plan.waters[plan.layout.exit]));
		for (const GuardPlan& guard : plan.guards) {
			CHECK_FALSE(isDeep(plan.waters[guard.cell]));
			const std::vector<bool> zone = patrolZone(plan, guard);
			for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
				CHECK_FALSE((zone[cell] && isDeep(plan.waters[cell])));
			}
		}
		for (const Prop& prop : propsOf(plan)) {
			CHECK((!isDeep(plan.waters[prop.cell]) || isLamp(prop.kind) || prop.kind == PropKind::Vine));
		}
		for (const CharacterPlan& character : charactersOf(plan)) {
			CHECK_FALSE(isDeep(plan.waters[character.cell]));
		}
	}
	CHECK(pools >= 9);
}

TEST_CASE("En el editor, el agua se pinta arrastrando y apaga el suelo que quema") {
	Editor editor(createEmptyBlueprint({4, 2, 4}));
	const Blueprint& plan = editor.blueprint();
	const int row = plan.layout.indexOf({0, 1, 1});
	const auto paint = [&](int way, bool isErasing) {
		editor.tool = Tool::Hatch;
		editor.way = way;
		editor.press({row, -1}, isErasing);
		editor.drag({row + 3, -1});
		editor.release();
	};
	paint(kFireWay, false);
	paint(kWaterWay, false);
	CHECK(std::count(plan.waters.begin(), plan.waters.end(), Water::Deep) == 4);
	CHECK_FALSE(plan.hasFires());
	paint(kFireWay, false); // y al revés
	CHECK(std::count(plan.burning.begin(), plan.burning.end(), true) == 4);
	CHECK_FALSE(plan.hasWater());
	CHECK(editor.undo() >= row);
	CHECK(plan.hasWater());
	paint(kWaterWay, true);
	CHECK_FALSE(plan.hasWater());
	editor.press({plan.layout.start, -1}, false);
	editor.release();
	CHECK_FALSE(isDeep(plan.waters[plan.layout.start]));
}
