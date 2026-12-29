#include "core/cell_height.h"

#include "core/raft.h"
#include "core/raised_floor.h"
#include "core/random.h"
#include "core/sign.h"

#include <algorithm>
#include <utility>

namespace meshmaze {

namespace {

constexpr int kCellsPerZone = 12; // en un laberinto al azar, una zona a otra altura por cada tantas celdas; con «mucho», dos
constexpr int kMostInZone = 5;	  // lo grande que es cada una, como mucho

// ¿Hay ahí, o pasa por ahí, un vigilante que no sabe agacharse?
bool hasBigGuard(const Blueprint& blueprint, int cell) {
	return std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& guard) {
		return guard.kind != GuardKind::Spider && (guard.cell == cell || std::find(guard.route.begin(), guard.route.end(), cell) != guard.route.end());
	});
}

// ¿Se puede pasar por ahí en los dos sentidos?
bool isOpenWay(const Blueprint& blueprint, int cell, int direction) {
	const Maze& maze = blueprint.layout;
	const int beyond = maze.neighborOf(cell, direction);
	const int rise = std::abs(maze.raiseAt(cell) - maze.raiseAt(beyond));
	const int squeeze = maze.squeezeBetween(cell, beyond);
	const bool isTight = squeeze == kCrouchSqueeze;
	return squeeze <= kCrouchSqueeze && (rise < 2 || (rise == 2 && !isTight)) && !(isTight && hasBigGuard(blueprint, cell) && hasBigGuard(blueprint, beyond));
}

// De un paso por el que no se cabe tiene la culpa el techo más bajo o, si no es cosa del techo, el suelo más alto.
bool isToBlame(const Blueprint& blueprint, int cell, bool isCeiling) {
	const Maze& maze = blueprint.layout;
	for (const int direction : kSideWays) {
		if (!maze.hasLink(cell, direction) || isOpenWay(blueprint, cell, direction)) {
			continue;
		}
		const int beyond = maze.neighborOf(cell, direction);
		const bool isTooHigh = std::abs(maze.raiseAt(cell) - maze.raiseAt(beyond)) > 2;
		const bool isTooLow = !isTooHigh && maze.dropAt(cell) + maze.dropAt(beyond) > 0;
		if (isCeiling ? isTooLow && maze.dropAt(cell) >= maze.dropAt(beyond) : !isTooLow && maze.raiseAt(cell) >= maze.raiseAt(beyond)) {
			return true;
		}
	}
	return false;
}

} // namespace

bool fitsHeights(const Blueprint& blueprint, int cell, int raise, int drop) {
	const Maze& maze = blueprint.layout;
	const auto anySide = [&](const auto& test) { return std::any_of(std::begin(kSideWays), std::end(kSideWays), test); };
	if ((raise * kRaiseStep > kWindowLow || 1 - drop * kRaiseStep < kWindowHigh) && anySide([&](int side) { return blueprint.findWindow(cell, side) != nullptr; })) {
		return false; // la taparía
	}
	const bool isTight = !maze.opensHall(cell, Up) && raise + drop >= kCrouchSqueeze;
	if (raise < kTallestRaise && !isTight) {
		return true;
	}
	if (blueprint.materials[cell] == Material::OpenAir || isSwept(blueprint, cell) || anySide([&](int side) { return findSign(blueprint, cell, side) != nullptr; })) {
		return false;
	}
	return !isTight || (raise + drop == kCrouchSqueeze && isClear(blueprint, cell) && !maze.hasLink(cell, Down) && !hasBigGuard(blueprint, cell));
}

bool fitsDrop(const Blueprint& blueprint, int cell, int drop) {
	const Maze& maze = blueprint.layout;
	const auto isTall = [&](int at) { return maze.isInStair(at) || blueprint.isInShaft(at); };
	const bool isOutdoors = blueprint.materials[cell] == Material::Field || blueprint.materials[cell] == Material::OpenAir;
	const bool isOpen = isOutdoors || isTall(cell) || maze.hasLink(cell, Up) || maze.opensHall(cell, Up);
	const bool isBusy = blueprint.lows[cell] || blueprint.crushers[cell] || isDeep(blueprint.waters[cell]) || blueprint.hasTeleport(cell) || findRaft(blueprint, cell);
	if (!blueprint.gravity || !maze.isInUse(cell) || isOpen || isBusy || (maze.hasLink(cell, Down) && drop > 1)) {
		return false;
	}
	if (std::any_of(std::begin(kSideWays), std::end(kSideWays), [&](int side) { return maze.hasLink(cell, side) && isTall(maze.neighborOf(cell, side)); })) {
		return false;
	}
	const bool hasTallThing = std::any_of(blueprint.items.begin(), blueprint.items.end(), [&](const ItemPlan& item) {
		return item.cell == cell && (item.kind == ItemKind::Fountain || item.kind == ItemKind::Camera || item.kind == ItemKind::Cable);
	});
	return !hasTallThing && fitsHeights(blueprint, cell, maze.raiseAt(cell), drop);
}

void setDrop(Maze& maze, int cell, int drop) {
	if (drop > 0) {
		maze.drops.resize(maze.links.size(), 0);
	}
	if (!maze.drops.empty()) {
		maze.drops[cell] = static_cast<std::uint8_t>(drop);
	}
	if (std::all_of(maze.drops.begin(), maze.drops.end(), [](std::uint8_t one) { return one == 0; })) {
		maze.drops.clear(); // así dos planos sin ninguno son iguales
	}
}

