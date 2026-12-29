#include "core/blueprint.h"

#include "core/ambush.h"
#include "core/cable.h"
#include "core/barrel.h"
#include "core/bent_wall.h"
#include "core/cell_height.h"
#include "core/blueprint_text.h"
#include "core/decor.h"
#include "core/door.h"
#include "core/crusher.h"
#include "core/escape.h"
#include "core/fire.h"
#include "core/fog.h"
#include "core/fountain.h"
#include "core/friend.h"
#include "core/gas.h"
#include "core/hall.h"
#include "core/hoist.h"
#include "core/security_camera.h"
#include "core/survivor.h"
#include "core/lift.h"
#include "core/low_passage.h"
#include "core/lock.h"
#include "core/outdoors.h"
#include "core/power.h"
#include "core/raft.h"
#include "core/random.h"
#include "core/secret.h"
#include "core/teleport.h"
#include "core/trap.h"
#include "core/water.h"
#include "core/window.h"

#include <algorithm>

namespace meshmaze {

namespace {

// Un vigilante que va al azar no se aleja de su sitio más de estos pasos.
constexpr int kPatrolRange = 6;
// Ni un personaje del suyo, más de estos.
constexpr int kStrollRange = 5;

// Al repartir los personajes: uno por cada tantas celdas, a algunos pasos del inicio y con sitio para andar.
constexpr int kCellsPerCharacter = 30;
constexpr int kCharacterSteps = 2;
constexpr int kStrollCells = 3;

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

// La primera arma está cerca del inicio y la segunda, más adentro. La munición, por ahí, mejor en callejones.
std::vector<ItemPlan> placeItems(Blueprint blueprint, int weapons) {
	Maze maze = layoutWithoutSecrets(blueprint);
	for (const LockPlan& lock : blueprint.locks) {
		if (lock.hasDoor()) {
			setLink(maze, lock.cell, lock.direction, false);
		}
	}
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	Random random("armas:" + blueprint.seed);
	// En una celda libre a esos pasos del inicio, si la hay; si no, no se pone y devuelve false.
	const auto place = [&](ItemKind kind, int nearest, int farthest, bool prefersDeadEnds) {
		std::vector<int> cells;
		std::vector<int> deadEnds;
		for (int cell = 0; cell < maze.cellCount(); ++cell) {
			if (steps[cell] >= nearest && steps[cell] <= farthest && !blueprint.isTaken(cell)) {
				cells.push_back(cell);
				if (maze.linkCount(cell) == 1) {
					deadEnds.push_back(cell);
				}
			}
		}
		const std::vector<int>& options = prefersDeadEnds && !deadEnds.empty() ? deadEnds : cells;
		if (!options.empty()) {
			blueprint.items.push_back({kind, options[random.below(static_cast<int>(options.size()))]});
		}
		return !options.empty();
	};
	if (weapons > 0) {
		place(ItemKind::Pistol, 1, kSafeSteps, false);
		const int boxes = static_cast<int>(blueprint.guards.size()) + weapons;
		for (int i = 0; i < boxes; ++i) {
			place(ItemKind::Ammo, kSafeSteps, kUnreachable - 1, true);
		}
	}
	if (weapons > 1 && !place(ItemKind::Shotgun, 2 * kSafeSteps, 4 * kSafeSteps, true)) {
		place(ItemKind::Shotgun, 1, kUnreachable - 1, true); // si hay una puerta cerca, no queda nada tan lejos
	}
	if (weapons > 2) { // el hacha, cerca; las otras dos, bien adentro
		place(ItemKind::Axe, 1, 2 * kSafeSteps, true);
		for (const ItemKind kind : {ItemKind::Plasma, ItemKind::Launcher}) {
			place(kind, 3 * kSafeSteps, kUnreachable - 1, true) || place(kind, 1, kUnreachable - 1, true);
		}
	}
	return blueprint.items;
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

int countReachable(const Maze& maze, int from) {
	const std::vector<int> steps = stepsFrom(maze, from);
	return static_cast<int>(std::count_if(steps.begin(), steps.end(), [](int count) { return count < kUnreachable; }));
}

// Una misma semilla los pone siempre en los mismos sitios. Las clases se van turnando.
std::vector<CharacterPlan> placeCharacters(const Blueprint& blueprint) {
	const Maze& maze = blueprint.layout;
	const std::vector<int> fromStart = stepsFrom(maze, maze.start);
	std::vector<int> places;
	int open = 0;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		open += maze.links[cell] != 0;
		const bool hasGuard = std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& guard) { return guard.cell == cell; });
		if (maze.links[cell] != 0 && fromStart[cell] >= kCharacterSteps && !hasGuard && fitsCharacter(blueprint, cell)) {
			places.push_back(cell);
		}
	}
	Random random("gente:" + blueprint.seed);
	const std::size_t count = std::clamp(open / kCellsPerCharacter, 1, kMaxCharacters);
	const int first = random.below(kCharacterKindCount);
	std::vector<CharacterPlan> characters;
	while (characters.size() < count && !places.empty()) {
		const int choice = random.below(static_cast<int>(places.size()));
		const int turn = first + static_cast<int>(characters.size());
		const CharacterPlan character{static_cast<CharacterKind>(turn % kCharacterKindCount), places[choice]};
		places.erase(places.begin() + choice);
		if (countReachable(groundOf(blueprint, character), character.cell) >= kStrollCells) {
			characters.push_back(character);
		}
	}
	return characters;
}

} // namespace

