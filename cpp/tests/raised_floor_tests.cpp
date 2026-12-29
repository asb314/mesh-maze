// Los suelos elevados: a un escalón se sube andando y a una tarima, de un salto. Los vigilantes suben a los dos.
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/discovery.h"
#include "core/flood.h"
#include "core/hall.h"
#include "core/low_passage.h"
#include "core/low_wall.h"
#include "core/outdoors.h"
#include "core/pilot.h"
#include "core/raised_floor.h"
#include "core/session.h"
#include "core/stair.h"
#include "core/traveler.h"
#include "core/weapon.h"
#include "editor/block.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr double kEyes = kWalkBody.below;

// Una habitación de 6 x 3 con un escalón en la fila del norte y una tarima en la del medio:
//
//	S . 1 1 . .
//	. . 1 2 2 .
//	. . . 2 . E
Blueprint createRoom() {
	Blueprint plan = createEmptyBlueprint({6, 1, 3});
	Maze& maze = plan.layout;
	for (int z = 0; z < 3; ++z) {
		for (int x = 0; x < 6; ++x) {
			if (x < 5) {
				setLink(maze, maze.indexOf({x, 0, z}), East, true);
			}
			if (z < 2) {
				setLink(maze, maze.indexOf({x, 0, z}), South, true);
			}
		}
	}
	plan.gravity = true;
	constexpr const char* kRows[] = {"..11..", "..122.", "...2.."};
	for (int z = 0; z < 3; ++z) {
		for (int x = 0; x < 6; ++x) {
			setRaise(maze, maze.indexOf({x, 0, z}), kRows[z][x] == '.' ? 0 : kRows[z][x] - '0');
		}
	}
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

int cellAt(const Blueprint& plan, int x, int z) {
	return plan.layout.indexOf({x, 0, z});
}

double heightOf(const Session& session) {
	return session.walker().feet();
}

// Anda hacia el este ese rato y devuelve lo que más han cambiado los ojos de altura de una vez.
double walkEast(Session& session, double seconds, bool isJumping = false) {
	session.turn(std::numbers::pi / 2 - session.look().yaw, -session.look().pitch);
	double sharpest = 0;
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		const double before = session.position()[1];
		session.step({1, 0, isJumping, false}, kFrame);
		sharpest = std::max(sharpest, std::abs(session.position()[1] - before));
	}
	return sharpest;
}

} // namespace

TEST_CASE("A un escalón se sube andando, sin que la vista dé un salto, y se baja igual") {
	const Blueprint plan = createRoom();
	CHECK(checkBlueprint(plan).empty());
	Session session(plan);
	CHECK(heightOf(session) == doctest::Approx(0).epsilon(0.01));
	CHECK(walkEast(session, 1.4) < 0.03);
	CHECK(session.currentCell() == cellAt(plan, 2, 0));
	CHECK(heightOf(session) == doctest::Approx(kRaiseStep).epsilon(0.02));
	CHECK(session.walker().grounded);
	CHECK(session.position()[1] == doctest::Approx(kRaiseStep + kEyes).epsilon(0.01));
	CHECK(walkEast(session, 2.5) < 0.03);
	CHECK(session.currentCell() == cellAt(plan, 5, 0));
	CHECK(heightOf(session) == doctest::Approx(0).epsilon(0.01));
	CHECK(session.walker().grounded);
}

