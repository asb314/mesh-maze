#include "core/ambush.h"

#include "core/random.h"
#include "core/teleport.h"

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
		if (item.kind != ItemKind::Idol && item.kind != ItemKind::Barrel && item.kind != ItemKind::Fountain && item.kind != ItemKind::Camera && item.kind != ItemKind::Cable) {
			cells.push_back(item.cell);
		}
	}
	if (blueprint.flashlight >= 0) {
		cells.push_back(blueprint.flashlight);
	}
	return cells;
}

// ¿Se puede terminar sin volver a pasar por delante de quien espera en `home`, una vez cogido lo que hay en `trigger`? Entre
// puertas de color no hay rodeos: junto al único camino, no dejaría pasar.
bool canAvoid(const Blueprint& blueprint, const Maze& maze, int home, int trigger) {
	Maze hidden = maze; // sin las celdas que ve desde ahí
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (hidden.hasLink(cell, direction) && canSee(maze, blueprint.gravity, home, cell)) {
				setLink(hidden, cell, direction, false);
			}
		}
	}
	const std::vector<int> steps = stepsFrom(hidden, maze.start);
	return steps[maze.exit] < kUnreachable && std::all_of(blueprint.locks.begin(), blueprint.locks.end(), [&](const LockPlan& lock) {
			   return !lock.hasDoor() || lock.keyCell == trigger || steps[lock.keyCell] < kUnreachable;
		   });
}

} // namespace

int triggerOf(const Blueprint& blueprint, const DoorPlan& wall) {
	const std::vector<int> steps = stepsFrom(blueprint.layout, wall.cell);
	const std::vector<int> beyond = stepsFrom(blueprint.layout, blueprint.layout.neighborOf(wall.cell, wall.direction));
	Maze closed = blueprint.layout; // lo que quede encerrado detrás no puede abrirla
	setLink(closed, wall.cell, wall.direction, false);
	openTeleports(closed, blueprint);
	const std::vector<int> fromStart = stepsFrom(closed, closed.start);
	int trigger = -1;
	int nearest = kUnreachable;
	for (const int cell : listPrizes(blueprint)) {
		const int distance = std::min(steps[cell], beyond[cell]);
		if (distance < nearest && fromStart[cell] < kUnreachable) {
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
		const auto hasWindow = [&](int direction) { return blueprint.findWindow(cell, direction) != nullptr; };
		if (hasWindow(East) || hasWindow(West) || hasWindow(South) || hasWindow(North)) {
			continue; // se le vería esperar
		}
		for (const int direction : {East, West, South, North}) {
			if (!maze.hasLink(cell, direction) || blueprint.hasDoor(cell, direction)) {
				continue;
			}
			const DoorPlan wall = doorAt(maze, cell, direction, true, false, true);
			const int trigger = triggerOf(blueprint, wall);
			if (trigger >= 0 && isBait(trigger) && stepsFrom(maze, cell)[trigger] <= kTriggerSteps &&
				(!hasLocks || canAvoid(blueprint, maze, cell, trigger))) {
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
