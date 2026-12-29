#include "core/arena.h"

#include "core/arena_drawings.h"
#include "core/blueprint_text.h"
#include "core/decor.h"
#include "core/door.h"
#include "core/fountain.h"
#include "core/lift.h"
#include "core/random.h"
#include "core/teleport.h"
#include "core/water.h"
#include "core/window.h"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace meshmaze {

namespace {

constexpr int kCellsPerBatch = 24; // por cada tantas celdas libres se reparten algunas cosas más
constexpr int kCellsPerBarrel = 14;
constexpr std::size_t kFewestSpots = 8; // el doble de las que juegan, como mucho

// Las celdas a las que se llega y en las que se puede estar quieto. Con `isEmpty`, solo las que no tienen nada.
std::vector<int> listPlaces(const Blueprint& blueprint, bool isEmpty = true) {
	Maze maze = layoutWithoutSecrets(blueprint);
	openTeleports(maze, blueprint);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	std::vector<int> places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		const bool isDangerous = blueprint.burning[cell] || blueprint.crushers[cell] || blueprint.gases[cell] != Gas::None || isDeep(blueprint.waters[cell]) || isToxic(blueprint.waters[cell]);
		const bool isBusy = isEmpty ? blueprint.isTaken(cell) : std::any_of(blueprint.items.begin(), blueprint.items.end(), [&](const ItemPlan& item) { return item.kind == ItemKind::Barrel && item.cell == cell; });
		if (steps[cell] < kUnreachable && !isDangerous && !isBusy && !blueprint.hasTeleport(cell) && !blueprint.hasLift(cell)) {
			places.push_back(cell);
		}
	}
	return places;
}

// Reparte las armas, la munición y lo que cura. La primera, la mejor, en medio de todo; cada una de las siguientes, lo más lejos que se pueda
// de lo que ya hay.
void equip(Blueprint& blueprint) {
	Maze maze = layoutWithoutSecrets(blueprint);
	openTeleports(maze, blueprint);
	std::vector<int> places = listPlaces(blueprint);
	const int extra = static_cast<int>(places.size()) / kCellsPerBatch;
	std::vector<ItemKind> kinds = {ItemKind::Launcher, ItemKind::Shotgun, ItemKind::Plasma, ItemKind::Medikit, ItemKind::Ammo, ItemKind::Armor, ItemKind::Axe, ItemKind::Medikit, ItemKind::Ammo};
	for (int i = 0; i < extra; ++i) {
		const ItemKind more[] = {ItemKind::Ammo, ItemKind::Medikit, i % 2 == 0 ? ItemKind::Shotgun : ItemKind::Plasma};
		kinds.insert(kinds.end(), std::begin(more), std::end(more));
	}
	if (extra > 1) {
		kinds.push_back(ItemKind::Heart);
		kinds.push_back(ItemKind::Strength);
	}
	kinds.insert(kinds.end(), {ItemKind::DoubleShotgun, ItemKind::Pistols, ItemKind::Knife, ItemKind::Rifle, ItemKind::Grenades, ItemKind::SmokeBombs}); // al final: lo demás se queda donde siempre
	std::vector<int> nearest(maze.links.size(), kUnreachable); // de cada celda, lo que hay hasta la cosa más cercana
	for (const ItemKind kind : kinds) {
		if (places.empty()) {
			return;
		}
		const auto measure = [&](int cell) {
			const std::vector<int> steps = stepsFrom(maze, cell);
			int farthest = 0;
			for (const int other : places) {
				farthest = std::max(farthest, steps[other]);
			}
			return farthest;
		};
		const bool isFirst = kind == kinds.front();
		const auto place = isFirst ? std::min_element(places.begin(), places.end(), [&](int one, int other) { return measure(one) < measure(other); })
								   : std::max_element(places.begin(), places.end(), [&](int one, int other) { return nearest[one] < nearest[other]; });
		const std::vector<int> steps = stepsFrom(maze, *place);
		for (std::size_t cell = 0; cell < nearest.size(); ++cell) {
			nearest[cell] = std::min(nearest[cell], steps[cell]);
		}
		blueprint.items.push_back({kind, *place});
		places.erase(place);
	}
}