DoorPlan doorAt(const Maze& maze, int cell, int direction, bool isSecret, bool isCracked, bool isAmbush) {
	const bool isHere = signOf(direction) > 0;
	return {isHere ? cell : maze.neighborOf(cell, direction), isHere ? direction : oppositeOf(direction), isSecret, isCracked, isAmbush};
}

WindowPlan windowAt(const Maze& maze, int cell, int direction, bool hasGlass) {
	const int beyond = maze.neighborOf(cell, direction);
	return signOf(direction) > 0 || beyond < 0 ? WindowPlan{cell, direction, hasGlass} : WindowPlan{beyond, oppositeOf(direction), hasGlass};
}

bool LockPlan::isAt(const Maze& maze, int fromCell, int fromDirection) const {
	return hasDoor() && maze.joins(cell, direction, fromCell, maze.neighborOf(fromCell, fromDirection));
}

void LockPlan::removeKey() {
	keyCell = -1;
	isLever = false;
	isTimed = false;
	isTarget = false;
}

void TeleportPlan::remove(int cell) {
	one = one == cell ? -1 : one;
	other = other == cell ? -1 : other;
}

bool Blueprint::hasZones() const {
	return std::any_of(materials.begin(), materials.end(), [&](Material material) { return material != materials[0]; });
}

bool Blueprint::hasDark() const {
	return std::any_of(lights.begin(), lights.end(), [](Light light) { return light == Light::Dark || light == Light::Flickering; });
}

bool Blueprint::hasDoor(int cell, int direction) const {
	return findDoor(cell, direction) || std::any_of(locks.begin(), locks.end(), [&](const LockPlan& lock) { return lock.isAt(layout, cell, direction); });
}

const DoorPlan* Blueprint::findDoor(int cell, int direction) const {
	const DoorPlan place = doorAt(layout, cell, direction);
	const auto found = std::find_if(doors.begin(), doors.end(), [&](const DoorPlan& door) { return door.cell == place.cell && door.direction == place.direction; });
	return found == doors.end() ? nullptr : &*found;
}

bool Blueprint::hasSecrets() const {
	return std::any_of(doors.begin(), doors.end(), [](const DoorPlan& door) { return door.isSecret; });
}

