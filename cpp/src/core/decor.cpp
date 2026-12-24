#include "core/decor.h"

#include "core/random.h"

#include <algorithm>
#include <utility>

namespace meshmaze {

std::vector<Material> paintCells(const Maze& layout, Material material, const std::string& seed) {
	std::vector<Material> cells(layout.links.size(), material);
	if (material != Material::Mixed) {
		return cells;
	}
	// Los materiales, barajados: en cada laberinto se empieza en uno distinto.
	std::vector<Material> order = {Material::Brick, Material::Stone, Material::Metal, Material::Wood, Material::Tile};
	Random random("zonas:" + seed);
	for (int i = static_cast<int>(order.size()) - 1; i > 0; --i) {
		std::swap(order[i], order[random.below(i + 1)]);
	}
	order.resize(std::min(order.size(), static_cast<std::size_t>(layout.longestSide())));

	// Una celda de partida por zona, lejos unas de otras: la primera es el inicio, y cada una de las
	// siguientes, la más alejada de todas las anteriores.
	struct Zone {
		std::vector<int> cells; // las suyas y, a partir de `next`, las vecinas que podría ocupar
		std::size_t next = 0;
		int size = 0;
	};
	std::vector<Zone> zones;
	std::vector<int> nearest(layout.links.size(), kUnreachable);
	int first = layout.start;
	for (std::size_t i = 0; i < order.size(); ++i) {
		zones.push_back({{first}});
		const std::vector<int> steps = stepsFrom(layout, first);
		std::transform(nearest.begin(), nearest.end(), steps.begin(), nearest.begin(), [](int a, int b) { return std::min(a, b); });
		first = static_cast<int>(std::max_element(nearest.begin(), nearest.end()) - nearest.begin());
	}

	// Crecen de celda en celda. Siempre le toca a la más pequeña que aún pueda, para que salgan parecidas.
	std::vector<bool> isPainted(layout.links.size(), false);
	while (true) {
		int turn = -1;
		for (int i = 0; i < static_cast<int>(zones.size()); ++i) {
			const bool canGrow = zones[i].next < zones[i].cells.size();
			if (canGrow && (turn < 0 || zones[i].size < zones[turn].size)) {
				turn = i;
			}
		}
		if (turn < 0) {
			return cells;
		}
		Zone& zone = zones[turn];
		const int cell = zone.cells[zone.next++];
		if (isPainted[cell]) {
			continue;
		}
		isPainted[cell] = true;
		cells[cell] = order[turn];
		++zone.size;
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (layout.hasLink(cell, direction)) {
				zone.cells.push_back(layout.neighborOf(cell, direction));
			}
		}
	}
}

std::vector<PanelLook> dressPanels(
	const Maze& layout,
	const std::vector<Panel>& panels,
	const std::vector<Material>& cells,
	const std::string& seed
) {
	Random random("detalles:" + seed);
	std::vector<PanelLook> looks;
	looks.reserve(panels.size());
	for (const Panel& panel : panels) {
		// En el borde del laberinto solo hay celda a un lado: la otra cara no se ve.
		Cell high = panel.corner;
		Cell low = panel.corner;
		high[panel.axis] = std::min(high[panel.axis], layout.size[panel.axis] - 1);
		low[panel.axis] = std::max(low[panel.axis] - 1, 0);
		PanelLook look = {cells[layout.indexOf(low)], cells[layout.indexOf(high)]};

		// Una de cada cuatro paredes lleva algo: una grieta (en metal, no) o una tubería. En el suelo y el techo, solo
		// grietas, y los trozos de alrededor de una trampilla se quedan como están.
		const double roll = random.next();
		const bool isWhole = panel.from == Panel{}.from && panel.to == Panel{}.to && !panel.hasWindow;
		const bool isMetal = look.low == Material::Metal || look.high == Material::Metal;
		if (isWhole && roll < 0.12) {
			look.detail = panel.axis == 1 ? Detail::None : Detail::Pipe;
		} else if (isWhole && !isMetal && roll < 0.25) {
			look.detail = Detail::Crack;
		}
		looks.push_back(look);
	}
	return looks;
}

} // namespace meshmaze
