#include "core/blueprint_check.h"

#include "core/ambush.h"
#include "core/barrel.h"
#include "core/fire.h"
#include "core/flood.h"
#include "core/gas.h"
#include "core/hall.h"
#include "core/hoist.h"
#include "core/language.h"
#include "core/lock.h"
#include "core/low_passage.h"
#include "core/outdoors.h"
#include "core/raft.h"
#include "core/teleport.h"
#include "core/water.h"
#include "core/window.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

namespace {

// ¿Se puede abrir esa puerta de color, llegando a donde dice `steps`? A una diana también vale tenerla enfrente, con algo que dispararle.
bool canOpen(const Blueprint& blueprint, const Maze& maze, const std::vector<int>& steps, const LockPlan& lock) {
	const auto isReached = [&](int cell) { return steps[cell] < kUnreachable; };
	if (isReached(lock.keyCell) || !lock.isTarget) {
		return isReached(lock.keyCell);
	}
	const Arms arms = armsOf(blueprint);
	if (std::none_of(arms.cells.begin(), arms.cells.end(), isReached)) {
		return false;
	}
	Maze walls = maze;
	for (const DoorPlan& door : blueprint.doors) {
		if (!door.isSecret) {
			setLink(walls, door.cell, door.direction, false);
		}
	}
	openWindows(walls, blueprint);
	walls.airs = listAirs(blueprint.layout, blueprint.materials); // al aire libre se dispara por encima de la valla
	if (blueprint.gravity) {
		markLows(walls, blueprint);
	}
	const std::vector<int> aims = listAims(walls, blueprint.gravity, lock.keyCell);
	return std::any_of(aims.begin(), aims.end(), isReached);
}

// Deja abiertas, o cerradas, las paredes que seguro que abre un disparador cuando se llega a su celda.
void setOpeners(const Blueprint& blueprint, Maze& maze, bool areOpen) {
	for (const TriggerPlan& trigger : blueprint.triggers) {
		if (trigger.effect == Effect::Open && isSure(trigger)) {
			setLink(maze, trigger.target, trigger.direction, areOpen);
		}
	}
}

// A qué distancia está cada celda, cogiendo por el camino todas las llaves que se pueda. Las puertas y esas paredes que
// siguen cerradas al final se quedan en `maze` como pared.
std::vector<int> stepsWithKeys(const Blueprint& blueprint, Maze& maze) {
	std::array<bool, kMaxDoors> isOpen = {};
	for (const LockPlan& lock : blueprint.locks) {
		if (lock.hasDoor()) {
			setLink(maze, lock.cell, lock.direction, false);
		}
	}
	setOpeners(blueprint, maze, false);
	while (true) {
		const std::vector<int> steps = stepsFrom(maze, maze.start);
		bool hasChanged = false;
		for (int color = 0; color < kMaxDoors; ++color) {
			const LockPlan& lock = blueprint.locks[color];
			if (!isOpen[color] && lock.hasDoor() && lock.hasKey() && canOpen(blueprint, maze, steps, lock)) {
				isOpen[color] = true;
				hasChanged = true;
				setLink(maze, lock.cell, lock.direction, true);
			}
		}
		for (const TriggerPlan& trigger : blueprint.triggers) {
			if (trigger.effect == Effect::Open && isSure(trigger) && steps[trigger.cell] < kUnreachable && !maze.hasLink(trigger.target, trigger.direction)) {
				hasChanged = true;
				setLink(maze, trigger.target, trigger.direction, true);
			}
		}
		if (!hasChanged) {
			return steps;
		}
	}
}

// Cierra las emboscadas que no se abren nunca, y las devuelve: no hay nada que las abra, o está detrás de otra de ellas. Se
// empieza con todas cerradas, y se van abriendo las que tienen a mano lo suyo.
std::vector<DoorPlan> closeStuckAmbushes(const Blueprint& blueprint, Maze& maze) {
	std::vector<DoorPlan> stuck;
	std::copy_if(blueprint.doors.begin(), blueprint.doors.end(), std::back_inserter(stuck), [](const DoorPlan& door) { return door.isAmbush; });
	for (const DoorPlan& door : stuck) {
		setLink(maze, door.cell, door.direction, false);
	}
	bool hasChanged = true;
	while (hasChanged && !stuck.empty()) {
		Maze withKeys = maze;
		const std::vector<int> steps = stepsWithKeys(blueprint, withKeys);
		hasChanged = std::erase_if(stuck, [&](const DoorPlan& door) {
			const TriggerPlan* const opener = findOpener(blueprint, door.cell, door.direction);
			const int trigger = opener ? opener->cell : triggerOf(blueprint, door);
			const bool opens = trigger >= 0 && steps[trigger] < kUnreachable;
			if (opens) {
				setLink(maze, door.cell, door.direction, true);
			}
			return opens;
		}) > 0;
	}
	return stuck;
}

// Lo que se tarda en cruzar una celda, como poco.
constexpr double kCellSeconds = 0.6;

// Volando no se puede saltar el fuego: con más celdas seguidas que estas, se pierden los tres corazones por el camino.
constexpr int kMostBurning = 5;

// ¿Se llega a esa celda sin pasar por más de `most` seguidas de las que hacen daño? En contra de la corriente cuentan más.
bool canCross(const Maze& maze, const std::vector<bool>& isHarmful, int most, int target) {
	std::vector<int> fewest(isHarmful.size(), most + 1); // con cuántas seguidas se llega a cada una, como poco
	std::vector<int> queue = {maze.start};
	fewest[maze.start] = 0;
	const auto reach = [&](int cell, int from, int effort) {
		const int count = isHarmful[cell] ? fewest[from] + effort : 0;
		if (count < fewest[cell]) {
			fewest[cell] = count;
			queue.push_back(cell);
		}
	};
	for (std::size_t i = 0; i < queue.size(); ++i) {
		const int cell = queue[i];
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (maze.hasLink(cell, direction)) {
				reach(maze.neighborOf(cell, direction), cell, maze.effortOf(cell, direction));
			}
		}
		if (const int beyond = maze.jumpFrom(cell); beyond >= 0) {
			reach(beyond, cell, 1);
		}
	}
	return fewest[target] <= most;
}

