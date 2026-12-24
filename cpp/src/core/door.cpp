#include "core/door.h"

#include "core/random.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

// Pasos que hay, como poco, entre una puerta y la siguiente.
constexpr int kDoorSteps = 2;

} // namespace

bool isAtDoor(const Maze& maze, int cell, int direction, bool gravity, const Vec3& position, double reach) {
	const int here = maze.indexAt(position);
	if (here != cell && here != maze.neighborOf(cell, direction)) {
		return false;
	}
	const int axis = axisOf(direction);
	if (gravity && axis == 1) {
		const double half = (kHatchTo - kHatchFrom) / 2;
		return std::abs(position[0] - std::floor(position[0]) - kHatchCenter) < half &&
			   std::abs(position[2] - std::floor(position[2]) - kHatchCenter) < half;
	}
	const int plane = maze.cellOf(cell)[axis] + (signOf(direction) > 0 ? 1 : 0);
	return std::abs(position[axis] - plane) < reach;
}

std::vector<DoorPlan> placeDoors(const Blueprint& blueprint, int count) {
	const Maze& maze = blueprint.layout;
	std::vector<DoorPlan> options;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (const int direction : {East, Up, South}) { // las otras tres son las mismas, vistas al revés
			const int beyond = maze.hasLink(cell, direction) ? maze.neighborOf(cell, direction) : -1;
			const auto isEnd = [&](int place) { return place == maze.start || place == maze.exit; };
			if (beyond >= 0 && !isEnd(cell) && !isEnd(beyond) && !blueprint.hasDoor(cell, direction)) {
				options.push_back({cell, direction});
			}
		}
	}
	Random random("puertas sueltas:" + blueprint.seed);
	std::vector<DoorPlan> doors;
	while (static_cast<int>(doors.size()) < count && !options.empty()) {
		const DoorPlan door = options[random.below(static_cast<int>(options.size()))];
		doors.push_back(door);
		const std::vector<int> steps = stepsFrom(maze, door.cell);
		std::erase_if(options, [&](const DoorPlan& other) {
			return steps[other.cell] < kDoorSteps || steps[maze.neighborOf(other.cell, other.direction)] < kDoorSteps;
		});
	}
	return doors;
}

} // namespace meshmaze
