// Las escaleras de peldaños: se suben andando, y por su hueco se ve y se dispara.
#include "bot.h"

#include "core/blueprint_text.h"
#include "core/discovery.h"
#include "core/guard.h"
#include "core/hall.h"
#include "core/movement.h"
#include "core/outdoors.h"
#include "core/stair.h"
#include "core/traveler.h"
#include "core/weapon.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

int cellAt(const Blueprint& plan, int x, int floor, int z) {
	return plan.layout.indexOf({x, floor, z});
}

// Un pasillo de cinco celdas abajo y otro igual arriba. La escalera, en medio, sube hacia el este:
//
//	arriba:  0 1   hueco → 3 4
//	abajo:   0 1 → escalera   (3 y 4, macizas)
Blueprint createFlight() {
	Blueprint plan = createEmptyBlueprint({5, 2, 5});
	Maze& maze = plan.layout;
	setLink(maze, maze.indexOf({0, 0, 1}), East, true);
	setLink(maze, maze.indexOf({3, 1, 1}), East, true);
	setLink(maze, maze.indexOf({4, 1, 1}), South, true);
	plan.gravity = true;
	maze.start = maze.indexOf({0, 0, 1});
	maze.exit = maze.indexOf({4, 1, 2});
	buildStair(maze, maze.indexOf({2, 0, 1}), East);
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

} // namespace

TEST_CASE("Una escalera de peldaños abre sus tres pasos, y ninguno más") {
	Blueprint plan = createFlight();
	const Maze& maze = plan.layout;
	const int foot = cellAt(plan, 2, 0, 1);
	const int well = cellAt(plan, 2, 1, 1);
	CHECK(fitsStair(plan, foot));
	CHECK(maze.hasLink(foot, West));
	CHECK(maze.hasLink(foot, Up));
	CHECK(maze.hasLink(well, East));
	CHECK(maze.linkCount(foot) == 2);
	CHECK(maze.linkCount(well) == 2);
	CHECK(maze.isInStair(well));
	CHECK_FALSE(maze.hasStair(well));
	CHECK_FALSE(maze.isInStair(cellAt(plan, 1, 0, 1)));
	CHECK(maze.slopeAt({2.25, 0.8, 1.5}) == doctest::Approx(0.25));
	CHECK(maze.slopeAt({2.75, 1.3, 1.5}) == doctest::Approx(0.75));
	CHECK_FALSE(maze.slopeAt({1.5, 0.5, 1.5}).has_value());

	// Otra igual al lado la hace más ancha. Con un paso solo abajo, no vale.
	const int beside = cellAt(plan, 2, 0, 2);
	buildStair(plan.layout, beside, East);
	CHECK(maze.hasLink(foot, South));
	CHECK(maze.hasLink(well, South));
	CHECK(fitsStair(plan, foot));
	CHECK(fitsStair(plan, beside));
	setLink(plan.layout, well, South, false);
	CHECK_FALSE(fitsStair(plan, foot));
	setLink(plan.layout, foot, South, false);
	CHECK(fitsStair(plan, foot));

	// Ni con algo dentro, ni sin gravedad.
	plan.crystals.push_back(foot);
	CHECK_FALSE(fitsStair(plan, foot));
	plan.crystals.clear();
	plan.guards.push_back({well});
	CHECK_FALSE(fitsStair(plan, foot));
	plan.guards.clear();
	plan.gravity = false;
	CHECK_FALSE(fitsStair(plan, foot));
	setStair(plan.layout, foot, -1);
	setStair(plan.layout, beside, -1);
	CHECK(plan.layout.stairs.empty());
	CHECK_FALSE(buildStair(plan.layout, cellAt(plan, 0, 0, 0), East)); // la entrada cae fuera
}