TEST_CASE("A una tarima no se sube andando, pero sí de un salto o desde un escalón") {
	Blueprint plan = createRoom();
	plan.layout.start = cellAt(plan, 2, 2);
	Session blocked(plan);
	CHECK(blocked.isByPlatform());
	walkEast(blocked, 2);
	CHECK(blocked.currentCell() == cellAt(plan, 2, 2));
	CHECK(heightOf(blocked) == doctest::Approx(0).epsilon(0.01));

	const Vec3 arrow = pointAlong(blocked, {cellAt(plan, 2, 2), cellAt(plan, 3, 2)}); // la flecha señala hacia ella y hacia arriba
	CHECK(arrow[0] > 0.3);
	CHECK(arrow[1] > 0.3);
	CHECK(pointAlong(blocked, {cellAt(plan, 2, 2), cellAt(plan, 2, 1)})[1] == 0); // a un escalón, no

	Session jumping(plan);
	CHECK(walkEast(jumping, 0.6, true) < 0.03);
	CHECK(jumping.currentCell() == cellAt(plan, 3, 2));
	CHECK_FALSE(jumping.isByPlatform());
	walkEast(jumping, 0.1);
	CHECK(heightOf(jumping) == doctest::Approx(2 * kRaiseStep).epsilon(0.01));
	CHECK(jumping.walker().crouch == 0); // de pie, bajo el techo
	walkEast(jumping, 1.5);
	CHECK(heightOf(jumping) == doctest::Approx(0).epsilon(0.01)); // y baja al otro lado

	plan.layout.start = cellAt(plan, 1, 1);
	Session climbing(plan);
	CHECK_FALSE(climbing.isByPlatform()); // antes hay un escalón
	walkEast(climbing, 1.2);
	CHECK(climbing.currentCell() == cellAt(plan, 3, 1));
	CHECK(heightOf(climbing) == doctest::Approx(2 * kRaiseStep).epsilon(0.01));

	plan.layout.start = cellAt(plan, 3, 1); // se puede empezar encima
	Session above(plan);
	CHECK(heightOf(above) == doctest::Approx(2 * kRaiseStep).epsilon(0.01));
	CHECK(above.walker().crouch == 0);
}

TEST_CASE("Un vigilante sube y baja por una cuesta corta, y llega justo a donde va") {
	const Blueprint plan = createRoom();
	const Maze& maze = plan.layout;
	Traveler traveler;
	traveler.placeIn(maze, cellAt(plan, 0, 1));
	double sharpest = 0;
	for (const int x : {3, 5, 2}) {
		const Vec3 goal = maze.middleOf(cellAt(plan, x, 1));
		for (int frame = 0; frame < 2000 && !(traveler.position() == goal); ++frame) {
			const double before = traveler.position()[1];
			REQUIRE(traveler.moveTo(maze, true, cellAt(plan, x, 1), goal, kFrame));
			sharpest = std::max(sharpest, std::abs(traveler.position()[1] - before));
		}
		CHECK(traveler.position() == goal);
		CHECK(traveler.position()[1] == 0.5 + maze.raiseOf(cellAt(plan, x, 1)));
	}
	CHECK(sharpest < 0.02);
	// Justo en el borde, a media altura de los dos.
	CHECK(maze.raiseUnder({2, 0.5, 1.5}) == doctest::Approx(kRaiseStep / 2));
	CHECK(maze.raiseUnder({1.9999, 0.5, 1.5}) == doctest::Approx(kRaiseStep / 2).epsilon(0.01));
	CHECK(maze.raiseUnder({2.5, 0.5, 1.5}) == kRaiseStep);

	Blueprint chased = plan;
	chased.layout.start = cellAt(plan, 2, 1); // en el inicio, nadie lo ve
	chased.guards = {{cellAt(plan, 0, 1), Patrol::Still, {}}};
	Session session(chased);
	walkEast(session, 0.8);
	CHECK(session.currentCell() == cellAt(plan, 3, 1));
	bool isHit = false;
	for (int frame = 0; frame < 10 / kFrame && !isHit; ++frame) {
		session.step({0, 0, false, false}, kFrame);
		isHit = session.hearts() < 3 || session.timesCaught() > 0;
	}
	CHECK(isHit); // arriba no se está a salvo
}

