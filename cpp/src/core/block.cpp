#include "core/block.h"

#include "core/bent_wall.h"
#include "core/hall.h"
#include "core/raft.h"
#include "core/cell_height.h"
#include "core/raised_floor.h"

#include <algorithm>
#include <array>
#include <functional>

namespace meshmaze {

namespace {

// Cómo se pasa de un plano a otro: a qué celda va cada una, o -1 si a ninguna, y hacia dónde queda cada dirección.
struct Placement {
	std::function<int(int)> cellOf;
	std::array<int, kDirectionCount> directions = {East, West, Up, Down, South, North};
};

// Una pared con algo: la celda y el lado, vistos desde dentro.
struct Side {
	int cell;
	int direction;
};

// Las dos formas de decir la misma pared.
std::array<Side, 2> sidesOf(const Maze& maze, int cell, int direction) {
	return {Side{cell, direction}, Side{maze.neighborOf(cell, direction), oppositeOf(direction)}};
}

bool hasColorDoor(const Blueprint& plan, int cell, int direction) {
	return std::any_of(plan.locks.begin(), plan.locks.end(), [&](const LockPlan& lock) { return lock.isAt(plan.layout, cell, direction); });
}

// Abre o cierra ese paso, ya sin la puerta que tuviera. Si es de color, se queda como está.
void resetPassage(Blueprint& plan, int cell, int direction, bool isOpen) {
	if (hasColorDoor(plan, cell, direction)) {
		return;
	}
	setLink(plan.layout, cell, direction, isOpen);
	const DoorPlan door = doorAt(plan.layout, cell, direction);
	std::erase_if(plan.doors, [&](const DoorPlan& other) { return other.cell == door.cell && other.direction == door.direction; });
}

// ¿Va ese disparador con el trozo que tiene esas celdas? Entero, y si no es de un vigilante, que no se copia.
bool isCopied(const Maze& maze, const TriggerPlan& trigger, const std::function<bool(int)>& isInside) {
	const bool isAboutGuard = trigger.cause == Cause::Fall || trigger.effect == Effect::Appear;
	const bool hasWall = !movesWall(trigger.effect) || isInside(maze.neighborOf(trigger.target, trigger.direction));
	return !isAboutGuard && hasWall && isInside(trigger.cell) && isInside(trigger.target);
}

void removeTriggers(Blueprint& plan, const std::function<bool(int)>& isInside) {
	std::erase_if(plan.triggers, [&](const TriggerPlan& trigger) { return isCopied(plan.layout, trigger, isInside); });
}

// Quita de esa celda todo lo que se copia, menos los pasos, las puertas, las paredes, las plataformas y los disparadores, que pasan por varias.
void emptyCell(Blueprint& plan, int cell) {
	const auto isHere = [cell](const auto& thing) { return thing.cell == cell; };
	plan.lights[cell] = Light::Lit;
	plan.burning[cell] = false;
	plan.foggy[cell] = false;
	plan.gases[cell] = Gas::None;
	plan.waters[cell] = Water::None;
	plan.currents[cell] = -1;
	plan.crushers[cell] = false;
	plan.lows[cell] = false;
	plan.ceilings[cell] = CeilingShape::Flat;
	setHall(plan.layout, cell, false);
	setRaise(plan.layout, cell, 0);
	setDrop(plan.layout, cell, 0);
	plan.tunes[cell] = Tune::Usual;
	plan.ambiences[cell] = Noise::None;
	std::erase_if(plan.sounds, isHere);
	std::erase_if(plan.signs, isHere);
	std::erase(plan.crystals, cell);
	std::erase_if(plan.items, [&](const ItemPlan& item) { return item.cell == cell && !isUnique(item.kind); });
	std::erase_if(plan.traps, isHere);
	std::erase_if(plan.windows, [&](const WindowPlan& window) {
		const auto sides = sidesOf(plan.layout, window.cell, window.direction);
		return std::any_of(sides.begin(), sides.end(), isHere);
	});
	if (plan.props) {
		std::erase_if(*plan.props, isHere);
	}
	if (plan.characters) {
		std::erase_if(*plan.characters, isHere);
	}
}

// Las esquinas, con sus paredes. Las del borde del trozo solo se llevan si están torcidas: si no, se quedan como estén.
void transferBends(const Maze& from, Maze& to, const std::vector<int>& cells, const Placement& place) {
	const auto goes = [&](int cell) { return cell >= 0 && cells[cell] >= 0; };
	for (int cell = 0; cell < from.cellCount() && !(from.bends.empty() && to.bends.empty()); ++cell) {
		if (!goes(cell)) {
			continue;
		}
		const Cell here = from.cellOf(cell);
		const Cell there = to.cellOf(cells[cell]);
		for (const int alongX : {East, West}) {
			for (const int alongZ : {South, North}) {
				const Bend bend = from.bendAt(here[0] + (alongX == East), here[2] + (alongZ == South));
				if (bend == Bend{} && !(goes(from.neighborOf(cell, alongX)) && goes(from.neighborOf(cell, alongZ)))) {
					continue;
				}
				const auto isOn = [&](int side) { return place.directions[alongX] == side || place.directions[alongZ] == side ? 1 : 0; };
				std::array<int, 3> moved = {0, 0, 0};
				moved[axisOf(place.directions[East])] = signOf(place.directions[East]) * bend.x;
				moved[axisOf(place.directions[South])] = signOf(place.directions[South]) * bend.z;
				setBend(to, there[0] + isOn(East), there[2] + isOn(South), {static_cast<std::int8_t>(moved[0]), static_cast<std::int8_t>(moved[2])});
			}
		}
	}
}

// Las esquinas de ese trozo que ya no son de ninguna pared a la vista, en ninguna planta, vuelven a su sitio.
void straightenCorners(Maze& maze, const BlockArea& area) {
	const auto isUsed = [&](int x, int z) {
		for (int floor = 0; floor < maze.size[1]; ++floor) {
			for (const Cell& cell : {Cell{x - 1, floor, z - 1}, Cell{x, floor, z - 1}, Cell{x - 1, floor, z}, Cell{x, floor, z}}) {
				const bool isInside = cell[0] >= 0 && cell[0] < maze.size[0] && cell[2] >= 0 && cell[2] < maze.size[2];
				if (isInside && (maze.isInUse(maze.indexOf(cell)) || maze.isHollow(maze.indexOf(cell)))) {
					return true;
				}
			}
		}
		return false;
	};
	for (int z = area.corner[2]; z <= area.corner[2] + area.depth; ++z) {
		for (int x = area.corner[0]; x <= area.corner[0] + area.width; ++x) {
			if (maze.bendAt(x, z) != Bend{} && !isUsed(x, z)) {
				setBend(maze, x, z, {});
			}
		}
	}
}

// Lleva las celdas de un plano al otro. De copiar, pegar y dar la vuelta solo cambia adónde va cada una.
void transfer(const Blueprint& from, Blueprint& to, const Placement& place) {
	const Maze& maze = from.layout;
	std::vector<int> cells(maze.cellCount());
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		cells[cell] = place.cellOf(cell);
	}
	const auto placeOf = [&](int cell) { return cell < 0 ? -1 : cells[cell]; };
	// Las plataformas que iban por aquí se van. De la que solo pasa un trozo, se verá al final si aún cabe.
	std::erase_if(to.rafts, [&](const RaftPlan& raft) {
		const std::vector<int> row = listRow(to.layout, raft);
		return std::all_of(row.begin(), row.end(), [&](int cell) { return std::find(cells.begin(), cells.end(), cell) != cells.end(); });
	});
	removeTriggers(to, [&](int cell) { return cell >= 0 && std::find(cells.begin(), cells.end(), cell) != cells.end(); });

	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		const int there = cells[cell];
		if (there < 0) {
			continue;
		}
		emptyCell(to, there);
		to.materials[there] = from.materials[cell];
		to.lights[there] = from.lights[cell];
		to.burning[there] = from.burning[cell];
		to.foggy[there] = from.foggy[cell];
		to.gases[there] = from.gases[cell];
		to.waters[there] = from.waters[cell];
		to.currents[there] = from.currents[cell] < 0 ? -1 : place.directions[from.currents[cell]];
		to.crushers[there] = from.crushers[cell];
		to.lows[there] = from.lows[cell];
		to.ceilings[there] = from.ceilings[cell];
		setHall(to.layout, there, maze.isHall(cell));
		setRaise(to.layout, there, maze.raiseAt(cell));
		setDrop(to.layout, there, maze.dropAt(cell));
		to.tunes[there] = from.tunes[cell];
		to.ambiences[there] = from.ambiences[cell];
	}
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (const int direction : {East, South}) {
			if (cells[cell] < 0 || placeOf(maze.neighborOf(cell, direction)) < 0) {
				continue; // da a una celda que no va: ese paso se queda como esté
			}
			resetPassage(to, cells[cell], place.directions[direction], maze.hasLink(cell, direction));
			if (maze.hasLowWall(cell, direction) && !to.layout.hasLink(cells[cell], place.directions[direction])) {
				setLowWall(to.layout, cells[cell], place.directions[direction], true);
			}
		}
	}
	transferBends(maze, to.layout, cells, place);
	for (const DoorPlan& door : from.doors) {
		const bool isInside = axisOf(door.direction) != 1 && placeOf(door.cell) >= 0 && placeOf(maze.neighborOf(door.cell, door.direction)) >= 0;
		if (isInside && !hasColorDoor(to, cells[door.cell], place.directions[door.direction])) {
			to.doors.push_back(doorAt(to.layout, cells[door.cell], place.directions[door.direction], door.isSecret, door.isCracked, door.isAmbush));
		}
	}
	for (const WindowPlan& window : from.windows) {
		for (const Side& side : sidesOf(maze, window.cell, window.direction)) {
			if (placeOf(side.cell) >= 0 && !to.findWindow(cells[side.cell], place.directions[side.direction])) {
				to.windows.push_back(windowAt(to.layout, cells[side.cell], place.directions[side.direction], window.hasGlass));
			}
		}
	}
	for (const TrapPlan& trap : from.traps) {
		if (placeOf(trap.cell) >= 0) {
			to.traps.push_back({cells[trap.cell], place.directions[trap.direction]});
		}
	}
	std::erase_if(to.rafts, [&](const RaftPlan& raft) { return !fitsRaft(to, raft); });
	for (const RaftPlan& raft : from.rafts) {
		if (placeOf(raft.cell) >= 0 && placeOf(raft.end) >= 0) {
			const RaftPlan moved = {cells[raft.cell], cells[raft.end]};
			std::erase_if(to.rafts, [&](const RaftPlan& other) { return doMeet(to.layout, other, moved); });
			to.rafts.push_back(moved);
		}
	}
	// En una celda cabe una sola cosa: donde sigue habiendo algo, no se pone otra.
	for (const int cell : from.crystals) {
		if (placeOf(cell) >= 0 && !to.isTaken(cells[cell])) {
			to.crystals.push_back(cells[cell]);
		}
	}
	for (const ItemPlan& item : from.items) {
		if (placeOf(item.cell) >= 0 && !isUnique(item.kind) && !to.isTaken(cells[item.cell])) {
			to.items.push_back({item.kind, cells[item.cell]});
		}
	}
	for (SoundPlan sound : from.sounds) {
		if (placeOf(sound.cell) >= 0 && static_cast<int>(to.sounds.size()) < kMaxSounds) {
			sound.cell = cells[sound.cell];
			to.sounds.push_back(sound);
		}
	}
	for (SignPlan sign : from.signs) {
		if (placeOf(sign.cell) >= 0 && static_cast<int>(to.signs.size()) < kMaxSigns) {
			sign.cell = cells[sign.cell];
			sign.wall = place.directions[sign.wall];
			to.signs.push_back(sign);
		}
	}
	for (TriggerPlan trigger : from.triggers) {
		if (!isCopied(maze, trigger, [&](int cell) { return placeOf(cell) >= 0; })) {
			continue;
		}
		trigger.cell = cells[trigger.cell];
		trigger.target = cells[trigger.target];
		if (movesWall(trigger.effect)) {
			const DoorPlan wall = doorAt(to.layout, trigger.target, place.directions[trigger.direction]);
			trigger.target = wall.cell;
			trigger.direction = wall.direction;
		}
		if (hasRoomFor(to, trigger)) {
			to.triggers.push_back(trigger);
		}
	}
	if (from.props && to.props) { // si se ponen solos, ya saldrán
		for (Prop prop : *from.props) {
			if (placeOf(prop.cell) >= 0) {
				prop.cell = cells[prop.cell];
				prop.wall = place.directions[prop.wall];
				to.props->push_back(prop);
			}
		}
	}
	if (from.characters && to.characters) {
		for (const CharacterPlan& character : *from.characters) {
			if (placeOf(character.cell) >= 0 && static_cast<int>(to.characters->size()) < kMaxCharacters) {
				to.characters->push_back({character.kind, cells[character.cell]});
			}
		}
	}
}