TEST_CASE("Por los peldaños se sube y se baja andando, sin saltos ni caídas") {
	for (const int way : {East, West, South, North}) {
		CAPTURE(way);
		Blueprint plan = createEmptyBlueprint({5, 2, 5});
		const int foot = cellAt(plan, 2, 0, 2);
		const int well = cellAt(plan, 2, 1, 2);
		buildStair(plan.layout, foot, way);
		const Maze& maze = plan.layout;
		const int entry = maze.neighborOf(foot, oppositeOf(way));
		const int landing = maze.neighborOf(well, way);
		Vec3 ahead = {0, 0, 0};
		ahead[axisOf(way)] = signOf(way);
		Walker walker = walkerAt(maze, standIn(maze, entry));
		const auto advance = [&](int sign, int to) {
			double before = walker.feet();
			for (int frame = 0; frame < 360 && maze.indexAt(walker.position) != to; ++frame) {
				walker = stepWalk(maze, walker, sign * ahead[0], sign * ahead[2], false, false, kFrame);
				REQUIRE(sign * (walker.feet() - before) >= -0.011);			  // nunca al revés: como mucho, lo que lo separa del suelo
				REQUIRE(std::abs(walker.feet() - before) < 0.02);			  // ni a saltos
				REQUIRE((frame == 0 || walker.grounded));					  // siempre pisando
				before = walker.feet();
			}
			REQUIRE(maze.indexAt(walker.position) == to);
		};
		advance(1, landing);
		for (int frame = 0; frame < 30; ++frame) {
			walker = stepWalk(maze, walker, ahead[0], ahead[2], false, false, kFrame);
		}
		CHECK(walker.feet() == doctest::Approx(1).epsilon(0.01));
		advance(-1, entry);
		CHECK(walker.feet() < 0.03);
	}
}

TEST_CASE("En los peldaños también se salta, se agacha y se está de pie quieto") {
	const Blueprint plan = createFlight();
	const Maze& maze = plan.layout;
	for (const int cell : {cellAt(plan, 2, 0, 1), cellAt(plan, 2, 1, 1)}) {
		const Walker start = walkerAt(maze, standIn(maze, cell));
		CHECK(start.crouch == 0);
		CHECK(maze.indexAt(start.position) == cell);
		Walker walker = start;
		for (int frame = 0; frame < 60; ++frame) {
			walker = stepWalk(maze, walker, 0, 0, false, false, kFrame);
		}
		CHECK(length(walker.position - start.position) < 1e-6); // no resbala
		double highest = 0;
		for (int frame = 0; frame < 120; ++frame) {
			walker = stepWalk(maze, walker, 0, 0, frame == 0, false, kFrame);
			highest = std::max(highest, walker.feet() - start.feet());
		}
		CHECK(highest > 0.1);
		CHECK(length(walker.position - start.position) < 1e-6);
		for (int frame = 0; frame < 60; ++frame) {
			walker = stepWalk(maze, walker, 0, 0, false, true, kFrame);
		}
		CHECK(walker.crouch == 1);
		CHECK(walker.feet() == doctest::Approx(start.feet()));
	}
	// Arriba del todo, con medio cuerpo sobre el rellano, también se levanta quien iba agachado.
	Walker high = walkerAt(maze, {2.95, 0.95 + kWalkBody.below + 0.001, 1.5});
	CHECK(high.crouch == 0);
	for (int frame = 0; frame < 60; ++frame) {
		high = stepWalk(maze, high, 0, 0, false, frame < 30, kFrame);
	}
	CHECK(high.crouch == 0);
	// Contra las paredes de los lados y la del fondo no se pasa.
	Walker pushed = walkerAt(maze, standIn(maze, cellAt(plan, 2, 1, 1)));
	for (int frame = 0; frame < 240; ++frame) {
		pushed = stepWalk(maze, pushed, 0, 1, false, false, kFrame);
	}
	CHECK(pushed.position[2] < 2 - kWalkBody.side);
}

TEST_CASE("Quien vuela no atraviesa los peldaños") {
	const Blueprint plan = createFlight();
	Vec3 position = {1.5, 0.3, 1.5};
	for (int frame = 0; frame < 240; ++frame) {
		position = stepFlight(plan.layout, position, {1, 0, 0}, 1, kFrame);
	}
	CHECK(position[0] < 2.2);
	for (int frame = 0; frame < 240; ++frame) {
		position = stepFlight(plan.layout, position, {1, 1, 0}, 1, kFrame);
	}
	CHECK(position[0] > 3);
	CHECK(position[1] > 1);
}

