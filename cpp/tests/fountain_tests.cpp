#include "core/fountain.h"

#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/hearing.h"
#include "core/water.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto, de oeste a este, con una fuente en esa columna y fuego en la última antes de la salida.
Blueprint createCorridor(int column, int length = 14) {
	Blueprint plan = createEmptyBlueprint({length, 1, 3});
	Maze& maze = plan.layout;
	for (int x = 0; x + 1 < length; ++x) {
		setLink(maze, maze.indexOf({x, 0, 0}), East, true);
	}
	maze.exit = length - 1;
	plan.gravity = true;
	plan.burning[length - 2] = true;
	plan.items = {{ItemKind::Fountain, column}};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

int countEvents(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

std::vector<int> listFountains(const Blueprint& plan) {
	std::vector<int> cells;
	for (const ItemPlan& item : plan.items) {
		if (item.kind == ItemKind::Fountain) {
			cells.push_back(item.cell);
		}
	}
	return cells;
}

double loudnessOf(const Hearing& hearing) {
	return hearing.left + hearing.right;
}

} // namespace

TEST_CASE("Beber de una fuente devuelve un corazón, una sola vez, y sin heridas no se gasta") {
	const Blueprint plan = createCorridor(8);
	Session session(plan);
	REQUIRE(session.hasHearts());
	REQUIRE(Bot(session).goTo(8));
	CHECK_FALSE(session.hasTaken(session.items()[0]));
	CHECK(countEvents(session.takeEvents(), GameEvent::Drank) == 0);
	REQUIRE(Bot(session).goTo(12));
	while (session.hearts() == kHearts || (session.hearts() == kHearts - 1 && session.heat() < 0.3)) {
		session.step({}, kFrame);
	}
	REQUIRE(session.hearts() == kHearts - 1);
	REQUIRE(Bot(session).goTo(6)); // basta con pasar por delante
	CHECK(session.hearts() == kHearts);
	CHECK(session.hasTaken(session.items()[0]));
	CHECK(countEvents(session.takeEvents(), GameEvent::Drank) == 1);
	const double before = loudnessOf(hearFountain(session));
	CHECK(before > 0.3); // el agua sigue cayendo
	REQUIRE(Bot(session).goTo(12));
	while (session.hearts() == kHearts) {
		session.step({}, kFrame);
	}
	REQUIRE(Bot(session).goTo(6));
	CHECK(session.hearts() == kHearts - 1); // ya no da más
	CHECK(countEvents(session.takeEvents(), GameEvent::Drank) == 0);
}

TEST_CASE("La fuente se oye de lejos, más cuanto más cerca, y desde su lado") {
	Session session(createCorridor(11));
	CHECK(loudnessOf(hearFountain(session)) == 0);
	double last = 0;
	for (int column = 3; column <= 10; ++column) {
		REQUIRE(Bot(session).goTo(column));
		const double now = loudnessOf(hearFountain(session));
		CHECK(now > last);
		last = now;
	}
	session.turn(-session.look().yaw, 0); // mira al norte: la tiene a la derecha
	CHECK(hearFountain(session).right > 2 * hearFountain(session).left);
	Blueprint dry = createCorridor(11);
	dry.items.clear();
	CHECK(loudnessOf(hearFountain(Session(dry))) == 0);
}

TEST_CASE("La fuente va en una pared entera, mejor de frente a quien llega y sin nada colgado") {
	Blueprint plan = createCorridor(5);
	Maze& maze = plan.layout;
	CHECK(wallOfFountain(plan, 5) == North);
	setLink(maze, 5, South, true); // llegando desde el sur, se ve de frente la del norte
	CHECK(wallOfFountain(plan, 5) == North);
	setLink(maze, 5, South, false);
	plan.props = std::vector<Prop>{{PropKind::Picture, 5, North}};
	CHECK(wallOfFountain(plan, 5) == South);
	plan.windows = {windowAt(maze, 5, South, true)};
	CHECK(wallOfFountain(plan, 5) == North); // solo queda la del cuadro
	plan.waters[5] = Water::Pond;
	CHECK(wallOfFountain(plan, 5) == North);
	plan.waters[5] = Water::Deep;
	CHECK(wallOfFountain(plan, 5) == -1);
	plan.waters[5] = Water::None;
	Blueprint open = createEmptyBlueprint({3, 1, 3});
	const int middle = open.layout.indexOf({1, 0, 1});
	for (const int direction : {North, South, East, West}) {
		CHECK(wallOfFountain(open, middle) >= 0);
		setLink(open.layout, middle, direction, true);
	}
	CHECK(wallOfFountain(open, middle) == -1);
}

TEST_CASE("Los objetos que se ponen solos no tapan la fuente") {
	int moved = 0;
	for (int seed = 0; seed < 40; ++seed) {
		Blueprint plan = createBlueprint({.id = "azar", .name = "Azar", .tip = "", .size = 6, .seed = "fuente " + std::to_string(seed), .gravity = true, .fountains = 4});
		for (const int cell : listFountains(plan)) {
			const int wall = wallOfFountain(plan, cell);
			const std::vector<Prop> props = propsOf(plan);
			CHECK(std::none_of(props.begin(), props.end(), [&](const Prop& prop) { return prop.cell == cell && prop.wall == wall; }));
			Blueprint bare = plan;
			bare.items.clear();
			moved += propsOf(bare).size() > props.size();
		}
	}
	CHECK(moved > 10); // alguno había
}

TEST_CASE("Las fuentes al azar caben, se alcanzan y están lejos unas de otras") {
	int total = 0;
	int crossings = 0;
	for (int seed = 0; seed < 60; ++seed) {
		CAPTURE(seed);
		const Level level = {.id = "azar", .name = "Azar", .tip = "", .size = 5, .seed = "chorro " + std::to_string(seed), .gravity = seed % 2 == 0, .secrets = 2, .fires = 3, .pools = 2, .ponds = seed % 2 == 0 ? 2 : 0, .toxicPonds = seed % 2 == 0 ? 2 : 0, .fountains = 3};
		const Blueprint plan = createBlueprint(level);
		const std::vector<int> cells = listFountains(plan);
		total += static_cast<int>(cells.size());
		const Maze maze = layoutWithoutSecrets(plan);
		for (const int cell : cells) {
			const std::vector<int> steps = stepsFrom(maze, cell);
			CHECK(wallOfFountain(plan, cell) >= 0);
			CHECK(steps[maze.start] >= 4);
			CHECK(steps[maze.start] < kUnreachable);
			CHECK_FALSE(plan.burning[cell]);
			CHECK_FALSE(isToxic(plan.waters[cell]));
			CHECK(std::count_if(plan.items.begin(), plan.items.end(), [&](const ItemPlan& item) { return item.cell == cell; }) == 1);
			CHECK(std::all_of(cells.begin(), cells.end(), [&](int other) { return other == cell || steps[other] >= 4; }));
			crossings += maze.linkCount(cell) > 2;
		}
		CHECK(createBlueprint(level).items == plan.items);
		const std::vector<Problem> problems = checkBlueprint(plan);
		CHECK(std::none_of(problems.begin(), problems.end(), [](const Problem& problem) { return problem.isSerious; }));
		Level without = level;
		without.fountains = 0;
		Blueprint same = createBlueprint(without);
		CHECK(same.items.size() + cells.size() == plan.items.size());
		same.items = plan.items;
		CHECK(writeBlueprint(same) == writeBlueprint(plan)); // no cambian nada de lo demás
	}
	CHECK(total > 140);
	CHECK(crossings > total / 2);
}

TEST_CASE("Los laberintos al azar pueden tener fuentes, también los fáciles") {
	int with = 0;
	for (int seed = 0; seed < 60; ++seed) {
		const Level level = createRandomLevel(Difficulty::Easy, "bebe " + std::to_string(seed));
		CHECK(level.fountains >= 0);
		CHECK(level.fountains <= 2);
		with += level.fountains > 0;
	}
	CHECK(with > 25);
	CHECK(with < 55);
}

TEST_CASE("La fuente se escribe con una W, y sin pared se dice en qué línea está") {
	const Blueprint plan = createCorridor(5);
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("# W a fountain") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->items == plan.items);
	CHECK(writeBlueprint(*read) == text);
	Blueprint dry = plan;
	dry.items.clear();
	CHECK(writeBlueprint(dry).find("fountain") == std::string::npos); // los niveles de antes siguen igual

	Blueprint open = plan;
	open.waters[5] = Water::Deep;
	CHECK_FALSE(readBlueprint(writeBlueprint(open), error));
	CHECK(error.find("a fountain needs a wall") != std::string::npos);
}

TEST_CASE("En el editor, la fuente se quita sola cuando se queda sin pared") {
	Editor editor(createCorridor(5));
	editor.tool = Tool::Crystal;
	editor.item = ItemKind::Fountain;
	const Maze& maze = editor.blueprint().layout;
	const auto click = [&](const Spot& spot) {
		editor.press(spot, false);
		editor.release();
	};
	click({7});
	CHECK(listFountains(editor.blueprint()) == std::vector<int>{5, 7});
	const int below = maze.indexOf({7, 0, 1});
	editor.tool = Tool::Passage;
	click({7, South});
	CHECK(maze.hasLink(7, South));
	CHECK(maze.hasLink(below, North));
	CHECK(listFountains(editor.blueprint()) == std::vector<int>{5, 7}); // aún tiene la del norte
	editor.tool = Tool::Hatch;
	editor.way = kWaterWay;
	click({7});
	CHECK(editor.blueprint().waters[7] == Water::Deep);
	CHECK(listFountains(editor.blueprint()) == std::vector<int>{5});
	CHECK(editor.undo() >= 0);
	CHECK(listFountains(editor.blueprint()) == std::vector<int>{5, 7});
}
