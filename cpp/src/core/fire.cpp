#include "core/fire.h"

#include "core/random.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr int kStartSteps = 3; // los que hay, como poco, del inicio a la primera

} // namespace

bool fitsFire(const Blueprint& blueprint, int cell) {
	return cell != blueprint.layout.start && !blueprint.layout.isInStair(cell) && (blueprint.gravity || !blueprint.layout.hasLink(cell, Down));
}

void placeFires(Blueprint& blueprint, int count) {
	const Maze& maze = blueprint.layout;
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	std::vector<int> places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		const bool isCorridor = maze.linkCount(cell) == 2 && !maze.hasLink(cell, Up) && !maze.hasLink(cell, Down);
		const bool hasGuard = std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& guard) { return guard.cell == cell; });
		if (isCorridor && steps[cell] >= kStartSteps && steps[cell] < kUnreachable && !hasGuard && !blueprint.isTaken(cell)) {
			places.push_back(cell);
		}
	}
	Random random("fuegos:" + blueprint.seed);
	for (int number = 0; number < count && !places.empty(); ++number) {
		const int cell = places[random.below(static_cast<int>(places.size()))];
		blueprint.burning[cell] = true;
		// Ni ella ni las de al lado: dos seguidas quitan un corazón.
		std::erase_if(places, [&](int other) { return other == cell || maze.areNeighbors(cell, other); });
	}
}

} // namespace meshmaze
