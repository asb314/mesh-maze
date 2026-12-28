#include "core/low_passage.h"

#include "core/random.h"
#include "core/trap.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr int kStartSteps = 3; // los que hay, como poco, del inicio al primero
constexpr int kMostCells = 3;  // lo largo que es cada uno, como mucho
constexpr double kInset = 0.02; // lo que se mete hacia dentro la pared de la boca: en el borde puede haber una puerta

} // namespace

bool fitsLow(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const bool isSpecial = cell == maze.start || cell == maze.exit || cell == blueprint.secretExit || cell == blueprint.flashlight || blueprint.hasTeleport(cell);
	const bool isOutdoors = blueprint.materials[cell] == Material::Field || blueprint.materials[cell] == Material::OpenAir;
	if (!blueprint.gravity || isSpecial || isOutdoors || maze.linkCount(cell) == 0 || maze.hasLink(cell, Up) || maze.hasLink(cell, Down) || blueprint.crushers[cell] || blueprint.waters[cell] != Water::None) {
		return false;
	}
	for (const int direction : {East, West, South, North}) {
		if (blueprint.findWindow(cell, direction)) {
			return false;
		}
	}
	const bool isSwept = std::any_of(blueprint.traps.begin(), blueprint.traps.end(), [&](const TrapPlan& trap) {
		const std::vector<int> line = listTrapLine(maze, trap.cell, trap.direction);
		return std::find(line.begin(), line.end(), cell) != line.end();
	});
	const bool hasGuard = std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& guard) {
		return guard.kind != GuardKind::Spider && (guard.cell == cell || std::find(guard.route.begin(), guard.route.end(), cell) != guard.route.end());
	});
	const bool hasLever = std::any_of(blueprint.locks.begin(), blueprint.locks.end(), [&](const LockPlan& lock) { return lock.isLever && lock.keyCell == cell; });
	const bool hasItem = std::any_of(blueprint.items.begin(), blueprint.items.end(), [&](const ItemPlan& item) { return item.cell == cell; });
	return !isSwept && !hasGuard && !hasLever && !hasItem;
}

void markLows(Maze& maze, const Blueprint& blueprint) {
	if (blueprint.gravity && blueprint.hasLows()) {
		maze.lows = blueprint.lows;
	}
}

Vec3 middleOf(const Maze& maze, int cell) {
	return centerOf(maze.cellOf(cell)) - Vec3{0, maze.isLow(cell) ? kLowDrop : 0, 0};
}

void closeLows(Maze& maze, const Blueprint& blueprint) {
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (blueprint.lows[cell] && maze.hasLink(cell, direction)) {
				setLink(maze, cell, direction, false);
			}
		}
	}
}

std::vector<Panel> listLowPanels(const Maze& layout) {
	std::vector<Panel> panels;
	for (int cell = 0; cell < layout.cellCount(); ++cell) {
		if (!layout.isLow(cell)) {
			continue;
		}
		panels.push_back(panelAt(layout, cell, Up));
		panels.back().shift = kLowHeight - 1;
		for (const int direction : {East, West, South, North}) {
			if (layout.hasLink(cell, direction) && !layout.isLow(layout.neighborOf(cell, direction))) {
				Panel wall = panelAt(layout, cell, direction);
				wall.from[wall.axis == 0 ? 0 : 1] = kLowHeight; // en las paredes de eje x, la primera medida es la altura; en las de eje z, la segunda
				wall.shift = -signOf(direction) * kInset;
				panels.push_back(wall);
			}
		}
	}
	return panels;
}

void placeLows(Blueprint& blueprint, int count) {
	const Maze& maze = blueprint.layout;
	const std::vector<int> steps = stepsFrom(layoutWithoutSecrets(blueprint), maze.start);
	const auto isBesideLow = [&](int cell) {
		const auto leadsToLow = [&](int direction) { return maze.hasLink(cell, direction) && blueprint.lows[maze.neighborOf(cell, direction)]; };
		return leadsToLow(East) || leadsToLow(West) || leadsToLow(South) || leadsToLow(North);
	};
	const auto fits = [&](int cell) {
		return maze.linkCount(cell) == 2 && steps[cell] >= kStartSteps && steps[cell] < kUnreachable && !blueprint.lows[cell] && !blueprint.isTaken(cell) && fitsLow(blueprint, cell);
	};
	std::vector<int> places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (fits(cell)) {
			places.push_back(cell);
		}
	}
	Random random("pasadizos:" + blueprint.seed);
	for (int number = 0; number < count && !places.empty(); ++number) {
		// Empieza en una celda y sigue por el pasillo, hacia un lado y hacia el otro.
		std::vector<int> passage = {places[random.below(static_cast<int>(places.size()))]};
		const int size = 1 + random.below(kMostCells);
		for (std::size_t i = 0; i < passage.size(); ++i) {
			for (const int direction : {East, West, South, North}) {
				const int beyond = maze.hasLink(passage[i], direction) ? maze.neighborOf(passage[i], direction) : -1;
				const bool isNew = beyond >= 0 && std::find(passage.begin(), passage.end(), beyond) == passage.end();
				if (isNew && static_cast<int>(passage.size()) < size && fits(beyond) && !isBesideLow(beyond)) {
					passage.push_back(beyond);
				}
			}
		}
		for (const int cell : passage) {
			blueprint.lows[cell] = true;
		}
		std::erase_if(places, [&](int cell) { return !fits(cell) || isBesideLow(cell); }); // dos seguidos serían uno muy largo
	}
}

} // namespace meshmaze
