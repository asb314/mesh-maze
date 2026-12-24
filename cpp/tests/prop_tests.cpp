#include "core/blueprint.h"
#include "core/prop.h"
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
			} else if (prop.kind != PropKind::Picture) {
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
	CHECK(static_cast<int>(counts.size()) == kPropKindCount);
	CHECK(static_cast<int>(pictures.size()) > kPictureCount);
	CHECK(props.size() * 2 < plan.layout.links.size()); // sin llenarlo todo: dejarían de servir de referencia

	CHECK(placeProps(plan.layout, plan.materials, plan.seed) == props);
	CHECK(propsOf(plan) == props);
	CHECK(placeProps(plan.layout, std::vector<Material>(plan.materials.size(), Material::Plain), plan.seed).empty());
}

TEST_CASE("Ningún objeto sobresale tanto como para que el jugador se meta dentro") {
	Blueprint plan = createEmptyBlueprint({3, 1, 3});
	const int cell = plan.layout.indexOf({1, 0, 1});
	for (int kind = 0; kind < kPropKindCount; ++kind) {
		for (const int wall : {East, West, South, North}) {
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
