// Los muros bajos: se ve y se dispara por encima, nadie los salta y tapan a quien se agacha detrás.
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/discovery.h"
#include "core/flood.h"
#include "core/guard.h"
#include "core/hall.h"
#include "core/light.h"
#include "core/low_wall.h"
#include "core/outdoors.h"
#include "core/session.h"
#include "core/weapon.h"
#include "core/window.h"
#include "editor/block.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Una habitación de 6 x 3 partida en dos por un muro bajo que deja un hueco al sur:
//
//	S . . _ . . .
//	. . . _ . . .
//	. . .   . . E
Blueprint createRoom() {
	Blueprint plan = createEmptyBlueprint({6, 1, 3});
	Maze& maze = plan.layout;
	for (int z = 0; z < 3; ++z) {
		for (int x = 0; x < 6; ++x) {
			if (x < 5 && (x != 2 || z == 2)) {
				setLink(maze, maze.indexOf({x, 0, z}), East, true);
			}
			if (z < 2) {
				setLink(maze, maze.indexOf({x, 0, z}), South, true);
			}
		}
	}
	plan.gravity = true;
	setLowWall(maze, maze.indexOf({2, 0, 0}), East, true);
	setLowWall(maze, maze.indexOf({2, 0, 1}), East, true);
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

int cellAt(const Blueprint& plan, int x, int z) {
	return plan.layout.indexOf({x, 0, z});
}

void walk(Session& session, double yaw, double seconds, const PlayerInput& input) {
	session.turn(yaw - session.look().yaw, -session.look().pitch);
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step(input, kFrame);
	}
}

} // namespace

TEST_CASE("Por encima de un muro bajo se ve y se dispara, y por debajo no") {
	const Blueprint plan = createRoom();
	CHECK(checkBlueprint(plan).empty());
	const Session session(plan);
	const Maze& walls = session.walls();
	const int here = cellAt(plan, 1, 1);
	const int there = cellAt(plan, 4, 1);
	CHECK(canSee(walls, true, here, there));
	CHECK(isInSight(walls, true, {1.5, 0.55, 1.5}, {4.5, 0.5, 1.5}));
	CHECK(isInSight(walls, true, {1.5, 0.55, 0.5}, {4.5, 0.5, 1.5})); // también de lado
	CHECK_FALSE(isInSight(walls, true, {1.5, 0.28, 1.5}, {4.5, 0.28, 1.5}));
	CHECK(traceShot(walls, true, {1.5, 0.55, 1.5}, {1, 0, 0}, {}).position[0] > 5.9);
	CHECK(traceShot(walls, true, {1.5, 0.28, 1.5}, {1, 0, 0}, {}).position[0] < 3);
	CHECK(walls.isOpenAt(cellAt(plan, 2, 1), East, {3, 0.31, 1.5}));
	CHECK_FALSE(walls.isOpenAt(cellAt(plan, 2, 1), East, {3, 0.29, 1.5}));

	CHECK(isBehindLowWall(plan.layout, here, there));
	CHECK(isBehindLowWall(plan.layout, there, here));
	CHECK_FALSE(isBehindLowWall(plan.layout, here, cellAt(plan, 2, 1)));
	CHECK_FALSE(isBehindLowWall(plan.layout, cellAt(plan, 1, 2), cellAt(plan, 4, 2))); // por el hueco
	CHECK_FALSE(isBehindLowWall(plan.layout, here, here));
}

TEST_CASE("Nadie salta un muro bajo, ni quien juega ni un vigilante; un volador, por encima") {
	Blueprint plan = createRoom();
	plan.layout.start = cellAt(plan, 2, 0);
	Session session(plan);
	walk(session, std::numbers::pi / 2, 3, {1, 0, true, false});
	CHECK(session.currentCell() == plan.layout.start);
	CHECK(session.position()[0] < 3);

	CHECK_FALSE(plan.layout.hasLink(cellAt(plan, 2, 1), East)); // para los caminos, una pared
	Maze skies = plan.layout;
	openHalls(skies, plan);
	CHECK(skies.hasLink(cellAt(plan, 2, 1), East));
	CHECK(skies.hasLink(cellAt(plan, 3, 1), West));
}