// Une unas cuantas celdas en una plaza de dos por dos.
void openSquare(Maze& maze, const Cell& corner) {
	const auto at = [&](int x, int z) { return maze.indexOf({corner[0] + x, corner[1], corner[2] + z}); };
	setLink(maze, at(0, 0), East, true);
	setLink(maze, at(0, 1), East, true);
	setLink(maze, at(0, 0), South, true);
	setLink(maze, at(1, 0), South, true);
}

// Abre otra salida en cada callejón. Si puede ser, hacia otro callejón: de una vez se quitan dos.
void openDeadEnds(Maze& maze, Random& random) {
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (maze.linkCount(cell) != 1) {
			continue;
		}
		std::vector<int> options;
		std::vector<int> best;
		for (const int direction : {East, West, South, North}) {
			if (const int neighbor = maze.neighborOf(cell, direction); neighbor >= 0 && !maze.hasLink(cell, direction)) {
				options.push_back(direction);
				if (maze.linkCount(neighbor) == 1) {
					best.push_back(direction);
				}
			}
		}
		const std::vector<int>& choices = best.empty() ? options : best;
		setLink(maze, cell, choices[random.below(static_cast<int>(choices.size()))], true);
	}
}

// Sube de cada planta a la siguiente por unos cuantos sitios, separados.
void joinFloors(Maze& maze, int count, Random& random) {
	for (int floor = 0; floor + 1 < maze.size[1]; ++floor) {
		std::vector<int> cells;
		for (int cell = 0; cell < maze.cellCount(); ++cell) {
			if (maze.cellOf(cell)[1] == floor && !maze.hasLink(cell, Down)) { // una trampilla encima de otra sería un pozo
				cells.push_back(cell);
			}
		}
		for (int left = count; left > 0 && !cells.empty(); --left) {
			const int chosen = cells[random.below(static_cast<int>(cells.size()))];
			setLink(maze, chosen, Up, true);
			const Cell here = maze.cellOf(chosen);
			std::erase_if(cells, [&](int cell) {
				const Cell there = maze.cellOf(cell);
				return std::abs(there[0] - here[0]) + std::abs(there[2] - here[2]) < 3;
			});
		}
	}
}

// Una pareja de teletransportes, en los dos sitios más alejados entre sí de unos cuantos al azar.
void joinFarApart(Blueprint& blueprint, Random& random) {
	std::vector<int> places = listPlaces(blueprint);
	std::erase_if(places, [&](int cell) { return !fitsTeleport(blueprint, cell); });
	TeleportPlan best;
	int farthest = 0;
	for (int attempt = 0; attempt < 12 && places.size() > 1; ++attempt) {
		const int one = places[random.below(static_cast<int>(places.size()))];
		const int other = places[random.below(static_cast<int>(places.size()))];
		if (const int steps = stepsFrom(blueprint.layout, one)[other]; steps > farthest && steps < kUnreachable) {
			farthest = steps;
			best = {one, other};
		}
	}
	blueprint.teleports[0] = best;
}

} // namespace

const char* const kPlainArenaTip = "Everybody against everybody! What you pick up comes back after a while";

const std::vector<Arena>& listArenas() {
	static const std::vector<Arena> arenas = {
		{"ring", "The ring", "The rocket launcher is in the middle, and everybody goes for it", kRingDrawing},
		{"rooftop", "The rooftop", "Rooms below, a rooftop above, and two lifts and two ladders between them", kRooftopDrawing},
		{"baths", "The baths", "The best things are in the pool. You are slow in it, and the middle is toxic", kBathsDrawing},
		{"foundry", "The foundry", "The rocket launcher lies between two crushers, and there is a walkway above", kFoundryDrawing},
		{"orbit", "In orbit", "No weight: they can come at you from all six sides", kOrbitDrawing},
	};
	return arenas;
}

Blueprint createArena(const Arena& arena) {
	std::string error;
	Blueprint blueprint = readBlueprint(arena.drawing, error).value(); // las pruebas las leen todas
	blueprint.name = arena.name;
	blueprint.seed = arena.id;
	blueprint = arenaOf(blueprint);
	blueprint.tip = arena.tip;
	return blueprint;
}