bool hasOpenWays(const Blueprint& blueprint, int cell) {
	return std::all_of(std::begin(kSideWays), std::end(kSideWays), [&](int side) { return !blueprint.layout.hasLink(cell, side) || isOpenWay(blueprint, cell, side); });
}

void settleHeights(Blueprint& blueprint) {
	Maze& maze = blueprint.layout;
	bool hasChanged = !maze.raises.empty() || !maze.drops.empty();
	while (hasChanged) { // cada vuelta quita algún escalón, así que acaba
		hasChanged = false;
		for (int cell = 0; cell < maze.cellCount(); ++cell) {
			for (int drop = maze.dropAt(cell); drop > 0 && (!fitsDrop(blueprint, cell, drop) || isToBlame(blueprint, cell, true)); hasChanged = true) {
				setDrop(maze, cell, --drop);
			}
			for (int raise = maze.raiseAt(cell); raise > 0 && (!fitsRaise(blueprint, cell, raise) || isToBlame(blueprint, cell, false)); hasChanged = true) {
				setRaise(maze, cell, --raise);
			}
		}
	}
}

namespace {

// ¿Se pasa bien de esa celda a las de al lado? Al pie de una escalera de mano, o al salir de ella, ni se salta ni se agacha uno con facilidad.
bool hasEasyWays(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const auto hasLadder = [&](int at) { return maze.hasLink(at, Up) || maze.hasLink(at, Down); };
	return hasOpenWays(blueprint, cell) && std::all_of(std::begin(kSideWays), std::end(kSideWays), [&](int side) {
		const int beyond = maze.hasLink(cell, side) ? maze.neighborOf(cell, side) : cell;
		return (!hasLadder(cell) && !hasLadder(beyond)) || (std::abs(maze.raiseAt(cell) - maze.raiseAt(beyond)) < 2 && std::max(maze.dropAt(cell), maze.dropAt(beyond)) < 2 && maze.squeezeBetween(cell, beyond) < kCrouchSqueeze);
	});
}

} // namespace

void placeHeights(Blueprint& blueprint, int amount, const std::string& seed) {
	if (amount <= 0 || !blueprint.gravity) {
		return;
	}
	// Lo que sube el suelo y lo que baja el techo. Con «un poco», solo las primeras: se cabe de pie, y no hay que saltar.
	constexpr std::pair<int, int> kHeights[] = {{1, 0}, {0, 1}, {0, 2}, {1, 1}, {2, 0}, {0, 3}, {1, 2}, {2, 1}, {3, 0}};
	constexpr int kEasy = 4;
	Maze& maze = blueprint.layout;
	Random random("alturas:" + seed);
	const int zones = std::max(1, maze.cellCount() * amount / kCellsPerZone);
	for (int number = 0; number < zones; ++number) {
		std::vector<int> zone = {random.below(maze.cellCount())};
		const auto [raise, drop] = kHeights[random.below(amount < 2 ? kEasy : static_cast<int>(std::size(kHeights)))];
		const int size = 1 + random.below(kMostInZone);
		for (std::size_t i = 0; i < zone.size(); ++i) {
			const int cell = zone[i];
			if (maze.raiseAt(cell) > 0 || maze.dropAt(cell) > 0) {
				continue; // ya es de otra zona
			}
			// Si no cabe tanto, algo menos.
			for (int up = raise; up > 0 && maze.raiseAt(cell) == 0; --up) {
				setRaise(maze, cell, up);
				setRaise(maze, cell, fitsRaise(blueprint, cell, up) && hasEasyWays(blueprint, cell) ? up : 0);
			}
			for (int down = drop; down > 0 && maze.dropAt(cell) == 0; --down) {
				setDrop(maze, cell, down);
				setDrop(maze, cell, fitsDrop(blueprint, cell, down) && hasEasyWays(blueprint, cell) ? down : 0);
			}
			for (const int side : kSideWays) {
				const int beyond = maze.hasLink(cell, side) ? maze.neighborOf(cell, side) : -1;
				if (beyond >= 0 && static_cast<int>(zone.size()) < size && std::find(zone.begin(), zone.end(), beyond) == zone.end()) {
					zone.push_back(beyond);
				}
			}
		}
	}
}

std::vector<Panel> listDropPanels(const Maze& layout, const std::vector<std::uint8_t>& airs) {
	constexpr double kInset = 0.02; // lo que se mete el canto hacia dentro: en el borde puede haber una puerta
	std::vector<Panel> panels;
	for (int cell = 0; cell < layout.cellCount() && !layout.drops.empty(); ++cell) {
		if (layout.dropAt(cell) == 0) {
			continue;
		}
		const double height = layout.ceilingOf(cell);
		panels.push_back(panelAt(layout, cell, Up));
		panels.back().shift = height - 1;
		for (const int side : kSideWays) {
			const int beyond = layout.neighborOf(cell, side);
			const double high = beyond >= 0 ? layout.ceilingOf(beyond) : 1;
			const bool isOpen = layout.hasLink(cell, side) || (!airs.empty() && (airs[cell] >> side & 1) != 0);
			if (isOpen && high > height) {
				Panel edge = panelAt(layout, cell, side);
				const int upward = edge.axis == 0 ? 0 : 1; // de los otros dos ejes, el vertical
				edge.from[upward] = height;
				edge.to[upward] = high;
				edge.shift = -signOf(side) * kInset;
				panels.push_back(edge);
			}
		}
	}
	return panels;
}

} // namespace meshmaze
