#include "core/teleport.h"

#include "core/language.h"
#include "core/random.h"

#include <algorithm>

namespace meshmaze {

namespace {

// Los pasos que se ahorra quien los usa, como poco, y los que hay del inicio al más cercano.
constexpr int kJumpSteps = 8;
constexpr int kStartSteps = 2;

} // namespace

const char* nameTeleport(int color) {
	const char* names[] = {tr("blue"), tr("lime"), tr("pink")};
	static_assert(std::size(names) == kMaxTeleports);
	return names[color];
}

void openTeleports(Maze& maze, const Blueprint& blueprint) {
	for (const TeleportPlan& pair : blueprint.teleports) {
		if (pair.isWhole()) {
			maze.jumps.resize(maze.links.size(), -1);
			maze.jumps[pair.one] = pair.other;
			maze.jumps[pair.other] = pair.one;
		}
	}
}

bool fitsTeleport(const Blueprint& blueprint, int cell) {
	return !(blueprint.gravity && blueprint.layout.hasLink(cell, Down)) && !blueprint.layout.hasStair(cell);
}

void placeTeleports(Blueprint& blueprint, int count) {
	const Maze open = layoutWithoutSecrets(blueprint);
	Maze maze = open;
	for (const LockPlan& lock : blueprint.locks) {
		if (lock.hasDoor()) {
			setLink(maze, lock.cell, lock.direction, false); // lo que queda al otro lado, como si no se llegara
		}
	}
	const std::vector<int> fromStart = stepsFrom(maze, maze.start);
	std::vector<int> places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		const bool hasGuard = std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& guard) { return guard.cell == cell; });
		// Sin salida de verdad: delante de una puerta cerrada, se llevaría a quien viene con la llave.
		if (open.linkCount(cell) == 1 && fromStart[cell] >= kStartSteps && !hasGuard && !blueprint.isTaken(cell) && fitsTeleport(blueprint, cell)) {
			places.push_back(cell);
		}
	}
	Random random("teletransportes:" + blueprint.seed);
	int number = 0;
	while (number < std::min(count, kMaxTeleports) && !places.empty()) {
		const int one = places[random.below(static_cast<int>(places.size()))];
		std::erase(places, one);
		const std::vector<int> steps = stepsFrom(maze, one);
		std::vector<int> options;
		std::copy_if(places.begin(), places.end(), std::back_inserter(options), [&](int cell) { return steps[cell] >= kJumpSteps && steps[cell] < kUnreachable; });
		if (!options.empty()) {
			const int other = options[random.below(static_cast<int>(options.size()))];
			std::erase(places, other);
			blueprint.teleports[number++] = {one, other};
		}
	}
}

} // namespace meshmaze