TEST_CASE("A quien se agacha detrás de un muro bajo no lo ven desde el otro lado") {
	Blueprint plan = createRoom();
	plan.layout.start = cellAt(plan, 0, 0);
	plan.guards = {{cellAt(plan, 4, 1), Patrol::Still, {}}};
	const auto isCaught = [&](bool isCrouching) {
		Session session(plan);
		// Con el inicio pegado: baja una celda y se queda enfrente del vigilante, con el muro en medio.
		walk(session, std::numbers::pi, 1, {isCrouching ? 1.0 : 0.6, 0, false, isCrouching});
		CHECK(session.currentCell() == cellAt(plan, 0, 1));
		bool isSeen = false;
		for (int frame = 0; frame < 120; ++frame) {
			session.step({0, 0, false, isCrouching}, kFrame);
			isSeen = isSeen || session.guards()[0].isChasing();
		}
		return isSeen;
	};
	CHECK(isCaught(false));
	CHECK_FALSE(isCaught(true));
}

TEST_CASE("Un muro bajo se dibuja cortado, una sola vez, y deja pasar la luz") {
	Blueprint plan = createRoom();
	const Maze& maze = plan.layout;
	const int here = cellAt(plan, 2, 1);
	const Panel whole = panelAt(maze, here, East);
	const auto isThere = [&](const Panel& panel) { return panel.axis == whole.axis && panel.corner == whole.corner; };
	const std::vector<Panel> walls = listWalls(maze);
	CHECK(std::none_of(walls.begin(), walls.end(), isThere));
	const std::vector<Railing> railings = listRailings(maze, plan.materials);
	REQUIRE(railings.size() == 2);
	CHECK(std::all_of(railings.begin(), railings.end(), [](const Railing& railing) { return railing.isLowWall && railing.isBattlement && railing.material == Material::Brick; }));
	const Panel low = lowWallAt(maze, railings[1]);
	CHECK(isThere(low));
	CHECK(low.to[0] == kRailHeight);

	// La penumbra de un lado se mezcla con la luz del otro, como si no hubiera pared.
	plan.lights[here] = Light::Dark;
	const Panel floor = panelAt(maze, here, Down);
	Blueprint walled = plan;
	setLowWall(walled.layout, here, East, false);
	setLowWall(walled.layout, cellAt(plan, 2, 0), East, false);
	const std::array<float, 4> closed = lightPanels(walled.layout, {floor}, plan.lights, true)[0].high;
	const std::array<float, 4> open = lightPanels(maze, {floor}, plan.lights, true)[0].high;
	CHECK(open[0] == closed[0]); // las esquinas de lejos, igual
	CHECK(open != closed);

	// Al aire libre, entre dos prados, es un seto bajo.
	std::fill(plan.materials.begin(), plan.materials.end(), Material::Field);
	CHECK(fitsLowWall(plan, here, East));
	const std::vector<Railing> fences = listRailings(maze, plan.materials);
	CHECK(std::count_if(fences.begin(), fences.end(), [](const Railing& railing) { return railing.isLowWall && railing.material == Material::Field; }) == 2);
}

TEST_CASE("Dónde cabe un muro bajo") {
	Blueprint plan = createRoom();
	const int here = cellAt(plan, 2, 1);
	CHECK(fitsLowWall(plan, here, East));
	CHECK(fitsLowWall(plan, cellAt(plan, 3, 1), West)); // es el mismo
	CHECK_FALSE(fitsLowWall(plan, here, South)); // hay un paso
	CHECK_FALSE(fitsLowWall(plan, cellAt(plan, 0, 1), West)); // la pared de fuera
	CHECK_FALSE(fitsLowWall(plan, here, Up));
	CHECK_FALSE(fitsWindow(plan, here, East)); // no queda pared para una ventana

	plan.gravity = false;
	CHECK_FALSE(fitsLowWall(plan, here, East));
	plan.gravity = true;
	plan.waters[here] = Water::Pond;
	CHECK(fitsLowWall(plan, here, East));
	plan.waters[here] = Water::Deep;
	CHECK_FALSE(fitsLowWall(plan, here, East));
	plan.waters[here] = Water::None;
	plan.lows[here] = true;
	CHECK_FALSE(fitsLowWall(plan, here, East));
	plan.lows[here] = false;

	Blueprint walled = plan;
	setLowWall(walled.layout, here, East, false);
	setLowWall(walled.layout, cellAt(plan, 2, 0), East, false);
	CHECK(walled.layout.lowWalls.empty());
	CHECK(fitsLowWall(walled, here, East)); // en una pared entera
	sealCell(walled.layout, here);
	CHECK(fitsLowWall(walled, here, East)); // basta con que se pueda estar a un lado: al otro puede haber un mueble
	sealCell(walled.layout, cellAt(plan, 3, 1));
	CHECK_FALSE(fitsLowWall(walled, here, East)); // entre piedra y piedra, no
}

