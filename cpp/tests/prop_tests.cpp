#include "core/blueprint.h"
#include "core/outdoors.h"
#include "core/prop.h"
#include "core/session.h"
#include "render/prop_maker.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <array>
#include <map>
#include <set>

using namespace meshmaze;

namespace {

// Los niveles del juego y unos cuantos al azar, volando y andando.
std::vector<Blueprint> samplePlans() {
	std::vector<Blueprint> plans;
	for (const Level& level : campaignLevels()) {
		plans.push_back(createBlueprint(level));
	}
	for (int seed = 0; seed < 10; ++seed) {
		plans.push_back(createBlueprint({"x", "", "", 7, "objetos" + std::to_string(seed), seed % 2 == 0, false, Material::Mixed, 3, 3}));
	}
	return plans;
}

} // namespace

TEST_CASE("Cada objeto está pegado a una pared de verdad, y no estorba") {
	for (const Blueprint& plan : samplePlans()) {
		CAPTURE(plan.name);
		const Maze& maze = plan.layout;
		std::set<int> cells;
		for (const Prop& prop : placeProps(maze, plan.materials, plan.seed)) {
			CHECK(cells.insert(prop.cell).second); // uno por celda
			CHECK(prop.cell != maze.start);
			CHECK(prop.cell != maze.exit);
			CHECK(maze.linkCount(prop.cell) > 0);
			CHECK(axisOf(prop.wall) != 1);
			CHECK_FALSE(maze.hasLink(prop.cell, prop.wall)); // tampoco delante de una puerta
			CHECK(fitsProp(maze, prop));
			CHECK(prop.variant < countVariants(prop.kind));
			if (prop.kind == PropKind::Vine) {
				CHECK_FALSE(maze.hasLink(prop.cell, Up));
			} else if (prop.kind != PropKind::Picture && prop.kind != PropKind::Banner) {
				CHECK_FALSE(maze.hasLink(prop.cell, Down)); // que no flote sobre una trampilla
			}
			if (maze.hasLink(prop.cell, Up)) {
				CHECK(prop.wall != East); // es donde va la escalera
				CHECK((prop.wall != South || placeAlong(maze, prop) <= 0)); // ni tampoco en su esquina
			}
		}
	}
}

TEST_CASE("Hay de todo, los mismos con la misma semilla, y los cuadros tardan en repetirse") {
	const Blueprint plan = createBlueprint({"x", "", "", 10, "museo", false, false, Material::Mixed, 3});
	const std::vector<Prop> props = placeProps(plan.layout, plan.materials, plan.seed);
	std::map<PropKind, int> counts;
	std::set<int> pictures;
	for (const Prop& prop : props) {
		++counts[prop.kind];
		if (prop.kind == PropKind::Picture && static_cast<int>(pictures.size()) < kPictureCount * kFrameCount) {
			CHECK(pictures.insert(prop.variant).second);
		}
	}
	CHECK(static_cast<int>(counts.size()) == kPropKindCount - 29); // lámparas, alcantarillas y reflejos van aparte, y los del castillo, el campo, cada paisaje y las habitaciones no salen en estas zonas
	CHECK(static_cast<int>(pictures.size()) > kPictureCount);
	CHECK(props.size() * 2 < plan.layout.links.size()); // sin llenarlo todo: dejarían de servir de referencia

	CHECK(placeProps(plan.layout, plan.materials, plan.seed) == props);
	const std::vector<Prop> all = propsOf(plan);
	REQUIRE(all.size() > props.size());
	// La instalación y los charcos se añaden detrás, sin mover nada; solo algunos cuadros pasan a ser espejos.
	CHECK(std::equal(props.begin(), props.end(), all.begin(), [](const Prop& before, const Prop& after) {
		return before == after || (before.kind == PropKind::Picture && after == Prop{PropKind::Mirror, before.cell, before.wall, after.variant});
	}));
	CHECK(placeProps(plan.layout, std::vector<Material>(plan.materials.size(), Material::Plain), plan.seed).empty());
}

