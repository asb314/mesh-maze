#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/hearing.h"
#include "core/water.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto con agua de esa clase desde la tercera celda.
Blueprint createChannel(Water water, int count, int length = 12) {
	Blueprint plan = createEmptyBlueprint({length, 1, 3});
	Maze& maze = plan.layout;
	for (int x = 0; x + 1 < length; ++x) {
		setLink(maze, maze.indexOf({x, 0, 0}), East, true);
	}
	for (int x = 2; x < 2 + count; ++x) {
		plan.waters[maze.indexOf({x, 0, 0})] = water;
	}
	maze.exit = maze.indexOf({length - 1, 0, 0});
	plan.gravity = true;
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

// Anda hacia el este hasta llegar a esa columna. Devuelve los segundos que tarda.
double walkEast(Session& session, double x) {
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	int frames = 0;
	for (; frames < 2400 && session.position()[0] < x; ++frames) {
		session.step({1}, kFrame);
	}
	return frames * kFrame;
}

bool complains(const Blueprint& plan, const char* text) {
	const std::vector<Problem> problems = checkBlueprint(plan);
	return std::any_of(problems.begin(), problems.end(), [&](const Problem& problem) { return problem.text.find(text) != std::string::npos; });
}

} // namespace

TEST_CASE("Por un estanque se anda más despacio y chapoteando, y los ojos quedan más abajo") {
	Session dry(createChannel(Water::None, 0));
	Session wet(createChannel(Water::Pond, 6));
	const double height = dry.positionAt(1)[1];
	walkEast(dry, 3);
	walkEast(wet, 3);
	dry.takeEvents();
	wet.takeEvents();
	CHECK(wet.isWading());
	CHECK_FALSE(wet.isInWater());
	CHECK(dry.positionAt(1)[1] == doctest::Approx(height).epsilon(0.01));
	CHECK(wet.positionAt(1)[1] == doctest::Approx(height - kWadeDepth).epsilon(0.01));
	CHECK(walkEast(wet, 6) == doctest::Approx(walkEast(dry, 6) / kWadePace).epsilon(0.03));
	const std::vector<GameEvent> events = wet.takeEvents();
	CHECK(countEvents(events, GameEvent::Waded) >= 4);
	CHECK(countEvents(events, GameEvent::Step) == 0);
	CHECK(countEvents(dry.takeEvents(), GameEvent::Waded) == 0);
	CHECK(wet.hearts() == kHearts); // el agua limpia no hace nada
	walkEast(wet, 9);
	CHECK_FALSE(wet.isWading());
	CHECK(wet.positionAt(1)[1] == doctest::Approx(height).epsilon(0.01));
}

TEST_CASE("El vigilante que está cerca oye el chapoteo y va a mirar; por el suelo seco, no") {
	for (const Water water : {Water::Pond, Water::None}) {
		Blueprint plan = createChannel(water, 6, 14);
		Maze& maze = plan.layout;
		// Está a la vuelta de la esquina, de guardia, en un pasillo que sale del final del agua.
		setLink(maze, maze.indexOf({7, 0, 0}), South, true);
		setLink(maze, maze.indexOf({7, 0, 1}), South, true);
		setLink(maze, maze.indexOf({7, 0, 2}), West, true);
		plan.guards = {{.cell = maze.indexOf({6, 0, 2}), .patrol = Patrol::Still}};
		Session session(plan);
		walkEast(session, 5.5);
		wait(session, 1.5);
		CHECK((session.guards()[0].position() != centerOf(maze.cellOf(plan.guards[0].cell))) == (water == Water::Pond));
	}
}

TEST_CASE("Dos celdas de agua tóxica se cruzan sin perder nada; quedarse dentro cuesta un corazón cada poco") {
	Session quick(createChannel(Water::ToxicPond, 2));
	CHECK(quick.hasHearts());
	walkEast(quick, 5);
	CHECK(quick.hearts() == kHearts);
	CHECK(countEvents(quick.takeEvents(), GameEvent::Poisoned) == 0);

	Session slow(createChannel(Water::ToxicPond, 2));
	walkEast(slow, 3);
	CHECK(slow.isPoisoned());
	wait(slow, kToxicSeconds);
	CHECK(slow.hearts() == kHearts - 1);
	CHECK(countEvents(slow.takeEvents(), GameEvent::Poisoned) == 1);
	wait(slow, 2 * kToxicSeconds);
	const std::vector<GameEvent> events = slow.takeEvents();
	CHECK(countEvents(events, GameEvent::Poisoned) == 1);
	CHECK(countEvents(events, GameEvent::Dissolved) == 1); // y vuelve al principio
	CHECK(slow.currentCell() == slow.layout().start);
	CHECK(slow.hearts() == kHearts);
	CHECK_FALSE(slow.isPoisoned());
}

TEST_CASE("Saltando por encima, el agua tóxica no hace nada") {
	Session session(createChannel(Water::ToxicPond, 1));
	walkEast(session, 1.85);
	session.step({1, 0, true}, kFrame);
	for (int frame = 0; frame < 240 && session.position()[0] < 2.6; ++frame) {
		session.step({1}, kFrame);
		CHECK_FALSE(session.isWading());
	}
	CHECK(session.heat() == 0);
}

TEST_CASE("El traje protege del agua tóxica, también de la que llega al techo") {
	for (const Water water : {Water::ToxicPond, Water::ToxicDeep}) {
		CAPTURE(static_cast<int>(water));
		for (const bool hasSuit : {true, false}) {
			Blueprint plan = createChannel(water, 7);
			if (hasSuit) {
				plan.items = {{ItemKind::Suit, plan.layout.indexOf({1, 0, 0})}};
			}
			Session session(plan);
			walkEast(session, 9.5);
			CHECK((session.hearts() == kHearts) == hasSuit);
			CHECK((session.air() == 1) == (hasSuit || water == Water::ToxicPond));
			CHECK(session.timesCaught() == 0); // kMostToxic: se sale vivo
		}
	}
	REQUIRE(kMostToxic == 7);
}

