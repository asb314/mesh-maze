// Las salas altas: el hueco de en medio, las galerías y lo que se ve desde ellas.
#include "core/barrel.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/discovery.h"
#include "core/hall.h"
#include "core/light.h"
#include "core/outdoors.h"
#include "core/session.h"
#include "core/weapon.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false};
constexpr int kSide = 7;

// Una sala de 7 × 7 celdas y tres plantas de alto, sin nada en medio. Abajo todo está abierto; en las otras dos, una galería la rodea. La
// escalera sube por una esquina, y el inicio está en la contraria.
Blueprint createHall() {
	Blueprint plan = createEmptyBlueprint({kSide, 3, kSide});
	Maze& maze = plan.layout;
	const auto isRing = [](int x, int z) { return x == 0 || z == 0 || x == kSide - 1 || z == kSide - 1; };
	for (int floor = 0; floor < 3; ++floor) {
		for (int x = 0; x < kSide; ++x) {
			for (int z = 0; z < kSide; ++z) {
				const int cell = maze.indexOf({x, floor, z});
				if (x + 1 < kSide && (floor == 0 || (isRing(x, z) && isRing(x + 1, z) && (z == 0 || z == kSide - 1)))) {
					setLink(maze, cell, East, true);
				}
				if (z + 1 < kSide && (floor == 0 || (isRing(x, z) && isRing(x, z + 1) && (x == 0 || x == kSide - 1)))) {
					setLink(maze, cell, South, true);
				}
			}
		}
	}
	setLink(maze, maze.indexOf({0, 0, 0}), Up, true);
	setLink(maze, maze.indexOf({0, 1, 0}), Up, true);
	plan.gravity = true;
	maze.start = maze.indexOf({kSide - 1, 0, kSide - 1});
	maze.exit = maze.indexOf({kSide - 1, 2, kSide - 1});
	for (int cell = kSide; cell < maze.cellCount(); ++cell) {
		if (maze.cellOf(cell)[1] > 0) {
			setHall(maze, cell, true);
		}
	}
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

int cellAt(const Blueprint& plan, int x, int floor, int z) {
	return plan.layout.indexOf({x, floor, z});
}

// Mira hacia ahí y echa a andar, tantos segundos.
void walk(Session& session, double yaw, double seconds, bool isJumping = false) {
	session.turn(yaw - session.look().yaw, -session.look().pitch);
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step({1, 0, isJumping, false}, kFrame);
	}
}

} // namespace

TEST_CASE("En una sala alta no hay techo, ni suelo, ni pared entre la galería y el hueco") {
	const Blueprint plan = createHall();
	const Maze& maze = plan.layout;
	const int below = cellAt(plan, 3, 0, 3);
	const int air = cellAt(plan, 3, 1, 3);
	const int gallery = cellAt(plan, 0, 1, 3);
	CHECK(maze.isHollow(air));
	CHECK_FALSE(maze.isHollow(gallery));
	CHECK(maze.opensHall(below, Up));
	CHECK(maze.opensHall(air, Down));
	CHECK(maze.opensHall(air, Up));
	CHECK(maze.opensHall(air, East));
	CHECK(maze.opensHall(cellAt(plan, 1, 1, 3), West));
	CHECK(maze.opensHall(gallery, East));
	CHECK_FALSE(maze.opensHall(gallery, Down)); // ahí hay suelo
	CHECK_FALSE(maze.opensHall(gallery, Up));	// y el de la galería de encima
	CHECK_FALSE(maze.opensHall(gallery, South)); // un paso normal
	CHECK_FALSE(maze.opensHall(cellAt(plan, 3, 2, 3), Up)); // el techo del laberinto

	// Las paredes que se dibujan: el techo de arriba del todo, sí; en medio, nada.
	const std::vector<Panel> panels = listWalls(maze);
	const auto hasPanel = [&](int cell, int direction) {
		const Panel wall = panelAt(maze, cell, direction);
		return std::any_of(panels.begin(), panels.end(), [&](const Panel& panel) { return panel.axis == wall.axis && panel.corner == wall.corner; });
	};
	CHECK(hasPanel(cellAt(plan, 3, 2, 3), Up));
	CHECK(hasPanel(gallery, West));
	CHECK(hasPanel(gallery, Down));
	CHECK_FALSE(hasPanel(below, Up));
	CHECK_FALSE(hasPanel(air, East));
	CHECK_FALSE(hasPanel(gallery, East));

	// Donde no hay galería, la sala tiene su pared hasta arriba, y puede tener una ventana.
	Blueprint tower = createEmptyBlueprint({3, 2, 3});
	setLink(tower.layout, cellAt(tower, 0, 0, 0), East, true);
	tower.gravity = true;
	setHall(tower.layout, cellAt(tower, 0, 1, 0), true);
	const std::vector<Panel> walls = listWalls(tower.layout);
	CHECK(walls.size() == listWalls(createEmptyBlueprint({3, 2, 3}).layout).size() - 6 + 10 + 4); // las de dos celdas, y lo que sube una de ellas
	CHECK(fitsWindow(tower, cellAt(tower, 0, 1, 0), West));
	CHECK_FALSE(fitsWindow(plan, gallery, East));

	const std::vector<Railing> railings = listRailings(maze, plan.materials);
	CHECK(railings.size() == 2 * 4 * (kSide - 2));
	CHECK(std::all_of(railings.begin(), railings.end(), [&](const Railing& railing) { return railing.isBattlement && maze.isInUse(railing.cell); }));
}

