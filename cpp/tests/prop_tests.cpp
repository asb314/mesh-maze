#include "core/blueprint.h"
#include "core/prop.h"
#include "render/prop_maker.h"

#include "doctest/doctest.h"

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
			if (prop.kind == PropKind::Vine) {
				CHECK_FALSE(maze.hasLink(prop.cell, Up));
			} else if (prop.kind != PropKind::Picture) {
				CHECK_FALSE(maze.hasLink(prop.cell, Down)); // que no flote sobre una trampilla
			}
			if (maze.hasLink(prop.cell, Up)) {
				CHECK(prop.wall != East); // es donde va la escalera
				CHECK((axisOf(prop.wall) == 0 || prop.along <= 0));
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
	CHECK(static_cast<int>(counts.size()) == kPropKindCount);
	CHECK(static_cast<int>(pictures.size()) > kPictureCount);
	CHECK(props.size() * 2 < plan.layout.links.size()); // sin llenarlo todo: dejarían de servir de referencia

	const std::vector<Prop> again = placeProps(plan.layout, plan.materials, plan.seed);
	CHECK(buildProps(again, plan.layout) == buildProps(props, plan.layout));
	CHECK(placeProps(plan.layout, std::vector<Material>(plan.materials.size(), Material::Plain), plan.seed).empty());
}

TEST_CASE("Ningún objeto sobresale tanto como para que el jugador se meta dentro") {
	Maze maze;
	maze.size = {3, 1, 3};
	maze.links.assign(9, 0);
	const int cell = maze.indexOf({1, 0, 1});
	for (int kind = 0; kind < kPropKindCount; ++kind) {
		for (const int wall : {East, West, South, North}) {
			for (int variant = 0; variant < kPictureCount * kFrameCount; ++variant) {
				CAPTURE(kind);
				CAPTURE(wall);
				CAPTURE(variant);
				Prop prop{static_cast<PropKind>(kind), cell, wall};
				const bool isCentered = prop.kind == PropKind::Picture || prop.kind == PropKind::Shelf;
				prop.along = isCentered ? 0 : 0.3;
				prop.variant = variant;
				prop.isMetal = variant % 2 == 0;
				const std::vector<float> values = buildProps({prop}, maze);
				REQUIRE(!values.empty());
				REQUIRE(values.size() % 27 == 0); // triángulos enteros
				const int axis = axisOf(wall);
				const double face = 1.0 + (signOf(wall) > 0 ? 1 : 0);
				bool isInside = true;
				bool isOut = true;
				for (std::size_t i = 0; i < values.size(); i += 9) {
					const double depth = (face - values[i + axis]) * signOf(wall); // lo que se separa de la pared
					isInside = isInside && depth > -0.001 && depth <= kPropDepth && values[i + 1] >= -0.001 && values[i + 1] <= 1.001;
					const double side = values[i + (axis == 0 ? 2 : 0)];
					isOut = isOut && side >= 1 && side <= 2; // en su celda
				}
				CHECK(isInside);
				CHECK(isOut);
			}
		}
	}
}