// Un plano vacío para un bloque. Lleva los objetos y los personajes puestos a mano solo si aquel también.
Blueprint createBlock(const Blueprint& like, int width, int depth) {
	Blueprint block = createEmptyBlueprint({width, 1, depth});
	block.layout.start = -1; // no tiene, y así no estorban
	block.layout.exit = -1;
	block.props = like.props ? std::optional(std::vector<Prop>{}) : std::nullopt;
	block.characters = like.characters ? std::optional(std::vector<CharacterPlan>{}) : std::nullopt;
	return block;
}

} // namespace

bool BlockArea::contains(const Cell& cell) const {
	return cell[1] == corner[1] && cell[0] >= corner[0] && cell[0] < corner[0] + width && cell[2] >= corner[2] && cell[2] < corner[2] + depth;
}

BlockArea areaBetween(const Cell& one, const Cell& other) {
	return {{std::min(one[0], other[0]), one[1], std::min(one[2], other[2])}, std::abs(one[0] - other[0]) + 1, std::abs(one[2] - other[2]) + 1};
}

Blueprint copyBlock(const Blueprint& plan, const BlockArea& area) {
	Blueprint block = createBlock(plan, area.width, area.depth);
	transfer(plan, block, {[&](int index) {
		const Cell cell = plan.layout.cellOf(index);
		return area.contains(cell) ? block.layout.indexOf({cell[0] - area.corner[0], 0, cell[2] - area.corner[2]}) : -1;
	}});
	return block;
}