TEST_CASE("Un suelo elevado para las balas y la vista, y a quien vuela") {
	const Blueprint plan = createRoom();
	const Session session(plan);
	const Maze& walls = session.walls();
	CHECK(traceShot(walls, true, {1.5, 0.2, 2.5}, {1, 0, 0}, {}).position[0] < 3); // da en el canto
	CHECK(traceShot(walls, true, {1.5, 0.4, 2.5}, {1, 0, 0}, {}).position[0] > 5.9);
	const double slant = std::sqrt(0.5);
	CHECK(traceShot(walls, true, {3.4, 0.55, 1.5}, {slant, -slant, 0}, {}).position[1] == doctest::Approx(0.31).epsilon(0.05));
	CHECK(isInSight(walls, true, {1.5, 0.55, 2.5}, {4.5, 0.5, 2.5}));
	CHECK_FALSE(isInSight(walls, true, {1.5, 0.2, 2.5}, {4.5, 0.2, 2.5}));
	CHECK_FALSE(isInSight(walls, true, {1.5, 0.55, 2.5}, {4.3, 0.05, 2.5})); // detrás, en el suelo

	CHECK(hitsWall(walls, {3.5, 0.4, 1.5}, kFlyBody));
	CHECK_FALSE(hitsWall(walls, {3.5, 0.5, 1.5}, kFlyBody));
	const Vec3 stopped = stepFlight(walls, {2.5, 0.2, 2.5}, {1, 0, 0}, 1, 1, false, kFlyBody);
	CHECK(stopped[0] < 3);
}

TEST_CASE("Lo que hay sobre un suelo elevado sube con él, y se coge") {
	Blueprint plan = createRoom();
	const int here = cellAt(plan, 3, 1);
	plan.crystals = {here};
	plan.items = {{ItemKind::Medikit, cellAt(plan, 4, 1)}, {ItemKind::Barrel, cellAt(plan, 3, 2)}};
	plan.flashlight = cellAt(plan, 2, 0);
	CHECK(middleOf(plan.layout, here)[1] == doctest::Approx(0.5 + 2 * kRaiseStep));
	Session session(plan);
	REQUIRE(session.items().size() == 1);
	CHECK(session.items()[0].position[1] == doctest::Approx(0.5 + 2 * kRaiseStep));
	REQUIRE(session.barrels().size() == 1);
	CHECK(session.barrels()[0].position[1] == doctest::Approx(0.5 + 2 * kRaiseStep));
	CHECK_FALSE(session.hasFlashlight());
	walkEast(session, 1.5);
	CHECK(session.hasFlashlight());

	plan.layout.start = cellAt(plan, 2, 1);
	Session second(plan);
	walkEast(second, 1);
	CHECK(second.crystals()[0].taken);
}

TEST_CASE("Una barandilla y un muro bajo suben con el suelo, y desde arriba un muro no tapa") {
	Blueprint plan = createRoom();
	Maze& maze = plan.layout;
	const int step = cellAt(plan, 2, 1);
	const int high = cellAt(plan, 3, 1);
	setLink(maze, step, East, false);
	setLowWall(maze, step, East, true);
	CHECK(maze.railBase(step, East) == doctest::Approx(kRaiseStep)); // desde el más bajo de los dos
	CHECK(maze.railBase(high, West) == doctest::Approx(kRaiseStep));
	const std::vector<Railing> railings = listRailings(maze, plan.materials);
	REQUIRE(railings.size() == 1);
	const Panel wall = lowWallAt(maze, railings[0]);
	CHECK(wall.from[0] == doctest::Approx(kRaiseStep));
	CHECK(wall.to[0] == doctest::Approx(kRaiseStep + kRailHeight));
	CHECK(isBehindLowWall(maze, high, step)); // a quien está abajo lo tapa
	CHECK_FALSE(isBehindLowWall(maze, step, high)); // a quien está arriba, no
	Maze stage = maze; // el borde de una tarima: por arriba sobresale un escalón
	setRaise(stage, step, 0);
	CHECK(stage.railBase(step, East) == doctest::Approx(kRaiseStep));
	CHECK(stage.railBase(high, West) + kRailHeight == doctest::Approx(3 * kRaiseStep));
	for (const int raise : {1, 2}) { // y nadie lo salta porque detrás el suelo esté más alto
		Blueprint blocked = plan;
		setRaise(blocked.layout, step, raise - 1);
		setRaise(blocked.layout, high, raise);
		blocked.layout.start = step;
		Session session(blocked);
		walkEast(session, 3, true);
		CHECK(session.currentCell() == step);
	}

	// Una galería elevada, junto al hueco de una sala.
	Blueprint tall = createEmptyBlueprint({3, 2, 1});
	for (const int floor : {0, 1}) {
		setLink(tall.layout, tall.layout.indexOf({0, floor, 0}), East, true);
	}
	setLink(tall.layout, tall.layout.indexOf({1, 0, 0}), East, true);
	tall.gravity = true;
	setHall(tall.layout, tall.layout.indexOf({1, 1, 0}), true);
	setHall(tall.layout, tall.layout.indexOf({2, 1, 0}), true);
	const int gallery = tall.layout.indexOf({1, 1, 0});
	CHECK(fitsRaise(tall, gallery));
	setRaise(tall.layout, gallery, 2);
	const std::vector<Railing> rails = listRailings(tall.layout, tall.materials);
	REQUIRE(rails.size() == 1);
	CHECK(lowWallAt(tall.layout, rails[0]).to[0] == doctest::Approx(2 * kRaiseStep + kRailHeight));
	const Session session(tall);
	CHECK_FALSE(session.walls().isOpenAt(gallery, East, {2, 1.5, 0.5}));
	CHECK(session.walls().isOpenAt(gallery, East, {2, 1.65, 0.5}));
}

