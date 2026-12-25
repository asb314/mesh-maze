#include "core/fog.h"

#include "core/random.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr int kStartSteps = 3; // los que hay, como poco, del inicio a la primera celda con niebla
constexpr int kBankCells = 9;  // las celdas de un banco, más o menos
constexpr double kEdge = 0.3;  // lo espesa que es en sus orillas

} // namespace

bool isFogBetween(const Blueprint& blueprint, int from, int to) {
	const Maze& maze = blueprint.layout;
	if (blueprint.foggy[from] || blueprint.foggy[to]) {
		return true;
	}
	const Cell a = maze.cellOf(from);
	const Cell b = maze.cellOf(to);
	int direction = -1;
	for (int axis = 0; axis < 3; ++axis) {
		if (a[axis] != b[axis]) {
			if (direction >= 0) {
				return false; // no están en línea
			}
			direction = axis * 2 + (b[axis] < a[axis] ? 1 : 0);
		}
	}
	for (int cell = from; cell != to; cell = maze.neighborOf(cell, direction)) {
		if (blueprint.foggy[cell]) {
			return true;
		}
	}
	return false;
}

std::vector<double> thickenFog(const Blueprint& blueprint) {
	const Maze& maze = blueprint.layout;
	std::vector<double> fog(maze.links.size(), 0);
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			const int beyond = maze.hasLink(cell, direction) ? maze.neighborOf(cell, direction) : cell;
			const bool isThroughHatch = blueprint.gravity && axisOf(direction) == 1; // por una trampilla apenas pasa
			fog[cell] = blueprint.foggy[cell] ? 1 : blueprint.foggy[beyond] && !isThroughHatch ? kEdge : fog[cell];
		}
	}
	return fog;
}

void placeFog(Blueprint& blueprint, int count) {
	const Maze maze = layoutWithoutSecrets(blueprint);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	const auto canBeFoggy = [&](int cell) { return !blueprint.foggy[cell] && steps[cell] >= kStartSteps && steps[cell] < kUnreachable; };
	std::vector<int> places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (canBeFoggy(cell)) {
			places.push_back(cell);
		}
	}
	Random random("niebla:" + blueprint.seed);
	for (; count > 0 && !places.empty(); --count) {
		// Un banco crece desde una celda por los pasillos.
		std::vector<int> bank = {places[random.below(static_cast<int>(places.size()))]};
		blueprint.foggy[bank[0]] = true;
		for (std::size_t next = 0; next < bank.size(); ++next) {
			for (int direction = 0; direction < kDirectionCount; ++direction) {
				const int beyond = maze.hasLink(bank[next], direction) ? maze.neighborOf(bank[next], direction) : -1;
				if (beyond >= 0 && canBeFoggy(beyond) && static_cast<int>(bank.size()) < kBankCells) {
					blueprint.foggy[beyond] = true;
					bank.push_back(beyond);
				}
			}
		}
		std::erase_if(places, [&](int cell) { return blueprint.foggy[cell]; });
	}
}

} // namespace meshmaze