TEST_CASE("Por una escalera se ve de una planta a otra, y los peldaños paran los disparos") {
	const Blueprint plan = createFlight();
	const Maze& maze = plan.layout;
	const int below = cellAt(plan, 1, 0, 1);
	const int landing = cellAt(plan, 3, 1, 1);
	CHECK(canSee(maze, true, below, landing, 5));
	CHECK(canSee(maze, true, landing, below, 5));
	CHECK(canSee(maze, true, below, cellAt(plan, 2, 1, 1), 5));
	CHECK(canSee(maze, true, landing, cellAt(plan, 2, 0, 1), 5));
	CHECK_FALSE(canSee(maze, true, below, landing, 1)); // demasiado lejos
	CHECK_FALSE(canSee(maze, true, below, cellAt(plan, 4, 1, 2), 5)); // a la vuelta de la esquina

	CHECK(isInSight(maze, true, {1.5, 0.55, 1.5}, {3.5, 1.5, 1.5}));
	CHECK_FALSE(isInSight(maze, true, {1.5, 0.55, 1.5}, {2.9, 0.4, 1.5})); // debajo de los peldaños
	const Hit hit = traceShot(maze, true, {1.5, 0.55, 1.5}, {1, 0, 0}, {});
	CHECK(hit.position[0] == doctest::Approx(2.55).epsilon(0.05));
}

TEST_CASE("Un vigilante sube y baja por los peldaños, sin despegarse de ellos") {
	const Blueprint plan = createFlight();
	const Maze& maze = plan.layout;
	Traveler traveler;
	const int below = cellAt(plan, 0, 0, 1);
	const int above = cellAt(plan, 4, 1, 1);
	traveler.placeIn(maze, below);
	for (const int target : {above, below, cellAt(plan, 2, 0, 1), cellAt(plan, 2, 1, 1), cellAt(plan, 2, 0, 1)}) {
		CAPTURE(target);
		const Vec3 goal = maze.middleOf(target);
		int frames = 0;
		while (traveler.position() != goal && ++frames < 1200) {
			const Vec3 before = traveler.position();
			traveler.begin();
			REQUIRE(traveler.moveTo(maze, true, target, goal, 0.01));
			REQUIRE(length(traveler.position() - before) < 0.025);
			const std::optional<double> slope = maze.slopeAt(traveler.position());
			const double floor = slope.value_or(std::floor(traveler.position()[1]));
			REQUIRE(traveler.position()[1] == doctest::Approx(floor + 0.5).epsilon(0.03));
		}
		CHECK(traveler.position() == goal);
	}
}

