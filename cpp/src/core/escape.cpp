#include "core/escape.h"

#include "core/random.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

double secondsToEscape(int steps) {
	return std::ceil((8 + 1.6 * steps) / 5) * 5;
}

void placeIdol(Blueprint& blueprint) {
	Maze maze = layoutWithoutSecrets(blueprint);
	for (const LockPlan& lock : blueprint.locks) {
		if (lock.hasDoor()) {
			setLink(maze, lock.cell, lock.direction, false);
		}
	}
	const std::vector<int> steps = stepsFrom(maze, maze.exit);
	// Entre los callejones más lejanos, uno al azar; si no hay ninguno libre, la celda más lejana.
	std::vector<int> places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (steps[cell] < kUnreachable && !blueprint.isTaken(cell) && !blueprint.burning[cell]) {
			places.push_back(cell);
		}
	}
	if (places.empty()) {
		return;
	}
	std::stable_sort(places.begin(), places.end(), [&](int one, int other) {
		const bool isDeadEnd = maze.linkCount(one) == 1;
		return isDeadEnd != (maze.linkCount(other) == 1) ? isDeadEnd : steps[one] > steps[other];
	});
	Random random("idolo:" + blueprint.seed);
	const auto deadEnds = std::count_if(places.begin(), places.end(), [&](int cell) { return maze.linkCount(cell) == 1; });
	const int choices = std::clamp(static_cast<int>(deadEnds) / 3, 1, 4);
	blueprint.items.push_back({ItemKind::Idol, places[random.below(choices)]});
}

} // namespace meshmaze