TEST_CASE("Ningún objeto sobresale tanto como para que el jugador se meta dentro") {
	Blueprint plan = createEmptyBlueprint({3, 1, 3});
	const int cell = plan.layout.indexOf({1, 0, 1});
	for (int kind = 0; kind < kPropKindCount; ++kind) {
		for (const int wall : {East, West, South, North}) {
			const auto mine = static_cast<PropKind>(kind);
			if (fixedWallOf(mine) >= 0 || isOutward(mine) || fillsCell(mine) || mine == PropKind::Barrier) {
				continue; // los del techo, los del suelo y los grandes, en las pruebas siguientes; y los de fuera no estorban a nadie
			}
			for (int variant = 0; variant < countVariants(static_cast<PropKind>(kind)); ++variant) {
				CAPTURE(kind);
				CAPTURE(wall);
				CAPTURE(variant);
				plan.props = {{static_cast<PropKind>(kind), cell, wall, variant}};
				plan.materials[cell] = variant % 2 == 0 ? Material::Metal : Material::Wood;
				const std::vector<float> values = buildProps(plan);
				REQUIRE(!values.empty());
				REQUIRE(values.size() % (3 * kPropVertexSize) == 0); // triángulos enteros
				const int axis = axisOf(wall);
				const double face = 1.0 + (signOf(wall) > 0 ? 1 : 0);
				bool isInside = true;
				bool isOut = true;
				for (std::size_t i = 0; i < values.size(); i += kPropVertexSize) {
					const double depth = (face - values[i + axis]) * signOf(wall); // lo que se separa de la pared
					isInside = isInside && depth > 0 && depth <= kPropDepth && values[i + 1] > 0 && values[i + 1] < 1; // sin llegar a tocar nada
					const double side = values[i + (axis == 0 ? 2 : 0)];
					isOut = isOut && side >= 1 && side <= 2; // en su celda
				}
				CHECK(isInside);
				CHECK(isOut);
			}
		}
	}
}

TEST_CASE("Los muebles grandes y los de un muro bajo no se salen de su sitio") {
	Blueprint plan = createEmptyBlueprint({3, 1, 3});
	const int cell = plan.layout.indexOf({1, 0, 1});
	for (const PropKind kind : {PropKind::Car, PropKind::Furniture, PropKind::Machine, PropKind::Barrier}) {
		for (const int wall : {East, West, South, North}) {
			for (int variant = 0; variant < countVariants(kind); ++variant) {
				CAPTURE(static_cast<int>(kind));
				CAPTURE(wall);
				CAPTURE(variant);
				plan.props = {{kind, cell, wall, variant}};
				const std::vector<float> values = buildProps(plan);
				REQUIRE(!values.empty());
				const int axis = axisOf(wall);
				const double face = 1.0 + (signOf(wall) > 0 ? 1 : 0);
				constexpr double kNothing = 0.003; // el último hilo de una red va justo en el borde
				double nearest = 9;
				double farthest = -9;
				double top = 0;
				bool isOut = true;
				for (std::size_t i = 0; i < values.size(); i += kPropVertexSize) {
					const double depth = (face - values[i + axis]) * signOf(wall);
					nearest = std::min(nearest, depth);
					farthest = std::max(farthest, depth);
					top = std::max<double>(top, values[i + 1]);
					const double side = values[i + (axis == 0 ? 2 : 0)];
					isOut = isOut && side >= 1 - kNothing && side <= 2 + kNothing && values[i + 1] >= 0;
				}
				CHECK(isOut);
				CHECK(top < 1);
				if (kind == PropKind::Barrier) { // a los dos lados de su muro, sin que nadie meta en él los ojos
					CHECK(nearest >= -kPropDepth);
					CHECK(farthest <= kPropDepth);
				} else {
					CHECK(nearest >= 0);
					CHECK(farthest <= 1);
				}
			}
		}
	}
}

TEST_CASE("Un mueble grande va en una celda cerrada, y se ve en lugar de sus muros bajos") {
	Blueprint plan = createEmptyBlueprint({3, 1, 1});
	const int cell = 1;
	const std::vector<Prop> props = {{PropKind::Car, cell, East, 0}};
	setLink(plan.layout, 0, East, true);
	CHECK_FALSE(fitsProp(plan.layout, props[0])); // se puede entrar
	setLink(plan.layout, 0, East, false);
	CHECK_FALSE(fitsProp(plan.layout, props[0])); // es piedra: no se vería
	setLowWall(plan.layout, 0, East, true);
	setLowWall(plan.layout, cell, East, true);
	CHECK(fitsProp(plan.layout, props[0]));
	CHECK(replacesLowWall(props, plan.layout, 0, East));
	CHECK(replacesLowWall(props, plan.layout, cell, East));
	CHECK_FALSE(replacesLowWall({}, plan.layout, 0, East));
	// Una red, solo el suyo.
	const std::vector<Prop> net = {{PropKind::Barrier, 0, East, 0}};
	CHECK(fitsProp(plan.layout, net[0]));
	CHECK(replacesLowWall(net, plan.layout, cell, West));
	CHECK_FALSE(replacesLowWall(net, plan.layout, cell, East));
	CHECK_FALSE(fitsProp(plan.layout, {PropKind::Barrier, 0, North, 0})); // hace falta el muro
}

