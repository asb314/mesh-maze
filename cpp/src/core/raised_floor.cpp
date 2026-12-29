#include "core/raised_floor.h"

#include "core/cell_height.h"

#include <algorithm>

namespace meshmaze {

bool fitsRaise(const Blueprint& blueprint, int cell, int raise) {
	const Maze& maze = blueprint.layout;
	const auto startsBelow = [&](int at) { return maze.isInStair(at) || blueprint.isInShaft(at) || blueprint.lows[at]; };
	const bool isBusy = startsBelow(cell) || maze.hasLink(cell, Up) || maze.hasLink(cell, Down) || blueprint.burning[cell] || blueprint.crushers[cell] || blueprint.waters[cell] != Water::None || blueprint.hasTeleport(cell);
	if (!blueprint.gravity || !maze.isInUse(cell) || isBusy || blueprint.materials[cell] == Material::Field) {
		return false;
	}
	for (const int direction : {East, West, South, North}) {
		if (maze.hasLink(cell, direction) && startsBelow(maze.neighborOf(cell, direction))) {
			return false;
		}
	}
	const bool hasTallThing = std::any_of(blueprint.items.begin(), blueprint.items.end(), [&](const ItemPlan& item) { // van del suelo a la pared, o al techo
		return item.cell == cell && (item.kind == ItemKind::Fountain || item.kind == ItemKind::Cable);
	});
	return !hasTallThing && fitsHeights(blueprint, cell, raise, maze.dropAt(cell));
}

void setRaise(Maze& maze, int cell, int raise) {
	if (raise > 0) {
		maze.raises.resize(maze.links.size(), 0);
	}
	if (!maze.raises.empty()) {
		maze.raises[cell] = static_cast<std::uint8_t>(raise);
	}
	if (std::all_of(maze.raises.begin(), maze.raises.end(), [](std::uint8_t one) { return one == 0; })) {
		maze.raises.clear(); // así dos planos sin ninguno son iguales
	}
}

std::vector<Panel> listRaisePanels(const Maze& layout, const std::vector<std::uint8_t>& airs) {
	constexpr double kInset = 0.01; // lo que se mete el canto hacia dentro: en el borde puede haber una puerta o un muro bajo
	std::vector<Panel> panels;
	for (int cell = 0; cell < layout.cellCount(); ++cell) {
		const double height = layout.raiseOf(cell);
		if (height == 0) {
			continue;
		}
		panels.push_back(panelAt(layout, cell, Down));
		panels.back().shift = height;
		for (const int side : {East, West, South, North}) {
			const int beyond = layout.neighborOf(cell, side);
			const double low = beyond >= 0 ? layout.raiseOf(beyond) : 0;
			const bool isOpen = layout.hasLink(cell, side) || (!airs.empty() && (airs[cell] >> side & 1) != 0);
			if (isOpen && low < height) {
				Panel edge = panelAt(layout, cell, side);
				const int upward = edge.axis == 0 ? 0 : 1; // de los otros dos ejes, el vertical
				edge.from[upward] = low;
				edge.to[upward] = height;
				edge.shift = -signOf(side) * kInset;
				panels.push_back(edge);
			}
		}
	}
	return panels;
}

} // namespace meshmaze
