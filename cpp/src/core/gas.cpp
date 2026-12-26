#include "core/gas.h"

#include "core/fog.h"
#include "core/random.h"

#include <algorithm>
#include <numeric>

namespace meshmaze {

namespace {

constexpr int kStartSteps = 4; // los que hay, como poco, del inicio a la primera celda con gas
constexpr int kCloudCells = 6; // las celdas de una nube, como mucho

// Las celdas a las que se llega sin llaves y sin cruzar el gas, y en las que cabe la careta.
std::vector<int> listCleanCells(const Blueprint& blueprint, Maze maze) {
	for (const LockPlan& lock : blueprint.locks) {
		if (lock.hasDoor()) {
			setLink(maze, lock.cell, lock.direction, false);
		}
	}
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (blueprint.gases[cell] != Gas::None && maze.hasLink(cell, direction)) {
				setLink(maze, cell, direction, false);
			}
		}
	}
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	std::vector<int> cells;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (steps[cell] < kUnreachable && !blueprint.isTaken(cell) && !blueprint.burning[cell] && !blueprint.crushers[cell] && blueprint.waters[cell] == Water::None) {
			cells.push_back(cell);
		}
	}
	return cells;
}

} // namespace

bool startsWithMask(const Blueprint& blueprint) {
	return blueprint.hasGas() && !blueprint.hasItem(ItemKind::Mask);
}

void placeGas(Blueprint& blueprint, int count) {
	const Maze maze = layoutWithoutSecrets(blueprint);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	const auto canHaveGas = [&](int cell) {
		return blueprint.gases[cell] == Gas::None && !blueprint.foggy[cell] && !isDeep(blueprint.waters[cell]) && steps[cell] >= kStartSteps && steps[cell] < kUnreachable;
	};
	std::vector<int> everywhere(maze.links.size());
	std::iota(everywhere.begin(), everywhere.end(), 0);
	std::vector<int> places = findPath(maze, maze.start, maze.exit);
	Random random("gas:" + blueprint.seed);
	for (int number = 0; number < count; ++number) {
		std::erase_if(places, [&](int cell) { return !canHaveGas(cell); });
		if (places.empty()) {
			places = everywhere;
			std::erase_if(places, [&](int cell) { return !canHaveGas(cell); });
		}
		if (places.empty()) {
			break;
		}
		const auto color = static_cast<Gas>(1 + random.below(kGasCount - 1));
		for (const int cell : growBank(maze, places[random.below(static_cast<int>(places.size()))], kCloudCells, canHaveGas)) {
			blueprint.gases[cell] = color;
		}
		places = everywhere;
	}
	if (blueprint.hasGas() && random.next() < 0.5) {
		if (const std::vector<int> cells = listCleanCells(blueprint, maze); !cells.empty()) {
			blueprint.items.push_back({ItemKind::Mask, cells[random.below(static_cast<int>(cells.size()))]});
		}
	}
}

} // namespace meshmaze
