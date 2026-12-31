#include "core/blueprint_text.h"
#include "core/decor.h"
#include "core/guard.h"
#include "core/outdoors.h"
#include "core/session.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

using namespace meshmaze;

namespace {

// Una casa de piedra de una celda con su azotea, un campo de tres celdas al sur y una arboleda al norte. Al este, un hueco sin nada.
//
//     planta 1      planta 2
//     árboles .     aire    .
//     casa    .     azotea  .
//     campo campo   aire  aire
Blueprint createHouse() {
	Blueprint plan = createEmptyBlueprint({2, 2, 3});
	Maze& maze = plan.layout;
	plan.gravity = true;
	const int house = maze.indexOf({0, 0, 1});
	const int near = maze.indexOf({0, 0, 2});
	setLink(maze, near, East, true);
	setLink(maze, near, North, true);
	setLink(maze, house, Up, true);
	maze.start = maze.indexOf({1, 0, 2});
	maze.exit = maze.indexOf({0, 1, 1});
	std::fill(plan.materials.begin(), plan.materials.end(), Material::Stone);
	for (const Cell& cell : {Cell{0, 0, 0}, {0, 0, 2}, {1, 0, 2}}) {
		plan.materials[maze.indexOf(cell)] = Material::Field;
	}
	plan.materials[maze.exit] = Material::OpenAir;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

Maze withAirs(const Blueprint& plan) {
	Maze maze = plan.layout;
	openWindows(maze, plan);
	maze.airs = listAirs(maze, plan.materials);
	return maze;
}

} // namespace

TEST_CASE("Una celda de campo sin pasos es una arboleda, y encima de lo que está al aire libre hay aire") {
	const Blueprint plan = createHouse();
	const Maze& maze = plan.layout;
	const std::vector<Space> spaces = spacesOf(maze, plan.materials);
	const auto at = [&](const Cell& cell) { return spaces[maze.indexOf(cell)]; };
	CHECK(at({0, 0, 0}) == Space::Grove);
	CHECK(at({0, 0, 1}) == Space::Inside);
	CHECK(at({1, 0, 1}) == Space::Inside);
	CHECK(at({1, 0, 2}) == Space::Open);
	CHECK(at({0, 1, 0}) == Space::Open); // aunque en el editor no se haya pintado
	CHECK(at({0, 1, 1}) == Space::Open);
	CHECK(at({1, 1, 1}) == Space::Inside);
	CHECK(at({1, 1, 2}) == Space::Open);

	// Pintar de campo las plantas de arriba no pone árboles en el aire.
	std::vector<Material> all(maze.links.size(), Material::Field);
	CHECK(spacesOf(maze, all)[maze.indexOf({1, 1, 2})] == Space::Open);
	CHECK_FALSE(hasOutdoors(std::vector<Material>(4, Material::Castle)));
	CHECK(listAirs(maze, std::vector<Material>(maze.links.size(), Material::Stone)).empty());
}

TEST_CASE("Por el aire se ve y se dispara, por encima del murete, pero no se pasa") {
	const Blueprint plan = createHouse();
	const Maze maze = withAirs(plan);
	const int roof = maze.indexOf({0, 1, 1});
	CHECK(maze.hasAir(roof, South));
	CHECK(maze.hasAir(roof, North));
	CHECK(maze.hasAir(roof, Up));
	CHECK(maze.hasAir(roof, West)); // el borde del laberinto
	CHECK_FALSE(maze.hasAir(roof, East)); // ahí hay piedra
	CHECK_FALSE(maze.hasAir(roof, Down)); // y ahí, el suelo
	CHECK_FALSE(maze.hasAir(maze.indexOf({0, 0, 2}), North)); // un paso no es aire

	// Desde la azotea se le da a lo que hay en el campo, dos celdas más allá.
	const Vec3 eye = {0.5, 1.6, 1.5};
	const Vec3 foe = {1.5, 0.5, 2.6};
	const auto shoot = [&](const Vec3& from, const Vec3& to, const std::vector<Target>& targets) {
		const Vec3 way = to - from;
		return traceShot(maze, true, from, way * (1 / length(way)), targets);
	};
	Target target;
	target.position = foe;
	target.radius = 0.3;
	CHECK(shoot({0.5, 1.6, 1.9}, foe, {target}).target == 0);
	CHECK(shoot(eye, {0.5, 1.1, 2.0}, {target}).target == -1);
	CHECK_FALSE(shoot(eye, {0.5, 1.1, 2.0}, {}).isOutside); // al murete
	CHECK(shoot(eye, {0.5, 3, 1.4}, {}).isOutside);			// al cielo

	// Y no se pasa: el jugador se queda en la azotea.
	const Body body = {0.2, 0.3, 0.2, true};
	CHECK(hitsWall(maze, {0.5, 1.4, 1.95}, body));
}

TEST_CASE("Los vigilantes se ven de una azotea a otra, por encima de un patio") {
	Blueprint plan = createEmptyBlueprint({3, 1, 2});
	for (const int x : {0, 2}) {
		setLink(plan.layout, plan.layout.indexOf({x, 0, 0}), South, true);
	}
	std::fill(plan.materials.begin(), plan.materials.end(), Material::OpenAir);
	CHECK(canSee(withAirs(plan), true, 0, 2));
	std::fill(plan.materials.begin(), plan.materials.end(), Material::Castle);
	CHECK_FALSE(canSee(withAirs(plan), true, 0, 2));
}

TEST_CASE("Entre dos celdas de campo hay un seto; entre el campo y una terraza, un murete") {
	Blueprint plan = createEmptyBlueprint({2, 1, 2});
	setLink(plan.layout, 0, South, true);
	setLink(plan.layout, 1, South, true);
	std::fill(plan.materials.begin(), plan.materials.end(), Material::Field);
	CHECK_FALSE(withAirs(plan).hasAir(0, East));
	plan.materials[1] = plan.materials[3] = Material::OpenAir;
	CHECK(withAirs(plan).hasAir(0, East));
	const std::vector<Railing> railings = listRailings(plan.layout, plan.materials);
	const auto between = [&](int cell, int direction) {
		return std::count_if(railings.begin(), railings.end(), [&](const Railing& railing) { return railing.cell == cell && railing.direction == direction; });
	};
	CHECK(between(0, East) == 0); // solo uno, y es de la terraza
	CHECK(between(1, West) == 1);
	CHECK(between(0, West) == 1); // la valla del borde
	for (const Railing& railing : railings) {
		CHECK(railing.isBattlement == (plan.materials[railing.cell] == Material::OpenAir));
	}
}

TEST_CASE("Un balcón es de la casa de la que sale; un puente entre dos prados, de madera") {
	Blueprint plan = createEmptyBlueprint({3, 2, 1});
	Maze& maze = plan.layout;
	setLink(maze, maze.indexOf({0, 1, 0}), East, true);
	setLink(maze, maze.indexOf({1, 1, 0}), East, true);
	std::fill(plan.materials.begin(), plan.materials.end(), Material::Field);
	plan.materials[maze.indexOf({0, 1, 0})] = Material::Wood;
	plan.materials[maze.indexOf({1, 1, 0})] = plan.materials[maze.indexOf({2, 1, 0})] = Material::OpenAir;
	CHECK(materialUnder(maze, plan.materials, maze.indexOf({2, 1, 0})) == Material::Wood);
	plan.materials[maze.indexOf({0, 1, 0})] = Material::Tile;
	CHECK(materialUnder(maze, plan.materials, maze.indexOf({2, 1, 0})) == Material::Tile);
	plan.materials[maze.indexOf({0, 1, 0})] = Material::Field;
	CHECK(materialUnder(maze, plan.materials, maze.indexOf({2, 1, 0})) == Material::Wood);
	plan.materials[maze.indexOf({2, 0, 0})] = Material::Brick; // y con algo debajo, de lo que haya
	CHECK(materialUnder(maze, plan.materials, maze.indexOf({2, 1, 0})) == Material::Brick);
	CHECK(materialUnder(maze, plan.materials, maze.indexOf({1, 1, 0})) == Material::Brick); // lo que sigue, igual
}

TEST_CASE("Se dibujan las fachadas, ninguna dos veces, y nada donde hay aire") {
	std::vector<Blueprint> plans = {createHouse()};
	for (const Level& level : campaignLevels()) {
		if (const Blueprint plan = createBlueprint(level); hasOutdoors(plan.materials)) {
			plans.push_back(plan);
		}
	}
	for (const Blueprint& plan : plans) {
		CAPTURE(plan.name);
		REQUIRE(hasOutdoors(plan.materials));
		const Maze maze = withAirs(plan);
		std::vector<Panel> panels = listWalls(maze);
		const std::vector<Panel> hatches = listHatchPanels(maze);
		panels.insert(panels.end(), hatches.begin(), hatches.end());
		const std::vector<Panel> walls = listOutdoorWalls(maze, panels, plan.materials);
		const std::vector<Space> spaces = spacesOf(maze, plan.materials);
		std::set<std::tuple<int, Cell, std::array<double, 2>, std::array<double, 2>>> seen;
		std::set<std::pair<int, Cell>> places;
		for (const Panel& wall : walls) {
			CHECK(seen.insert({wall.axis, wall.corner, wall.from, wall.to}).second);
			places.insert({wall.axis, wall.corner});
		}
		for (int cell = 0; cell < maze.cellCount(); ++cell) {
			for (int direction = 0; direction < kDirectionCount; ++direction) {
				const Panel wall = panelAt(maze, cell, direction);
				const int beyond = maze.neighborOf(cell, direction);
				if (maze.hasAir(cell, direction)) {
					CHECK_FALSE(places.contains({wall.axis, wall.corner}));
				} else if (spaces[cell] == Space::Open && beyond >= 0 && spaces[beyond] == Space::Inside && !maze.hasLink(cell, direction)) {
					CHECK(places.contains({wall.axis, wall.corner}));
				}
			}
		}
	}
	const std::vector<Panel> panels = listWalls(createHouse().layout);
	CHECK(listOutdoorWalls(createHouse().layout, panels, std::vector<Material>(12, Material::Stone)).size() == panels.size());
}

TEST_CASE("No cabe una ventana en el aire ni contra piedra maciza, y desde una se ve el campo") {
	Blueprint plan = createHouse();
	Maze& maze = plan.layout;
	const int house = maze.indexOf({0, 0, 1});
	const int roof = maze.indexOf({0, 1, 1});
	CHECK_FALSE(fitsWindow(plan, roof, South));
	CHECK_FALSE(fitsWindow(plan, house, East)); // detrás hay una celda maciza
	CHECK(fitsWindow(plan, house, North));		// a los árboles
	setLink(maze, house, South, false);
	REQUIRE(fitsWindow(plan, house, South));
	plan.windows = {windowAt(maze, house, South, false)};
	CHECK(withAirs(plan).beyondWindow(house, South) == maze.indexOf({0, 0, 2}));

	// De los lados que dan al aire tampoco cuelga nada, pero un barril puede estar al lado.
	const std::vector<std::uint8_t> airs = listAirs(maze, plan.materials);
	CHECK_FALSE(fitsProp(maze, {PropKind::Banner, roof, South}, airs));
	CHECK(fitsProp(maze, {PropKind::Barrel, maze.start, South}, airs));
	CHECK(fitsProp(maze, {PropKind::Banner, roof, East}, airs));
}

TEST_CASE("Fuera es de noche solo si está a oscuras algo de fuera") {
	Blueprint plan = createHouse();
	plan.lights[plan.layout.indexOf({0, 0, 1})] = Light::Dark;
	CHECK(skyOf(plan) != Sky::Night);
	plan.lights[plan.layout.start] = Light::Dark;
	CHECK(skyOf(plan) == Sky::Night);
	CHECK(lightsOf(plan)[plan.layout.start] == Light::Dim); // hay luna
	CHECK(lightsOf(plan)[plan.layout.indexOf({0, 0, 1})] == Light::Dark);
}

TEST_CASE("El fichero guarda las zonas al aire libre y sus objetos") {
	Blueprint plan = createHouse();
	plan.materials[plan.layout.indexOf({0, 0, 1})] = Material::Castle;
	plan.props = std::vector<Prop>{
		{PropKind::Tree, plan.layout.start, East, 5}, {PropKind::Bush, plan.layout.start, South, 1}, {PropKind::Banner, plan.layout.indexOf({0, 0, 1}), West, 2}, {PropKind::SuitOfArmor, plan.layout.indexOf({0, 0, 1}), North, 3},
		{PropKind::Tombstone, plan.layout.indexOf({0, 0, 2}), Down, 2}, {PropKind::Hay, plan.layout.indexOf({0, 0, 2}), South, 4},
	};
	const std::string text = writeBlueprint(plan);
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	REQUIRE_MESSAGE(copy, error);
	CHECK(copy->materials == plan.materials);
	CHECK(copy->props == plan.props);
	CHECK(text.find("C castle") != std::string::npos);
	CHECK(text.find("tree, bush") != std::string::npos);
	// En un nivel sin nada de esto, ni una palabra: así conserva su récord.
	const std::string plain = writeBlueprint(createEmptyBlueprint({3, 1, 3}));
	CHECK(plain.find("castle") == std::string::npos);
	CHECK(plain.find("tree") == std::string::npos);
}

TEST_CASE("En el editor, sacar una habitación al aire libre quita lo que colgaba de sus paredes") {
	Blueprint plan = createEmptyBlueprint({3, 1, 3});
	const int middle = plan.layout.indexOf({1, 0, 1});
	setLink(plan.layout, middle, South, true);
	std::fill(plan.materials.begin(), plan.materials.end(), Material::Field);
	plan.materials[middle] = Material::Stone;
	const int below = plan.layout.indexOf({1, 0, 2});
	plan.materials[below] = Material::Stone;
	plan.props = std::vector<Prop>{{PropKind::Picture, below, South}, {PropKind::Barrel, middle, West}};
	plan.windows = {{below, South}};
	plan.windows.clear();
	Editor editor(plan);
	editor.tool = Tool::Material;
	editor.material = Material::OpenAir;
	editor.press({below, -1}, false);
	editor.release();
	CHECK(editor.blueprint().materials[below] == Material::OpenAir);
	REQUIRE(editor.blueprint().props);
	CHECK(editor.blueprint().props->size() == 1); // el cuadro daba al borde
	CHECK(editor.blueprint().props->front().kind == PropKind::Barrel);
}

TEST_CASE("Desde el nivel 8, todos los laberintos son al aire libre, y ningún otro. En todos se empieza en el campo, menos en el barco y en el espacio") {
	int count = 0;
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.id);
		const Blueprint plan = createBlueprint(level);
		const bool isLast = !level.isHidden() && chapterOf(count++) >= 7;
		CHECK(hasOutdoors(plan.materials) == isLast);
		CHECK((isLast && plan.materials[plan.layout.start] == Material::Field) == (isLast && level.id != "h73" && level.id != "h77"));
		CHECK((skyOf(plan) == Sky::Night) == (isLast ? level.id == "h51" || level.id == "h63" || level.id == "h71" || level.id == "h72" || level.id == "h75" || level.id == "h76" || level.id == "h79" || level.id == "h80" : plan.hasDark()));
	}
}