TEST_CASE("Las rayas del suelo giran con su trozo de plano") {
	std::array<int, kDirectionCount> quarter = {}; // un cuarto de vuelta
	quarter[East] = South;
	quarter[South] = West;
	quarter[West] = North;
	quarter[North] = East;
	quarter[Up] = Up;
	quarter[Down] = Down;
	std::set<int> turned;
	for (int variant = 0; variant < countVariants(PropKind::Marking); ++variant) {
		CAPTURE(variant);
		int now = variant;
		for (int i = 0; i < 4; ++i) {
			now = turnMarking(now, quarter);
			CHECK(now >= 0);
			CHECK(now < countVariants(PropKind::Marking));
		}
		CHECK(now == variant); // cuatro veces, y como estaba
		turned.insert(turnMarking(variant, quarter));
	}
	CHECK(static_cast<int>(turned.size()) == countVariants(PropKind::Marking));
	CHECK(turnMarking(0, quarter) != 0);
}

TEST_CASE("Las lámparas del techo y las alcantarillas no llegan a donde llegan los ojos") {
	Blueprint plan = createEmptyBlueprint({3, 1, 3});
	const int cell = plan.layout.indexOf({1, 0, 1});
	for (const PropKind kind : {PropKind::Lamp, PropKind::Drain}) {
		for (int variant = 0; variant < countVariants(kind); ++variant) {
			CAPTURE(variant);
			plan.props = {{kind, cell, fixedWallOf(kind), variant}};
			const std::vector<float> values = buildProps(plan);
			REQUIRE(!values.empty());
			bool isRight = true;
			for (std::size_t i = 0; i < values.size(); i += kPropVertexSize) {
				const double depth = kind == PropKind::Lamp ? 1 - values[i + 1] : values[i + 1];
				isRight = isRight && depth > 0 && depth <= (kind == PropKind::Lamp ? kLampDrop : 0.02);
				isRight = isRight && std::abs(values[i] - 1.5) < 0.3 && std::abs(values[i + 2] - 1.5) < 0.3;
			}
			CHECK(isRight);
		}
	}
}

TEST_CASE("Las lápidas dejan libre el medio de la celda, y se ve por encima de ellas") {
	Blueprint plan = createEmptyBlueprint({3, 1, 3});
	const int cell = plan.layout.indexOf({1, 0, 1});
	for (int variant = 0; variant < countVariants(PropKind::Tombstone); ++variant) {
		CAPTURE(variant);
		plan.props = {{PropKind::Tombstone, cell, Down, variant}};
		const std::vector<float> values = buildProps(plan);
		REQUIRE(!values.empty());
		bool isRight = true;
		for (std::size_t i = 0; i < values.size(); i += kPropVertexSize) {
			const double x = std::abs(values[i] - 1.5);
			const double z = std::abs(values[i + 2] - 1.5);
			isRight = isRight && values[i + 1] < 0.38 && x < 0.5 && z < 0.5 && std::max(x, z) > 0.14;
		}
		CHECK(isRight);
	}
}

TEST_CASE("Lámparas, apliques, alcantarillas y desagües salen solos, cada uno en su sitio") {
	std::map<PropKind, int> counts;
	int lit = 0;
	int off = 0;
	std::vector<Blueprint> plans = samplePlans();
	plans.push_back(createBlueprint({"x", "", "", 8, "apagon", true, false, Material::Mixed, 3, 0, 0, Lighting::Zones}));
	for (Blueprint& plan : plans) {
		CAPTURE(plan.name);
		std::set<std::pair<int, int>> walls;
		const std::vector<std::uint8_t> airs = listAirs(plan.layout, plan.materials);
		for (const Prop& prop : propsOf(plan)) {
			CHECK(walls.insert({prop.cell, prop.wall}).second); // uno por pared
			CHECK(fitsProp(plan.layout, prop, airs));
			CHECK(prop.variant < countVariants(prop.kind));
			CHECK((axisOf(prop.wall) == 1) == (fixedWallOf(prop.kind) >= 0));
			++counts[prop.kind];
			if (isLamp(prop.kind) && !plan.props) {
				(isLit(prop) ? lit : off) += 1;
				CHECK((!isLit(prop) || plan.lights[prop.cell] == Light::Lit)); // a oscuras, todas apagadas
			}
		}
		if (!plan.props) {
			plan.windows.clear(); // por ellas entra la luz de fuera
			std::replace_if(plan.waters.begin(), plan.waters.end(), isToxic, Water::None); // y esta brilla
			CHECK(lightsOf(plan) == plan.lights); // las que salen solas no cambian el nivel
		}
	}
	for (const PropKind kind : {PropKind::Lamp, PropKind::Sconce, PropKind::Drain, PropKind::Outlet, PropKind::Mirror, PropKind::Puddle}) {
		CHECK(counts[kind] > 20);
	}
	CHECK(lit > 3 * off / 2);
	CHECK(off > 20);
}