TEST_CASE("El agua que sube pasa por encima de un muro bajo") {
	Blueprint plan = createRoom();
	setLink(plan.layout, cellAt(plan, 2, 2), East, false); // ya solo se juntan por ahí
	CHECK(listFlood(plan, cellAt(plan, 0, 0))[0].size() == 18);
	setLowWall(plan.layout, cellAt(plan, 2, 0), East, false);
	setLowWall(plan.layout, cellAt(plan, 2, 1), East, false);
	CHECK(listFlood(plan, cellAt(plan, 0, 0))[0].size() == 9);
}

TEST_CASE("Los muros bajos van en el dibujo, con su letra") {
	const Blueprint plan = createRoom();
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("# _ a low wall") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->layout == plan.layout);
	CHECK(writeBlueprint(*read) == text);

	std::string flat = text;
	flat.replace(flat.find("gravity: yes"), 12, "gravity: no");
	CHECK_FALSE(readBlueprint(flat, error));
	std::string outer = text;
	outer.replace(outer.find("+---+") + 2, 1, "_");
	CHECK_FALSE(readBlueprint(outer, error));
}

TEST_CASE("El editor pone y quita muros bajos, los copia y los gira") {
	Blueprint empty = createRoom();
	setLowWall(empty.layout, cellAt(empty, 2, 0), East, false);
	setLowWall(empty.layout, cellAt(empty, 2, 1), East, false);
	Editor editor(empty);
	const Maze& maze = editor.blueprint().layout;
	const int here = cellAt(empty, 2, 1);
	const auto click = [&](int lock, const Spot& spot, bool isErasing = false) {
		editor.tool = Tool::Lock;
		editor.lock = lock;
		editor.press(spot, isErasing);
		editor.release();
	};
	click(kLowWallColor, {here, East});
	CHECK(maze.hasLowWall(here, East));
	CHECK(maze.hasLowWall(cellAt(empty, 3, 1), West));
	CHECK(editor.undo() == here);
	CHECK(maze.lowWalls.empty());
	editor.redo();
	click(kGlassColor, {here, East}); // una ventana lo cambia, y él a ella
	CHECK(maze.lowWalls.empty());
	CHECK(editor.blueprint().windows.size() == 1);
	click(kLowWallColor, {here, East});
	CHECK(maze.hasLowWall(here, East));
	CHECK(editor.blueprint().windows.empty());
	click(kNoColor, {here, East}); // y una puerta
	CHECK(maze.lowWalls.empty());
	CHECK(editor.blueprint().doors.size() == 1);
	click(kLowWallColor, {here, East});
	CHECK(editor.blueprint().doors.empty());
	CHECK_FALSE(maze.hasLink(here, East));
	click(kLowWallColor, {cellAt(empty, 1, 1), South}); // en un paso
	CHECK(maze.hasLowWall(cellAt(empty, 1, 1), South));
	click(kLowWallColor, {cellAt(empty, 0, 1), West}); // ahí no cabe
	CHECK_FALSE(maze.hasLowWall(cellAt(empty, 0, 1), West));

	const Blueprint block = copyBlock(editor.blueprint(), {{1, 0, 1}, 3, 2});
	CHECK(block.layout.hasLowWall(block.layout.indexOf({1, 0, 0}), East));
	CHECK(block.layout.hasLowWall(block.layout.indexOf({0, 0, 0}), South));
	const Blueprint turned = turnBlock(block);
	CHECK(std::count_if(turned.layout.lowWalls.begin(), turned.layout.lowWalls.end(), [](std::uint8_t sides) { return sides != 0; }) == 4);
	Blueprint pasted = createRoom();
	pasteBlock(pasted, block, {3, 0, 0});
	CHECK(pasted.layout.hasLowWall(cellAt(pasted, 4, 0), East));

	click(kLowWallColor, {here, East}, true); // al quitarlo, la pared
	CHECK_FALSE(maze.hasLowWall(here, East));
	CHECK_FALSE(maze.hasLink(here, East));
	editor.resize({7, 1, 3});
	CHECK(maze.hasLowWall(maze.indexOf({1, 0, 1}), South));
	editor.tool = Tool::Passage; // y con la herramienta de los pasos se abre
	editor.press({maze.indexOf({1, 0, 1}), South}, false);
	editor.release();
	CHECK(maze.lowWalls.empty());
	CHECK(maze.hasLink(maze.indexOf({1, 0, 1}), South));
}