TEST_CASE("En la campaña, ninguna pared al aire libre se queda sin pintar") {
	for (const Level& level : campaignLevels()) {
		const Blueprint plan = createBlueprint(level);
		if (!hasOutdoors(plan.materials)) {
			continue;
		}
		CAPTURE(level.name);
		const std::vector<Panel> walls = listOutdoorWalls(plan.layout, listWalls(plan.layout), plan.materials);
		const std::vector<PanelLook> looks = dressPanels(plan.layout, walls, plan.materials, plan.seed);
		int plain = 0;
		for (std::size_t i = 0; i < walls.size(); ++i) {
			if (walls[i].axis != 1) {
				plain += (looks[i].isLowOutside && looks[i].low == Material::Plain) + (looks[i].isHighOutside && looks[i].high == Material::Plain);
			}
		}
		CHECK(plain == 0);
	}
}

TEST_CASE("El paisaje se guarda en el fichero, y en un prado no se dice nada") {
	for (int i = 0; i < kLandCount; ++i) {
		Blueprint plan = createHouse();
		plan.land = static_cast<Land>(i);
		CAPTURE(nameLand(plan.land));
		const std::string text = writeBlueprint(plan);
		CHECK((text.find("land") != std::string::npos) == (plan.land != Land::Meadow));
		std::string error;
		const std::optional<Blueprint> copy = readBlueprint(text, error);
		REQUIRE_MESSAGE(copy, error);
		CHECK(copy->land == plan.land);
	}
	std::string text = writeBlueprint(createHouse());
	text.insert(text.find("gravity:"), "land: desert\n");
	std::string error;
	CHECK_FALSE(readBlueprint(text, error));
	CHECK(error.find("'snow'") != std::string::npos);
	CHECK(error.find("'space'") != std::string::npos);

	Editor editor(createHouse());
	editor.setLand(Land::Snow);
	CHECK(editor.blueprint().land == Land::Snow);
	editor.undo();
	CHECK(editor.blueprint().land == Land::Meadow);
}

