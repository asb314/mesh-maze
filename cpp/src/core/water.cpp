#include "core/water.h"

#include "core/random.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr int kStartSteps = 3; // los que hay, como poco, del inicio al agua
constexpr int kMostCells = 8;  // las celdas de un rincón inundado, como mucho
constexpr int kMostPond = 5;   // las de un estanque
constexpr int kMostSlime = 2;  // y las de uno tóxico

// Las celdas que se inundarían con esa: por los lados y hacia abajo, hasta donde llegue el agua.
std::vector<int> listPool(const Maze& maze, int cell) {
	std::vector<int> pool = {cell};
	for (std::size_t i = 0; i < pool.size() && static_cast<int>(pool.size()) <= kMostCells; ++i) {
		for (const int direction : {East, West, Down, South, North}) {
			const int beyond = maze.hasLink(pool[i], direction) ? maze.neighborOf(pool[i], direction) : -1;
			if (beyond >= 0 && std::find(pool.begin(), pool.end(), beyond) == pool.end()) {
				pool.push_back(beyond);
			}
		}
	}
	std::sort(pool.begin(), pool.end());
	return pool;
}

// ¿Hay en esa celda algo que no puede estar bajo el agua?
bool hasDryThing(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const auto isHere = [&](const auto& thing) { return thing.cell == cell; };
	const auto isBeside = [&](const auto& thing) { return thing.cell == cell || maze.neighborOf(thing.cell, thing.direction) == cell; };
	return cell == maze.exit || blueprint.hasTeleport(cell) ||
		   std::any_of(blueprint.guards.begin(), blueprint.guards.end(), isHere) ||
		   std::any_of(blueprint.items.begin(), blueprint.items.end(), [&](const ItemPlan& item) { return item.cell == cell && (item.kind == ItemKind::Barrel || item.kind == ItemKind::Friend); }) ||
		   std::any_of(blueprint.doors.begin(), blueprint.doors.end(), isBeside) || std::any_of(blueprint.traps.begin(), blueprint.traps.end(), isBeside) ||
		   std::any_of(blueprint.locks.begin(), blueprint.locks.end(), [&](const LockPlan& lock) { return lock.hasDoor() && isBeside(lock); });
}

} // namespace

bool fitsWater(const Blueprint& blueprint, int cell, Water water) {
	const int below = blueprint.layout.neighborOf(cell, Down);
	const bool fits = cell != blueprint.layout.start && !blueprint.burning[cell] && !blueprint.hasLift(cell) && (below < 0 || !blueprint.hasLift(below));
	return fits && (!isShallow(water) || (blueprint.gravity && !blueprint.layout.hasLink(cell, Down) && !blueprint.hasTeleport(cell)));
}

int findSpill(const Blueprint& blueprint) {
	const Maze& maze = blueprint.layout;
	for (int cell = 0; cell < maze.cellCount() && blueprint.gravity; ++cell) {
		for (const int direction : {East, West, Down, South, North}) {
			if (isDeep(blueprint.waters[cell]) && maze.hasLink(cell, direction) && !isDeep(blueprint.waters[maze.neighborOf(cell, direction)])) {
				return cell;
			}
		}
	}
	return -1;
}

void closeWater(Maze& maze, const Blueprint& blueprint) {
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (isDeep(blueprint.waters[cell]) && maze.hasLink(cell, direction)) {
				setLink(maze, cell, direction, false);
			}
		}
	}
}

void placeWater(Blueprint& blueprint, int count) {
	const Maze& maze = blueprint.layout;
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	const auto canFlood = [&](int cell) {
		return steps[cell] >= kStartSteps && steps[cell] < kUnreachable && blueprint.waters[cell] == Water::None && fitsWater(blueprint, cell, Water::Deep) && !hasDryThing(blueprint, cell);
	};
	std::vector<std::vector<int>> pools;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		const std::vector<int> pool = listPool(maze, cell);
		const bool isNew = std::find(pools.begin(), pools.end(), pool) == pools.end();
		if (isNew && pool.size() > 1 && static_cast<int>(pool.size()) <= kMostCells && std::all_of(pool.begin(), pool.end(), canFlood)) {
			pools.push_back(pool);
		}
	}
	Random random("agua:" + blueprint.seed);
	for (int number = 0; number < count && !pools.empty(); ++number) {
		const std::vector<int> pool = pools[random.below(static_cast<int>(pools.size()))];
		for (const int cell : pool) {
			blueprint.waters[cell] = Water::Deep;
		}
		std::erase_if(pools, [&](const std::vector<int>& other) { return !std::all_of(other.begin(), other.end(), canFlood); });
	}
}

void placePonds(Blueprint& blueprint, int count, Water kind) {
	const Maze& maze = blueprint.layout;
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	// Ni pegados a otra agua: se juntarían.
	const auto isBesideWater = [&](int cell) {
		const auto isWet = [&](int direction) { return maze.hasLink(cell, direction) && blueprint.waters[maze.neighborOf(cell, direction)] != Water::None; };
		return isWet(East) || isWet(West) || isWet(Up) || isWet(South) || isWet(North);
	};
	const auto canFill = [&](int cell) {
		return steps[cell] >= kStartSteps && steps[cell] < kUnreachable && cell != blueprint.secretExit && blueprint.waters[cell] == Water::None && fitsWater(blueprint, cell, kind) && !isBesideWater(cell) && !hasDryThing(blueprint, cell) && !(isToxic(kind) && blueprint.isTaken(cell));
	};
	std::vector<int> places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (canFill(cell)) {
			places.push_back(cell);
		}
	}
	Random random((isToxic(kind) ? "tóxica:" : "estanques:") + blueprint.seed);
	for (int number = 0; number < count && !places.empty(); ++number) {
		// Empieza en una celda y crece hacia las de al lado.
		std::vector<int> pond = {places[random.below(static_cast<int>(places.size()))]};
		const int size = isToxic(kind) ? kMostSlime : 2 + random.below(kMostPond - 1);
		while (static_cast<int>(pond.size()) < size) {
			std::vector<int> beside;
			for (const int cell : pond) {
				for (const int direction : {East, West, South, North}) {
					const int beyond = maze.hasLink(cell, direction) ? maze.neighborOf(cell, direction) : -1;
					if (beyond >= 0 && canFill(beyond) && std::find(pond.begin(), pond.end(), beyond) == pond.end()) {
						beside.push_back(beyond);
					}
				}
			}
			if (beside.empty()) {
				break;
			}
			pond.push_back(beside[random.below(static_cast<int>(beside.size()))]);
		}
		for (const int cell : pond) {
			blueprint.waters[cell] = kind;
		}
		std::erase_if(places, [&](int cell) { return !canFill(cell); });
	}
}

} // namespace meshmaze