TEST_CASE("El agua tóxica brilla en la oscuridad, y se oye") {
	Blueprint plan = createChannel(Water::ToxicPond, 2);
	std::fill(plan.lights.begin(), plan.lights.end(), Light::Dark);
	const std::vector<Light> lights = lightsOf(plan);
	CHECK(lights[plan.layout.indexOf({2, 0, 0})] == Light::Dim);
	CHECK(lights[plan.layout.indexOf({4, 0, 0})] == Light::Dark);
	CHECK_FALSE(isSilent(hearToxicWater(Session(plan))));
	CHECK(isSilent(hearToxicWater(Session(createChannel(Water::Pond, 2)))));
}

TEST_CASE("El fichero guarda cada clase de agua, y solo la explica si la hay") {
	Blueprint plan = createChannel(Water::Deep, 4);
	CHECK(writeBlueprint(plan).find("toxic") == std::string::npos);
	int x = 2;
	for (const Water water : {Water::Deep, Water::Pond, Water::ToxicPond, Water::ToxicDeep}) {
		plan.waters[plan.layout.indexOf({x++, 0, 0})] = water;
	}
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("..~-xX......") != std::string::npos);
	CHECK(text.find("toxic") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	REQUIRE(copy);
	CHECK(copy->waters == plan.waters);
	// Sin gravedad no hay estanques.
	std::string floating = text;
	floating.replace(floating.find("gravity: yes"), 12, "gravity: no ");
	CHECK_FALSE(readBlueprint(floating, error));
	CHECK(error.find("pond") != std::string::npos);
}

TEST_CASE("Avisa si hay demasiada agua tóxica seguida y ningún traje") {
	CHECK_FALSE(complains(createChannel(Water::ToxicPond, kMostToxic), "toxic water"));
	Blueprint plan = createChannel(Water::ToxicPond, kMostToxic + 1);
	CHECK(complains(plan, "toxic water"));
	plan.items = {{ItemKind::Suit, plan.layout.indexOf({1, 0, 0})}};
	CHECK(checkBlueprint(plan).empty());
}

TEST_CASE("Los laberintos aleatorios reparten estanques donde caben, y los tóxicos se cruzan sin daño") {
	int clean = 0;
	int toxic = 0;
	for (int number = 0; number < 12; ++number) {
		Level level;
		level.size = 5;
		level.gravity = true;
		level.seed = "estanques-" + std::to_string(number);
		level.guards = 3;
		level.doors = 2;
		level.weapons = 2;
		level.pools = 1;
		const Blueprint dry = createBlueprint(level);
		level.ponds = 2;
		level.toxicPonds = 2;
		const Blueprint plan = createBlueprint(level);
		CHECK(createBlueprint(level) == plan);
		CHECK(plan.crystals == dry.crystals); // lo demás no cambia
		CHECK(plan.items == dry.items);
		CHECK(checkBlueprint(plan).empty());
		for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
			const Water water = plan.waters[cell];
			clean += water == Water::Pond;
			toxic += water == Water::ToxicPond;
			CHECK((water == Water::None || fitsWater(plan, cell, water)));
			CHECK_FALSE((water == Water::ToxicPond && plan.isTaken(cell)));
			for (int direction = 0; direction < kDirectionCount && isShallow(water); ++direction) {
				const Water other = plan.layout.hasLink(cell, direction) ? plan.waters[plan.layout.neighborOf(cell, direction)] : water;
				CHECK((other == water || other == Water::None)); // no se junta con otra
			}
		}
		for (const Prop& prop : propsOf(plan)) {
			CHECK_FALSE((prop.wall == Down && plan.waters[prop.cell] != Water::None));
		}
		level.gravity = false;
		CHECK_FALSE(createBlueprint(level).hasToxicWater());
	}
	CHECK(clean >= 30);
	CHECK(toxic >= 30);
}

TEST_CASE("El editor pinta cada clase de agua donde cabe") {
	Blueprint start = createEmptyBlueprint({4, 2, 4});
	start.gravity = true;
	const int above = start.layout.indexOf({1, 1, 1});
	setLink(start.layout, above, Down, true);
	Editor editor(start);
	const Blueprint& plan = editor.blueprint();
	const auto click = [&](Water water, int cell, bool isErasing = false) {
		editor.tool = Tool::Hatch;
		editor.way = kWaterWay + static_cast<int>(water) - 1;
		CHECK(editor.water() == water);
		editor.press({cell, -1}, isErasing);
		editor.release();
	};
	const int below = start.layout.indexOf({1, 0, 1});
	for (const Water water : {Water::Pond, Water::ToxicDeep, Water::ToxicPond, Water::Deep}) {
		click(water, below);
		CHECK(plan.waters[below] == water);
	}
	click(Water::Pond, above); // no tiene suelo
	CHECK(plan.waters[above] == Water::None);
	click(Water::ToxicDeep, above);
	CHECK(plan.waters[above] == Water::ToxicDeep);
	click(Water::Pond, above); // se queda la que había
	CHECK(plan.waters[above] == Water::ToxicDeep);
	click(Water::Pond, above, true); // y con el botón derecho se quita cualquiera
	CHECK(plan.waters[above] == Water::None);
	// Un teletransporte encima quita el estanque.
	click(Water::Pond, below);
	editor.way = kTeleportWay;
	editor.press({below, -1}, false);
	editor.release();
	CHECK(plan.hasTeleport(below));
	CHECK(plan.waters[below] == Water::None);
}
