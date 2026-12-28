#include "core/cable.h"

#include "core/random.h"
#include "core/trap.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr int kNearest = 4; // a cuántos pasos del inicio, como poco
constexpr int kApart = 4;	// y unos de otros

// La celda y, si es de un estanque, todas las que comparten su agua.
std::vector<int> listWet(const Blueprint& blueprint, int cell) {
	const Maze maze = layoutWithoutSecrets(blueprint);
	std::vector<int> cells = {cell};
	for (std::size_t next = 0; next < cells.size() && isShallow(blueprint.waters[cell]); ++next) {
		for (const int direction : {East, West, South, North}) {
			const int beyond = maze.hasLink(cells[next], direction) ? maze.neighborOf(cells[next], direction) : -1;
			if (beyond >= 0 && isShallow(blueprint.waters[beyond]) && std::find(cells.begin(), cells.end(), beyond) == cells.end()) {
				cells.push_back(beyond);
			}
		}
	}
	return cells;
}

} // namespace

double sparkAt(double time) {
	const double turn = std::fmod(time, kCablePeriod);
	if (turn < kCableRest) {
		return 0.05;
	}
	return turn < kCableRest + kCableWarning ? 0.2 + 0.5 * (turn - kCableRest) / kCableWarning : 1;
}

bool Cable::isLive() const {
	return sparkAt(time) >= 1;
}

double Cable::secondsLeft() const {
	return std::max(0.0, kCableRest + kCableWarning - std::fmod(time, kCablePeriod));
}

void Cable::step(double seconds) {
	time += seconds;
	if (!isLive()) {
		struckPlayers = struckGuards = 0;
	}
}

bool fitsCable(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const bool isSpecial = cell == maze.start || cell == maze.exit || cell == blueprint.secretExit || blueprint.hasTeleport(cell);
	return !isSpecial && maze.linkCount(cell) > 0 && !maze.hasLink(cell, Up) && !maze.opensHall(cell, Up) && !isDeep(blueprint.waters[cell]) && !blueprint.crushers[cell];
}

Cable setCable(const Blueprint& blueprint, int cell) {
	const Cell place = blueprint.layout.cellOf(cell);
	return {.cell = cell, .reach = listWet(blueprint, cell), .time = (place[0] + place[1] + place[2]) % 3 * kCablePeriod / 3};
}

void placeCables(Blueprint& blueprint, int count) {
	const Maze maze = layoutWithoutSecrets(blueprint);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	std::vector<bool> isUsed(maze.links.size(), false); // por donde pasan clavos, o con una lámpara, que cuelga del mismo sitio
	for (const TrapPlan& trap : blueprint.traps) {
		for (const int cell : listTrapLine(blueprint.layout, trap.cell, trap.direction)) {
			isUsed[cell] = true;
		}
	}
	for (const Prop& prop : propsOf(blueprint)) {
		isUsed[prop.cell] = isUsed[prop.cell] || prop.wall == Up;
	}
	const auto isCalm = [&](int cell) {
		return !blueprint.burning[cell] && !blueprint.crushers[cell] && blueprint.waters[cell] == Water::None && blueprint.gases[cell] == Gas::None;
	};
	std::vector<int> cells;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		bool isGood = maze.linkCount(cell) == 2 && !maze.hasLink(cell, Down) && steps[cell] >= kNearest && steps[cell] < kUnreachable && !isUsed[cell] && isCalm(cell) && !blueprint.isTaken(cell) && fitsCable(blueprint, cell);
		for (const int direction : {East, West, South, North}) {
			isGood = isGood && (!maze.hasLink(cell, direction) || isCalm(maze.neighborOf(cell, direction))); // para esperar sin peligro al lado
		}
		if (isGood) {
			cells.push_back(cell);
		}
	}
	Random random("cables:" + blueprint.seed);
	for (int number = 0; number < count && !cells.empty(); ++number) {
		const int cell = cells[random.below(static_cast<int>(cells.size()))];
		blueprint.items.push_back({ItemKind::Cable, cell});
		const std::vector<int> away = stepsFrom(maze, cell);
		std::erase_if(cells, [&](int other) { return away[other] < kApart; });
	}
}

} // namespace meshmaze