TEST_CASE("Los charcos, solo con gravedad, y nunca donde quema, sube un ascensor o hay un teletransporte") {
	Blueprint plan = createBlueprint({"x", "", "", 8, "charcos", true, false, Material::Stone, 3});
	const auto listPuddles = [&] {
		std::vector<int> cells;
		for (const Prop& prop : propsOf(plan)) {
			if (prop.kind == PropKind::Puddle) {
				cells.push_back(prop.cell);
			}
		}
		return cells;
	};
	const std::vector<int> cells = listPuddles();
	REQUIRE(cells.size() > 5);
	for (const int cell : cells) {
		CHECK_FALSE(plan.layout.hasLink(cell, Down));
		CHECK(cell != plan.layout.start);
		CHECK(cell != plan.layout.exit);
	}
	plan.burning[cells[0]] = true;
	plan.lifts = {cells[1]};
	plan.teleports[0] = {cells[2], cells[3]};
	CHECK(listPuddles() == std::vector<int>(cells.begin() + 4, cells.end())); // los demás no cambian
	plan.gravity = false;
	CHECK(listPuddles().empty());
}

TEST_CASE("Una lámpara encendida alumbra su celda y un poco las de al lado; apagada, nada") {
	Blueprint plan = createEmptyBlueprint({5, 2, 1 + 1});
	for (int x = 0; x < 4; ++x) {
		setLink(plan.layout, plan.layout.indexOf({x, 0, 0}), East, true);
	}
	const int cell = plan.layout.indexOf({2, 0, 0});
	setLink(plan.layout, cell, Up, true);
	plan.lights.assign(plan.lights.size(), Light::Dark);
	const auto lightAt = [&](int x, int y = 0) { return lightsOf(plan)[plan.layout.indexOf({x, y, 0})]; };
	plan.props = {{PropKind::Sconce, cell, North, kLampModels}};
	CHECK(lightAt(2) == Light::Dark);
	plan.props = {{PropKind::Sconce, cell, North, 0}};
	CHECK(lightAt(2) == Light::Lit);
	CHECK(lightAt(1) == Light::Dim);
	CHECK(lightAt(3) == Light::Dim);
	CHECK(lightAt(0) == Light::Dark);
	CHECK(lightAt(2, 1) == Light::Dim); // volando, sube por el hueco
	plan.gravity = true;
	CHECK(lightAt(2, 1) == Light::Dark); // con una trampilla, no
	plan.doors = {{cell, East}};
	CHECK(lightAt(3) == Light::Dark); // ni por una puerta
	// Lo mismo, durante la partida: debajo de la lámpara se le ve de lejos.
	const Session session(plan);
	CHECK(session.lights()[cell] == Light::Lit);
	// Su resplandor va en la cara de su pared, y en ninguna otra.
	const std::vector<Panel> panels = listWalls(plan.layout);
	const std::vector<PanelGlow> glows = findGlows(plan.layout, panels, *plan.props, plan.burning, std::vector<bool>(plan.burning.size()), plan.lights);
	int count = 0;
	for (std::size_t i = 0; i < panels.size(); ++i) {
		if (glows[i].low != Glow::None || glows[i].high != Glow::None) {
			++count;
			CHECK((panels[i].axis == 2 && panels[i].corner == Cell{2, 0, 0} && glows[i].high == Glow::Lamp));
		}
	}
	CHECK(count == 1);
}

TEST_CASE("En una celda cabe un objeto por pared, y no se pisan") {
	// Lo que ocupa cada uno, visto desde arriba. Los de las esquinas son los que pueden coincidir.
	for (const bool hasLadder : {false, true}) {
		Blueprint plan = createEmptyBlueprint({3, 2, 3});
		const int cell = plan.layout.indexOf({1, 0, 1});
		if (hasLadder) {
			setLink(plan.layout, cell, Up, true);
		}
		std::vector<std::array<double, 4>> boxes;
		for (const int wall : {East, West, South, North}) {
			plan.props = {{PropKind::Barrel, cell, wall, 2}};
			if (!fitsProp(plan.layout, plan.props->front())) {
				CHECK((hasLadder && wall == East));
				continue;
			}
			const std::vector<float> values = buildProps(plan);
			std::array<double, 4> box = {9, 9, -9, -9};
			for (std::size_t i = 0; i < values.size(); i += kPropVertexSize) {
				box = {std::min<double>(box[0], values[i]), std::min<double>(box[1], values[i + 2]), std::max<double>(box[2], values[i]), std::max<double>(box[3], values[i + 2])};
			}
			for (const auto& other : boxes) {
				CHECK((box[2] <= other[0] || other[2] <= box[0] || box[3] <= other[1] || other[3] <= box[1]));
			}
			boxes.push_back(box);
		}
	}
}
