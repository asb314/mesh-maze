#include "core/ambush.h"

#include "core/random.h"

#include <algorithm>

namespace meshmaze {

namespace {

// A cuántos pasos del callejón está lo que lo abre, como mucho, y a cuántos del inicio queda el callejón, como poco.
constexpr int kTriggerSteps = 5;
constexpr int kStartSteps = 5;

// Todo lo que se puede coger, por orden de importancia.
std::vector<int> listPrizes(const Blueprint& blueprint) {
	std::vector<int> cells;
	for (const LockPlan& lock : blueprint.locks) {
		if (lock.hasDoor() && lock.hasKey()) {
			cells.push_back(lock.keyCell);
		}
	}
	for (const ItemPlan& item : blueprint.items) {
		if (item.kind == ItemKind::Idol) {
			cells.push_back(item.cell);
		}
	}
	cells.insert(cells.end(), blueprint.crystals.begin(), blueprint.crystals.end());
	for (const ItemPlan& item : blueprint.items) {
		if (item.kind != ItemKind::Idol && item.kind != ItemKind::Barrel) {
			cells.push_back(item.cell);
		}
	}
	return cells;
}

} // namespace

int triggerOf(const Blueprint& blueprint, const DoorPlan& wall) {
	const std::vector<int> steps = stepsFrom(blueprint.layout, wall.cell);
	const std::vector<int> beyond = stepsFrom(blueprint.layout, blueprint.layout.neighborOf(wall.cell, wall.direction));
	int trigger = -1;
	int nearest = kUnreachable;
	for (const int cell : listPrizes(blueprint)) {
		if (const int distance = std::min(steps[cell], beyond[cell]); distance < nearest) {
			nearest = distance;
			trigger = cell;
		}
	}
	return trigger;
}

void placeAmbushes(Blueprint& blueprint, int count) {
	const Maze maze = layoutWithoutSecrets(blueprint);
	const std::vector<int> fromStart = stepsFrom(maze, maze.start);
	const bool hasLocks = std::any_of(blueprint.locks.begin(), blueprint.locks.end(), [](const LockPlan& lock) { return lock.hasDoor(); });
	const auto isBait = [&](int cell) {
		const auto isKeyHere = [&](const LockPlan& lock) { return lock.keyCell == cell; };
		return hasLocks ? std::any_of(blueprint.locks.begin(), blueprint.locks.end(), isKeyHere)
						: std::find(blueprint.crystals.begin(), blueprint.crystals.end(), cell) != blueprint.crystals.end();
	};
	std::vector<DoorPlan> options;
	std::vector<int> homes; // el callejón de cada opción
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		const bool hasGuard = std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& guard) { return guard.cell == cell; });
		// Un solo paso, contando también los secretos, y sin nada dentro que haga falta.
		if (blueprint.layout.linkCount(cell) != 1 || fromStart[cell] < kStartSteps || fromStart[cell] == kUnreachable || hasGuard || blueprint.isTaken(cell) || blueprint.burning[cell]) {
			continue;
		}
		for (const int direction : {East, West, South, North}) {
			const bool hasWindow = blueprint.findWindow(cell, direction) != nullptr;
			if (hasWindow) {
				break; // se le vería esperar
			}
			if (!maze.hasLink(cell, direction) || blueprint.hasDoor(cell, direction)) {
				continue;
			}
			const DoorPlan wall = doorAt(maze, cell, direction, true, false, true);
			const int trigger = triggerOf(blueprint, wall);
			if (trigger >= 0 && isBait(trigger) && stepsFrom(maze, cell)[trigger] <= kTriggerSteps) {
				options.push_back(wall);
				homes.push_back(cell);
			}
		}
	}
	Random random("emboscadas:" + blueprint.seed);
	while (count > 0 && !options.empty() && blueprint.guards.size() < static_cast<std::size_t>(kMaxGuards)) {
		const int choice = random.below(static_cast<int>(options.size()));
		blueprint.doors.push_back(options[choice]);
		blueprint.guards.push_back({homes[choice], Patrol::Still});
		options.erase(options.begin() + choice);
		homes.erase(homes.begin() + choice);
		--count;
	}
}

} // namespace meshmaze