// ¿Se llega a la salida sin pasar por esa celda?
bool canAvoid(Maze maze, int cell) {
	sealCell(maze, cell);
	return !findPath(maze, maze.start, maze.exit).empty();
}

using Fix = std::function<void(Blueprint&)>;

template <typename Thing>
Fix removeFrom(std::vector<Thing> Blueprint::*list, const Thing& thing) {
	return [list, thing](Blueprint& plan) { std::erase(plan.*list, thing); };
}

Fix removeItems(ItemKind kind) {
	return [kind](Blueprint& plan) { std::erase_if(plan.items, [&](const ItemPlan& item) { return item.kind == kind; }); };
}

// Una pared que no se abre nunca: queda la pared.
Fix removeSecret(const DoorPlan& door) {
	return [door](Blueprint& plan) {
		std::erase(plan.doors, door);
		setLink(plan.layout, door.cell, door.direction, false);
	};
}

} // namespace

std::vector<Problem> checkBlueprint(const Blueprint& blueprint) {
	std::vector<Problem> serious;
	std::vector<Problem> minor;
	// Terminar tiene que poder hacerse sin encontrar ningún secreto. Lo demás puede estar detrás de uno.
	const Maze ground = layoutWithoutSecrets(blueprint);
	Maze roads = ground; // por donde van los vigilantes
	closeWater(roads, blueprint);
	Maze skies = roads; // los voladores
	closeLows(skies, blueprint);
	openHalls(skies, blueprint);
	closeShafts(roads, blueprint);
	Maze tunnels = roads; // y las arañas
	closeLows(roads, blueprint);
	Maze layout = ground;
	setOpeners(blueprint, layout, true); // estas no son un secreto: se abren al pasar por donde sea
	openTeleports(layout, blueprint);
	const std::vector<int> steps = stepsFrom(layout, layout.start);
	Maze withKeys = layout;
	withKeys.currents = blueprint.currents;
	const std::vector<int> reachable = stepsWithKeys(blueprint, withKeys);
	Maze closed = ground; // con todas las puertas cerradas, como al empezar
	for (const LockPlan& lock : blueprint.locks) {
		if (lock.hasDoor()) {
			setLink(closed, lock.cell, lock.direction, false);
		}
	}
	const Maze withPlainDoors = closed; // solo cerradas las de color: las demás se abren solas
	for (const DoorPlan& door : blueprint.doors) {
		setLink(closed, door.cell, door.direction, false);
	}
	Maze withSecrets = blueprint.layout;
	openTeleports(withSecrets, blueprint);
	const std::vector<DoorPlan> stuckAmbushes = closeStuckAmbushes(blueprint, withSecrets);
	const Maze open = withSecrets;
	const std::vector<int> withLuck = stepsWithKeys(blueprint, withSecrets);

	if (layout.start == layout.exit) {
		serious.push_back({true, tr("The start and the exit are in the same cell"), layout.start});
	} else if (steps[layout.exit] == kUnreachable && blueprint.hasSecrets() && stepsFrom(open, layout.start)[layout.exit] < kUnreachable) {
		serious.push_back({true, tr("The only way to the exit is through a secret door or an ambush"), layout.exit});
	} else if (steps[layout.exit] == kUnreachable) {
		serious.push_back({true, tr("There is no way from the start to the exit"), layout.exit});
	} else if (reachable[layout.exit] == kUnreachable) {
		const auto stuck = std::find_if(blueprint.triggers.begin(), blueprint.triggers.end(), [&](const TriggerPlan& trigger) {
			return trigger.effect == Effect::Open && isSure(trigger) && reachable[trigger.cell] == kUnreachable;
		});
		if (stuck != blueprint.triggers.end()) {
			serious.push_back({true, tr("A wall of the way to the exit never opens: the cell of its trigger can't be reached"), stuck->cell});
		}
	}
	const auto lonely = std::find_if(blueprint.triggers.begin(), blueprint.triggers.end(), [&](const TriggerPlan& trigger) { return withLuck[trigger.cell] == kUnreachable; });
	if (lonely != blueprint.triggers.end()) {
		minor.push_back({false, tr("There is a trigger that nobody can set off: its cell can't be reached"), lonely->cell, removeFrom(&Blueprint::triggers, *lonely)});
	}

	if (const int secret = blueprint.secretExit; secret >= 0) {
		if (withLuck[secret] == kUnreachable) {
			minor.push_back({false, tr("The secret exit can't be reached"), secret, [](Blueprint& plan) { plan.secretExit = -1; }});
		} else if (steps[layout.exit] < kUnreachable && !canAvoid(layout, secret)) {
			minor.push_back({false, tr("The secret exit is in the only way to the other one"), secret});
		}
	}

	for (int color = 0; color < kMaxDoors; ++color) {
		const LockPlan& lock = blueprint.locks[color];
		const char* name = nameLock(color);
		const auto choose = [&](const char* key, const char* lever, const char* target) { return lock.isTarget ? target : lock.isLever ? lever : key; };
		if (lock.hasDoor() && !lock.hasKey()) {
			serious.push_back({true, tr("The {} door has no key", name), lock.cell, [color](Blueprint& plan) { plan.locks[color].cell = -1; }});
		} else if (!lock.hasDoor() && lock.hasKey()) {
			minor.push_back({false, tr(choose("The {} key opens no door", "The {} lever opens no door", "The {} target opens no door"), name), lock.keyCell, [color](Blueprint& plan) { plan.locks[color].removeKey(); }});
		} else if (lock.hasDoor() && !canOpen(blueprint, withKeys, reachable, lock)) {
			// Si impide terminar es grave; si no, solo sobra.
			const bool isNeeded = reachable[layout.exit] == kUnreachable;
			const bool isHidden = canOpen(blueprint, withSecrets, withLuck, lock);
			if (isHidden && isNeeded) {
				serious.push_back({true, tr(choose("The {} key is behind a secret door or an ambush", "The {} lever is behind a secret door or an ambush", "The {} target is behind a secret door or an ambush"), name), lock.keyCell});
			} else if (!isHidden) {
				(isNeeded ? serious : minor).push_back({isNeeded, tr(choose("The {} key can't be reached", "The {} lever can't be reached", "The {} target can't be reached, nor shot from anywhere"), name), lock.keyCell});
			}
		}
	}

	const auto lost = std::count_if(blueprint.crystals.begin(), blueprint.crystals.end(), [&](int cell) {
		return withLuck[cell] == kUnreachable;
	});
	if (lost > 0) {
		const int cell = *std::find_if(blueprint.crystals.begin(), blueprint.crystals.end(), [&](int crystal) {
			return withLuck[crystal] == kUnreachable;
		});
		minor.push_back({false, trCount(lost, "There is a crystal that can't be reached", "There are {} crystals that can't be reached"), cell, [withLuck](Blueprint& plan) {
			std::erase_if(plan.crystals, [&](int crystal) { return withLuck[crystal] == kUnreachable; });
		}});
	}

	for (int color = 0; color < kMaxTeleports; ++color) {
		const TeleportPlan& pair = blueprint.teleports[color];
		if (!pair.isWhole() && pair != TeleportPlan{}) {
			minor.push_back({false, tr("The {} teleporter leads nowhere: it needs its pair", nameTeleport(color)), std::max(pair.one, pair.other), [color](Blueprint& plan) { plan.teleports[color] = {}; }});
		}
		for (const int cell : {pair.one, pair.other}) {
			if (pair.isWhole() && withPlainDoors.linkCount(cell) == 0) {
				minor.push_back({false, tr("The {} teleporter can leave the player shut in", nameTeleport(color)), cell});
			}
		}
	}

	if (!blueprint.gravity && !blueprint.hasItem(ItemKind::Suit) && reachable[layout.exit] < kUnreachable && !canCross(withKeys, blueprint.burning, kMostBurning, layout.exit)) {
		minor.push_back({false, tr("There is too much burning floor in a row on the way to the exit"), layout.exit});
	}
	const auto canWade = [&](bool (*isHarmful)(Water), int most) {
		std::vector<bool> cells;
		std::transform(blueprint.waters.begin(), blueprint.waters.end(), std::back_inserter(cells), isHarmful);
		for (const Raft& raft : listRafts(blueprint)) { // por ahí se pasa sin mojarse
			for (const int cell : raft.row) {
				cells[cell] = false;
			}
		}
		// Ni por donde alguien saca antes el agua, si se llega hasta donde se saca.
		std::vector<const TriggerPlan*> drains;
		for (const TriggerPlan& trigger : blueprint.triggers) {
			if (trigger.effect == Effect::Drain && isSure(trigger)) {
				drains.push_back(&trigger);
			}
		}
		while (std::erase_if(drains, [&](const TriggerPlan* drain) {
			const bool isReached = canCross(withKeys, cells, most, drain->cell);
			for (const std::vector<int>& floor : isReached ? listDrain(blueprint, drain->target) : std::vector<std::vector<int>>{}) {
				for (const int dry : floor) {
					cells[dry] = false;
				}
			}
			return isReached;
		}) > 0) {
		}
		return blueprint.hasItem(ItemKind::Suit) || reachable[layout.exit] == kUnreachable || canCross(withKeys, cells, most, layout.exit);
	};
	if (!canWade(isDeep, kMostSwum)) {
		minor.push_back({false, tr("There is too much water in a row on the way to the exit: the air runs out"), layout.exit});
	}
	if (!canWade(isToxic, kMostToxic)) {
		minor.push_back({false, tr("There is too much toxic water in a row on the way to the exit"), layout.exit});
	}
	// Con la careta, el gas da igual; pero antes hay que llegar hasta ella.
	if (blueprint.hasGas() && !blueprint.hasItem(ItemKind::Suit) && !startsWithMask(blueprint) && reachable[layout.exit] < kUnreachable) {
		std::vector<bool> cells;
		std::transform(blueprint.gases.begin(), blueprint.gases.end(), std::back_inserter(cells), [](Gas gas) { return gas != Gas::None; });
		const bool canTakeMask = std::any_of(blueprint.items.begin(), blueprint.items.end(), [&](const ItemPlan& item) {
			return item.kind == ItemKind::Mask && canCross(withKeys, cells, kMostGassed, item.cell);
		});
		if (!canTakeMask && !canCross(withKeys, cells, kMostGassed, layout.exit)) {
			minor.push_back({false, tr("There is too much gas in a row on the way to the exit, and no mask before it"), layout.exit});
		}
	}
	if (const int cell = findSpill(blueprint); cell >= 0) {
		minor.push_back({false, tr("The water would run out of here: flood the cells next to it and below it too, or close the way"), cell});
	} else if (blueprint.hasFlood()) {
		Blueprint risen = blueprint;
		for (const TriggerPlan& trigger : blueprint.triggers) {
			for (const std::vector<int>& floor : trigger.effect == Effect::Flood ? listFlood(blueprint, trigger.target) : std::vector<std::vector<int>>{}) {
				for (const int wet : floor) {
					risen.waters[wet] = waterAfter(blueprint, wet, 1);
				}
			}
		}
		if (const int edge = findSpill(risen); edge >= 0) {
			minor.push_back({false, tr("The rising water stops here, next to the open air, a lift or a platform: it will look like a wall of water"), edge});
		}
	}
	for (const TriggerPlan& trigger : blueprint.triggers) {
		if (trigger.effect != Effect::Light || blueprint.lights[trigger.target] != trigger.light) {
			continue;
		}
		const std::vector<int> cells = listRelit(blueprint, trigger.target);
		const bool isUndone = std::any_of(blueprint.triggers.begin(), blueprint.triggers.end(), [&](const TriggerPlan& other) {
			return other.effect == Effect::Light && other.light != trigger.light && std::find(cells.begin(), cells.end(), other.target) != cells.end();
		});
		if (!isUndone) {
			minor.push_back({false, tr("This light would not change: it is like that from the start"), trigger.target, removeFrom(&Blueprint::triggers, trigger)});
		}
	}
	for (const TriggerPlan& trigger : blueprint.triggers) {
		if (trigger.effect != Effect::Close || reachable[layout.exit] == kUnreachable) {
			continue;
		}
		Maze closed = withKeys;
		setLink(closed, trigger.target, trigger.direction, false);
		if (stepsFrom(closed, trigger.cell)[layout.exit] == kUnreachable) {
			minor.push_back({false, tr("This wall would never come down: from the cell of its trigger there is no other way out"), trigger.target, removeFrom(&Blueprint::triggers, trigger)});
		}
	}

	if (blueprint.flashlight >= 0 && withLuck[blueprint.flashlight] == kUnreachable) {
		minor.push_back({false, tr("The flashlight can't be reached"), blueprint.flashlight, [](Blueprint& plan) { plan.flashlight = -1; }});
	}

	if (const int idol = blueprint.idolCell(); idol >= 0) {
		const std::vector<int> fromIdol = stepsFrom(layout, idol);
		if (reachable[idol] == kUnreachable) {
			serious.push_back({true, withLuck[idol] < kUnreachable ? tr("The idol is behind a secret door or an ambush, and the exit is closed without it") : tr("The idol can't be reached, and the exit is closed without it"), idol});
		} else if (blueprint.escapeSeconds > 0 && fromIdol[layout.exit] < kUnreachable && blueprint.escapeSeconds < kCellSeconds * fromIdol[layout.exit]) {
			minor.push_back({false, tr("There is no time to get out with the idol: {} seconds are not enough", blueprint.escapeSeconds), idol});
		}
	}

	for (const int cell : blueprint.survivorCells()) {
		if (reachable[cell] == kUnreachable) {
			serious.push_back({true, withLuck[cell] < kUnreachable ? tr("There is someone trapped behind a secret door or an ambush, and the exit is closed without them") : tr("There is someone trapped who can't be reached, and the exit is closed without them"), cell});
		}
	}

	const auto describeUnreachable = [](ItemKind kind) {
		if (isPower(kind)) {
			return tr("There is a power that can't be reached");
		}
		switch (kind) {
		case ItemKind::Medikit:
		case ItemKind::Heart:
		case ItemKind::Armor:
			return tr("There is a medikit, a heart or an armor that can't be reached");
		case ItemKind::Friend:
			return tr("There is a friend who can't be reached");
		case ItemKind::Bottles:
			return tr("There are bottles that can't be reached");
		case ItemKind::Grenades:
		case ItemKind::SmokeBombs:
			return tr("There are grenades or smoke bombs that can't be reached");
		case ItemKind::Fountain:
			return tr("There is a fountain that can't be reached");
		case ItemKind::Mask:
			return tr("There is a gas mask that can't be reached");
		default:
			return tr("There is a weapon or a box of ammunition that can't be reached");
		}
	};
	for (const ItemPlan& item : blueprint.items) {
		if (item.kind != ItemKind::Barrel && item.kind != ItemKind::Idol && item.kind != ItemKind::Survivor && item.kind != ItemKind::Bystander && item.kind != ItemKind::Camera && item.kind != ItemKind::Cable && withLuck[item.cell] == kUnreachable) {
			minor.push_back({false, describeUnreachable(item.kind), item.cell, removeFrom(&Blueprint::items, item)});
			break; // con una basta: al arreglarla se verá la siguiente
		}
	}
	for (const ItemPlan& item : blueprint.items) {
		if ((item.kind == ItemKind::Barrel && !blueprint.hasWeapons()) || (item.kind == ItemKind::Ammo && !blueprint.usesAmmo())) {
			minor.push_back({false, item.kind == ItemKind::Barrel ? tr("There are barrels, but no weapon to shoot them") : tr("There is ammunition, but no weapon that uses it"), item.cell, removeItems(item.kind)});
			break;
		}
	}
	// Lo que no serviría de nada.
	const auto findUse = [&](ItemKind kind) -> const char* {
		switch (kind) {
		case ItemKind::Medikit:
		case ItemKind::Heart:
			return blueprint.takesHearts() ? nullptr : tr("There is a medikit or a heart, but nothing takes hearts away");
		case ItemKind::Armor:
			return blueprint.guards.empty() && !blueprint.hasItem(ItemKind::Barrel) ? tr("There is an armor, but nothing to protect the player from") : nullptr;
		case ItemKind::Camera:
			return blueprint.guards.empty() ? tr("There is a security camera, but no guards to call") : nullptr;
		case ItemKind::Suit:
			return blueprint.hasFires() || blueprint.hasDeepWater() || blueprint.hasToxicWater() || blueprint.hasGas() || blueprint.hasItem(ItemKind::Cable) ? nullptr : tr("There is a protective suit, but no burning floor, water, gas or broken cables");
		case ItemKind::Mask:
			return blueprint.hasGas() ? nullptr : tr("There is a gas mask, but no gas");
		case ItemKind::Strength:
			return blueprint.hasWeapons() ? nullptr : tr("There is strength, but no weapon to use it with");
		case ItemKind::Bystander:
			return blueprint.guards.empty() ? tr("There is an innocent person, but no guards to hide from") : nullptr;
		case ItemKind::Bottles:
			return blueprint.guards.empty() ? tr("There are bottles to throw, but no guard to hear them") : nullptr;
		default:
			return nullptr;
		}
	};
	for (const ItemPlan& item : blueprint.items) {
		if (const char* complaint = findUse(item.kind)) {
			minor.push_back({false, complaint, item.cell, removeItems(item.kind)});
			break;
		}
	}
	for (const DoorPlan& door : blueprint.doors) {
		const bool isDoomed = std::any_of(blueprint.items.begin(), blueprint.items.end(), [&](const ItemPlan& item) {
			return item.kind == ItemKind::Barrel && isInBlast(closed, listBlastCells(closed, item.cell), door.cell, door.direction);
		});
		if (door.isCracked && !isDoomed && !blueprint.hasItem(ItemKind::Launcher) && !blueprint.hasItem(ItemKind::Grenades)) {
			minor.push_back({false, tr("There is a cracked wall, but no barrel next to it, no rocket launcher and no grenades"), door.cell, removeSecret(door)});
			break;
		}
	}

	const auto unexplained = std::find_if(stuckAmbushes.begin(), stuckAmbushes.end(), [&](const DoorPlan& door) { return !findOpener(blueprint, door.cell, door.direction); });
	if (unexplained != stuckAmbushes.end()) {
		const DoorPlan& door = *unexplained;
		const char* reason = triggerOf(blueprint, door) < 0 ? tr("There is an ambush wall, but nothing to take that would open it") : tr("There is an ambush wall that never opens: what would open it can't be reached");
		minor.push_back({false, reason, door.cell, removeSecret(door)});
	}

	const auto boss = std::find_if(blueprint.guards.begin(), blueprint.guards.end(), [](const GuardPlan& guard) { return guard.kind == GuardKind::Boss; });
	if (boss != blueprint.guards.end()) {
		const auto canReach = [&](const ItemPlan& item) { return isWeapon(item.kind) && withLuck[item.cell] < kUnreachable; };
		if (withLuck[boss->cell] == kUnreachable) {
			serious.push_back({true, tr("The boss can't be reached, and the exit is closed until it falls"), boss->cell});
		} else if (std::none_of(blueprint.items.begin(), blueprint.items.end(), canReach)) {
			minor.push_back({false, tr("There is a boss, but no weapon to bring it down, and the exit is closed until it falls"), boss->cell});
		}
	}
	const auto wraith = std::find_if(blueprint.guards.begin(), blueprint.guards.end(), [](const GuardPlan& guard) { return guard.kind == GuardKind::Wraith; });
	if (wraith != blueprint.guards.end()) {
		const std::vector<Prop> props = propsOf(blueprint);
		const bool hasPond = std::find(blueprint.waters.begin(), blueprint.waters.end(), Water::Pond) != blueprint.waters.end();
		if (!hasPond && std::none_of(props.begin(), props.end(), [](const Prop& prop) { return isReflective(prop.kind); })) {
			minor.push_back({false, tr("There is a wraith, but no mirror or puddle to see it in"), wraith->cell});
		}
	}
	// A un perseguidor no se lo puede apartar: si no hay ni una vuelta por la que rodearlo, puede tapar el único camino.
	const auto pursuer = std::find_if(blueprint.guards.begin(), blueprint.guards.end(), [](const GuardPlan& guard) { return guard.kind == GuardKind::Pursuer; });
	if (pursuer != blueprint.guards.end()) {
		int cells = 0;
		int links = 0;
		for (int cell = 0; cell < layout.cellCount(); ++cell) {
			cells += steps[cell] < kUnreachable ? 1 : 0;
			links += steps[cell] < kUnreachable ? layout.linkCount(cell) : 0;
		}
		if (links / 2 < cells) {
			minor.push_back({false, tr("There is a pursuer, but no way around: nobody could get past them"), pursuer->cell});
		}
	}
	for (const TrapPlan& trap : blueprint.traps) {
		if (trap.cell == layout.start) {
			minor.push_back({false, tr("There is a nail trap at the start: nothing hurts the player there"), trap.cell, removeFrom(&Blueprint::traps, trap)});
			break;
		}
	}

	// A uno quieto en medio del paso se lo puede apartar con una botella, o derribar con una granada. Con un hacha o un puñal, que no se gastan, siempre se puede con él. Y si
	// uno lanza bolas y hay otro de distinta clase, se los puede hacer pelear, y entonces dejan pasar.
	const bool canFight = blueprint.hasItem(ItemKind::Axe) || blueprint.hasItem(ItemKind::Knife) || std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& thrower) {
		const bool isThrower = thrower.kind == GuardKind::Shooter || thrower.kind == GuardKind::Boss || thrower.kind == GuardKind::Flyer;
		return isThrower && std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& other) { return other.kind != thrower.kind; });
	});
	for (std::size_t i = 0; i < blueprint.guards.size(); ++i) {
		const GuardPlan& guard = blueprint.guards[i];
		const std::size_t number = i + 1;
		if (guard.cell == layout.start) {
			serious.push_back({true, tr("Guard {} is at the start", number), guard.cell, removeFrom(&Blueprint::guards, guard)});
			continue;
		}
		if (isDeep(blueprint.waters[guard.cell])) {
			const bool isDrained = std::any_of(blueprint.triggers.begin(), blueprint.triggers.end(), [&](const TriggerPlan& trigger) {
				const std::vector<std::vector<int>> floors = trigger.effect == Effect::Drain ? listDrain(blueprint, trigger.target) : std::vector<std::vector<int>>{};
				return std::any_of(floors.begin(), floors.end(), [&](const std::vector<int>& floor) { return std::find(floor.begin(), floor.end(), guard.cell) != floor.end(); });
			});
			if (isDrained && isAwaited(blueprint, guard.cell)) { // sale cuando se vaya el agua
				continue;
			}
			minor.push_back({false, tr("Guard {} is under water, and guards don't swim", number), guard.cell, removeFrom(&Blueprint::guards, guard)});
			continue;
		}
		if (steps[guard.cell] <= 2 && !isAwaited(blueprint, guard.cell)) {
			minor.push_back({false, tr("Guard {} is too close to the start", number), guard.cell});
		}
		if (guard.patrol == Patrol::Still && !isInvincible(guard.kind) && !canFight && !blueprint.hasItem(ItemKind::Bottles) && !blueprint.hasItem(ItemKind::Grenades) && steps[layout.exit] < kUnreachable && guard.cell != layout.exit && !canAvoid(layout, guard.cell)) {
			minor.push_back({false, tr("Guard {} stands still in the only way to the exit", number), guard.cell});
		}
		if (guard.patrol == Patrol::Route) {
			const std::vector<int> fromHome = stepsFrom(guard.kind == GuardKind::Spider ? tunnels : guard.kind == GuardKind::Flyer ? skies : roads, guard.cell);
			const auto isLost = [&](int cell) { return fromHome[cell] == kUnreachable; };
			const auto point = std::find_if(guard.route.begin(), guard.route.end(), isLost);
			if (guard.route.empty()) {
				minor.push_back({false, tr("Guard {} has no stops in its route", number), guard.cell});
			} else if (point != guard.route.end()) {
				minor.push_back({false, tr("Guard {} can't reach a stop of its route", number), *point, [i, stop = *point](Blueprint& plan) { std::erase(plan.guards[i].route, stop); }});
			}
		}
	}
	serious.insert(serious.end(), minor.begin(), minor.end());
	return serious;
}

bool isPlayable(const Blueprint& blueprint) {
	return findProblem(blueprint).empty();
}

std::string findProblem(const Blueprint& blueprint) {
	const std::vector<Problem> problems = checkBlueprint(blueprint);
	return problems.empty() || !problems[0].isSerious ? "" : problems[0].text;
}

} // namespace meshmaze
