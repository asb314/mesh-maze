#include "core/crusher.h"

#include "core/random.h"
#include "core/trap.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr int kStartSteps = 3; // los que hay, como poco, del inicio a la primera
constexpr double kTop = 0;	   // los momentos de su vuelta: arriba, cae, abajo y sube
constexpr double kDrop = kTop + kCrusherWait;
constexpr double kBottom = kDrop + kCrusherFall;
constexpr double kLift = kBottom + kCrusherRest;

} // namespace

double Crusher::height() const {
	if (time < kDrop) {
		return 1;
	}
	if (time < kBottom) {
		const double part = (time - kDrop) / kCrusherFall;
		return 1 - part * part; // cada vez más deprisa
	}
	return time < kLift ? 0 : std::min(1.0, (time - kLift) / kCrusherRise);
}

double Crusher::secondsLeft() const {
	const double strike = kDrop + kCrusherFall * std::sqrt(1 - kCrusherGap);
	return isLow() ? 0 : time < strike ? strike - time : kCrusherPeriod - time + strike;
}

void Crusher::step(double seconds) {
	time = std::fmod(time + seconds, kCrusherPeriod);
}

void Crusher::bounce() {
	time = kLift + (kCrusherGap + 0.01) * kCrusherRise;
}

bool fitsCrusher(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const bool isSpecial = cell == maze.start || cell == maze.exit || cell == blueprint.secretExit || blueprint.hasTeleport(cell);
	if (isSpecial || maze.linkCount(cell) == 0 || maze.hasLink(cell, Up) || maze.hasLink(cell, Down) || maze.isHall(cell) || maze.opensHall(cell, Up) || blueprint.burning[cell] || blueprint.lows[cell] || blueprint.waters[cell] != Water::None) {
		return false;
	}
	for (const int direction : {East, West, South, North}) {
		const bool isBesideAnother = maze.hasLink(cell, direction) && blueprint.crushers[maze.neighborOf(cell, direction)];
		if (isBesideAnother || blueprint.hasDoor(cell, direction) || blueprint.findWindow(cell, direction) || blueprint.findTrap(cell, direction)) {
			return false;
		}
	}
	const bool hasGuard = std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& guard) {
		return guard.cell == cell || std::find(guard.route.begin(), guard.route.end(), cell) != guard.route.end();
	});
	const bool hasLever = std::any_of(blueprint.locks.begin(), blueprint.locks.end(), [&](const LockPlan& lock) { return lock.isLever && lock.keyCell == cell; });
	const bool hasHardThing = std::any_of(blueprint.items.begin(), blueprint.items.end(), [&](const ItemPlan& item) {
		return item.cell == cell && (item.kind == ItemKind::Barrel || isPerson(item.kind) || item.kind == ItemKind::Fountain || item.kind == ItemKind::Camera || item.kind == ItemKind::Cable);
	});
	return !hasGuard && !hasLever && !hasHardThing;
}

Crusher setCrusher(const Maze& maze, int cell) {
	const Cell place = maze.cellOf(cell);
	return {cell, (place[0] + place[1] + place[2]) % 3 * kCrusherPeriod / 3};
}

void placeCrushers(Blueprint& blueprint, int count) {
	const Maze& maze = blueprint.layout;
	const std::vector<int> steps = stepsFrom(layoutWithoutSecrets(blueprint), maze.start);
	std::vector<bool> isSwept(maze.links.size(), false); // por donde pasan clavos: las dos cosas a la vez serían demasiado
	for (const TrapPlan& trap : blueprint.traps) {
		for (const int cell : listTrapLine(maze, trap.cell, trap.direction)) {
			isSwept[cell] = true;
		}
	}
	std::vector<int> places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (maze.linkCount(cell) == 2 && steps[cell] >= kStartSteps && steps[cell] < kUnreachable && !isSwept[cell] && !blueprint.isTaken(cell) && fitsCrusher(blueprint, cell)) {
			places.push_back(cell);
		}
	}
	Random random("prensas:" + blueprint.seed);
	for (int number = 0; number < count && !places.empty(); ++number) {
		const int cell = places[random.below(static_cast<int>(places.size()))];
		blueprint.crushers[cell] = true;
		std::erase_if(places, [&](int other) { return other == cell || !fitsCrusher(blueprint, other); });
	}
}

} // namespace meshmaze