TEST_CASE("Se dibuja el suelo a su altura y los cantos que se ven") {
	const Blueprint plan = createRoom();
	const std::vector<Panel> panels = listRaisePanels(plan.layout, {});
	CHECK(std::count_if(panels.begin(), panels.end(), [](const Panel& panel) { return panel.axis == 1; }) == 6);
	const auto edges = std::count_if(panels.begin(), panels.end(), [](const Panel& panel) { return panel.axis != 1; });
	// Los lados que dan a algo más bajo, contados uno a uno.
	int expected = 0;
	for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
		for (const int side : {East, West, South, North}) {
			const int beyond = plan.layout.neighborOf(cell, side);
			expected += beyond >= 0 && plan.layout.raiseAt(beyond) < plan.layout.raiseAt(cell) ? 1 : 0;
		}
	}
	CHECK(edges == expected);
	for (const Panel& panel : panels) {
		if (panel.axis == 1) {
			CHECK((panel.shift == doctest::Approx(kRaiseStep) || panel.shift == doctest::Approx(2 * kRaiseStep)));
		} else {
			CHECK(std::abs(panel.shift) < 0.02);
			CHECK(panel.from[panel.axis == 0 ? 0 : 1] < panel.to[panel.axis == 0 ? 0 : 1]);
		}
	}
	CHECK(listRaisePanels(createEmptyBlueprint({3, 1, 3}).layout, {}).empty());
}

TEST_CASE("El agua que sube cubre antes lo que está más bajo") {
	const Blueprint plan = createRoom();
	const int low = cellAt(plan, 0, 0);
	const int high = cellAt(plan, 3, 1);
	CHECK(waterAfter(plan, low, 0.2, 1) == Water::Pond);
	CHECK(waterAfter(plan, high, 0.2, 1) == Water::None);
	CHECK(waterAfter(plan, high, 0.35, 1) == Water::Pond);
	CHECK(waterAfter(plan, low, 0.5, 1) == Water::Deep);
	CHECK(waterAfter(plan, high, 0.5, 1) == Water::Pond);
	CHECK(waterAfter(plan, high, 0.8, 1) == Water::Deep);
}