TEST_CASE("Desde la galería se ve y se dispara abajo, por encima de la barandilla, y no se cae nadie") {
	const Blueprint plan = createHall();
	Session session(plan);
	const Maze& walls = session.walls();
	const Vec3 eye = {0.7, 1.6, 3.5};
	CHECK(isInSight(walls, true, eye, {4.5, 0.4, 3.5}));
	CHECK_FALSE(isInSight(walls, true, {0.5, 1.6, 3.5}, {1.4, 0.4, 3.5})); // justo debajo lo tapa la galería
	CHECK(isInSight(walls, true, {4.5, 0.5, 3.5}, {0.5, 2.6, 3.5}));
	const Vec3 way = Vec3{4.5, 0.5, 3.5} - eye;
	CHECK(traceShot(walls, true, eye, way * (1 / length(way)), {{{4.5, 0.5, 3.5}, 0.3}}).target == 0);
	CHECK(traceShot(walls, true, {0.5, 1.2, 3.5}, {1, 0, 0}, {}).position[0] < 1); // más bajo, da en la barandilla
	CHECK(traceShot(walls, true, {0.5, 1.6, 3.5}, {1, 0, 0}, {}).position[0] > 6); // y más alto, cruza

	// Una explosión en el aire llega a la galería de al lado, y en la galería, a lo que haya en el aire.
	const std::vector<int> blast = listBlastCells(walls, cellAt(plan, 1, 1, 3));
	CHECK(blast.size() == 7);
	CHECK(std::find(blast.begin(), blast.end(), cellAt(plan, 0, 1, 3)) != blast.end());
	CHECK(listBlastCells(walls, cellAt(plan, 0, 1, 3)).size() == 4); // la de al lado, dos de la galería y ella: ni la de arriba ni la de abajo

	Blueprint high = plan;
	high.layout.start = cellAt(plan, 0, 1, 3);
	Session above(high);
	walk(above, std::numbers::pi / 2, 0.5);
	CHECK(above.discovery().knows(cellAt(plan, 1, 1, 3))); // el hueco también sale en el mapa
	CHECK(above.discovery().knows(cellAt(plan, 6, 1, 3)));
	walk(above, std::numbers::pi / 2, 2, true);
	CHECK(above.currentCell() == high.layout.start);
	CHECK(above.position()[1] > 1);
}

TEST_CASE("Los vigilantes ven de una planta a otra de la sala, y un tirador dispara desde la galería") {
	Blueprint plan = createHall();
	const int post = cellAt(plan, 0, 1, 3);
	plan.guards = {{post, Patrol::Still, {}, GuardKind::Shooter}};
	Session session(plan);
	const Maze& walls = session.walls();
	CHECK(canSee(walls, true, post, cellAt(plan, 4, 0, 4)));
	CHECK(canSee(walls, true, cellAt(plan, 4, 0, 4), post)); // y al revés
	CHECK_FALSE(canSee(walls, true, post, cellAt(plan, 1, 0, 3))); // debajo de la barandilla no llega la vista
	CHECK_FALSE(canSee(walls, true, post, cellAt(plan, 4, 0, 4), 3)); // ni tan lejos, con poca luz
	CHECK_FALSE(canSee(walls, true, cellAt(plan, 0, 0, 3), post));

	walk(session, -std::numbers::pi / 2, 1.2); // sale del inicio, que es un refugio
	CHECK(session.currentCell() != plan.layout.start);
	CHECK(canSee(walls, true, post, session.currentCell()));
	bool hasThrown = false;
	for (int frame = 0; frame < 4 * 120; ++frame) {
		session.step(kStay, kFrame);
		hasThrown = hasThrown || !session.missiles().empty();
	}
	CHECK(session.guards()[0].isChasing());
	CHECK(hasThrown);
	CHECK(session.hearts() < session.fullHearts()); // y le da
}