const WindowPlan* Blueprint::findWindow(int cell, int direction) const {
	const WindowPlan place = windowAt(layout, cell, direction);
	const auto found = std::find_if(windows.begin(), windows.end(), [&](const WindowPlan& window) { return window.cell == place.cell && window.direction == place.direction; });
	return found == windows.end() ? nullptr : &*found;
}

const TrapPlan* Blueprint::findTrap(int cell, int direction) const {
	const int beyond = layout.neighborOf(cell, direction);
	const auto found = std::find_if(traps.begin(), traps.end(), [&](const TrapPlan& trap) {
		return trap.direction == oppositeOf(direction) ? trap.cell == cell : trap.direction == direction && trap.cell == beyond;
	});
	return found == traps.end() ? nullptr : &*found;
}

bool Blueprint::hasGuard(GuardKind kind) const {
	return std::any_of(guards.begin(), guards.end(), [&](const GuardPlan& guard) { return guard.kind == kind; });
}

bool Blueprint::hasWeapons() const {
	return std::any_of(items.begin(), items.end(), [](const ItemPlan& item) { return isWeapon(item.kind); });
}

bool Blueprint::usesAmmo() const {
	return std::any_of(items.begin(), items.end(), [](const ItemPlan& item) {
		const std::optional<Weapon> weapon = weaponOf(item.kind);
		return weapon && traitsOf(*weapon).needsAmmo();
	});
}

bool Blueprint::hasItem(ItemKind kind) const {
	return std::any_of(items.begin(), items.end(), [&](const ItemPlan& item) { return item.kind == kind; });
}

bool Blueprint::takesHearts() const {
	return (hardFalls && gravity) || hasFires() || hasGas() || hasDeepWater() || hasFlood() || hasToxicWater() || !traps.empty() || hasItem(ItemKind::Cable) || hasItem(ItemKind::Barrel) || hasItem(ItemKind::Launcher) || hasGuard(GuardKind::Spider) || hasGuard(GuardKind::Shooter) || hasGuard(GuardKind::Boss) || hasGuard(GuardKind::Wraith) || hasGuard(GuardKind::Flyer);
}

Blueprint planToPlay(Blueprint blueprint) {
	if (traitsOf(blueprint.skill).hasGuards) {
		return blueprint;
	}
	blueprint.guards.clear();
	blueprint.cleverGuards = false;
	const bool takesHearts = blueprint.takesHearts();
	std::erase_if(blueprint.items, [&](const ItemPlan& item) {
		switch (item.kind) {
		case ItemKind::Camera:
		case ItemKind::Invisibility:
		case ItemKind::Strength:
			return true;
		case ItemKind::Medikit:
		case ItemKind::Heart:
		case ItemKind::Armor:
			return !takesHearts;
		default:
			return false;
		}
	});
	// Tampoco están los disparadores que esperaban algo de lo que se ha quitado, ni las paredes que se quedan sin nadie que las abra.
	std::erase_if(blueprint.triggers, [&](const TriggerPlan& trigger) { return !fitsTrigger(blueprint, trigger); });
	std::erase_if(blueprint.doors, [&](const DoorPlan& door) { return door.isAmbush && !findOpener(blueprint, door.cell, door.direction); });
	return blueprint;
}

int Blueprint::idolCell() const {
	const auto found = std::find_if(items.begin(), items.end(), [](const ItemPlan& item) { return item.kind == ItemKind::Idol; });
	return found == items.end() ? -1 : found->cell;
}

bool Blueprint::hasFlood() const {
	return std::any_of(triggers.begin(), triggers.end(), [](const TriggerPlan& trigger) { return trigger.effect == Effect::Flood; });
}

bool Blueprint::movesWater() const {
	return hasFlood() || std::any_of(triggers.begin(), triggers.end(), [](const TriggerPlan& trigger) { return trigger.effect == Effect::Drain; });
}

