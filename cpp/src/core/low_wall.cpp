#include "core/low_wall.h"

#include "core/outdoors.h"

namespace meshmaze {

bool fitsLowWall(const Blueprint& blueprint, int cell, int direction) {
	const Maze& maze = blueprint.layout;
	const int beyond = axisOf(direction) == 1 ? -1 : maze.neighborOf(cell, direction);
	if (!blueprint.gravity || beyond < 0 || maze.hasLink(cell, direction) || blueprint.findWindow(cell, direction) || blueprint.findTrap(cell, direction)) {
		return false;
	}
	for (const int side : {cell, beyond}) {
		const bool isBusy = maze.isInStair(side) || blueprint.isInShaft(side) || blueprint.lows[side] || blueprint.crushers[side] || isDeep(blueprint.waters[side]);
		if (!maze.isInUse(side) || isBusy) {
			return false;
		}
	}
	if (maze.hasLink(signOf(direction) > 0 ? cell : beyond, Up) && axisOf(direction) == 0) {
		return false; // ahí se apoya la escalera de mano
	}
	Maze whole = maze; // donde ya hay solo aire, no hay pared que cortar
	setLowWall(whole, cell, direction, false);
	return !isAirAt(whole, blueprint.materials, cell, direction);
}

bool isBehindLowWall(const Maze& maze, int from, int to) {
	const Cell a = maze.cellOf(from);
	const Cell b = maze.cellOf(to);
	const int axis = a[0] != b[0] ? 0 : 2;
	if (maze.lowWalls.empty() || from == to || a[1] != b[1] || a[2 - axis] != b[2 - axis]) {
		return false;
	}
	const int direction = 2 * axis + (b[axis] > a[axis] ? 0 : 1);
	for (int cell = from; cell != to; cell = maze.neighborOf(cell, direction)) {
		if (maze.hasLowWall(cell, direction) && maze.cellOf(to)[1] + maze.raiseOf(to) <= maze.railBase(cell, direction)) {
			return true;
		}
	}
	return false;
}

} // namespace meshmaze
