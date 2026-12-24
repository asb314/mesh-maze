#include "core/blueprint_check.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr const char* kColors[] = {"violeta", "naranja", "blanca"};
static_assert(std::size(kColors) == kMaxDoors);

// A qué distancia está cada celda, cogiendo por el camino todas las llaves que se pueda. Las puertas que
// siguen cerradas al final se quedan en `maze` como pared.
std::vector<int> stepsWithKeys(const Blueprint& blueprint, Maze& maze) {
	std::array<bool, kMaxDoors> isOpen = {};
	for (const LockPlan& lock : blueprint.locks) {
		if (lock.hasDoor()) {
			setLink(maze, lock.cell, lock.direction, false);
		}
	}
	while (true) {
		const std::vector<int> steps = stepsFrom(maze, maze.start);
		bool hasChanged = false;
		for (int color = 0; color < kMaxDoors; ++color) {
			const LockPlan& lock = blueprint.locks[color];
			if (!isOpen[color] && lock.hasDoor() && lock.hasKey() && steps[lock.keyCell] < kUnreachable) {
				isOpen[color] = true;
				hasChanged = true;
				setLink(maze, lock.cell, lock.direction, true);
			}
		}
		if (!hasChanged) {
			return steps;
		}
	}
}

// ¿Se llega a la salida sin pasar por esa celda?
bool canAvoid(Maze maze, int cell) {
	for (int direction = 0; direction < kDirectionCount; ++direction) {
		if (maze.hasLink(cell, direction)) {
			setLink(maze, cell, direction, false);
		}
	}
	return !findPath(maze, maze.start, maze.exit).empty();
}

} // namespace

std::vector<Problem> checkBlueprint(const Blueprint& blueprint) {
	std::vector<Problem> serious;
	std::vector<Problem> minor;
	const Maze& layout = blueprint.layout;
	const std::vector<int> steps = stepsFrom(layout, layout.start);
	Maze withKeys = layout;
	const std::vector<int> reachable = stepsWithKeys(blueprint, withKeys);

	if (layout.start == layout.exit) {
		serious.push_back({true, "El inicio y la salida están en la misma celda", layout.start});
	} else if (steps[layout.exit] == kUnreachable) {
		serious.push_back({true, "No hay camino del inicio a la salida", layout.exit});
	}

	for (int color = 0; color < kMaxDoors; ++color) {
		const LockPlan& lock = blueprint.locks[color];
		const std::string name = kColors[color];
		if (lock.hasDoor() && !lock.hasKey()) {
			serious.push_back({true, "A la puerta " + name + " le falta su llave", lock.cell});
		} else if (!lock.hasDoor() && lock.hasKey()) {
			minor.push_back({false, "La llave " + name + " no abre ninguna puerta", lock.keyCell});
		} else if (lock.hasDoor() && reachable[lock.keyCell] == kUnreachable) {
			// Si impide terminar es grave; si no, solo sobra.
			const bool isNeeded = reachable[layout.exit] == kUnreachable;
			(isNeeded ? serious : minor).push_back({isNeeded, "No se puede llegar a la llave " + name, lock.keyCell});
		}
	}

	const auto lost = std::count_if(blueprint.crystals.begin(), blueprint.crystals.end(), [&](int cell) {
		return reachable[cell] == kUnreachable;
	});
	if (lost > 0) {
		const int cell = *std::find_if(blueprint.crystals.begin(), blueprint.crystals.end(), [&](int crystal) {
			return reachable[crystal] == kUnreachable;
		});
		minor.push_back({false, lost == 1 ? "Hay un cristal al que no se llega" : "Hay " + std::to_string(lost) + " cristales a los que no se llega", cell});
	}

	for (std::size_t i = 0; i < blueprint.guards.size(); ++i) {
		const GuardPlan& guard = blueprint.guards[i];
		const std::string name = "El vigilante " + std::to_string(i + 1);
		if (guard.cell == layout.start) {
			serious.push_back({true, name + " está en el inicio", guard.cell});
			continue;
		}
		if (steps[guard.cell] <= 2) {
			minor.push_back({false, name + " está pegado al inicio", guard.cell});
		}
		if (guard.patrol == Patrol::Still && steps[layout.exit] < kUnreachable && guard.cell != layout.exit && !canAvoid(layout, guard.cell)) {
			minor.push_back({false, name + " no se mueve del único camino a la salida", guard.cell});
		}
		if (guard.patrol == Patrol::Route) {
			const std::vector<int> fromHome = stepsFrom(layout, guard.cell);
			const auto isLost = [&](int cell) { return fromHome[cell] == kUnreachable; };
			const auto point = std::find_if(guard.route.begin(), guard.route.end(), isLost);
			if (guard.route.empty()) {
				minor.push_back({false, name + " no tiene puntos en su ronda", guard.cell});
			} else if (point != guard.route.end()) {
				minor.push_back({false, name + " no puede llegar a un punto de su ronda", *point});
			}
		}
	}
	serious.insert(serious.end(), minor.begin(), minor.end());
	return serious;
}

bool isPlayable(const Blueprint& blueprint) {
	const std::vector<Problem> problems = checkBlueprint(blueprint);
	return problems.empty() || !problems[0].isSerious;
}

} // namespace meshmaze