bool Blueprint::hasTeleport(int cell) const {
	return std::any_of(teleports.begin(), teleports.end(), [&](const TeleportPlan& pair) { return pair.one == cell || pair.other == cell; });
}

bool Blueprint::hasLift(int cell) const {
	return std::find(lifts.begin(), lifts.end(), cell) != lifts.end();
}

bool Blueprint::hasHoist(int cell) const {
	return std::find(hoists.begin(), hoists.end(), cell) != hoists.end();
}

bool Blueprint::isInShaft(int cell) const {
	const int below = layout.neighborOf(cell, Down);
	return hasHoist(cell) || (below >= 0 && hasHoist(below));
}

bool Blueprint::hasFires() const {
	return std::find(burning.begin(), burning.end(), true) != burning.end();
}

bool Blueprint::hasFog() const {
	return std::find(foggy.begin(), foggy.end(), true) != foggy.end();
}

bool Blueprint::hasGas() const {
	return std::any_of(gases.begin(), gases.end(), [](Gas gas) { return gas != Gas::None; });
}

bool Blueprint::hasWater() const {
	return std::any_of(waters.begin(), waters.end(), [](Water water) { return water != Water::None; });
}

bool Blueprint::hasDeepWater() const {
	return std::any_of(waters.begin(), waters.end(), isDeep);
}

bool Blueprint::hasToxicWater() const {
	return std::any_of(waters.begin(), waters.end(), isToxic);
}

std::vector<int> Blueprint::survivorCells() const {
	std::vector<int> cells;
	for (const ItemPlan& item : items) {
		if (item.kind == ItemKind::Survivor) {
			cells.push_back(item.cell);
		}
	}
	return cells;
}

bool Blueprint::hasCurrents() const {
	return std::any_of(currents.begin(), currents.end(), [](int direction) { return direction >= 0; });
}

bool Blueprint::hasCrushers() const {
	return std::find(crushers.begin(), crushers.end(), true) != crushers.end();
}

bool Blueprint::hasLows() const {
	return std::find(lows.begin(), lows.end(), true) != lows.end();
}

bool Blueprint::hasTunes() const {
	return std::any_of(tunes.begin(), tunes.end(), [](Tune tune) { return tune != Tune::Usual; });
}

bool Blueprint::hasAmbiences() const {
	return std::any_of(ambiences.begin(), ambiences.end(), [](Noise noise) { return noise != Noise::None; });
}

bool Blueprint::isTaken(int cell) const {
	return hasTeleport(cell) || cell == layout.start || cell == layout.exit || cell == secretExit || cell == flashlight || std::find(crystals.begin(), crystals.end(), cell) != crystals.end() ||
		   std::any_of(locks.begin(), locks.end(), [&](const LockPlan& lock) { return lock.keyCell == cell; }) ||
		   std::any_of(items.begin(), items.end(), [&](const ItemPlan& item) { return item.cell == cell; });
}

Maze layoutWithoutSecrets(const Blueprint& blueprint) {
	Maze maze = blueprint.layout;
	for (const DoorPlan& door : blueprint.doors) {
		if (door.isSecret) {
			setLink(maze, door.cell, door.direction, false);
		}
	}
	return maze;
}

bool isSwept(const Blueprint& blueprint, int cell) {
	return std::any_of(blueprint.traps.begin(), blueprint.traps.end(), [&](const TrapPlan& trap) {
		const std::vector<int> line = listTrapLine(blueprint.layout, trap.cell, trap.direction);
		return std::find(line.begin(), line.end(), cell) != line.end();
	});
}

bool isClear(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const bool isSpecial = cell == maze.start || cell == maze.exit || cell == blueprint.secretExit || cell == blueprint.flashlight || blueprint.hasTeleport(cell);
	const bool hasLever = std::any_of(blueprint.locks.begin(), blueprint.locks.end(), [&](const LockPlan& lock) { return lock.isLever && lock.keyCell == cell; });
	const bool hasItem = std::any_of(blueprint.items.begin(), blueprint.items.end(), [&](const ItemPlan& item) { return item.cell == cell; });
	return !isSpecial && !isSwept(blueprint, cell) && !hasLever && !hasItem && !blueprint.crushers[cell] && blueprint.waters[cell] == Water::None;
}