namespace {

// Una sala de 5 × 5 y dos plantas, con una escalera en medio que sube hacia el norte, hasta la galería que la rodea.
Blueprint createStaircase() {
	constexpr int kSide = 5;
	Blueprint plan = createEmptyBlueprint({kSide, 2, kSide});
	Maze& maze = plan.layout;
	plan.gravity = true;
	for (int x = 0; x < kSide; ++x) {
		for (int z = 0; z < kSide; ++z) {
			for (const int direction : {East, South}) {
				const bool isEdge = direction == East ? z == 0 || z == kSide - 1 : x == 0 || x == kSide - 1;
				if (maze.neighborOf(maze.indexOf({x, 0, z}), direction) >= 0) {
					setLink(maze, maze.indexOf({x, 0, z}), direction, true);
					setLink(maze, maze.indexOf({x, 1, z}), direction, isEdge);
				}
			}
			setHall(maze, maze.indexOf({x, 1, z}), true);
		}
	}
	buildStair(maze, maze.indexOf({2, 0, 1}), North);
	maze.start = maze.indexOf({0, 0, 4});
	maze.exit = maze.indexOf({4, 1, 4});
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

} // namespace

TEST_CASE("En una sala alta, una escalera queda a la vista por los lados, y por detrás es una pared") {
	const Blueprint plan = createStaircase();
	const int foot = cellAt(plan, 2, 0, 1);
	const int well = cellAt(plan, 2, 1, 1);
	REQUIRE(fitsStair(plan, foot));
	const Maze& layout = plan.layout;
	CHECK(layout.opensHall(foot, East));
	CHECK(layout.opensHall(cellAt(plan, 1, 0, 1), East));
	CHECK(layout.opensHall(well, West));
	CHECK(layout.opensHall(well, South));
	CHECK_FALSE(layout.opensHall(foot, North));
	CHECK_FALSE(layout.opensHall(cellAt(plan, 2, 0, 0), South));

	Maze maze = layout;
	maze.airs = listAirs(layout, plan.materials);
	// Por encima de los peldaños se ve, y por debajo, no. Del lado no se pasa.
	CHECK(isInSight(maze, true, {1.5, 0.55, 1.75}, {3.5, 0.55, 1.75}));
	CHECK_FALSE(isInSight(maze, true, {1.5, 0.55, 1.25}, {3.5, 0.55, 1.25}));
	CHECK(isInSight(maze, true, {0.5, 1.5, 3.5}, {2.5, 0.8, 1.7}));
	Walker walker = walkerAt(maze, standIn(maze, cellAt(plan, 1, 0, 1)));
	for (int frame = 0; frame < 120; ++frame) {
		walker = stepWalk(maze, walker, 1, 0, false, false, kFrame);
	}
	CHECK(walker.position[0] < 2 - kWalkBody.side);

	// Se dibujan los peldaños y sus dos costados; y en un pasillo, solo los peldaños.
	CHECK(listStairPanels(layout, maze.airs).size() == 4 * kStairSteps);
	const Blueprint flight = createFlight();
	CHECK(listStairPanels(flight.layout, listAirs(flight.layout, flight.materials)).size() == 2 * kStairSteps);
	for (const Railing& railing : listRailings(layout, plan.materials)) {
		CHECK_FALSE(layout.isInStair(railing.cell)); // su barandilla sube con ella
	}

	// Los voladores no se meten por encima de la barandilla: van por los peldaños, como todos.
	Maze skies = layout;
	openHalls(skies, plan);
	CHECK(skies.links[foot] == layout.links[foot]);
	CHECK(skies.links[well] == layout.links[well]);
}

TEST_CASE("Que haya una escalera no cambia lo que se ve por las trampillas de al lado") {
	Blueprint plan = createEmptyBlueprint({4, 2, 3});
	Maze& maze = plan.layout;
	plan.gravity = true;
	setLink(maze, maze.indexOf({0, 0, 0}), East, true);
	buildStair(maze, maze.indexOf({1, 0, 0}), East);
	std::vector<int> below;
	std::vector<int> above;
	for (int x = 0; x < 4; ++x) {
		for (int floor = 0; floor < 2; ++floor) {
			if (x < 3) {
				setLink(maze, maze.indexOf({x, floor, 2}), East, true);
			}
			(floor == 0 ? below : above).push_back(maze.indexOf({x, floor, 2}));
		}
	}
	setLink(maze, maze.indexOf({1, 0, 2}), Up, true);
	int crossings = 0; // en línea recta, por la trampilla pasaría la vista
	for (const int low : below) {
		for (const int high : above) {
			crossings += isInSight(maze, true, maze.middleOf(low), maze.middleOf(high));
			CHECK_FALSE(canSee(maze, true, low, high, 5));
			CHECK_FALSE(canSee(maze, true, high, low, 5));
		}
	}
	CHECK(crossings > 0);
	CHECK(canSee(maze, true, maze.indexOf({0, 0, 0}), maze.indexOf({1, 1, 0}), 5));
}

TEST_CASE("Al aire libre, una escalera sube a una terraza sin setos a los lados") {
	Blueprint plan = createEmptyBlueprint({3, 2, 3});
	Maze& maze = plan.layout;
	plan.gravity = true;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		plan.materials[cell] = maze.cellOf(cell)[1] == 0 ? Material::Field : Material::OpenAir;
	}
	for (const int x : {0, 1}) {
		setLink(maze, maze.indexOf({x, 0, 0}), East, true);
	}
	setLink(maze, maze.indexOf({0, 0, 0}), South, true);
	buildStair(maze, maze.indexOf({1, 0, 1}), South);
	CHECK(fitsStair(plan, maze.indexOf({1, 0, 1})));
	CHECK(isAirAt(maze, plan.materials, maze.indexOf({1, 0, 1}), West));
	CHECK(isAirAt(maze, plan.materials, maze.indexOf({0, 0, 1}), East));
	CHECK(isAirAt(maze, plan.materials, maze.indexOf({1, 1, 1}), West));
	CHECK_FALSE(isAirAt(maze, plan.materials, maze.indexOf({1, 0, 1}), South));
}

