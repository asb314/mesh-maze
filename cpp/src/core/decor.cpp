#include "core/decor.h"

#include "core/outdoors.h"
#include "core/random.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>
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

namespace {

// Rellena lowJoins y highJoins: una cara sigue en el panel de al lado si está en el mismo plano, es de lo mismo y no hay otra pared que se
// cruce entre los dos.
void joinPanels(const std::vector<Panel>& panels, std::vector<PanelLook>& looks) {
	std::map<std::tuple<int, Cell, double>, std::size_t> places;
	std::set<std::pair<int, Cell>> planes;
	for (std::size_t i = 0; i < panels.size(); ++i) {
		places.insert({{panels[i].axis, panels[i].corner, panels[i].shift}, i});
		planes.insert({panels[i].axis, panels[i].corner});
	}
	for (std::size_t i = 0; i < panels.size(); ++i) {
		const Panel& panel = panels[i];
		PanelLook& look = looks[i];
		for (int side = 0; side < 4; ++side) {
			const int across = (panel.axis + 1 + side % 2) % 3;
			const bool isFar = side >= 2;
			Cell beside = panel.corner;
			beside[across] += isFar ? 1 : -1;
			const auto next = places.find({panel.axis, beside, panel.shift});
			if (next == places.end()) {
				continue;
			}
			const PanelLook& other = looks[next->second];
			Cell crossing = panel.corner; // la pared que se cruzaría por la cara alta
			crossing[across] += isFar ? 1 : 0;
			if (look.high == other.high && look.isHighOutside == other.isHighOutside && !planes.contains({across, crossing})) {
				look.highJoins |= 1 << side;
			}
			--crossing[panel.axis];
			if (look.low == other.low && look.isLowOutside == other.isLowOutside && !planes.contains({across, crossing})) {
				look.lowJoins |= 1 << side;
			}
		}
	}
}

} // namespace

std::vector<PanelLook> dressPanels(
	const Maze& layout,
	const std::vector<Panel>& panels,
	const std::vector<Material>& cells,
	const std::string& seed
) {
	Random random("detalles:" + seed);
	const std::vector<Space> spaces = spacesOf(layout, cells);
	// De qué es la cara de `cell` en el panel que la separa de `beyond`.
	const auto faceOf = [&](int cell, int beyond, int axis, bool isCeiling) {
		if (spaces[cell] == Space::Inside) {
			return isCeiling && cells[cell] == Material::Castle ? Material::Wood : cells[cell];
		}
		for (const int stair : {cell, beyond}) {
			if (layout.hasStair(stair) && !isCeiling) {
				return materialOfStair(layout, cells, stair);
			}
		}
		if (axis == 1 && !isCeiling) { // el suelo: hierba en el campo y, si no, el tejado de lo que haya debajo
			return cells[cell] == Material::Field ? Material::Field : materialUnder(layout, cells, cell);
		}
		if (beyond != cell && spaces[beyond] == Space::Inside) {
			return facadeOf(cells[beyond]); // la fachada de lo que hay al otro lado
		}
		// Entre dos al aire libre, un seto; pero en una azotea, el murete o la pared, que es de lo mismo que el edificio.
		for (const int owner : {cell, beyond}) {
			if (cells[owner] == Material::OpenAir && layout.isInUse(owner) && spaces[beyond] != Space::Grove) {
				return materialUnder(layout, cells, owner);
			}
		}
		return Material::Field;
	};
	std::vector<PanelLook> looks;
	looks.reserve(panels.size());
	for (const Panel& panel : panels) {
		// En el borde del laberinto solo hay celda a un lado: la otra cara no se ve.
		Cell high = panel.corner;
		Cell low = panel.corner;
		high[panel.axis] = std::min(high[panel.axis], layout.size[panel.axis] - 1);
		low[panel.axis] = std::max(low[panel.axis] - 1, 0);
		const int lowCell = layout.indexOf(low);
		const int highCell = layout.indexOf(high);
		PanelLook look = {faceOf(lowCell, highCell, panel.axis, panel.axis == 1), faceOf(highCell, lowCell, panel.axis, false)};
		look.isLowOutside = spaces[lowCell] != Space::Inside;
		look.isHighOutside = spaces[highCell] != Space::Inside;

		// Una de cada cuatro paredes lleva algo: una grieta (en metal, no) o una tubería. En el suelo y el techo, solo
		// grietas, y los trozos de alrededor de una trampilla se quedan como están.
		const double roll = random.next();
		const bool isOutside = look.isLowOutside || look.isHighOutside; // en la hierba y en las fachadas, nada
		const bool isWhole = panel.from == Panel{}.from && panel.to == Panel{}.to && !panel.hasWindow && !isOutside;
		const bool isMetal = look.low == Material::Metal || look.high == Material::Metal;
		const bool isCastle = look.low == Material::Castle || look.high == Material::Castle;
		const bool isFine = (isRoom(look.low) && look.low != Material::Garage) || (isRoom(look.high) && look.high != Material::Garage); // ni en el papel pintado, ni en el mármol
		if (isFine) {
			look.detail = Detail::None;
		} else if (isWhole && roll < 0.12) {
			look.detail = panel.axis == 1 || isCastle ? Detail::None : Detail::Pipe; // en un castillo no había tuberías
		} else if (isWhole && !isMetal && roll < 0.25) {
			look.detail = Detail::Crack;
		}
		looks.push_back(look);
	}
	joinPanels(panels, looks);
	return looks;
}

} // namespace meshmaze