std::vector<Prop> propsOf(const Blueprint& blueprint) {
	// Debajo de una prensa no dura nada, en un pasadizo bajo, un montacargas o unos peldaños no hay sitio, y del mismo sitio no cuelgan una lámpara y una cámara o un cable. Ni
	// se tapa un cartel.
	const auto isLost = [&](const Prop& prop) {
		const auto isHanging = [&](const ItemPlan& item) { return (item.kind == ItemKind::Camera || item.kind == ItemKind::Cable) && item.cell == prop.cell; };
		return findSign(blueprint, prop.cell, prop.wall) || blueprint.crushers[prop.cell] || blueprint.lows[prop.cell] || blueprint.isInShaft(prop.cell) || blueprint.layout.hasStair(prop.cell) || !fitsHeight(blueprint.layout, prop) || (prop.wall == Up && std::any_of(blueprint.items.begin(), blueprint.items.end(), isHanging));
	};
	if (blueprint.props) {
		std::vector<Prop> props = *blueprint.props;
		std::erase_if(props, isLost);
		return props;
	}
	std::vector<Prop> props = placeProps(blueprint.layout, blueprint.materials, blueprint.seed);
	for (Prop& prop : props) {
		if (blueprint.land == Land::Space) { // allí no crece nada fuera, ni hay jarrones
			prop.kind = prop.kind == PropKind::Bush ? PropKind::Tree : prop.kind == PropKind::Vase ? PropKind::Crate : prop.kind;
		}
		prop.variant = prop.kind == PropKind::Tree ? treeFor(blueprint.land, prop.variant) : prop.variant;
	}
	placeFixtures(props, blueprint.layout, blueprint.materials, blueprint.lights, blueprint.seed);
	placeReflections(props, blueprint.layout, blueprint.materials, blueprint.gravity, blueprint.seed);
	loosenLamps(props, blueprint.lights, blueprint.seed);
	// Ni en la salida secreta, ni en una ventana, un lanzaclavos o una fuente, ni una alcantarilla o un charco debajo de un teletransporte o de un ascensor. Donde
	// quema el suelo, el agua es tóxica o pasa una plataforma, solo lo que cuelga; en un estanque, también las plantas; y bajo el agua, las lámparas y las enredaderas.
	std::erase_if(props, [&](const Prop& prop) {
		const bool isHanging = prop.kind == PropKind::Picture || prop.kind == PropKind::Mirror || isLamp(prop.kind);
		const bool isUnder = prop.wall == Down && (blueprint.hasTeleport(prop.cell) || (prop.kind == PropKind::Puddle && blueprint.hasLift(prop.cell)));
		const Water water = blueprint.waters[prop.cell];
		const bool isDrowned = isDeep(water) && !isLamp(prop.kind) && prop.kind != PropKind::Vine;
		const bool isWet = water == Water::Pond && !isHanging && prop.kind != PropKind::Vine && prop.kind != PropKind::Plant;
		const bool isRuined = (blueprint.burning[prop.cell] || water == Water::ToxicPond || findRaft(blueprint, prop.cell)) && !isHanging;
		const bool isBehind = std::any_of(blueprint.items.begin(), blueprint.items.end(), [&](const ItemPlan& item) {
			return item.kind == ItemKind::Fountain && item.cell == prop.cell && wallOfFountain(blueprint, item.cell) == prop.wall;
		});
		return isLost(prop) || isBehind || prop.cell == blueprint.secretExit || blueprint.findWindow(prop.cell, prop.wall) || blueprint.findTrap(prop.cell, prop.wall) || isUnder || isDrowned || isWet || isRuined;
	});
	return props;
}

