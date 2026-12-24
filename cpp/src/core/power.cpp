#include "core/power.h"

#include "core/random.h"

#include <algorithm>

namespace meshmaze {

void placePowers(Blueprint& blueprint, int count) {
	std::vector<ItemKind> kinds = {ItemKind::Plan};
	if (!blueprint.guards.empty()) {
		kinds.push_back(ItemKind::Invisibility);
	}
	if (blueprint.hasDark()) {
		kinds.push_back(ItemKind::NightVision);
	}
	const Maze maze = layoutWithoutSecrets(blueprint);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	std::vector<int> deadEnds;
	std::vector<int> others;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (steps[cell] < kUnreachable && !blueprint.isTaken(cell) && !blueprint.burning[cell]) {
			(maze.linkCount(cell) == 1 ? deadEnds : others).push_back(cell);
		}
	}
	Random random("poderes:" + blueprint.seed);
	for (int number = 0; number < count && !kinds.empty(); ++number) {
		std::vector<int>& places = deadEnds.empty() ? others : deadEnds;
		if (places.empty()) {
			return;
		}
		const auto kind = kinds.begin() + random.below(static_cast<int>(kinds.size()));
		const auto place = places.begin() + random.below(static_cast<int>(places.size()));
		blueprint.items.push_back({*kind, *place});
		if (*kind == ItemKind::Plan) {
			kinds.erase(kind); // con uno basta
		}
		places.erase(place);
	}
}

} // namespace meshmaze
