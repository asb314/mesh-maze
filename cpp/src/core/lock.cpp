#include "core/lock.h"

#include "core/language.h"
#include "core/random.h"

#include <cmath>

namespace meshmaze {

const char* nameLock(int color) {
	const char* names[] = {tr("violet"), tr("orange"), tr("white")};
	static_assert(std::size(names) == kMaxDoors);
	return names[color];
}

namespace {

// A esta distancia se abre una puerta, o se nota que falta la llave.
constexpr double kDoorReach = 0.4;

} // namespace

std::vector<LockPlan> placeLocks(Maze& maze, int count, const std::string& seed) {
	std::vector<LockPlan> locks;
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
	for (LockPlan& lock : locks) {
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

std::vector<int> findNextPath(const Maze& maze, const std::vector<Lock>& locks, int from) {
	// 1. Se abren puertas, una a una, hasta poder salir. Solo valen las que se pueden abrir de verdad: con la
	//    llave en la mano o con una a la que se llegue con las anteriores abiertas.
	std::vector<Maze> stages = {maze}; // stages[i]: con las i primeras puertas de `opened` abiertas
	std::vector<const Lock*> opened;
	while (true) {
		const std::vector<int> steps = stepsFrom(stages.back(), from);
		if (steps[maze.exit] < kUnreachable) {
			break;
		}
		const auto next = std::find_if(locks.begin(), locks.end(), [&](const Lock& lock) {
			const bool isNew = !lock.isOpen && std::find(opened.begin(), opened.end(), &lock) == opened.end();
			return isNew && (lock.hasKey || steps[lock.keyCell] < kUnreachable);
		});
		if (next == locks.end()) {
			return {};
		}
		stages.push_back(stages.back());
		setLink(stages.back(), next->cell, next->direction, true);
		opened.push_back(&*next);
	}
	// 2. Se va hacia la salida. Si por medio hay una puerta sin llave, primero la llave; y si para llegar a
	//    esa llave hay que pasar por otra puerta, antes la suya.
	int goal = maze.exit;
	std::size_t stage = opened.size();
	while (true) {
		std::vector<int> path = findPath(stages[stage], from, goal);
		std::size_t door = stage; // la primera puerta cerrada del camino
		std::size_t place = 1;
		for (; place < path.size() && door == stage; ++place) {
			for (std::size_t i = 0; i < stage; ++i) {
				const int beyond = maze.neighborOf(opened[i]->cell, opened[i]->direction);
				const bool isForward = path[place - 1] == opened[i]->cell && path[place] == beyond;
				const bool isBackward = path[place - 1] == beyond && path[place] == opened[i]->cell;
				if (isForward || isBackward) {
					door = i;
				}
			}
		}
		if (door == stage) {
			return path;
		}
		if (opened[door]->hasKey) {
			path.resize(place); // hasta el otro lado
			return path;
		}
		goal = opened[door]->keyCell;
		stage = door;
	}
}

std::vector<int> findWayOut(Maze maze, std::vector<Lock> locks) {
	std::vector<int> way = {maze.start};
	while (way.back() != maze.exit) {
		const std::vector<int> path = findNextPath(maze, locks, way.back());
		if (path.empty()) {
			return {};
		}
		way.insert(way.end(), path.begin() + 1, path.end());
		const int cell = way.back();
		for (Lock& lock : locks) {
			lock.hasKey = lock.hasKey || std::find(path.begin(), path.end(), lock.keyCell) != path.end();
			if (!lock.isOpen && lock.hasKey && (cell == lock.cell || cell == maze.neighborOf(lock.cell, lock.direction))) {
				lock.isOpen = true;
				setLink(maze, lock.cell, lock.direction, true);
			}
		}
	}
	return way;
}

} // namespace meshmaze