CornerList listTakenCorners(const Blueprint& blueprint) {
	const Maze& maze = blueprint.layout;
	CornerList corners(maze.links.size(), 0);
	for (const Prop& prop : propsOf(blueprint)) {
		const double along = placeAlong(maze, prop);
		if (along != 0) { // los del centro de la pared no estorban
			const bool isOnX = axisOf(prop.wall) == 0;
			const bool isWallHigh = signOf(prop.wall) > 0;
			corners[prop.cell] |= static_cast<std::uint8_t>(cornerBit(isOnX ? isWallHigh : along > 0, isOnX ? along > 0 : isWallHigh));
		}
	}
	for (int cell = 0; cell < maze.cellCount() && blueprint.gravity; ++cell) {
		corners[cell] |= static_cast<std::uint8_t>(maze.hasLink(cell, Up) || maze.hasLink(cell, Down) ? cornerBit(true, true) : 0);
	}
	return corners;
}

std::vector<Light> lightsOf(const Blueprint& blueprint) {
	const Maze& maze = blueprint.layout;
	std::vector<Light> lights = blueprint.lights;
	Maze open = maze; // con sus ventanas
	openWindows(open, blueprint);
	open.airs = listAirs(maze, blueprint.materials); // y con lo alto de las salas
	const std::vector<Space> spaces = spacesOf(maze, blueprint.materials);
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		const bool isGlowing = blueprint.burning[cell] || isToxic(blueprint.waters[cell]) || spaces[cell] == Space::Open; // al aire libre, de noche hay luna
		lights[cell] = isGlowing && lights[cell] == Light::Dark ? Light::Dim : lights[cell];
		for (const int direction : {East, West, South, North}) {
			const bool isOutside = open.hasWindow(cell, direction) && open.beyondWindow(cell, direction) < 0;
			lights[cell] = isOutside && lights[cell] == Light::Dark ? Light::Dim : lights[cell];
		}
	}
	for (const Prop& prop : propsOf(blueprint)) {
		if (!isLit(prop) || blueprint.lights[prop.cell] == Light::Lit || blueprint.lights[prop.cell] == Light::Flickering) {
			continue;
		}
		lights[prop.cell] = Light::Lit;
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			// Por una trampilla no pasa bastante luz, y una puerta la tapa.
			const bool isHatch = blueprint.gravity && axisOf(direction) == 1 && !maze.isStairWay(prop.cell, direction);
			const bool isWay = maze.hasLink(prop.cell, direction) && !isHatch && !blueprint.hasDoor(prop.cell, direction);
			const int beyond = isWay ? maze.neighborOf(prop.cell, direction) : open.beyondWindow(prop.cell, direction);
			if (beyond >= 0 && lights[beyond] == Light::Dark) {
				lights[beyond] = Light::Dim;
			}
		}
	}
	return lights;
}

std::vector<CharacterPlan> charactersOf(const Blueprint& blueprint) {
	return blueprint.characters ? *blueprint.characters : placeCharacters(blueprint);
}

bool fitsCharacter(const Blueprint& blueprint, int cell) {
	return !blueprint.isTaken(cell) && !blueprint.burning[cell] && !blueprint.crushers[cell] && !blueprint.lows[cell] && !blueprint.layout.needsCrouch(cell) && !blueprint.isInShaft(cell) && !blueprint.layout.isInStair(cell) && blueprint.waters[cell] == Water::None && !(blueprint.gravity && blueprint.layout.hasLink(cell, Down));
}

