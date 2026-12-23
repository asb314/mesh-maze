#include "core/lock.h"

#include "core/random.h"

#include <cmath>

namespace meshmaze {

namespace {

// A esta distancia se abre una puerta, o se nota que falta la llave.
constexpr double kDoorReach = 0.4;

} // namespace

std::vector<Lock> placeLocks(Maze& maze, int count, const std::string& seed) {
	std::vector<Lock> locks;
	if (count == 0) {
		return locks;
	}
	// Las puertas se reparten por el camino, de la más cercana al inicio a la más lejana.
	const Maze tree = maze; // como estaba, con todo abierto
	const std::vector<int> path = findPath(tree, tree.start, tree.exit);
	const int last = static_cast<int>(path.size()) - 1;
	for (int i = 0; i < count; ++i) {
		const int step = last * (i + 1) / (count + 1);
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (tree.neighborOf(path[step], direction) == path[step + 1]) {
				locks.push_back({path[step], direction});
				setLink(maze, path[step], direction, false);
			}
		}
	}

	// Cada llave va en el tramo que acaba en su puerta: en un callejón o, si no hay, en cualquier celda.
	Random random("llaves:" + seed);
	for (Lock& lock : locks) {
		const std::vector<int> steps = stepsFrom(maze, lock.cell); // solo llega a las celdas de su tramo
		std::vector<int> deadEnds;
		std::vector<int> others;
		for (int cell = 0; cell < maze.cellCount(); ++cell) {
			if (steps[cell] < kUnreachable && cell != maze.start) {
				(tree.linkCount(cell) == 1 ? deadEnds : others).push_back(cell);
			}
		}
		const std::vector<int>& options = deadEnds.empty() ? others : deadEnds;
		lock.keyCell = options.empty() ? maze.start : options[random.below(static_cast<int>(options.size()))];
	}
	return locks;
}

bool isAtDoor(const Maze& maze, const Lock& lock, bool gravity, const Vec3& position) {
	const int here = maze.indexAt(position);
	if (here != lock.cell && here != maze.neighborOf(lock.cell, lock.direction)) {
		return false;
	}
	const int axis = axisOf(lock.direction);
	if (gravity && axis == 1) {
		const double half = (kHatchTo - kHatchFrom) / 2;
		return std::abs(position[0] - std::floor(position[0]) - kHatchCenter) < half &&
			   std::abs(position[2] - std::floor(position[2]) - kHatchCenter) < half;
	}
	const int plane = maze.cellOf(lock.cell)[axis] + (signOf(lock.direction) > 0 ? 1 : 0);
	return std::abs(position[axis] - plane) < kDoorReach;
}

} // namespace meshmaze
