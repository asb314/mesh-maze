#include "core/flood.h"

#include "core/outdoors.h"
#include "core/raft.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr double kEyeLevel = 0.38; // a esta altura de la celda ya tapa los ojos: en el agua se está algo hundido
constexpr double kLowLevel = 0.1; // y a esta, los de quien va agachado

bool canHold(const Blueprint& blueprint, const std::vector<Space>& spaces, int cell) {
	const int below = blueprint.layout.neighborOf(cell, Down);
	return spaces[cell] != Space::Open && !blueprint.hasLift(cell) && (below < 0 || !blueprint.hasLift(below)) && !blueprint.isInShaft(cell) && !findRaft(blueprint, cell);
}

} // namespace

bool fitsFlood(const Blueprint& blueprint, int cell) {
	return canHold(blueprint, spacesOf(blueprint.layout, blueprint.materials), cell);
}

std::vector<std::vector<int>> listFlood(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const std::vector<Space> spaces = spacesOf(maze, blueprint.materials);
	const int top = maze.cellOf(cell)[1];
	std::vector<std::vector<int>> floors(top + 1);
	std::vector<bool> isWet(maze.cellCount(), false);
	std::vector<int> pool;
	const auto soak = [&](int next) {
		if (next >= 0 && !isWet[next] && maze.cellOf(next)[1] <= top && canHold(blueprint, spaces, next)) {
			isWet[next] = true;
			pool.push_back(next);
			floors[maze.cellOf(next)[1]].push_back(next);
		}
	};
	soak(cell);
	for (std::size_t i = 0; i < pool.size(); ++i) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			soak(maze.hasLink(pool[i], direction) ? maze.neighborOf(pool[i], direction) : -1);
		}
	}
	std::erase_if(floors, [](const std::vector<int>& floor) { return floor.empty(); });
	return floors;
}

double riseAt(double age, int secondsPerFloor, int floor) {
	return std::clamp(age / std::max(secondsPerFloor, 1) - floor, 0.0, 1.0);
}

Water waterAfter(const Blueprint& blueprint, int cell, double rise) {
	const Water before = blueprint.waters[cell];
	if (rise <= 0 || isDeep(before)) {
		return before;
	}
	if (rise >= (blueprint.lows[cell] ? kLowLevel : kEyeLevel)) {
		return isToxic(before) ? Water::ToxicDeep : Water::Deep;
	}
	return before == Water::None && blueprint.gravity ? Water::Pond : before; // sin gravedad no hay superficie: llega de golpe
}

} // namespace meshmaze
