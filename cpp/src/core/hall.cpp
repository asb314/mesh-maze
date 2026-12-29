#include "core/hall.h"

#include "core/outdoors.h"

#include <algorithm>

namespace meshmaze {

bool fitsHall(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const int below = maze.neighborOf(cell, Down);
	const auto isTall = [&](int at) { return !blueprint.crushers[at] && !blueprint.lows[at] && !isDeep(blueprint.waters[at]); };
	const bool isOpenBelow = !maze.isInUse(cell) && below >= 0;
	return blueprint.gravity && isTall(cell) && (!isOpenBelow || isTall(below)) && (!hasOutdoors(blueprint.materials) || spacesOf(maze, blueprint.materials)[cell] == Space::Inside);
}

void setHall(Maze& maze, int cell, bool isHall) {
	if (isHall) {
		maze.halls.resize(maze.links.size(), false);
	}
	if (!maze.halls.empty()) {
		maze.halls[cell] = isHall;
	}
	if (std::find(maze.halls.begin(), maze.halls.end(), true) == maze.halls.end()) {
		maze.halls.clear(); // así dos planos sin ninguna son iguales
	}
}

void openHalls(Maze& skies, const Blueprint& blueprint) {
	const Maze& layout = blueprint.layout;
	for (int cell = 0; cell < layout.cellCount() && !layout.lowWalls.empty(); ++cell) {
		for (const int direction : {East, South}) {
			if (layout.hasLowWall(cell, direction)) {
				setLink(skies, cell, direction, true);
			}
		}
	}
	for (int cell = 0; cell < layout.cellCount() && !layout.halls.empty(); ++cell) {
		for (const int direction : {East, Up, South}) {
			// Por encima de la barandilla de una escalera, no: van a la altura de sus peldaños.
			const bool isByStair = axisOf(direction) != 1 && layout.neighborOf(cell, direction) >= 0 && (layout.isInStair(cell) || layout.isInStair(layout.neighborOf(cell, direction)));
			if (layout.opensHall(cell, direction) && !isByStair) {
				setLink(skies, cell, direction, true);
			}
		}
		if (layout.opensHall(cell, Up)) {
			skies.shafts.resize(skies.links.size(), false);
			skies.shafts[cell] = true; // por el medio, y no por una trampilla
		}
	}
}

} // namespace meshmaze