Maze groundOf(const Blueprint& blueprint, const CharacterPlan& character) {
	Maze ground = layoutWithoutSecrets(blueprint);
	for (const LockPlan& lock : blueprint.locks) {
		if (lock.hasDoor()) {
			setLink(ground, lock.cell, lock.direction, false);
		}
	}
	const auto closeCell = [&](int cell, std::initializer_list<int> directions) {
		for (const int direction : directions) {
			if (ground.hasLink(cell, direction)) {
				setLink(ground, cell, direction, false);
			}
		}
	};
	for (int cell = 0; cell < ground.cellCount(); ++cell) {
		if (!fitsCharacter(blueprint, cell)) {
			closeCell(cell, {East, West, Up, Down, South, North});
		} else if (blueprint.gravity) {
			closeCell(cell, {Up, Down});
		}
	}
	const std::vector<int> steps = stepsFrom(ground, character.cell);
	for (int cell = 0; cell < ground.cellCount(); ++cell) {
		if (steps[cell] > kStrollRange) {
			closeCell(cell, {East, West, Up, Down, South, North});
		}
	}
	return ground;
}

std::vector<bool> patrolZone(const Blueprint& blueprint, const GuardPlan& guard) {
	const Maze open = layoutWithoutSecrets(blueprint);
	Maze maze = open;
	closeWater(maze, blueprint);
	if (guard.kind == GuardKind::Flyer) {
		openHalls(maze, blueprint);
	} else {
		closeShafts(maze, blueprint);
	}
	if (guard.kind != GuardKind::Spider) {
		closeLows(maze, blueprint);
	}
	const std::vector<int> fromStart = stepsFrom(open, open.start);
	const std::vector<int> fromHome = stepsFrom(maze, guard.cell);
	std::vector<bool> zone(fromHome.size());
	for (std::size_t cell = 0; cell < zone.size(); ++cell) {
		zone[cell] = fromHome[cell] == 0 || (fromHome[cell] <= kPatrolRange && fromStart[cell] > kSafeSteps && !blueprint.crushers[cell] && !open.isInStair(static_cast<int>(cell))); // ni debajo de una prensa ni en unos peldaños se paran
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
	blueprint.hardFalls = level.hardFalls;
	blueprint.cleverGuards = level.cleverGuards;

	const Cell size = {level.size, level.size, level.size};
	Maze maze = generateMaze(size, level.seed, level.longCorridors);
	const std::vector<LockPlan> locks = placeLocks(maze, level.doors, level.seed);
	std::copy(locks.begin(), locks.end(), blueprint.locks.begin());
	for (int color = 0; color < std::min<int>(level.levers, static_cast<int>(locks.size())); ++color) {
		blueprint.locks[color].isLever = true;
		blueprint.locks[color].isTimed = color < level.timedLevers;
	}
	for (int color = level.levers; color < std::min<int>(level.levers + level.targets, static_cast<int>(locks.size())); ++color) {
		blueprint.locks[color].isLever = true;
		blueprint.locks[color].isTarget = true;
	}
	const int guards = std::min(level.guards + level.spiders, kMaxGuards);
	if (guards > 0) {
		openLoops(maze, level.size * level.size, level.seed);
	}
	for (const LockPlan& lock : locks) {
		setLink(maze, lock.cell, lock.direction, true);
	}
	blueprint.layout = maze;
	blueprint.materials = paintCells(maze, level.material, level.seed);
	blueprint.lights = paintLights(maze, level.lighting, level.seed);
	blueprint.burning.assign(maze.links.size(), false);
	blueprint.foggy.assign(maze.links.size(), false);
	blueprint.gases.assign(maze.links.size(), Gas::None);
	blueprint.waters.assign(maze.links.size(), Water::None);
	blueprint.currents.assign(maze.links.size(), -1);
	blueprint.crushers.assign(maze.links.size(), false);
	blueprint.lows.assign(maze.links.size(), false);
	blueprint.ceilings.assign(maze.links.size(), CeilingShape::Flat);
	blueprint.tunes.assign(maze.links.size(), Tune::Usual);
	blueprint.ambiences.assign(maze.links.size(), Noise::None);
	blueprint.doors = placeDoors(blueprint, level.plainDoors);
	blueprint.crystals = placeCrystals(blueprint, level.crystals);
	blueprint.guards = placeGuards(maze, guards);
	// Primero los tiradores, luego los cazadores, los voladores, los normales y, al final, las arañas.
	for (int i = 0; i < static_cast<int>(blueprint.guards.size()); ++i) {
		const int beyondShooters = i - level.shooters;
		const int beyondHunters = beyondShooters - level.hunters;
		blueprint.guards[i].kind = i >= level.guards ? GuardKind::Spider : beyondShooters < 0 ? GuardKind::Shooter : beyondHunters < 0 ? GuardKind::Hunter : beyondHunters < level.flyers ? GuardKind::Flyer : GuardKind::Plain;
	}
	// Al final: todo lo demás se ha repartido sin contar con ellas.
	for (const DoorPlan& secret : placeSecrets(blueprint, level.secrets)) {
		blueprint.doors.push_back(secret);
		setLink(blueprint.layout, secret.cell, secret.direction, true);
	}
	blueprint.items = placeItems(blueprint, level.weapons);
	if (level.weapons > 0) {
		placeBarrels(blueprint);
	}
	if (level.hasWindows) {
		blueprint.windows = placeWindows(blueprint);
	}
	placeTeleports(blueprint, level.teleports);
	placeFires(blueprint, level.fires);
	if (level.gravity) {
		placeLifts(blueprint, level.lifts);
	}
	if (level.hasIdol) {
		placeIdol(blueprint);
	}
	placePowers(blueprint, level.powers);
	placeAmbushes(blueprint, level.ambushes);
	placeFog(blueprint, level.fogs);
	if (level.hasFriend) {
		placeFriend(blueprint);
	}
	placeTraps(blueprint, level.traps);
	placeSupplies(blueprint, level.supplies);
	placeWater(blueprint, level.pools);
	placeBottles(blueprint, level.bottles);
	placePonds(blueprint, level.toxicPonds, Water::ToxicPond);
	placePonds(blueprint, level.ponds, Water::Pond);
	placeFountains(blueprint, level.fountains);
	placeCrushers(blueprint, level.crushers);
	placeCurrents(blueprint, level.currents);
	placeSurvivors(blueprint, level.survivors);
	placeCameras(blueprint, level.cameras);
	placeGas(blueprint, level.gases);
	placeCables(blueprint, level.cables);
	placeLows(blueprint, level.lows);
	placeHoists(blueprint, level.hoists);
	placeRafts(blueprint, level.rafts);
	placeHeights(blueprint, level.heights, level.seed);
	bendWalls(blueprint, level.bends, level.seed);
	return blueprint;
}

Blueprint createEmptyBlueprint(const Cell& size) {
	Blueprint blueprint;
	blueprint.layout.size = size;
	blueprint.layout.links.assign(static_cast<std::size_t>(size[0]) * size[1] * size[2], 0);
	blueprint.layout.exit = blueprint.layout.cellCount() - 1;
	blueprint.materials.assign(blueprint.layout.links.size(), Material::Brick);
	blueprint.lights.assign(blueprint.layout.links.size(), Light::Lit);
	blueprint.burning.assign(blueprint.layout.links.size(), false);
	blueprint.foggy.assign(blueprint.layout.links.size(), false);
	blueprint.gases.assign(blueprint.layout.links.size(), Gas::None);
	blueprint.waters.assign(blueprint.layout.links.size(), Water::None);
	blueprint.currents.assign(blueprint.layout.links.size(), -1);
	blueprint.crushers.assign(blueprint.layout.links.size(), false);
	blueprint.lows.assign(blueprint.layout.links.size(), false);
	blueprint.ceilings.assign(blueprint.layout.links.size(), CeilingShape::Flat);
	blueprint.tunes.assign(blueprint.layout.links.size(), Tune::Usual);
	blueprint.ambiences.assign(blueprint.layout.links.size(), Noise::None);
	return blueprint;
}

} // namespace meshmaze