TEST_CASE("Dónde cabe un suelo elevado") {
	Blueprint plan = createRoom();
	const int here = cellAt(plan, 4, 1);
	const auto fits = [&](auto change) {
		Blueprint other = plan;
		change(other);
		return fitsRaise(other, here);
	};
	CHECK(fits([](Blueprint&) {}));
	CHECK_FALSE(fits([](Blueprint& other) { other.gravity = false; }));
	CHECK_FALSE(fits([&](Blueprint& other) { other.burning[here] = true; }));
	CHECK_FALSE(fits([&](Blueprint& other) { other.waters[here] = Water::Pond; }));
	CHECK_FALSE(fits([&](Blueprint& other) { other.lows[here] = true; }));
	CHECK_FALSE(fits([&](Blueprint& other) { other.lows[cellAt(other, 5, 1)] = true; })); // al lado: agachado se daría con el techo
	CHECK_FALSE(fits([&](Blueprint& other) { other.teleports[0] = {here, 0}; }));
	CHECK_FALSE(fits([&](Blueprint& other) { other.materials[here] = Material::Field; }));
	CHECK(fits([&](Blueprint& other) { other.materials[here] = Material::OpenAir; }));
	CHECK_FALSE(fits([&](Blueprint& other) { other.items = {{ItemKind::Cable, here}}; }));
	CHECK(fits([&](Blueprint& other) { other.items = {{ItemKind::Medikit, here}}; }));
	CHECK_FALSE(fits([&](Blueprint& other) { sealCell(other.layout, here); }));

	Blueprint tall = createEmptyBlueprint({4, 2, 1});
	for (int x = 0; x < 3; ++x) {
		setLink(tall.layout, tall.layout.indexOf({x, 0, 0}), East, true);
		setLink(tall.layout, tall.layout.indexOf({x, 1, 0}), East, true);
	}
	tall.gravity = true;
	CHECK(fitsRaise(tall, 1));
	setLink(tall.layout, 1, Up, true);
	CHECK_FALSE(fitsRaise(tall, 1)); // con una subida
	CHECK_FALSE(fitsRaise(tall, tall.layout.neighborOf(1, Up))); // y con una bajada
	CHECK(fitsRaise(tall, 2));
	setLink(tall.layout, 1, Up, false);
	REQUIRE(buildStair(tall.layout, 1, East));
	CHECK_FALSE(fitsRaise(tall, 0)); // a la entrada de una escalera
}

TEST_CASE("Los suelos elevados van en el fichero, con su bloque") {
	const Blueprint plan = createRoom();
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("\nraised 1\n..11..\n..122.\n...2..\n") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->layout == plan.layout);
	CHECK(writeBlueprint(*read) == text);
	CHECK(writeBlueprint(createEmptyBlueprint({4, 1, 4})).find("raised") == std::string::npos);

	std::string wrong = text;
	wrong.replace(wrong.find("..122."), 6, "..123.");
	CHECK_FALSE(readBlueprint(wrong, error));
	std::string flat = text;
	flat.replace(flat.find("gravity: yes"), 12, "gravity: no");
	CHECK_FALSE(readBlueprint(flat, error));
}

TEST_CASE("El editor eleva el suelo con un clic o arrastrando, y lo copia") {
	Blueprint empty = createRoom();
	for (int cell = 0; cell < empty.layout.cellCount(); ++cell) {
		setRaise(empty.layout, cell, 0);
	}
	CHECK(empty.layout.raises.empty());
	Editor editor(empty);
	const Maze& maze = editor.blueprint().layout;
	const int here = cellAt(empty, 2, 1);
	const int beside = cellAt(empty, 3, 1);
	const auto stroke = [&](int way, bool isErasing) {
		editor.tool = Tool::Hatch;
		editor.way = way;
		editor.press({here, -1}, isErasing);
		editor.drag({beside, -1});
		editor.release();
	};
	stroke(kRaiseWay, false);
	CHECK(maze.raiseAt(here) == 1);
	CHECK(maze.raiseAt(beside) == 1);
	stroke(kRaiseWay + 1, false);
	CHECK(maze.raiseAt(here) == 2);
	CHECK(editor.undo() == here);
	CHECK(maze.raiseAt(here) == 1);
	editor.redo();
	stroke(kLowWay, false); // lo último que se pone es lo que queda
	CHECK(maze.raises.empty());
	CHECK(editor.blueprint().lows[here]);
	editor.undo();
	CHECK(maze.raiseAt(beside) == 2);

	const Blueprint block = copyBlock(editor.blueprint(), {{2, 0, 1}, 2, 2});
	Blueprint pasted = createRoom();
	pasteBlock(pasted, block, {0, 0, 0});
	CHECK(pasted.layout.raiseAt(cellAt(pasted, 0, 0)) == 2);
	CHECK(pasted.layout.raiseAt(cellAt(pasted, 0, 1)) == 0);
	CHECK(pasted.layout.raiseAt(cellAt(pasted, 3, 1)) == 2); // lo de fuera no cambia

	editor.resize({7, 1, 4});
	CHECK(maze.raiseAt(maze.indexOf({2, 0, 1})) == 2);
	stroke(kRaiseWay, true);
	editor.setGravity(false);
	CHECK(maze.raises.empty());
}