TEST_CASE("Un mástil necesita el cielo encima, y la proa y las aspas, aire al otro lado de su pared") {
	const Blueprint plan = createHouse();
	const Maze& maze = plan.layout;
	const std::vector<std::uint8_t> airs = listAirs(maze, plan.materials);
	const int start = maze.start; // en el campo
	const int roof = maze.exit;
	const int house = maze.indexOf({0, 0, 1});
	CHECK(fitsProp(maze, {PropKind::Mast, start, Down}, airs));
	CHECK(fitsProp(maze, {PropKind::Mast, roof, Down}, airs) == !maze.hasLink(roof, Down)); // ahí está la trampilla
	CHECK_FALSE(fitsProp(maze, {PropKind::Mast, house, Down}, airs));
	CHECK_FALSE(fitsProp(maze, {PropKind::Mast, start, East}, airs));
	for (const PropKind kind : {PropKind::Prow, PropKind::Sails}) {
		CHECK(isOutward(kind));
		CHECK(fitsProp(maze, {kind, house, West}, airs));		 // al borde
		CHECK_FALSE(fitsProp(maze, {kind, house, South}, airs)); // ahí hay una puerta
		CHECK_FALSE(fitsProp(maze, {kind, start, North}, airs)); // y ahí, piedra maciza
		CHECK_FALSE(fitsProp(maze, {kind, house, Down}, airs));
	}
	CHECK_FALSE(isOutward(PropKind::Statue));
	// Una cama va a lo largo de una pared entera, en el medio.
	CHECK(fitsProp(maze, {PropKind::Bed, start, North}, airs));
	CHECK_FALSE(fitsProp(maze, {PropKind::Bed, start, East}, airs)); // al aire no hay pared
	CHECK_FALSE(fitsProp(maze, {PropKind::Bed, start, West}, airs)); // por ahí se pasa
	CHECK_FALSE(fitsProp(maze, {PropKind::Bed, house, West}, airs)); // junto a una escalera no hay sitio
	CHECK(placeAlong(maze, {PropKind::Bed, start, North}) == 0);
	// Y se guardan.
	Blueprint full = plan;
	full.props = std::vector<Prop>{{PropKind::Statue, start, South, 2}, {PropKind::Snowman, start, East, 1}, {PropKind::Mast, start, Down, 5}, {PropKind::Prow, house, West, 3}, {PropKind::Bed, start, North, 5}};
	const std::string text = writeBlueprint(full);
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	REQUIRE_MESSAGE(copy, error);
	CHECK(copy->props == full.props);
}