Blueprint createRandomArena(ArenaSize size, const std::string& seed) {
	Random random("arena:" + seed);
	const bool hasGravity = random.next() < 0.7;
	constexpr Cell kGrounds[] = {{5, 1, 5}, {6, 2, 5}, {7, 2, 7}}; // en el orden de ArenaSize
	constexpr Cell kSpaces[] = {{4, 2, 4}, {4, 3, 4}, {5, 4, 5}};
	static_assert(std::size(kGrounds) == kArenaSizeCount && std::size(kSpaces) == kArenaSizeCount);
	const Cell measures = hasGravity ? kGrounds[static_cast<int>(size)] : kSpaces[static_cast<int>(size)];
	Blueprint blueprint = createEmptyBlueprint(measures);
	blueprint.name = "Random arena";
	blueprint.seed = seed;
	blueprint.gravity = hasGravity;

	Maze& maze = blueprint.layout;
	const int floorCells = measures[0] * measures[2];
	for (int floor = 0; floor < measures[1]; ++floor) {
		const Maze plan = generateMaze({measures[0], 1, measures[2]}, seed + ":" + std::to_string(floor), true);
		for (int cell = 0; cell < plan.cellCount(); ++cell) {
			const Cell place = plan.cellOf(cell);
			maze.links[maze.indexOf({place[0], floor, place[2]})] = plan.links[cell];
		}
		for (int squares = floorCells / 20; squares > 0; --squares) {
			openSquare(maze, {random.below(measures[0] - 1), floor, random.below(measures[2] - 1)});
		}
	}
	openDeadEnds(maze, random);
	for (int left = maze.cellCount() / 10; left > 0; --left) { // y alguna vuelta más
		const int cell = random.below(maze.cellCount());
		const int direction = std::array{East, West, South, North}[random.below(4)];
		if (maze.neighborOf(cell, direction) >= 0) {
			setLink(maze, cell, direction, true);
		}
	}
	joinFloors(maze, std::max(2, floorCells / 9), random);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	maze.exit = static_cast<int>(std::max_element(steps.begin(), steps.end()) - steps.begin()); // no se usa, pero todos los planos tienen una

	blueprint.materials = paintCells(maze, Material::Mixed, seed);
	const double lamp = random.next();
	blueprint.lights = paintLights(maze, lamp < 0.65 ? Lighting::Everywhere : lamp < 0.85 ? Lighting::Zones : Lighting::Flickering, seed);
	blueprint.doors = placeDoors(blueprint, static_cast<int>(size) + 1);
	if (hasGravity) {
		placeLifts(blueprint, 1);
	}
	if (size != ArenaSize::Small) {
		joinFarApart(blueprint, random);
	}
	equip(blueprint);
	blueprint.windows = placeWindows(blueprint);
	placeFountains(blueprint, 1);
	std::vector<int> places = listPlaces(blueprint);
	for (int left = 1 + maze.cellCount() / kCellsPerBarrel; left > 0 && !places.empty(); --left) {
		const int cell = places[random.below(static_cast<int>(places.size()))];
		blueprint.items.push_back({ItemKind::Barrel, cell});
		std::erase(places, cell);
	}
	return arenaOf(blueprint);
}

Blueprint arenaOf(Blueprint blueprint) {
	blueprint.skill = Skill::Normal;
	blueprint.tip = kPlainArenaTip;
	blueprint.guards.clear();
	blueprint.cleverGuards = false;
	blueprint.hardFalls = false;
	blueprint.characters = std::vector<CharacterPlan>{}; // se los confundiría con alguien
	blueprint.crystals.clear();
	blueprint.locks = {};
	blueprint.secretExit = -1;
	blueprint.flashlight = -1; // cada persona, la suya
	blueprint.escapeSeconds = 0;
	blueprint.triggers.clear();
	std::erase_if(blueprint.doors, [](const DoorPlan& door) { return door.isAmbush; }); // detrás ya no espera nadie
	std::erase_if(blueprint.items, [](const ItemPlan& item) {
		return isPerson(item.kind) || item.kind == ItemKind::Idol || item.kind == ItemKind::Camera || item.kind == ItemKind::Plan || item.kind == ItemKind::Bottles;
	});
	if (!blueprint.hasWeapons()) {
		equip(blueprint);
	}
	return blueprint;
}

std::vector<int> listSpots(const Blueprint& blueprint) {
	std::vector<int> spots = listPlaces(blueprint);
	std::erase_if(spots, [&](int cell) { return blueprint.waters[cell] != Water::None; });
	if (spots.size() < kFewestSpots) {
		spots = listPlaces(blueprint, false); // mejor encima de un arma que siempre en el mismo sitio
	}
	return spots.empty() ? std::vector<int>{blueprint.layout.start} : spots;
}

} // namespace meshmaze
