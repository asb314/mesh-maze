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
	return spaces[cell] != Space::Open && !blueprint.layout.isHall(cell) && !blueprint.layout.opensHall(cell, Up) && !blueprint.hasLift(cell) && (below < 0 || !blueprint.hasLift(below)) && !blueprint.isInShaft(cell) && !blueprint.layout.isInStair(cell) && !findRaft(blueprint, cell);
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
			soak(maze.hasLink(pool[i], direction) || maze.hasLowWall(pool[i], direction) ? maze.neighborOf(pool[i], direction) : -1);
		}
	}
	std::erase_if(floors, [](const std::vector<int>& floor) { return floor.empty(); });
	return floors;
}

std::vector<std::vector<int>> listDrain(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const int bottom = maze.cellOf(cell)[1];
	const int top = maze.size[1] - 1;
	std::vector<std::vector<int>> floors(top - bottom + 1);
	std::vector<bool> isKnown(maze.cellCount(), false);
	std::vector<int> pool;
	const auto soak = [&](int next) {
		if (next >= 0 && !isKnown[next] && blueprint.waters[next] != Water::None) {
			isKnown[next] = true;
			pool.push_back(next);
			if (const int floor = maze.cellOf(next)[1]; floor >= bottom) {
				floors[top - floor].push_back(next);
			}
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

Water waterAfter(const Blueprint& blueprint, int cell, double rise, double left) {
	const double eyes = blueprint.lows[cell] || blueprint.layout.needsCrouch(cell) ? kLowLevel : kEyeLevel;
	rise -= blueprint.layout.raiseOf(cell); // sobre su suelo
	left -= blueprint.layout.raiseOf(cell);
	Water before = blueprint.waters[cell];
	if (left <= 0) {
		before = Water::None;
	} else if (isDeep(before) && left < eyes) { // sin gravedad no hay superficie: llega, y se va, de golpe
		before = !blueprint.gravity ? Water::None : isToxic(before) ? Water::ToxicPond : Water::Pond;
	}
	if (rise <= 0 || isDeep(before)) {
		return before;
	}
	if (rise >= eyes) {
		return isToxic(before) ? Water::ToxicDeep : Water::Deep;
	}
	return before == Water::None && blueprint.gravity ? Water::Pond : before;
}

} // namespace meshmaze