TEST_CASE("Se juega un nivel con escaleras: se llega a la salida, y un vigilante sube detrás y cae en los peldaños") {
	Blueprint plan = createStaircase();
	Session session(plan);
	Bot bot(session);
	CHECK_MESSAGE(bot.goTo(plan.layout.exit), "no llega");

	plan.layout.start = cellAt(plan, 4, 1, 4);
	plan.layout.exit = cellAt(plan, 0, 0, 4);
	plan.guards = {{cellAt(plan, 2, 0, 3), Patrol::Still}};
	Session chase(plan);
	const Maze& maze = chase.maze();
	// El vigilante lo ve desde abajo, y sube a por él.
	bool hasClimbed = false;
	for (int frame = 0; frame < 30 / kFrame && !hasClimbed; ++frame) {
		const Vec3 way = Vec3{2.5, 0, 0.5} - Vec3{chase.position()[0], 0, chase.position()[2]};
		chase.turn(std::atan2(way[0], -way[2]) - chase.look().yaw, 0);
		chase.step({length(way) > 0.1 ? 1.0 : 0.001, 0, false, false}, kFrame);
		const Vec3 place = chase.guards()[0].position();
		if (const std::optional<double> slope = maze.slopeAt(place)) {
			REQUIRE(place[1] == doctest::Approx(*slope + 0.5));
			hasClimbed = place[1] > 1.2;
		}
	}
	CHECK(hasClimbed);
}

TEST_CASE("Una escalera va en el fichero, y si no cabe se dice por qué") {
	const Blueprint plan = createStaircase();
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("stairs 1") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->layout == plan.layout);
	CHECK(writeBlueprint(*read) == text);
	std::string flat = text;
	flat.replace(flat.find("gravity: yes"), 12, "gravity: no");
	CHECK_FALSE(readBlueprint(flat, error));
	CHECK(error.find("stairs") != std::string::npos);
	std::string turned = text; // hacia el este no tiene salida arriba
	turned.replace(turned.find('^', turned.find("stairs 1")), 1, ">");
	CHECK_FALSE(readBlueprint(turned, error));
	std::string outside = text;
	outside.replace(outside.find("\n.....", outside.find("stairs 1")) + 1, 5, "^....");
	CHECK_FALSE(readBlueprint(outside, error));
	CHECK(error.find("out of the maze") != std::string::npos);
	CHECK(writeBlueprint(createEmptyBlueprint({3, 2, 3})).find("stairs") == std::string::npos); // si no hay, ni una línea
}

TEST_CASE("El editor pone una escalera, la gira, la ensancha y la quita") {
	Blueprint empty = createEmptyBlueprint({6, 2, 6});
	empty.gravity = true;
	setLink(empty.layout, empty.layout.indexOf({1, 0, 2}), East, true); // un pasillo que llega por el oeste
	Editor editor(empty);
	editor.tool = Tool::Hatch;
	editor.way = kStairWay;
	const auto at = [&](int x, int floor, int z) { return editor.blueprint().layout.indexOf({x, floor, z}); };
	const auto click = [&](int cell, bool isErasing = false) {
		editor.press({cell}, isErasing);
		editor.release();
	};
	const int foot = at(2, 0, 2);
	const Maze& maze = editor.blueprint().layout;
	click(foot);
	CHECK(maze.stairAt(foot) == East); // sigue el pasillo
	CHECK(maze.hasLink(at(2, 1, 2), East));
	CHECK(fitsStair(editor.blueprint(), foot));
	std::vector<int> ways;
	for (int turn = 0; turn < 4; ++turn) {
		click(turn % 2 == 0 ? foot : at(2, 1, 2)); // también vale su hueco
		ways.push_back(maze.stairAt(foot));
		CHECK(fitsStair(editor.blueprint(), foot));
	}
	CHECK(ways == std::vector<int>{South, West, North, East});

	// Arrastrando hacia un lado, otra igual: una más ancha.
	editor.press({at(2, 0, 3)}, false);
	editor.drag({at(2, 0, 4)});
	editor.release();
	CHECK(maze.stairAt(at(2, 0, 3)) == East);
	CHECK(maze.stairAt(at(2, 0, 4)) == East);
	CHECK(maze.hasLink(foot, South));
	CHECK(maze.hasLink(at(2, 1, 3), South));

	// En ella no se pone nada, y un paso de más la convierte en una trampilla. Con las que dependían de ella, igual.
	editor.tool = Tool::Crystal;
	click(foot);
	click(at(2, 1, 2));
	CHECK(editor.blueprint().crystals.empty());
	editor.tool = Tool::Hatch;
	editor.way = kWaterWay;
	click(foot);
	CHECK_FALSE(editor.blueprint().hasWater());
	editor.way = kStairWay;
	click(at(2, 0, 4), true);
	CHECK_FALSE(maze.hasLink(at(2, 0, 4), Up));
	CHECK_FALSE(maze.hasStair(at(2, 0, 4)));
	CHECK(maze.hasStair(at(2, 0, 3))); // las otras se quedan
	CHECK(fitsStair(editor.blueprint(), at(2, 0, 3)));
	editor.undo();
	CHECK(maze.hasStair(at(2, 0, 4)));
	editor.setGravity(false);
	CHECK(maze.stairs.empty());
	CHECK(maze.hasLink(foot, Up));
	editor.undo();
	editor.resize({3, 2, 6}); // la salida de arriba cae fuera
	CHECK(maze.stairs.empty());
}

