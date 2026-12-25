#include "core/trap.h"

#include "core/random.h"
#include "core/window.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr int kLongestLine = 3; // celdas que barre uno puesto al azar: corriendo se cruzan entre dos salvas
constexpr int kStartSteps = 3;	// los que hay, como poco, del inicio al primero

} // namespace

bool fitsTrap(const Blueprint& blueprint, int cell, int direction) {
	const int wall = oppositeOf(direction);
	return axisOf(direction) != 1 && fitsWindow(blueprint, cell, wall) && !blueprint.findWindow(cell, wall);
}

Trap setTrap(const Maze& maze, const TrapPlan& plan) {
	const Cell cell = maze.cellOf(plan.cell);
	const int turn = (cell[0] + cell[1] + cell[2]) % 3;
	return {plan.cell, plan.direction, kTrapWarning + turn * kTrapPeriod / 3};
}

std::vector<int> listTrapLine(const Maze& maze, int cell, int direction) {
	std::vector<int> line = {cell};
	while (maze.hasLink(line.back(), direction)) {
		line.push_back(maze.neighborOf(line.back(), direction));
	}
	return line;
}

void placeTraps(Blueprint& blueprint, int count) {
	const Maze& maze = blueprint.layout;
	const std::vector<int> steps = stepsFrom(layoutWithoutSecrets(blueprint), maze.start);
	// Ni donde se sube o se baja, que lleva su tiempo, ni donde quema, ni donde se aparece de golpe.
	const auto isClear = [&](int cell) {
		return steps[cell] >= kStartSteps && steps[cell] < kUnreachable && !maze.hasLink(cell, Up) && !maze.hasLink(cell, Down) && !blueprint.burning[cell] && !blueprint.hasTeleport(cell);
	};
	std::vector<TrapPlan> places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (const int direction : {East, West, South, North}) {
			const std::vector<int> line = listTrapLine(maze, cell, direction);
			const bool hasDoor = std::any_of(line.begin(), line.end(), [&](int other) { return blueprint.hasDoor(other, direction); });
			if (static_cast<int>(line.size()) <= kLongestLine && !hasDoor && fitsTrap(blueprint, cell, direction) && std::all_of(line.begin(), line.end(), isClear)) {
				places.push_back({cell, direction});
			}
		}
	}
	Random random("clavos:" + blueprint.seed);
	for (int number = 0; number < count && !places.empty(); ++number) {
		const TrapPlan trap = places[random.below(static_cast<int>(places.size()))];
		blueprint.traps.push_back(trap);
		// Dos en la misma línea, o en la de al lado, no dejarían pasar.
		const std::vector<int> line = listTrapLine(maze, trap.cell, trap.direction);
		std::erase_if(places, [&](const TrapPlan& other) {
			const std::vector<int> cells = listTrapLine(maze, other.cell, other.direction);
			return std::any_of(cells.begin(), cells.end(), [&](int cell) {
				return std::any_of(line.begin(), line.end(), [&](int own) { return own == cell || maze.areLinked(own, cell); });
			});
		});
	}
}

} // namespace meshmaze