void pasteBlock(Blueprint& plan, const Blueprint& block, const Cell& corner) {
	const Cell& size = plan.layout.size;
	transfer(block, plan, {[&](int index) {
		const Cell cell = block.layout.cellOf(index);
		const Cell there = {corner[0] + cell[0], corner[1], corner[2] + cell[2]};
		const bool isInside = there[0] >= 0 && there[0] < size[0] && there[2] >= 0 && there[2] < size[2];
		return isInside ? plan.layout.indexOf(there) : -1;
	}});
}

void wipeBlock(Blueprint& plan, const BlockArea& area) {
	removeTriggers(plan, [&](int cell) { return cell >= 0 && area.contains(plan.layout.cellOf(cell)); });
	std::erase_if(plan.rafts, [&](const RaftPlan& raft) {
		const std::vector<int> row = listRow(plan.layout, raft);
		return std::any_of(row.begin(), row.end(), [&](int cell) { return area.contains(plan.layout.cellOf(cell)); });
	});
	for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
		if (!area.contains(plan.layout.cellOf(cell))) {
			continue;
		}
		emptyCell(plan, cell);
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (plan.layout.neighborOf(cell, direction) >= 0) {
				resetPassage(plan, cell, direction, false);
			}
		}
	}
	straightenCorners(plan.layout, area);
}

Blueprint turnBlock(const Blueprint& block) {
	const Cell& size = block.layout.size;
	Blueprint turned = createBlock(block, size[2], size[0]);
	const auto turn = [&](int index) {
		const Cell cell = block.layout.cellOf(index);
		return turned.layout.indexOf({size[2] - 1 - cell[2], 0, cell[0]});
	};
	transfer(block, turned, {turn, {South, North, Up, Down, West, East}}); // el este pasa al sur; el sur, al oeste...
	return turned;
}

Blueprint mirrorBlock(const Blueprint& block) {
	const Cell& size = block.layout.size;
	Blueprint mirrored = createBlock(block, size[0], size[2]);
	const auto flip = [&](int index) {
		const Cell cell = block.layout.cellOf(index);
		return mirrored.layout.indexOf({size[0] - 1 - cell[0], 0, cell[2]});
	};
	transfer(block, mirrored, {flip, {West, East, Up, Down, South, North}});
	return mirrored;
}

} // namespace meshmaze
