#include "core/decor.h"
#include "core/session.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <map>
#include <set>

using namespace meshmaze;

namespace {

Session makeSession(int size, Material material) {
	return Session({"prueba", "", "", size, "zonas" + std::to_string(size), false, false, material, size});
}

// Cuántas celdas se alcanzan desde una sin cambiar de material.
int countZone(const Maze& maze, const std::vector<Material>& cells, int from) {
	std::set<int> seen = {from};
	std::vector<int> pending = {from};
	while (!pending.empty()) {
		const int cell = pending.back();
		pending.pop_back();
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			const int neighbor = maze.neighborOf(cell, direction);
			if (maze.hasLink(cell, direction) && cells[neighbor] == cells[from] && seen.insert(neighbor).second) {
				pending.push_back(neighbor);
			}
		}
	}
	return static_cast<int>(seen.size());
}

} // namespace

TEST_CASE("Por zonas, cada material ocupa un solo trozo seguido del laberinto") {
	for (int size = 3; size <= 12; ++size) {
		CAPTURE(size);
		const Session session = makeSession(size, Material::Mixed);
		const std::vector<Material>& cells = session.blueprint().materials;
		std::map<Material, int> counts;
		for (const Material material : cells) {
			++counts[material];
		}
		CHECK(static_cast<int>(counts.size()) == std::min(size, 5));
		CHECK_FALSE(counts.contains(Material::Plain));
		CHECK_FALSE(counts.contains(Material::Mixed));
		for (const auto& [material, count] : counts) {
			const auto first = std::find(cells.begin(), cells.end(), material) - cells.begin();
			CHECK(countZone(session.layout(), cells, static_cast<int>(first)) == count);
			CHECK(count * 40 > static_cast<int>(cells.size())); // ninguna es un rincón
		}
	}
}

TEST_CASE("Con un solo material, todas las celdas son iguales") {
	const Session session = makeSession(4, Material::Wood);
	for (const Material material : session.blueprint().materials) {
		CHECK(material == Material::Wood);
	}
}

TEST_CASE("Cada cara de un panel es del material de la celda a la que da") {
	const Session session = makeSession(6, Material::Mixed);
	const Maze& maze = session.layout();
	const std::vector<Material>& cells = session.blueprint().materials;
	const std::vector<Panel> panels = listWalls(maze);
	const std::vector<PanelLook> looks = dressPanels(maze, panels, cells, "prueba");
	REQUIRE(looks.size() == panels.size());
	std::set<Detail> details;
	for (std::size_t i = 0; i < panels.size(); ++i) {
		const Panel& panel = panels[i];
		Cell low = panel.corner;
		--low[panel.axis];
		if (panel.corner[panel.axis] < maze.size[panel.axis]) {
			CHECK(looks[i].high == cells[maze.indexOf(panel.corner)]);
		}
		if (low[panel.axis] >= 0) {
			CHECK(looks[i].low == cells[maze.indexOf(low)]);
		}
		// Las lámparas, solo en el techo, y las tuberías, solo en las paredes.
		CHECK_FALSE((looks[i].detail == Detail::Lamp && panel.axis != 1));
		CHECK_FALSE((looks[i].detail == Detail::Pipe && panel.axis == 1));
		details.insert(looks[i].detail);
	}
	CHECK(details.size() == 4); // hay de todo
	const std::vector<PanelLook> again = dressPanels(maze, panels, cells, "prueba");
	CHECK(std::equal(looks.begin(), looks.end(), again.begin(), [](const PanelLook& a, const PanelLook& b) {
		return a.detail == b.detail;
	}));
}

TEST_CASE("El suelo de alrededor de una trampilla no lleva detalles") {
	const Session session({"prueba", "", "", 5, "trampillas", true, false, Material::Mixed, 3});
	const std::vector<Panel> panels = listHatchPanels(session.layout());
	for (const PanelLook& look : dressPanels(session.layout(), panels, session.blueprint().materials, "prueba")) {
		CHECK(look.detail == Detail::None);
	}
}