TEST_CASE("En la costa, el mar llega a donde el agua que se ve; sin agua, un poco por debajo de la playa") {
	Blueprint plan = createHouse();
	CHECK(groundOutside(plan) == 0);
	plan.land = Land::Coast;
	CHECK(groundOutside(plan) < 0);
	CHECK(groundOutside(plan) > -0.5);
	plan.waters[plan.layout.start] = Water::Deep;
	CHECK(groundOutside(plan) == 1); // llena hasta el techo
	plan.land = Land::Meadow;
	CHECK(groundOutside(plan) == 0);
}

TEST_CASE("En el espacio, con campo se está en la Luna, y sin él, en órbita, sin nada debajo") {
	Blueprint plan = createHouse();
	plan.land = Land::Space;
	CHECK(groundOutside(plan) == 0);
	std::replace(plan.materials.begin(), plan.materials.end(), Material::Field, Material::OpenAir);
	CHECK(groundOutside(plan) == kNoGround);
	plan.land = Land::Meadow;
	CHECK(groundOutside(plan) > -10);
}

TEST_CASE("En el espacio no crece nada: donde iría un árbol o un arbusto hay una peña") {
	Blueprint plan = createHouse();
	plan.props.reset(); // los que salen solos
	const auto count = [&](auto isWanted) {
		const std::vector<Prop> props = propsOf(plan);
		return std::count_if(props.begin(), props.end(), isWanted);
	};
	const auto isTree = [](const Prop& prop) { return prop.kind == PropKind::Tree && prop.variant != kBoulder; };
	int trees = 0;
	int boulders = 0;
	for (int i = 0; i < 20; ++i) {
		plan.seed = "luna " + std::to_string(i);
		plan.land = Land::Meadow;
		trees += static_cast<int>(count(isTree));
		plan.land = Land::Space;
		CHECK(count(isTree) == 0);
		CHECK(count([](const Prop& prop) { return prop.kind == PropKind::Bush || prop.kind == PropKind::Vase; }) == 0);
		boulders += static_cast<int>(count([](const Prop& prop) { return prop.kind == PropKind::Tree; }));
	}
	CHECK(trees > 0);
	CHECK(boulders >= trees);
}

