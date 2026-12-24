#include "core/blueprint.h"

#include "core/blueprint_text.h"
#include "core/decor.h"
#include "core/lock.h"
#include "core/random.h"

#include <algorithm>

namespace meshmaze {

namespace {

// Un vigilante que va al azar no se aleja de su sitio más de estos pasos.
constexpr int kPatrolRange = 6;

// Los cristales van en callejones sin salida elegidos al azar: así hay motivo para explorarlos.
std::vector<int> placeCrystals(const Blueprint& blueprint, int count) {
	const Maze& maze = blueprint.layout;
	std::vector<int> deadEnds;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		const bool hasKey = std::any_of(blueprint.locks.begin(), blueprint.locks.end(), [&](const LockPlan& lock) {
			return lock.keyCell == cell;
		});
		if (maze.linkCount(cell) == 1 && cell != maze.start && cell != maze.exit && !hasKey) {
			deadEnds.push_back(cell);
		}
	}
	Random random("cristales:" + blueprint.seed);
	std::vector<int> crystals;
	while (static_cast<int>(crystals.size()) < count && !deadEnds.empty()) {
		const int choice = random.below(static_cast<int>(deadEnds.size()));
		crystals.push_back(deadEnds[choice]);
		deadEnds.erase(deadEnds.begin() + choice);
	}
	return crystals;
}

// Los vigilantes se reparten por el camino a la salida, a distancias parecidas.
std::vector<GuardPlan> placeGuards(const Maze& maze, int count) {
	std::vector<GuardPlan> guards;
	const std::vector<int> path = findPath(maze, maze.start, maze.exit);
	const int last = static_cast<int>(path.size()) - 1;
	int step = std::min(kSafeSteps + 1, last);
	for (int i = 0; i < count; ++i, ++step) {
		step = std::max(step, last * (i + 1) / (count + 1));
		if (step > last) {
			break; // un camino tan corto que no caben todos: dos en la misma celda no se pueden guardar
		}
		guards.push_back({path[step]});
	}
	return guards;
}

} // namespace

bool LockPlan::isAt(const Maze& maze, int fromCell, int fromDirection) const {
	const bool isHere = cell == fromCell && direction == fromDirection;
	const bool isBehind = cell == maze.neighborOf(fromCell, fromDirection) && direction == oppositeOf(fromDirection);
	return hasDoor() && (isHere || isBehind);
}

bool Blueprint::hasZones() const {
	return std::any_of(materials.begin(), materials.end(), [&](Material material) { return material != materials[0]; });
}

bool Blueprint::hasDark() const {
	return std::find(lights.begin(), lights.end(), Light::Dark) != lights.end();
}

std::vector<Prop> propsOf(const Blueprint& blueprint) {
	return blueprint.props ? *blueprint.props : placeProps(blueprint.layout, blueprint.materials, blueprint.seed);
}

std::vector<bool> patrolZone(const Blueprint& blueprint, const GuardPlan& guard) {
	const std::vector<int> fromStart = stepsFrom(blueprint.layout, blueprint.layout.start);
	const std::vector<int> fromHome = stepsFrom(blueprint.layout, guard.cell);
	std::vector<bool> zone(fromHome.size());
	for (std::size_t cell = 0; cell < zone.size(); ++cell) {
		zone[cell] = fromHome[cell] == 0 || (fromHome[cell] <= kPatrolRange && fromStart[cell] > kSafeSteps);
	}
	return zone;
}

bool isValidSize(const Cell& size) {
	return size[0] >= kMinSide && size[2] >= kMinSide && size[0] <= kMaxSide && size[2] <= kMaxSide && size[1] >= 1 &&
		   size[1] <= kMaxFloors && size[0] * size[1] * size[2] <= kMaxCells;
}

Blueprint createBlueprint(const Level& level) {
	Blueprint blueprint;
	if (level.drawing) {
		std::string error;
		blueprint = readBlueprint(level.drawing, error).value(); // las pruebas los leen todos
	}
	blueprint.name = level.name;
	blueprint.tip = level.tip;
	if (level.drawing) {
		blueprint.seed = level.id;
		return blueprint;
	}
	blueprint.seed = level.seed;
	blueprint.gravity = level.gravity;

	const Cell size = {level.size, level.size, level.size};
	Maze maze = generateMaze(size, level.seed, level.longCorridors);
	const std::vector<LockPlan> locks = placeLocks(maze, level.doors, level.seed);
	std::copy(locks.begin(), locks.end(), blueprint.locks.begin());
	if (level.guards > 0) {
		openLoops(maze, level.size * level.size, level.seed);
	}
	for (const LockPlan& lock : locks) {
		setLink(maze, lock.cell, lock.direction, true);
	}
	blueprint.layout = maze;
	blueprint.materials = paintCells(maze, level.material, level.seed);
	blueprint.lights = paintLights(maze, level.lighting, level.seed);
	blueprint.crystals = placeCrystals(blueprint, level.crystals);
	blueprint.guards = placeGuards(maze, level.guards);
	return blueprint;
}

Blueprint createEmptyBlueprint(const Cell& size) {
	Blueprint blueprint;
	blueprint.layout.size = size;
	blueprint.layout.links.assign(static_cast<std::size_t>(size[0]) * size[1] * size[2], 0);
	blueprint.layout.exit = blueprint.layout.cellCount() - 1;
	blueprint.materials.assign(blueprint.layout.links.size(), Material::Brick);
	blueprint.lights.assign(blueprint.layout.links.size(), Light::Lit);
	return blueprint;
}

} // namespace meshmaze
