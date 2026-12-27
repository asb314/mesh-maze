#include "core/fountain.h"

#include "core/outdoors.h"
#include "core/random.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr int kApart = 4; // las celdas de camino que hay, como poco, entre dos fuentes, y entre una y el inicio

} // namespace

int wallOfFountain(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	if (isDeep(blueprint.waters[cell])) {
		return -1;
	}
	int best = -1;
	int bestScore = -1;
	for (const int wall : {North, South, East, West}) {
		if (maze.hasLink(cell, wall) || blueprint.findWindow(cell, wall) || blueprint.findTrap(cell, wall) || isAirAt(maze, blueprint.materials, cell, wall)) {
			continue;
		}
		const bool isFree = !blueprint.props || std::none_of(blueprint.props->begin(), blueprint.props->end(), [&](const Prop& prop) { return prop.cell == cell && prop.wall == wall; });
		const int score = 2 * isFree + maze.hasLink(cell, oppositeOf(wall));
		if (score > bestScore) {
			best = wall;
			bestScore = score;
		}
	}
	return best;
}

void placeFountains(Blueprint& blueprint, int count) {
	const Maze maze = layoutWithoutSecrets(blueprint);
	std::vector<int> nearest = stepsFrom(maze, maze.start); // lo que hay hasta el inicio o la fuente más cercana
	Random random("fuentes:" + blueprint.seed);
	for (int number = 0; number < count; ++number) {
		// Los cruces, y si no quedan, cualquier sitio.
		std::vector<int> crossings;
		std::vector<int> others;
		for (int cell = 0; cell < maze.cellCount(); ++cell) {
			if (nearest[cell] >= kApart && nearest[cell] < kUnreachable && !blueprint.isTaken(cell) && !blueprint.burning[cell] && !isToxic(blueprint.waters[cell]) && wallOfFountain(blueprint, cell) >= 0) {
				(maze.linkCount(cell) > 2 ? crossings : others).push_back(cell);
			}
		}
		const std::vector<int>& places = crossings.empty() ? others : crossings;
		if (places.empty()) {
			return;
		}
		const int place = places[random.below(static_cast<int>(places.size()))];
		blueprint.items.push_back({ItemKind::Fountain, place});
		const std::vector<int> steps = stepsFrom(maze, place);
		for (int cell = 0; cell < maze.cellCount(); ++cell) {
			nearest[cell] = std::min(nearest[cell], steps[cell]);
		}
	}
}

} // namespace meshmaze