TEST_CASE("Un volador cruza la sala por el aire, y al caer llega abajo") {
	Blueprint plan = createHall();
	const int home = cellAt(plan, 0, 2, 3);
	plan.guards = {{home, Patrol::Route, {cellAt(plan, 3, 0, 3), cellAt(plan, 6, 1, 3)}, GuardKind::Flyer}};
	CHECK(checkBlueprint(plan).empty());
	Session session(plan);
	bool hasBeenInAir = false;
	bool hasCrossed = false;
	for (int frame = 0; frame < 30 * 120; ++frame) {
		session.step(kStay, kFrame);
		const int cell = plan.layout.indexAt(session.guards()[0].position());
		hasBeenInAir = hasBeenInAir || plan.layout.isHollow(cell);
		hasCrossed = hasCrossed || cell == cellAt(plan, 6, 1, 3);
	}
	CHECK(hasBeenInAir);
	CHECK(hasCrossed);

	Maze skies = plan.layout;
	openHalls(skies, plan);
	Guard flyer(skies, cellAt(plan, 3, 2, 3), {cellAt(plan, 3, 2, 3)}, "volador", true, GuardKind::Flyer);
	while (flyer.isAlive()) {
		flyer.hurt(1);
	}
	for (int frame = 0; frame < 4 * 120; ++frame) {
		flyer.step(skies, session.walls(), true, {6.5, 0.5, 6.5}, kFrame, -1);
	}
	CHECK(flyer.position()[1] == doctest::Approx(0.5));

	// Los que andan van por las galerías, como siempre: al aire de en medio no llegan.
	plan.guards[0].kind = GuardKind::Plain;
	CHECK(checkBlueprint(plan).empty());
	CHECK_FALSE(patrolZone(plan, plan.guards[0])[cellAt(plan, 1, 2, 3)]);
	plan.guards[0].route = {cellAt(plan, 3, 1, 3)};
	CHECK_FALSE(checkBlueprint(plan).empty());
	plan.guards[0].kind = GuardKind::Flyer;
	CHECK(checkBlueprint(plan).empty());
	CHECK(patrolZone(plan, plan.guards[0])[cellAt(plan, 1, 2, 3)]);
}

TEST_CASE("Una sala alta va en el fichero y se pinta con el editor") {
	const Blueprint plan = createHall();
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("ceiling 2") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->layout == plan.layout);
	CHECK(writeBlueprint(*read) == text);
	std::string flat = text;
	flat.replace(flat.find("gravity: yes"), 12, "gravity: no");
	CHECK_FALSE(readBlueprint(flat, error));

	Blueprint start = plan;
	start.layout.halls.clear();
	Editor editor(start);
	editor.tool = Tool::Hatch;
	editor.way = kHallWay;
	const int air = cellAt(plan, 3, 1, 3);
	editor.press({air}, false);
	editor.drag({cellAt(plan, 4, 1, 3)});
	editor.release();
	CHECK(editor.blueprint().layout.isHollow(air));
	CHECK(editor.blueprint().layout.isHall(cellAt(plan, 4, 1, 3)));
	editor.press({air}, true);
	editor.release();
	CHECK_FALSE(editor.blueprint().layout.isHall(air));
	CHECK(editor.undo() == air);
	CHECK(editor.blueprint().layout.isHall(air));

	// Lo que cuelga del techo que ya no hay se va; y debajo no se puede poner nada que lo necesite.
	editor.tool = Tool::Crystal;
	editor.item = ItemKind::Cable;
	editor.press({cellAt(plan, 2, 0, 3)}, false);
	editor.release();
	CHECK(editor.blueprint().hasItem(ItemKind::Cable));
	editor.tool = Tool::Hatch;
	editor.press({cellAt(plan, 2, 1, 3)}, false);
	editor.release();
	CHECK_FALSE(editor.blueprint().hasItem(ItemKind::Cable));
	for (const int way : {kLowWay, kCrusherWay, kWaterWay}) {
		editor.way = way;
		editor.press({cellAt(plan, 3, 0, 3)}, false);
		editor.release();
	}
	CHECK_FALSE(editor.blueprint().hasLows());
	CHECK_FALSE(editor.blueprint().hasCrushers());
	CHECK_FALSE(editor.blueprint().hasWater());

	editor.resize({kSide - 1, 3, kSide});
	CHECK(editor.blueprint().layout.isHall(cellAt(editor.blueprint(), 3, 1, 3)));
	CHECK_FALSE(editor.blueprint().layout.isHall(cellAt(editor.blueprint(), 5, 1, 3)));
	editor.setGravity(false);
	CHECK(editor.blueprint().layout.halls.empty());
}

TEST_CASE("No puede haber una sala alta al aire libre, y la luz sube por ella") {
	Blueprint plan = createHall();
	const int air = cellAt(plan, 3, 1, 3);
	CHECK(fitsHall(plan, air));
	plan.materials[air] = Material::OpenAir;
	CHECK_FALSE(fitsHall(plan, air));
	plan.materials[air] = Material::Stone;
	plan.waters[cellAt(plan, 3, 0, 3)] = Water::Pond; // un estanque, sí
	CHECK(fitsHall(plan, air));
	plan.waters[cellAt(plan, 3, 0, 3)] = Water::Deep;
	CHECK_FALSE(fitsHall(plan, air));

	Blueprint dark = createHall();
	std::fill(dark.lights.begin(), dark.lights.end(), Light::Dark);
	dark.props = std::vector<Prop>{{PropKind::Sconce, cellAt(dark, 0, 1, 3), West, 0}};
	const std::vector<Light> lights = lightsOf(dark);
	CHECK(lights[cellAt(dark, 0, 1, 3)] == Light::Lit);
	CHECK(lights[cellAt(dark, 1, 1, 3)] == Light::Dim); // al hueco le llega algo
	CHECK(lights[cellAt(dark, 0, 0, 3)] == Light::Dark); // y por el suelo no pasa
}