TEST_CASE("Cada paisaje tiene sus árboles, y en un prado salen los de siempre") {
	for (int variant = 0; variant < kTreeCount; ++variant) {
		CHECK(treeFor(Land::Meadow, variant) == variant);
		for (int i = 0; i < kLandCount; ++i) {
			const int tree = treeFor(static_cast<Land>(i), variant);
			CHECK(tree >= 0);
			CHECK(tree < kTreeCount);
		}
		CHECK(treeFor(Land::Snow, variant) != kPalm);
	}
	CHECK(treeFor(Land::Jungle, 1) == kPalm);
	CHECK(treeFor(Land::Space, 1) == kBoulder);
}

TEST_CASE("Cada laberinto del nivel 8 tiene su paisaje") {
	const std::map<std::string, Land> lands = {{"h55", Land::Coast}, {"h56", Land::Farm}, {"h57", Land::Snow}, {"h58", Land::Jungle}, {"h61", Land::Coast}, {"h73", Land::Coast}, {"h67", Land::Snow}, {"h68", Land::Jungle}, {"h77", Land::Space}, {"h78", Land::Snow}};
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.id);
		const auto found = lands.find(level.id);
		CHECK(createBlueprint(level).land == (found == lands.end() ? Land::Meadow : found->second));
	}
}

TEST_CASE("Del castillo se sale por lo más alto") {
	const auto castle = std::find_if(campaignLevels().begin(), campaignLevels().end(), [](const Level& level) { return level.id == "h49"; });
	const Blueprint plan = createBlueprint(*castle);
	Session session(plan);
	CHECK(session.isOutdoors(plan.layout.start));
	CHECK(session.isOutdoors(plan.layout.exit));
	CHECK(plan.layout.cellOf(plan.layout.exit)[1] == plan.layout.size[1] - 1);
	CHECK(plan.materials[plan.layout.start] == Material::Field);
	CHECK_FALSE(session.torches().empty());
	CHECK(skyOf(plan) == Sky::Sunset);
}