TEST_CASE("Una rampa es una escalera sin peldaños: se anda igual, y se dibuja como una sola cuesta") {
	Blueprint plan = createStaircase();
	const Maze stairs = plan.layout;
	const int foot = cellAt(plan, 2, 0, 1);
	buildStair(plan.layout, foot, North, true);
	const Maze& maze = plan.layout;
	CHECK(maze.links == stairs.links);
	CHECK(maze.isRamp(foot));
	CHECK(fitsStair(plan, foot));
	CHECK(maze.slopeAt({2.5, 0.2, 1.75}) == stairs.slopeAt({2.5, 0.2, 1.75}));
	const std::vector<Panel> panels = listStairPanels(maze, listAirs(maze, plan.materials));
	CHECK(panels.size() == 3); // la cuesta y sus dos costados
	CHECK(std::all_of(panels.begin(), panels.end(), [](const Panel& panel) { return panel.slope == North; }));

	const std::string text = writeBlueprint(plan);
	CHECK(text.find("ramps 1") != std::string::npos);
	CHECK(text.find("stairs 1") == std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->layout == maze);
	CHECK(writeBlueprint(*read) == text);

	// Al lado de unos peldaños no hace una más ancha: son dos, con pared en medio.
	const int beside = cellAt(plan, 3, 0, 1);
	buildStair(plan.layout, beside, North);
	CHECK_FALSE(maze.hasLink(foot, East));
	CHECK(fitsStair(plan, foot));
	CHECK(fitsStair(plan, beside));
	setStair(plan.layout, foot, -1);
	CHECK(maze.ramps.empty());
}

TEST_CASE("El editor cambia unos peldaños por una rampa de una vez, y al revés") {
	Blueprint empty = createEmptyBlueprint({6, 2, 6});
	empty.gravity = true;
	Editor editor(empty);
	editor.tool = Tool::Hatch;
	editor.way = kRampWay;
	const Maze& maze = editor.blueprint().layout;
	const int foot = maze.indexOf({2, 0, 2});
	const int beside = maze.indexOf({3, 0, 2});
	const auto click = [&](int cell) {
		editor.press({cell}, false);
		editor.release();
	};
	click(foot);
	CHECK(maze.stairAt(foot) == North);
	CHECK(maze.isRamp(foot));
	click(beside);
	CHECK(maze.stairAt(beside) == North);
	CHECK(maze.hasLink(foot, East));
	editor.way = kStairWay;
	click(foot);
	CHECK(maze.stairAt(foot) == North);
	CHECK(maze.ramps.empty()); // las dos
	CHECK(maze.hasLink(foot, East));
	editor.undo();
	CHECK(maze.isRamp(foot));
	CHECK(maze.isRamp(beside));
	editor.resize({7, 2, 6});
	CHECK(maze.isRamp(maze.indexOf({3, 0, 2})));
}
