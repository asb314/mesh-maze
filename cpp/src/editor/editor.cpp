#include "core/bent_wall.h"
#include "editor/editor.h"

#include "core/cable.h"
#include "core/ceiling_shape.h"
#include "core/cell_height.h"
#include "core/cell_layers.h"
#include "core/crusher.h"
#include "core/fire.h"
#include "core/fountain.h"
#include "core/hall.h"
#include "core/hoist.h"
#include "core/language.h"
#include "core/lift.h"
#include "core/low_passage.h"
#include "core/low_wall.h"
#include "core/outdoors.h"
#include "core/raft.h"
#include "core/raised_floor.h"
#include "core/security_camera.h"
#include "core/stair.h"
#include "core/teleport.h"
#include "core/trap.h"
#include "core/water.h"
#include "core/window.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <type_traits>
#include <utility>

namespace meshmaze {

namespace {

constexpr std::size_t kUndoSteps = 200;
constexpr int kEscapeTimes[] = {0, 20, 30, 45, 60, 90, 120}; // los que ofrece changeEscape

// ¿Tienen los dos laberintos lo mismo en esa celda: los pasos, los muros bajos, los peldaños, y el suelo y el techo a la misma altura?
bool hasSameShape(const Maze& one, const Maze& other, int cell) {
	return one.links[cell] == other.links[cell] && one.hasLowWall(cell, East) == other.hasLowWall(cell, East) && one.hasLowWall(cell, South) == other.hasLowWall(cell, South) &&
		   one.isHall(cell) == other.isHall(cell) && one.stairAt(cell) == other.stairAt(cell) && one.isRamp(cell) == other.isRamp(cell) &&
		   one.raiseAt(cell) == other.raiseAt(cell) && one.dropAt(cell) == other.dropAt(cell);
}

// La celda de lo que está en una de las dos listas y no en la otra, o -1.
template <typename Thing>
int findListChange(const std::vector<Thing>& before, const std::vector<Thing>& after) {
	for (const auto& [one, other] : {std::pair{&after, &before}, {&before, &after}}) {
		for (const Thing& thing : *one) {
			if (std::find(other->begin(), other->end(), thing) == other->end()) {
				if constexpr (std::is_same_v<Thing, int>) {
					return thing; // una lista de celdas
				} else {
					return thing.cell;
				}
			}
		}
	}
	return -1;
}

// Una celda en la que dos planos no coinciden, o -1 si la diferencia no está en ningún sitio concreto.
int findChange(const Blueprint& before, const Blueprint& after) {
	const Maze& maze = after.layout;
	if (before.layout.size != maze.size) {
		return -1;
	}
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (!hasSameLayersAt(before, after, cell) || !hasSameShape(before.layout, maze, cell)) {
			return cell;
		}
	}
	for (std::size_t corner = 0; before.layout.bends != maze.bends; ++corner) { // la celda que la tiene al noroeste o, en el borde, la última
		const int x = static_cast<int>(corner) % (maze.size[0] + 1);
		const int z = static_cast<int>(corner) / (maze.size[0] + 1);
		if (before.layout.bendAt(x, z) != maze.bendAt(x, z)) {
			return maze.indexOf({std::min(x, maze.size[0] - 1), 0, std::min(z, maze.size[2] - 1)});
		}
	}
	if (before.layout.start != maze.start) {
		return maze.start;
	}
	if (before.layout.exit != maze.exit) {
		return maze.exit;
	}
	if (before.secretExit != after.secretExit) {
		return after.secretExit >= 0 ? after.secretExit : before.secretExit;
	}
	for (const int cell : {
			 findListChange(before.crystals, after.crystals),
			 findListChange(before.lifts, after.lifts),
			 findListChange(before.hoists, after.hoists),
			 findListChange(before.items, after.items),
			 findListChange(before.signs, after.signs),
			 findListChange(before.triggers, after.triggers),
			 findListChange(before.sounds, after.sounds),
			 findListChange(before.rafts, after.rafts),
		 }) {
		if (cell >= 0) {
			return cell;
		}
	}
	for (int color = 0; color < kMaxTeleports; ++color) {
		const TeleportPlan& one = after.teleports[color];
		const TeleportPlan& other = before.teleports[color];
		for (const auto& [now, then] : {std::pair{one.one, other.one}, {one.other, other.other}}) {
			if (now != then) {
				return now >= 0 ? now : then;
			}
		}
	}
	if (before.flashlight != after.flashlight) {
		return after.flashlight >= 0 ? after.flashlight : before.flashlight;
	}
	for (const int cell : {
			 before.props && after.props ? findListChange(*before.props, *after.props) : -1,
			 before.characters && after.characters ? findListChange(*before.characters, *after.characters) : -1,
			 findListChange(before.doors, after.doors),
			 findListChange(before.windows, after.windows),
			 findListChange(before.traps, after.traps),
		 }) {
		if (cell >= 0) {
			return cell;
		}
	}
	for (int color = 0; color < kMaxDoors; ++color) {
		const LockPlan& one = after.locks[color];
		const LockPlan& other = before.locks[color];
		if (one.keyCell != other.keyCell) {
			return one.hasKey() ? one.keyCell : other.keyCell;
		}
		if (one != other) {
			return one.hasDoor() ? one.cell : other.cell;
		}
	}
	for (std::size_t i = 0; i < std::max(before.guards.size(), after.guards.size()); ++i) {
		if (i >= after.guards.size() || i >= before.guards.size() || before.guards[i] != after.guards[i]) {
			return i < after.guards.size() ? after.guards[i].cell : before.guards[i].cell;
		}
	}
	return -1;
}

// ¿Cabe ese objeto, contando con las ventanas, los lanzaclavos y los carteles?
bool fitsHere(const Blueprint& plan, const Prop& other) {
	return !findSign(plan, other.cell, other.wall) && fitsProp(plan.layout, other, listAirs(plan.layout, plan.materials)) && (other.kind == PropKind::Curtain || !plan.findWindow(other.cell, other.wall)) && !plan.findTrap(other.cell, other.wall);
}

// El plano con una pared entera en ese lado, para saber qué cabría en ella.
Blueprint wallUp(const Blueprint& plan, const Spot& spot) {
	Blueprint walled = plan;
	if (plan.layout.neighborOf(spot.cell, spot.direction) >= 0) {
		setLink(walled.layout, spot.cell, spot.direction, false);
	}
	return walled;
}

// Quita lo que ya no cabe donde está, después de cualquier cambio.
void dropMisfits(Blueprint& plan) {
	// Lo primero: de las escaleras y las salas altas depende lo que cabe alrededor. Al quitar una escalera puede sobrar la que iba a su lado.
	for (int cell = 0; cell < plan.layout.cellCount() && !plan.layout.stairs.empty(); ++cell) {
		if (plan.layout.hasStair(cell) && !fitsStair(plan, cell)) { // vuelve a ser una trampilla
			setStair(plan.layout, cell, -1);
			cell = -1;
		}
	}
	for (int cell = 0; cell < plan.layout.cellCount() && !plan.layout.halls.empty(); ++cell) {
		if (plan.layout.isHall(cell) && !fitsHall(plan, cell)) {
			setHall(plan.layout, cell, false);
		}
	}
	for (int cell = 0; cell < plan.layout.cellCount() && !plan.layout.lowWalls.empty(); ++cell) {
		for (const int direction : {East, South}) {
			if (plan.layout.hasLowWall(cell, direction) && !fitsLowWall(plan, cell, direction)) {
				setLowWall(plan.layout, cell, direction, false);
			}
		}
	}
	std::erase_if(plan.windows, [&](const WindowPlan& other) { return !fitsWindow(plan, other.cell, other.direction); });
	std::erase_if(plan.traps, [&](const TrapPlan& other) { return !fitsTrap(plan, other.cell, other.direction); });
	std::erase_if(plan.signs, [&](const SignPlan& other) { return !fitsSign(plan, other.cell, other.wall); });
	for (TeleportPlan& pair : plan.teleports) {
		for (const int cell : {pair.one, pair.other}) {
			if (cell >= 0 && !fitsTeleport(plan, cell)) {
				pair.remove(cell); // le han abierto una trampilla debajo
			}
		}
	}
	std::erase_if(plan.lifts, [&](int cell) { return !fitsLift(plan, cell); });
	for (const HoistShaft& shaft : listShafts(plan)) {
		if (!fitsShaft(plan, shaft)) { // vuelve a ser una escalera
			int cell = shaft.cell;
			for (int floor = 0; floor < shaft.floors; ++floor) {
				std::erase(plan.hoists, cell);
				cell = plan.layout.neighborOf(cell, Up);
			}
		}
	}
	plan.escapeSeconds = plan.idolCell() < 0 ? 0 : plan.escapeSeconds;
	for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
		plan.burning[cell] = plan.burning[cell] && fitsFire(plan, cell);
		plan.waters[cell] = fitsWater(plan, cell, plan.waters[cell]) ? plan.waters[cell] : Water::None;
		plan.currents[cell] = isDeep(plan.waters[cell]) ? plan.currents[cell] : -1;
		plan.crushers[cell] = plan.crushers[cell] && fitsCrusher(plan, cell);
		plan.lows[cell] = plan.lows[cell] && fitsLow(plan, cell);
	}
	std::erase_if(plan.rafts, [&](const RaftPlan& other) { return !fitsRaft(plan, other); });
	std::erase_if(plan.items, [&](const ItemPlan& other) {
		return (other.kind == ItemKind::Fountain && wallOfFountain(plan, other.cell) < 0) || (other.kind == ItemKind::Camera && !fitsCamera(plan, other.cell)) || (other.kind == ItemKind::Cable && !fitsCable(plan, other.cell));
	});
	settleHeights(plan);
	for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
		plan.ceilings[cell] = fitsCeilingShape(plan, cell) ? plan.ceilings[cell] : CeilingShape::Flat;
	}
	dropBends(plan);
	if (plan.props) {
		// Los objetos que se han quedado sin pared, sin suelo o sin techo desaparecen.
		std::erase_if(*plan.props, [&](const Prop& other) { return !fitsHere(plan, other); });
	}
	if (plan.characters) {
		// Y los personajes que se han quedado sin suelo, o a los que se les ha puesto algo encima.
		std::erase_if(*plan.characters, [&](const CharacterPlan& other) { return !fitsCharacter(plan, other.cell); });
	}
	std::erase_if(plan.triggers, [&](const TriggerPlan& other) { return !fitsTrigger(plan, other); });
}

// De medio en medio paso: la línea que deja recto un zigzag pasa entre las esquinas de dentro y las de fuera.
Vec3 snap(const Vec3& point) {
	return {std::round(2 * point[0]) / 2, 0, std::round(2 * point[2]) / 2};
}

// Al mover un vigilante o una llave, sus disparadores van detrás.
void moveTriggers(Blueprint& plan, Cause cause, int from, int to) {
	for (TriggerPlan& trigger : plan.triggers) {
		trigger.cell = trigger.cause == cause && trigger.cell == from ? to : trigger.cell;
		trigger.target = trigger.effect == Effect::Say ? trigger.cell : cause == Cause::Fall && trigger.effect == Effect::Appear && trigger.target == from ? to : trigger.target;
	}
}

} // namespace

Spot spotAhead(const Blueprint& plan, const Vec3& eye, const Vec3& direction, int cells) {
	const Maze& maze = plan.layout;
	Cell cell = maze.placeOf(eye);
	for (int axis = 0; axis < 3; ++axis) {
		cell[axis] = std::clamp(cell[axis], 0, maze.size[axis] - 1);
	}
	for (int index = maze.indexOf(cell);; --cells) {
		// De los lados hacia los que va la mirada, el que tiene más cerca.
		int side = -1;
		double nearest = std::numeric_limits<double>::infinity();
		for (int way = 0; way < kDirectionCount; ++way) {
			if (const double distance = maze.reachTo(index, way, eye, direction); distance < nearest) {
				nearest = distance;
				side = way;
			}
		}
		if (side < 0) {
			return {};
		}
		if (cells <= 1 || !maze.hasLink(index, side) || plan.hasDoor(index, side)) {
			return {index, side};
		}
		index = maze.neighborOf(index, side);
	}
}

// ---------------------------------------------------------------------------------------------
// Deshacer
// ---------------------------------------------------------------------------------------------

void Editor::begin() {
	release(); // con un botón de la pantalla, a mitad de un trazo: van por separado
	m_before = m_blueprint;
}

void Editor::commit() {
	dropMisfits(m_blueprint);
	if (m_blueprint == m_before) {
		return;
	}
	m_undo.push_back(std::move(m_before));
	if (m_undo.size() > kUndoSteps) {
		m_undo.erase(m_undo.begin());
	}
	m_redo.clear();
	++m_revision;
}

int Editor::swapWith(std::vector<Blueprint>& from, std::vector<Blueprint>& to) {
	if (from.empty() || m_isDrawing) {
		return -1;
	}
	to.push_back(std::exchange(m_blueprint, std::move(from.back())));
	from.pop_back();
	m_guard = std::min(m_guard, static_cast<int>(m_blueprint.guards.size()));
	++m_revision;
	return findChange(to.back(), m_blueprint);
}

int Editor::undo() {
	return swapWith(m_undo, m_redo);
}

int Editor::redo() {
	return swapWith(m_redo, m_undo);
}

// ---------------------------------------------------------------------------------------------
// Trazos
// ---------------------------------------------------------------------------------------------

void Editor::press(const Spot& spot, bool isErasing) {
	if (m_isDrawing || spot.cell < 0) {
		return;
	}
	if (tool == Tool::Block && isErasing) {
		m_selection = isPasting() ? m_selection : std::nullopt;
		stopPasting();
		return;
	}
	begin();
	m_isDrawing = true;
	m_isErasing = isErasing;
	m_hasMoved = false;
	m_heading = -1;
	m_isMovingGuard = false;
	m_movingCharacter = tool == Tool::Guard && character ? findCharacter(spot.cell) : -1;
	if (tool == Tool::Guard && !character && !isErasing) {
		// Pulsar encima de un vigilante lo elige. Con uno de ronda elegido, pulsar en otro sitio añade un punto.
		const std::vector<GuardPlan>& guards = m_blueprint.guards;
		const int found = findGuard(spot.cell);
		m_guard = found >= 0 ? found : m_guard;
		const bool isNew = m_guard == static_cast<int>(guards.size());
		m_isMovingGuard = found >= 0 || (!isNew && guards[m_guard].patrol != Patrol::Route);
	}
	m_movingSound.reset();
	for (const SoundPlan& other : m_blueprint.sounds) {
		m_movingSound = other.cell == spot.cell ? std::optional(other) : m_movingSound;
	}
	m_movingEnd = putsTeleports() ? findTeleport(spot.cell) : -1;
	m_isMovingDoor = tool == Tool::Lock && spot.direction >= 0;
	m_spot = spot;
	if (tool == Tool::Block && !m_isPasting) {
		m_corner = spot.cell;
		m_selection = areaBetween(m_blueprint.layout.cellOf(spot.cell), m_blueprint.layout.cellOf(spot.cell));
		return;
	}
	if (tool == Tool::Corner) {
		m_corner = spot.cell;
		m_grip = cornerNear(spot.point);
		m_lineStart = snap(spot.point);
		bendTo(spot);
	} else if (tool == Tool::Passage) {
		m_corner = spot.cell; // espera a ver si se arrastra
	} else {
		apply(spot);
	}
	++m_revision;
}

std::array<int, 2> Editor::cornerNear(const Vec3& point) const {
	const Maze& maze = m_blueprint.layout;
	const int x = static_cast<int>(std::floor(point[0]));
	const int z = static_cast<int>(std::floor(point[2]));
	std::array<int, 2> best = {0, 0};
	double nearest = std::numeric_limits<double>::infinity();
	for (int row = std::max(0, z - 1); row <= std::min(maze.size[2], z + 2); ++row) {
		for (int column = std::max(0, x - 1); column <= std::min(maze.size[0], x + 2); ++column) {
			const Vec3 place = maze.cornerAt(column, row);
			if (const double range = length({place[0] - point[0], 0, place[2] - point[2]}); range < nearest) {
				nearest = range;
				best = {column, row};
			}
		}
	}
	return best;
}

std::optional<BlockArea> Editor::roundArea() const {
	const bool isRounding = tool == Tool::Corner && corner == CornerOption::Round && m_isDrawing && !m_isErasing;
	return isRounding ? std::optional(areaBetween(m_blueprint.layout.cellOf(m_corner), m_blueprint.layout.cellOf(m_spot.cell))) : std::nullopt;
}

std::optional<BlockArea> Editor::roomArea() const {
	const bool isDigging = tool == Tool::Passage && digsRoom && m_isDrawing && m_hasMoved;
	return isDigging ? std::optional(areaBetween(m_blueprint.layout.cellOf(m_corner), m_blueprint.layout.cellOf(m_spot.cell))) : std::nullopt;
}

std::optional<WallLine> Editor::guide() const {
	if (tool != Tool::Corner || corner != CornerOption::Align || !m_isDrawing || m_isErasing) {
		return std::nullopt;
	}
	return WallLine{m_lineStart, snap(m_spot.point)};
}

// Mientras se arrastra se vuelve cada vez a como estaba todo. El botón derecho devuelve a su sitio cada esquina por la que pasa.
void Editor::bendTo(const Spot& spot) {
	m_spot = spot;
	if (m_isErasing) {
		const auto [x, z] = cornerNear(spot.point);
		setBend(m_blueprint.layout, x, z, {});
		return;
	}
	m_blueprint = m_before;
	switch (corner) {
	case CornerOption::Move:
		setBend(m_blueprint.layout, m_grip[0], m_grip[1], bendTowards(m_before, m_grip[0], m_grip[1], spot.point));
		break;
	case CornerOption::Round:
		roundRoom(m_blueprint, m_corner, spot.cell);
		break;
	case CornerOption::Align:
		alignCorners(m_blueprint, guide()->from, guide()->to);
		break;
	}
}

void Editor::drag(const Spot& spot) {
	if (!m_isDrawing || spot.cell < 0 || spot == m_spot) {
		return;
	}
	if (tool == Tool::Block && !m_isPasting) {
		m_selection = areaBetween(m_blueprint.layout.cellOf(m_corner), m_blueprint.layout.cellOf(spot.cell));
		m_spot = spot;
		return;
	}
	++m_revision;
	if (tool == Tool::Corner) {
		bendTo(spot);
		return;
	}
	if (tool == Tool::Passage && digsRoom) { // mientras se arrastra se ve ya cómo queda
		m_spot = spot;
		m_hasMoved = true;
		m_blueprint = m_before;
		digRoom(*roomArea(), !m_isErasing);
		return;
	}
	const bool isMoving = tool == Tool::Start || tool == Tool::Exit || tool == Tool::Guard || tool == Tool::Lock || (tool == Tool::Light && light == LightOption::Flashlight) ||
						  putsTeleports() || tool == Tool::Block || (tool == Tool::Sound && sound == SoundOption::Source);
	if (isMoving && !m_isErasing) {
		// Lo que se lleva con el ratón no debe borrar aquello por lo que pasa: se vuelve a como estaba todo
		// y se pone en el sitio nuevo.
		if (!m_isMovingDoor || spot.direction >= 0) {
			m_spot = spot;
			m_blueprint = m_before;
			apply(m_isMovingDoor ? spot : Spot{spot.cell, -1});
		}
		return;
	}

	const Maze& maze = m_blueprint.layout;
	const Cell to = maze.cellOf(spot.cell);
	// El ratón puede saltarse celdas si va deprisa: se recorren todas, primero a lo ancho.
	for (const int axis : {0, 2, 1}) {
		while (maze.cellOf(m_spot.cell)[axis] != to[axis]) {
			const int direction = axis * 2 + (to[axis] > maze.cellOf(m_spot.cell)[axis] ? 0 : 1);
			const int next = maze.neighborOf(m_spot.cell, direction);
			if (tool == Tool::Passage) {
				setPassage(m_spot.cell, direction, !m_isErasing);
			}
			m_hasMoved = true;
			m_heading = direction;
			m_spot = {next, -1};
			if (tool != Tool::Passage) {
				apply(m_spot);
			}
		}
	}
	m_spot = spot;
}

void Editor::release() {
	if (!m_isDrawing) {
		return;
	}
	m_isDrawing = false;
	if (tool == Tool::Passage && !m_hasMoved && m_spot.direction >= 0) {
		// Un clic junto a una pared la quita, y junto a un paso, la pone.
		const bool isOpen = m_blueprint.layout.hasLink(m_spot.cell, m_spot.direction);
		setPassage(m_spot.cell, m_spot.direction, !isOpen && !m_isErasing);
	}
	commit();
}

// Lo que hace la herramienta en un sitio, al pulsar y en cada celda por la que se arrastra.
void Editor::apply(const Spot& spot) {
	Blueprint& plan = m_blueprint;
	const int cell = spot.cell;
	const bool putsThing = tool == Tool::Start || tool == Tool::Exit || tool == Tool::Crystal || tool == Tool::Guard || (tool == Tool::Lock && spot.direction < 0) || (tool == Tool::Light && light == LightOption::Flashlight);
	if (putsThing && !m_isErasing && plan.layout.isInStair(cell)) {
		return; // en una escalera de peldaños no cabe nada: antes hay que quitarla
	}
	switch (tool) {
	case Tool::Passage:
		break; // lo llevan drag() y release()
	case Tool::Hatch:
		applyWay(cell);
		break;
	case Tool::Start:
	case Tool::Exit: {
		if (tool == Tool::Exit && m_isErasing) {
			plan.secretExit = plan.secretExit == cell ? -1 : plan.secretExit; // la otra se mueve, pero no se quita
			break;
		}
		if (tool == Tool::Exit && putsSecretExit) {
			if (makeRoom(cell)) {
				plan.secretExit = cell;
			}
			break;
		}
		int& mine = tool == Tool::Start ? plan.layout.start : plan.layout.exit;
		int& other = tool == Tool::Start ? plan.layout.exit : plan.layout.start;
		if (m_isErasing || mine == cell) {
			break; // siempre hay uno: se mueve, no se quita
		}
		const int start = tool == Tool::Start ? cell : other == cell ? mine : other;
		if (findGuard(start) >= 0) {
			break; // no se empieza encima de un vigilante
		}
		if (other == cell) {
			other = mine; // se cambian el sitio
		}
		removeThings(cell);
		mine = cell;
		break;
	}
	case Tool::Crystal:
		// Se quita lo que haya, sea lo que sea lo elegido.
		if (m_isErasing) {
			std::erase(plan.crystals, cell);
			std::erase_if(plan.items, [&](const ItemPlan& other) { return other.cell == cell; });
		} else if (makeRoom(cell)) {
			if (item) {
				std::erase_if(plan.items, [&](const ItemPlan& other) { return isUnique(*item) && other.kind == *item; });
				plan.items.push_back({*item, cell});
			} else {
				plan.crystals.push_back(cell);
			}
		}
		break;
	case Tool::Guard:
		if (character) {
			applyCharacter(cell);
		} else {
			applyGuard(cell);
		}
		break;
	case Tool::Lock:
		applyLock(spot);
		break;
	case Tool::Material:
		if (ceiling != CeilingShape::Flat) {
			plan.ceilings[cell] = m_isErasing || !fitsCeilingShape(plan, cell) ? CeilingShape::Flat : ceiling;
		} else {
			plan.materials[cell] = m_isErasing ? Material::Plain : material;
		}
		break;
	case Tool::Prop:
		applyProp(spot);
		break;
	case Tool::Light:
		applyLight(spot);
		break;
	case Tool::Sound:
		applySound(cell);
		break;
	case Tool::Sign: // al pinchar se abre para escribirlo (writeSign): aquí solo se quita
		std::erase_if(m_blueprint.signs, [&](const SignPlan& other) { return m_isErasing && other.cell == cell && (spot.direction < 0 || other.wall == spot.direction); });
		break;
	case Tool::Trigger: // se ponen con dos clics (addTrigger): aquí se quitan los de esa celda o, si no hay, los que hacen pasar algo en ella
		if (m_isErasing && std::erase_if(plan.triggers, [&](const TriggerPlan& other) { return other.cell == cell; }) == 0) {
			std::erase_if(plan.triggers, [&](const TriggerPlan& other) { return other.target == cell; });
		}
		break;
	case Tool::Block:
		pasteBlock(plan, *m_block, pasteArea(cell).corner);
		break;
	case Tool::Corner:
		break; // lo lleva bendTo()
	}
}

// Arrastrando, el agua corre hacia donde va el ratón. Con un clic, gira: cada vez, hacia el siguiente de los pasos de la celda.
// Si no había agua, la pone.
void Editor::applyCurrent(int cell) {
	Blueprint& plan = m_blueprint;
	if (m_isErasing) {
		plan.currents[cell] = -1;
		return;
	}
	if (!isDeep(plan.waters[cell])) {
		if (plan.burning[cell] || !fitsWater(plan, cell, Water::Deep)) {
			return;
		}
		plan.waters[cell] = Water::Deep;
	}
	if (m_heading >= 0) {
		plan.currents[cell] = m_heading;
		if (const int before = plan.layout.neighborOf(cell, oppositeOf(m_heading)); before >= 0 && isDeep(plan.waters[before])) {
			plan.currents[before] = m_heading;
		}
		return;
	}
	const int now = plan.currents[cell];
	int next = (now + 1) % kDirectionCount;
	for (int turn = 1; turn < kDirectionCount && !plan.layout.hasLink(cell, next); ++turn) {
		next = (next + 1) % kDirectionCount;
	}
	plan.currents[cell] = next;
}

// Un montacargas pasa por todas las plantas seguidas: al añadir una subida, las que ya había encima y debajo son también suyas.
void Editor::applyHoist(int cell) {
	Blueprint& plan = m_blueprint;
	const Maze& maze = plan.layout;
	const int first = m_isErasing && !maze.hasLink(cell, Up) ? maze.neighborOf(cell, Down) : cell; // al quitar, si no se sube, la bajada
	if (first < 0 || maze.neighborOf(first, Up) < 0) {
		return;
	}
	setPassage(first, Up, !m_isErasing);
	std::erase(plan.hoists, first);
	if (m_isErasing) {
		return;
	}
	int bottom = first;
	while (maze.hasLink(bottom, Down)) {
		bottom = maze.neighborOf(bottom, Down);
	}
	for (int next = bottom; maze.hasLink(next, Up); next = maze.neighborOf(next, Up)) {
		std::erase(plan.lifts, next);
		std::erase(plan.hoists, next);
		plan.hoists.push_back(next);
	}
	std::sort(plan.hoists.begin(), plan.hoists.end());
}

// Una plataforma recorre todo lo que queme o tenga agua en línea recta. Si ya había una, otro clic la cruza, si cabe.
void Editor::applyRaft(int cell) {
	Blueprint& plan = m_blueprint;
	const RaftPlan* const found = findRaft(plan, cell);
	const std::optional<RaftPlan> old = found ? std::optional(*found) : std::nullopt;
	if (m_isErasing) {
		std::erase(plan.rafts, old.value_or(RaftPlan{}));
		return;
	}
	const auto lengthOf = [&](const std::optional<RaftPlan>& run) { return run && run != old ? listRow(plan.layout, *run).size() : 0; };
	const std::optional<RaftPlan> along = findRun(plan, cell, East);
	const std::optional<RaftPlan> across = findRun(plan, cell, South);
	const std::optional<RaftPlan>& chosen = lengthOf(across) > lengthOf(along) ? across : along;
	if (lengthOf(chosen) == 0) {
		return;
	}
	std::erase_if(plan.rafts, [&](const RaftPlan& other) { return doMeet(plan.layout, other, *chosen); }); // dos no pueden pasar por el mismo sitio
	plan.rafts.push_back(*chosen);
}

// Una escalera de peldaños, o una rampa, hacia el primer lado en el que quepa: mejor, si sigue a otra que tenga al lado, si ya se llega a su entrada y si arriba
// hay algo. Otro clic la gira; y si era de las otras, la cambia por una de estas.
void Editor::applyStair(int cell) {
	Blueprint& plan = m_blueprint;
	const int foot = plan.layout.isStairwell(cell) ? plan.layout.neighborOf(cell, Down) : cell; // también vale señalar su hueco
	const int old = plan.layout.stairAt(foot);
	if (m_isErasing) {
		if (old >= 0) {
			removeStair(foot);
			setPassage(foot, Up, false);
		}
		return;
	}
	const int above = plan.layout.neighborOf(foot, Up);
	if (above < 0 || (old >= 0 && m_hasMoved)) {
		return; // al arrastrar por encima se queda como está
	}
	const bool isRamp = way == kRampWay;
	if (old >= 0 && plan.layout.isRamp(foot) != isRamp) {
		remakeStair(plan.layout, foot, isRamp);
		return;
	}
	constexpr int kTurns[] = {North, East, South, West};
	const auto worth = [&](int way) {
		if (old >= 0) { // las siguientes, por orden
			const auto turnOf = [&](int side) { return std::find(std::begin(kTurns), std::end(kTurns), side) - std::begin(kTurns); };
			return static_cast<int>((turnOf(old) - turnOf(way) + 4) % 4);
		}
		const Maze& maze = plan.layout;
		const int entry = maze.neighborOf(foot, oppositeOf(way));
		const int landing = maze.neighborOf(above, way);
		const bool isBeside = std::any_of(std::begin(kTurns), std::end(kTurns), [&](int side) {
			const int beside = axisOf(side) != axisOf(way) ? maze.neighborOf(foot, side) : -1;
			return beside >= 0 && maze.stairAt(beside) == way && maze.isRamp(beside) == isRamp;
		});
		return 8 * isBeside + 4 * maze.hasLink(foot, oppositeOf(way)) + 2 * (landing >= 0 && maze.isInUse(landing)) + (entry >= 0 && maze.isInUse(entry));
	};
	std::vector<int> ways(std::begin(kTurns), std::end(kTurns));
	std::stable_sort(ways.begin(), ways.end(), [&](int one, int other) { return worth(one) > worth(other); });
	const Blueprint before = plan;
	for (const int way : ways) {
		if (way == old || !buildStair(plan.layout, foot, way, isRamp)) {
			continue;
		}
		std::erase(plan.lifts, foot);
		for (const int place : {foot, above}) { // en los lados que se han cerrado no puede quedar una puerta
			for (int side = 0; side < kDirectionCount; ++side) {
				if (!plan.layout.hasLink(place, side)) {
					removeDoor(place, side);
				}
			}
		}
		if (fitsStair(plan, foot)) {
			return;
		}
		plan = before;
	}
}

void Editor::removeStair(int cell) {
	Maze& maze = m_blueprint.layout;
	for (const int side : {East, West, South, North}) {
		const int beside = maze.neighborOf(cell, side);
		if (maze.hasStair(cell) && beside >= 0 && maze.hasStair(beside)) {
			setPassage(cell, side, false);
			setPassage(maze.neighborOf(cell, Up), side, false);
		}
	}
	setStair(maze, cell, -1);
}

void Editor::applyWay(int cell) {
	Blueprint& plan = m_blueprint;
	const bool isInTheWay = plan.layout.isInStair(cell) && !m_isErasing; // en una escalera de peldaños no cabe nada más
	if (m_isErasing && plan.hasTeleport(cell)) {
		for (TeleportPlan& pair : plan.teleports) {
			pair.remove(cell);
		}
	} else if (way == kFireWay) {
		plan.burning[cell] = !m_isErasing && fitsFire(plan, cell);
	} else if (way == kCurrentWay) {
		applyCurrent(cell);
	} else if (way == kCrusherWay) {
		plan.crushers[cell] = !m_isErasing && fitsCrusher(plan, cell);
	} else if (way == kLowWay) {
		plan.lows[cell] = !m_isErasing && fitsLow(plan, cell);
	} else if (way == kHallWay) {
		setHall(plan.layout, cell, !m_isErasing && fitsHall(plan, cell));
	} else if (way >= kDropWay) {
		setDrop(plan.layout, cell, m_isErasing ? 0 : way - kDropWay + 1); // si no cabe tanto, después se queda en lo que quepa
	} else if (way >= kRaiseWay) {
		setRaise(plan.layout, cell, m_isErasing ? 0 : way - kRaiseWay + 1);
	} else if (way == kStairWay || way == kRampWay) {
		applyStair(cell);
	} else if (way == kHoistWay) {
		applyHoist(cell);
	} else if (way == kRaftWay) {
		applyRaft(cell);
	} else if (way >= kWaterWay) {
		plan.burning[cell] = plan.burning[cell] && m_isErasing; // una cosa o la otra: al revés lo hace fitsWater
		if (m_isErasing || fitsWater(plan, cell, water())) {
			plan.waters[cell] = m_isErasing ? Water::None : water();
		}
	} else if (way < kTeleportWay) {
		// Al quitar, si no se sube, se quita la bajada.
		const bool isDown = m_isErasing && !plan.layout.hasLink(cell, Up);
		setPassage(cell, isDown ? Down : Up, !m_isErasing);
		removeStair(cell);
		std::erase(plan.lifts, cell);
		std::erase(plan.hoists, cell);
		if (way == kLiftWay && !m_isErasing && fitsLift(plan, cell)) {
			plan.lifts.push_back(cell);
			std::sort(plan.lifts.begin(), plan.lifts.end());
		}
	} else if (!m_isErasing && !isInTheWay && findTeleport(cell) < 0 && fitsTeleport(plan, cell) && makeRoom(cell)) {
		TeleportPlan& pair = plan.teleports[way - kTeleportWay];
		if (m_movingEnd >= 0) {
			(m_movingEnd == 0 ? pair.one : pair.other) = cell;
		} else if (pair.one < 0 || pair.other < 0) {
			(pair.one < 0 ? pair.one : pair.other) = cell;
		} else {
			pair = {pair.other, cell}; // ya están los dos: se cambia el que lleva más tiempo
		}
	}
}

// Cuál de los dos del color elegido está en esa celda, 0 o 1; o -1.
int Editor::findTeleport(int cell) const {
	const TeleportPlan& pair = m_blueprint.teleports[way - kTeleportWay];
	return pair.one == cell ? 0 : pair.other == cell ? 1 : -1;
}

void Editor::applyLight(const Spot& spot) {
	Blueprint& plan = m_blueprint;
	if (light > LightOption::Flashlight) {
		applyProp(spot);
	} else if (light == LightOption::Fog) {
		plan.foggy[spot.cell] = !m_isErasing;
		plan.gases[spot.cell] = m_isErasing ? plan.gases[spot.cell] : Gas::None; // o niebla o gas
	} else if (isGas(light)) {
		const int color = 1 + static_cast<int>(light) - static_cast<int>(LightOption::GreenGas);
		plan.gases[spot.cell] = m_isErasing ? Gas::None : static_cast<Gas>(color);
		plan.foggy[spot.cell] = m_isErasing && plan.foggy[spot.cell];
	} else if (light < LightOption::Fog) {
		plan.lights[spot.cell] = m_isErasing ? Light::Lit : static_cast<Light>(light); // las primeras son las de Light
	} else if (m_isErasing) {
		plan.flashlight = plan.flashlight == spot.cell ? -1 : plan.flashlight;
	} else if (makeRoom(spot.cell)) {
		plan.flashlight = spot.cell;
	}
}

// Un clic pone el sonido elegido, aunque ya hubiera otro. Arrastrando uno que ya estaba, se lleva tal como es.
void Editor::applySound(int cell) {
	Blueprint& plan = m_blueprint;
	if (sound == SoundOption::Music) {
		plan.tunes[cell] = m_isErasing ? Tune::Usual : tune;
		return;
	}
	if (sound == SoundOption::Ambience) {
		plan.ambiences[cell] = m_isErasing ? Noise::None : noise;
		return;
	}
	SoundPlan put = {noise, cell, reach, isRare};
	if (m_movingSound && m_movingSound->cell != cell && !m_isErasing) {
		std::erase(plan.sounds, *m_movingSound);
		put = *m_movingSound;
		put.cell = cell;
	}
	std::erase_if(plan.sounds, [&](const SoundPlan& other) { return other.cell == cell; });
	if (!m_isErasing && static_cast<int>(plan.sounds.size()) < kMaxSounds) {
		plan.sounds.push_back(put);
	}
}

bool Editor::usesSides() const {
	return tool == Tool::Passage || tool == Tool::Lock || tool == Tool::Prop || tool == Tool::Sign || (tool == Tool::Trigger && movesWall(effect) && triggerCell >= 0) || (tool == Tool::Light && light > LightOption::Flashlight);
}

int Editor::findGuard(int cell) const {
	const std::vector<GuardPlan>& guards = m_blueprint.guards;
	const auto found = std::find_if(guards.begin(), guards.end(), [&](const GuardPlan& guard) { return guard.cell == cell; });
	return found == guards.end() ? -1 : static_cast<int>(found - guards.begin());
}

void Editor::applyGuard(int cell) {
	std::vector<GuardPlan>& guards = m_blueprint.guards;
	const int found = findGuard(cell);
	if (m_isErasing) {
		if (found >= 0) {
			guards.erase(guards.begin() + found);
			m_guard = std::min(m_guard, static_cast<int>(guards.size()));
		} else if (m_guard < static_cast<int>(guards.size())) {
			std::erase(guards[m_guard].route, cell);
		}
		return;
	}
	if (found >= 0 || cell == m_blueprint.layout.start) {
		return; // en el inicio no: atraparía nada más empezar
	}
	if (m_guard == static_cast<int>(guards.size())) {
		if (m_guard < kMaxPlacedGuards) {
			guards.push_back({cell});
		}
	} else if (m_isMovingGuard) {
		moveTriggers(m_blueprint, Cause::Fall, guards[m_guard].cell, cell);
		guards[m_guard].cell = cell;
	} else {
		guards[m_guard].route.push_back(cell); // el siguiente punto de su ronda
	}
}

int Editor::findCharacter(int cell) const {
	const std::vector<CharacterPlan> characters = charactersOf(m_blueprint);
	const auto found = std::find_if(characters.begin(), characters.end(), [&](const CharacterPlan& other) { return other.cell == cell; });
	return found == characters.end() ? -1 : static_cast<int>(found - characters.begin());
}

// Pone un personaje. Encima de otro, lo cambia por el elegido; arrastrándolo, lo lleva a otro sitio.
void Editor::applyCharacter(int cell) {
	std::vector<CharacterPlan> characters = charactersOf(m_blueprint);
	const int found = findCharacter(cell);
	if (m_isErasing) {
		if (found >= 0) {
			characters.erase(characters.begin() + found);
			m_blueprint.characters = characters;
		}
		return;
	}
	if (found >= 0) {
		if (m_movingCharacter >= 0 && characters[found].kind == *character) {
			return; // es el que se arrastra, o se ha llevado encima de otro
		}
		characters[found].kind = *character;
	} else if (!fitsCharacter(m_blueprint, cell)) {
		return;
	} else if (m_movingCharacter >= 0) {
		characters[m_movingCharacter].cell = cell;
	} else if (static_cast<int>(characters.size()) < kMaxCharacters) {
		characters.push_back({*character, cell});
	} else {
		return;
	}
	m_blueprint.characters = characters;
}

void Editor::applyLock(const Spot& spot) {
	Blueprint& plan = m_blueprint;
	if (spot.direction < 0) {
		if (lock >= kNoColor && !m_isErasing) {
			return; // las que no llevan llave solo se ponen en un lado
		}
		if (m_isErasing) {
			for (LockPlan& other : plan.locks) {
				if (other.keyCell == spot.cell) {
					other.removeKey();
				}
			}
		} else if (plan.locks[lock].keyCell == spot.cell) {
			// Encima de la suya: de llave a palanca, de palanca a palanca con tiempo, de ahí a diana, y vuelta a empezar.
			LockPlan& own = plan.locks[lock];
			const bool isPlainLever = own.isLever && !own.isTimed && !own.isTarget;
			own.isLever = !own.isTarget;
			own.isTarget = own.isTimed;
			own.isTimed = isPlainLever;
		} else if (makeRoom(spot.cell)) {
			if (plan.locks[lock].hasKey()) {
				moveTriggers(plan, Cause::Take, plan.locks[lock].keyCell, spot.cell);
			}
			plan.locks[lock].keyCell = spot.cell;
		}
		return;
	}
	if (m_isErasing ? plan.findTrap(spot.cell, spot.direction) != nullptr : lock == kTrapColor) {
		applyTrap(spot);
		return;
	}
	if (m_isErasing ? plan.layout.hasLowWall(spot.cell, spot.direction) : lock == kLowWallColor) {
		applyLowWall(spot);
		return;
	}
	if (m_isErasing ? plan.findWindow(spot.cell, spot.direction) != nullptr : lock >= kGlassColor) {
		applyWindow(spot);
		return;
	}
	const int beyond = plan.layout.neighborOf(spot.cell, spot.direction);
	const bool isSecret = lock == kSecretColor || lock == kCrackColor || lock == kAmbushColor;
	if (beyond < 0 || (isSecret && axisOf(spot.direction) == 1 && !m_isErasing)) {
		return; // en un suelo no hay secretos: con gravedad, no se podrían empujar
	}
	const DoorPlan* old = plan.findDoor(spot.cell, spot.direction);
	const bool wasSecret = old && old->isSecret;
	removeDoor(spot.cell, spot.direction); // donde había otra, se cambia
	if (m_isErasing) {
		if (wasSecret) {
			setLink(plan.layout, spot.cell, spot.direction, false); // parecía una pared: eso es lo que queda
		}
		return;
	}
	setLink(plan.layout, spot.cell, spot.direction, true);
	if (lock >= kNoColor) {
		plan.doors.push_back(doorAt(plan.layout, spot.cell, spot.direction, isSecret, lock == kCrackColor, lock == kAmbushColor));
	} else {
		plan.locks[lock].cell = spot.cell;
		plan.locks[lock].direction = spot.direction;
	}
}

// Una ventana, en una pared o donde había un paso o una puerta. Donde hay otra, la cambia.
void Editor::applyWindow(const Spot& spot) {
	Blueprint& plan = m_blueprint;
	const WindowPlan window = windowAt(plan.layout, spot.cell, spot.direction, lock == kGlassColor);
	const auto isHere = [&](const WindowPlan& other) { return other.cell == window.cell && other.direction == window.direction; };
	if (m_isErasing) {
		std::erase_if(plan.windows, isHere);
		return;
	}
	if (fitsWindow(wallUp(plan, spot), spot.cell, spot.direction)) {
		std::erase_if(plan.windows, isHere);
		setPassage(spot.cell, spot.direction, false);
		plan.windows.push_back(window);
	}
}

// Un muro bajo, en una pared o donde había un paso, una puerta, una ventana o un lanzaclavos. Al quitarlo queda la pared entera.
void Editor::applyLowWall(const Spot& spot) {
	Blueprint& plan = m_blueprint;
	if (m_isErasing) {
		setLowWall(plan.layout, spot.cell, spot.direction, false);
		return;
	}
	Blueprint walled = wallUp(plan, spot);
	const WindowPlan window = windowAt(plan.layout, spot.cell, spot.direction);
	std::erase_if(walled.windows, [&](const WindowPlan& other) { return other.cell == window.cell && other.direction == window.direction; });
	if (const TrapPlan* trap = walled.findTrap(spot.cell, spot.direction)) {
		walled.traps.erase(walled.traps.begin() + (trap - walled.traps.data()));
	}
	if (fitsLowWall(walled, spot.cell, spot.direction)) {
		setPassage(spot.cell, spot.direction, false);
		plan.windows = walled.windows;
		plan.traps = walled.traps;
		setLowWall(plan.layout, spot.cell, spot.direction, true);
	}
}

// Un lanzaclavos en esa pared, que dispara hacia la celda desde la que se señala. Lo que hubiera ahí se quita.
void Editor::applyTrap(const Spot& spot) {
	Blueprint& plan = m_blueprint;
	const auto removeOld = [&] {
		if (const TrapPlan* old = plan.findTrap(spot.cell, spot.direction)) {
			plan.traps.erase(plan.traps.begin() + (old - plan.traps.data()));
		}
	};
	if (m_isErasing) {
		removeOld();
		return;
	}
	Blueprint walled = wallUp(plan, spot);
	walled.windows.clear();
	if (fitsTrap(walled, spot.cell, oppositeOf(spot.direction))) {
		removeOld();
		const WindowPlan window = windowAt(plan.layout, spot.cell, spot.direction);
		std::erase_if(plan.windows, [&](const WindowPlan& other) { return other.cell == window.cell && other.direction == window.direction; });
		setPassage(spot.cell, spot.direction, false);
		plan.traps.push_back({spot.cell, oppositeOf(spot.direction)});
	}
}

// El objeto que toca poner, sin decidir aún dónde.
Prop Editor::chosenProp() const {
	if (tool != Tool::Light) {
		return {prop};
	}
	const bool isSconce = light >= LightOption::Sconce;
	const int state = static_cast<int>(light) - static_cast<int>(isSconce ? LightOption::Sconce : LightOption::Lamp); // las tres de cada una, en el orden de Prop::variant
	return {isSconce ? PropKind::Sconce : PropKind::Lamp, 0, East, state * kLampModels};
}

// El modelo que sigue al de otro objeto de la misma clase. Las lámparas siguen encendidas, apagadas o flojas, según lo elegido.
int Editor::nextVariantOf(const Prop& other) const {
	if (tool != Tool::Light) {
		return (other.variant + 1) % countVariants(other.kind);
	}
	const Prop mine = chosenProp();
	const int model = other.variant % kLampModels;
	const bool isAlike = other.variant / kLampModels == mine.variant / kLampModels;
	return mine.variant + (isAlike ? (model + 1) % kLampModels : model); // si no, la enciende, la apaga o la afloja
}

// Un objeto contra la pared que se señala o, si se señala la celda, contra la primera en la que quepa. Encima de otro
// lo cambia; si es de la misma clase, por el siguiente modelo. Las lámparas del techo y las alcantarillas van siempre en
// el mismo sitio, se señale lo que se señale.
void Editor::applyProp(const Spot& spot) {
	std::vector<Prop> props = propsOf(m_blueprint);
	const bool isBigHere = std::any_of(props.begin(), props.end(), [&](const Prop& other) { return other.cell == spot.cell && fillsCell(other.kind); });
	if (tool == Tool::Prop && (m_isErasing ? isBigHere : fillsCell(prop))) {
		applyBigProp(spot);
		return;
	}
	Prop mine = chosenProp();
	mine.cell = spot.cell;
	const int side = fixedWallOf(mine.kind) >= 0 ? fixedWallOf(mine.kind) : spot.direction;
	const bool isAnyWall = side < 0;
	const auto isHere = [&](const Prop& other) {
		// Sin señalar una pared, valen las cuatro. Al quitar, también el techo y el suelo.
		return other.cell == spot.cell && (other.wall == side || (isAnyWall && (m_isErasing || axisOf(other.wall) != 1)));
	};
	const auto found = std::find_if(props.begin(), props.end(), isHere);
	if (m_isErasing) {
		if (found != props.end()) {
			std::erase_if(props, isHere);
			m_blueprint.props = props;
		}
		return;
	}
	if (found != props.end()) {
		mine.wall = found->wall;
		if (found->kind == mine.kind) {
			if (m_hasMoved) {
				return; // al arrastrar por encima se queda como está
			}
			mine.variant = nextVariantOf(*found);
		}
		if (fitsHere(m_blueprint, mine)) {
			*found = mine;
			m_blueprint.props = props;
		}
		return;
	}
	for (const int wall : {North, West, South, East, Up, Down}) {
		mine.wall = wall;
		if ((isAnyWall || side == wall) && fitsHere(m_blueprint, mine)) {
			// Uno distinto del último de su clase, para que no salgan todos iguales.
			const auto last = std::find_if(props.rbegin(), props.rend(), [&](const Prop& other) {
				return other.kind == mine.kind && isLit(other) == isLit(mine);
			});
			mine.variant = last == props.rend() ? mine.variant : nextVariantOf(*last);
			props.push_back(mine);
			m_blueprint.props = props;
			return;
		}
	}
}

// Un mueble grande llena su celda (ver fillsCell): al ponerlo, la cierra; al quitarlo, vuelve a abrirla. Otro clic lo cambia por el siguiente modelo o, junto
// a otra pared, lo gira.
void Editor::applyBigProp(const Spot& spot) {
	const Blueprint before = m_blueprint;
	std::vector<Prop> props = propsOf(m_blueprint);
	const auto found = std::find_if(props.begin(), props.end(), [&](const Prop& other) { return other.cell == spot.cell && fillsCell(other.kind); });
	if (m_isErasing) {
		props.erase(found);
		m_blueprint.props = props;
		for (const int direction : kSideWays) {
			if (m_blueprint.layout.hasLowWall(spot.cell, direction)) {
				setLowWall(m_blueprint.layout, spot.cell, direction, false);
				setPassage(spot.cell, direction, true);
			}
		}
		return;
	}
	Prop mine = {prop, spot.cell, spot.direction >= 0 && axisOf(spot.direction) != 1 ? spot.direction : North};
	if (found != props.end()) {
		const bool isSame = found->kind == prop;
		if (isSame && m_hasMoved) {
			return; // al arrastrar por encima se queda como está
		}
		const bool isTurned = spot.direction >= 0 && spot.direction != found->wall;
		mine.wall = isTurned ? mine.wall : found->wall;
		mine.variant = !isSame ? 0 : isTurned ? found->variant : nextVariantOf(*found);
	} else {
		if (!closeAround(spot.cell)) {
			m_blueprint = before;
			return;
		}
		const auto last = std::find_if(props.rbegin(), props.rend(), [&](const Prop& other) { return other.kind == prop; });
		mine.variant = last == props.rend() ? 0 : nextVariantOf(*last);
	}
	std::erase_if(props, [&](const Prop& other) { return other.cell == spot.cell && other.wall != Up; }); // las lámparas del techo se quedan
	props.push_back(mine);
	m_blueprint.props = props;
	if (!fitsHere(m_blueprint, mine)) {
		m_blueprint = before;
	}
}

// Cierra todos los pasos de una celda y deja, en su lugar, muros bajos. Una que ya estaba cerrada se abre así hacia las de al lado. Devuelve false si no puede ser.
bool Editor::closeAround(int cell) {
	const Maze& maze = m_blueprint.layout;
	const bool isBusy = std::any_of(m_blueprint.guards.begin(), m_blueprint.guards.end(), [&](const GuardPlan& guard) { return guard.cell == cell; });
	if (isBusy || maze.hasLink(cell, Up) || maze.hasLink(cell, Down) || !makeRoom(cell)) {
		return false;
	}
	if (m_blueprint.characters) {
		std::erase_if(*m_blueprint.characters, [&](const CharacterPlan& other) { return other.cell == cell; });
	}
	const bool wasClosed = maze.linkCount(cell) == 0;
	for (const int direction : kSideWays) {
		const int beyond = maze.neighborOf(cell, direction);
		if (maze.hasLink(cell, direction) || (wasClosed && beyond >= 0 && maze.linkCount(beyond) > 0)) {
			applyLowWall({cell, direction});
		}
	}
	return maze.linkCount(cell) == 0 && maze.isInUse(cell);
}

// Abre o cierra un paso. Si se cierra uno con puerta, la puerta desaparece.
void Editor::setPassage(int cell, int direction, bool isOpen) {
	Maze& maze = m_blueprint.layout;
	if (maze.neighborOf(cell, direction) < 0) {
		return;
	}
	setLink(maze, cell, direction, isOpen);
	if (!isOpen) {
		removeDoor(cell, direction);
	}
}

// Abre todos los pasos que hay dentro, y quita las puertas que quedarían en medio. O la rellena: cierra también los que dan afuera.
void Editor::digRoom(const BlockArea& area, bool isOpen) {
	const Maze& maze = m_blueprint.layout;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (const int direction : kSideWays) {
			const int next = maze.neighborOf(cell, direction);
			if (area.contains(maze.cellOf(cell)) && next >= 0 && (!isOpen || area.contains(maze.cellOf(next)))) {
				setPassage(cell, direction, isOpen);
				removeDoor(cell, direction);
			}
		}
	}
}

void Editor::removeDoor(int cell, int direction) {
	for (LockPlan& other : m_blueprint.locks) {
		if (other.isAt(m_blueprint.layout, cell, direction)) {
			other.cell = -1;
		}
	}
	if (const DoorPlan* door = m_blueprint.findDoor(cell, direction)) {
		m_blueprint.doors.erase(m_blueprint.doors.begin() + (door - m_blueprint.doors.data()));
	}
}

// Deja sitio para poner algo en la celda. Devuelve false si no puede ser: el inicio y la salida no se quitan.
bool Editor::makeRoom(int cell) {
	if (cell == m_blueprint.layout.start || cell == m_blueprint.layout.exit) {
		return false;
	}
	removeThings(cell);
	return true;
}

// En una celda cabe una sola cosa: lo que se pone quita lo que hubiera. Los vigilantes van aparte.
void Editor::removeThings(int cell) {
	std::erase(m_blueprint.crystals, cell);
	std::erase_if(m_blueprint.items, [&](const ItemPlan& other) { return other.cell == cell; });
	m_blueprint.flashlight = m_blueprint.flashlight == cell ? -1 : m_blueprint.flashlight;
	m_blueprint.secretExit = m_blueprint.secretExit == cell ? -1 : m_blueprint.secretExit;
	for (TeleportPlan& pair : m_blueprint.teleports) {
		pair.remove(cell);
	}
	for (LockPlan& other : m_blueprint.locks) {
		if (other.keyCell == cell) {
			other.removeKey();
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Copiar y pegar
// ---------------------------------------------------------------------------------------------

std::optional<BlockArea> Editor::selection() const {
	const Cell& size = m_blueprint.layout.size;
	const auto fits = [&](const BlockArea& area) { // al cambiar las medidas, o al deshacerlo, puede quedarse fuera
		return area.corner[0] + area.width <= size[0] && area.corner[1] < size[1] && area.corner[2] + area.depth <= size[2];
	};
	return tool == Tool::Block && m_selection && fits(*m_selection) ? m_selection : std::nullopt;
}

bool Editor::copySelection() {
	const std::optional<BlockArea> area = selection();
	if (area) {
		m_block = copyBlock(m_blueprint, *area);
	}
	return area.has_value();
}

void Editor::wipeSelection() {
	if (const std::optional<BlockArea> area = selection()) {
		begin();
		wipeBlock(m_blueprint, *area);
		commit();
	}
}

void Editor::startPasting() {
	release();
	tool = Tool::Block;
	m_isPasting = m_block.has_value();
}

void Editor::turnCopy() {
	m_block = m_block ? std::optional(turnBlock(*m_block)) : std::nullopt;
}

void Editor::mirrorCopy() {
	m_block = m_block ? std::optional(mirrorBlock(*m_block)) : std::nullopt;
}

BlockArea Editor::pasteArea(int cell) const {
	const Cell& size = m_block->layout.size;
	const Cell middle = m_blueprint.layout.cellOf(cell);
	return {{middle[0] - (size[0] - 1) / 2, middle[1], middle[2] - (size[2] - 1) / 2}, size[0], size[2]};
}

Blueprint Editor::pastedAt(int cell) const {
	Blueprint plan = m_blueprint;
	pasteBlock(plan, *m_block, pasteArea(cell).corner);
	dropMisfits(plan);
	return plan;
}

// ---------------------------------------------------------------------------------------------
// Otros cambios
// ---------------------------------------------------------------------------------------------

void Editor::selectGuard(int guard) {
	m_guard = std::clamp(guard, 0, static_cast<int>(m_blueprint.guards.size()));
}

void Editor::setPatrol(Patrol patrol) {
	if (m_guard < static_cast<int>(m_blueprint.guards.size())) {
		begin();
		m_blueprint.guards[m_guard].patrol = patrol;
		commit();
	}
}

void Editor::setGuardKind(GuardKind kind) {
	if (m_guard < static_cast<int>(m_blueprint.guards.size())) {
		begin();
		GuardPlan& guard = m_blueprint.guards[m_guard];
		guard.kind = kind;
		guard.traits.eyes = guard.traits.eyes == eyesOf(kind) ? Eyes::Usual : guard.traits.eyes; // ya es lo suyo
		commit();
	}
}

void Editor::setGuardTraits(const GuardTraits& traits) {
	if (m_guard < static_cast<int>(m_blueprint.guards.size())) {
		begin();
		m_blueprint.guards[m_guard].traits = traits;
		commit();
	}
}

void Editor::setGuardPresence(Presence presence) {
	if (m_guard < static_cast<int>(m_blueprint.guards.size())) {
		begin();
		m_blueprint.guards[m_guard].presence = presence;
		commit();
	}
}

void Editor::setCleverGuards(bool areClever) {
	begin();
	m_blueprint.cleverGuards = areClever;
	commit();
}

void Editor::setGravity(bool gravity) {
	begin();
	m_blueprint.gravity = gravity;
	commit();
}

void Editor::setHardFalls(bool hardFalls) {
	begin();
	m_blueprint.hardFalls = hardFalls;
	commit();
}

void Editor::setLand(Land land) {
	begin();
	m_blueprint.land = land;
	commit();
}

void Editor::setMusic(Tune music, int song) {
	begin();
	m_blueprint.music = music;
	m_blueprint.song = song;
	commit();
}

std::optional<SignPlan> Editor::signAt(const Spot& spot) const {
	if (spot.cell < 0) {
		return std::nullopt;
	}
	if (const SignPlan* const found = findSign(m_blueprint, spot.cell, spot.direction)) {
		return *found;
	}
	for (const int wall : {North, West, South, East}) {
		if ((spot.direction < 0 || spot.direction == wall) && fitsSign(m_blueprint, spot.cell, wall) && static_cast<int>(m_blueprint.signs.size()) < kMaxSigns) {
			return SignPlan{signKind, spot.cell, wall, ""};
		}
	}
	return std::nullopt;
}

void Editor::writeSign(const SignPlan& sign) {
	begin();
	std::vector<SignPlan>& signs = m_blueprint.signs;
	const auto found = std::find_if(signs.begin(), signs.end(), [&](const SignPlan& other) { return other.cell == sign.cell && other.wall == sign.wall; });
	if (sign.text.empty()) {
		signs.erase(found, found == signs.end() ? found : found + 1);
	} else if (found != signs.end()) {
		*found = sign;
	} else {
		signs.push_back(sign);
	}
	dropMisfits(m_blueprint); // el objeto que hubiera ahí
	commit();
}

std::string Editor::addTrigger(const Spot& spot) {
	TriggerPlan trigger = {.cause = cause, .cell = triggerCell, .effect = effect, .target = spot.cell};
	trigger.noise = effect == Effect::Ring ? ringing : Noise::None;
	trigger.seconds = effect == Effect::Flood || effect == Effect::Drain ? floodSeconds : 0;
	trigger.light = effect == Effect::Light ? nextLight : Light::Lit;
	const Maze& maze = m_blueprint.layout;
	std::optional<DoorPlan> wall;
	if (effect == Effect::Open) {
		if (spot.direction < 0 || axisOf(spot.direction) == 1 || maze.neighborOf(spot.cell, spot.direction) < 0) {
			return tr("Click near a side of the cell: that is the wall that opens. It can't be an outer one");
		}
		wall = doorAt(maze, spot.cell, spot.direction, true, false, true);
		const DoorPlan* const door = m_blueprint.findDoor(spot.cell, spot.direction);
		if (m_blueprint.hasDoor(spot.cell, spot.direction) && !(door && door->isAmbush)) {
			return tr("There is another door there. Remove it first");
		}
		if (findOpener(m_blueprint, wall->cell, wall->direction)) {
			return tr("Another trigger opens that wall already");
		}
		trigger.target = wall->cell;
		trigger.direction = wall->direction;
		wall = door ? std::nullopt : wall;
	} else if (effect == Effect::Close) {
		if (!fitsShutter(m_blueprint, spot.cell, spot.direction)) {
			return tr("Click near an open side of the cell, without a door: that is where the wall comes down");
		}
		const DoorPlan way = doorAt(maze, spot.cell, spot.direction);
		if (findCloser(m_blueprint, way.cell, way.direction)) {
			return tr("Another trigger closes that way already");
		}
		trigger.target = way.cell;
		trigger.direction = way.direction;
	} else if (effect == Effect::Flood && !fitsFlood(m_blueprint, spot.cell)) {
		return tr("The water can't reach the open air, a lift or a platform");
	} else if (effect == Effect::Drain && m_blueprint.waters[spot.cell] == Water::None) {
		return tr("There is no water in that cell. Put some there first");
	} else if (effect == Effect::Light && listRelit(m_blueprint, spot.cell).empty()) {
		return tr("In the open air there is no light to switch");
	} else if (effect == Effect::Appear && findGuard(spot.cell) < 0) {
		return tr("No guard starts in that cell. Put one there first");
	}
	if (!hasRoomFor(m_blueprint, trigger)) {
		return tr("There can be up to {} triggers, and only {} of them can move walls or lower the water", kMaxTriggers, kMaxWayTriggers);
	}
	begin();
	if (wall) {
		setLink(m_blueprint.layout, wall->cell, wall->direction, true);
		m_blueprint.doors.push_back(*wall);
	}
	std::vector<TriggerPlan>& triggers = m_blueprint.triggers;
	if (std::find(triggers.begin(), triggers.end(), trigger) == triggers.end()) {
		triggers.push_back(trigger);
	}
	triggerCell = -1;
	commit();
	return "";
}

TriggerPlan Editor::messageAt(int cell) const {
	const TriggerPlan message = {.cause = cause, .cell = cell, .effect = Effect::Say, .target = cell};
	const auto found = std::find_if(m_blueprint.triggers.begin(), m_blueprint.triggers.end(), [&](const TriggerPlan& other) {
		return other.cause == cause && other.cell == cell && other.effect == Effect::Say;
	});
	return found == m_blueprint.triggers.end() ? message : *found;
}

void Editor::writeMessage(const TriggerPlan& message) {
	begin();
	std::vector<TriggerPlan>& triggers = m_blueprint.triggers;
	const auto found = std::find_if(triggers.begin(), triggers.end(), [&](const TriggerPlan& other) {
		return other.cause == message.cause && other.cell == message.cell && other.effect == Effect::Say;
	});
	if (found != triggers.end()) {
		found->text = message.text; // sin texto, lo quita commit
	} else if (!message.text.empty() && hasRoomFor(m_blueprint, message)) {
		triggers.push_back(message);
	}
	commit();
}

void Editor::change(const std::function<void(Blueprint&)>& change) {
	begin();
	change(m_blueprint);
	m_guard = std::min(m_guard, static_cast<int>(m_blueprint.guards.size()));
	commit();
}

void Editor::changeEscape() {
	begin();
	const auto next = std::upper_bound(std::begin(kEscapeTimes), std::end(kEscapeTimes), m_blueprint.escapeSeconds);
	m_blueprint.escapeSeconds = next == std::end(kEscapeTimes) ? 0 : *next;
	commit();
}

void Editor::chooseNextOption(int step) {
	const auto next = [step](auto value, int count) { return static_cast<decltype(value)>((static_cast<int>(value) + step + count) % count); };
	switch (tool) {
	case Tool::Passage:
		digsRoom = !digsRoom;
		break;
	case Tool::Hatch:
		way = next(way, kWayOptionCount);
		break;
	case Tool::Exit:
		putsSecretExit = !putsSecretExit;
		break;
	case Tool::Crystal: {
		// El cristal y cada arma.
		const int chosen = next(item ? 1 + static_cast<int>(*item) : 0, 1 + kItemKindCount);
		item = chosen > 0 ? std::optional(static_cast<ItemKind>(chosen - 1)) : std::nullopt;
		break;
	}
	case Tool::Guard: {
		// Los vigilantes que haya, uno nuevo y cada clase de personaje.
		const int guards = std::min(static_cast<int>(m_blueprint.guards.size()) + 1, kMaxPlacedGuards);
		const int current = character ? guards + static_cast<int>(*character) : m_guard;
		const int chosen = next(current, guards + kCharacterKindCount);
		if (chosen < guards) {
			character.reset();
			selectGuard(chosen);
		} else {
			character = static_cast<CharacterKind>(chosen - guards);
		}
		break;
	}
	case Tool::Lock:
		lock = next(lock, kLockOptionCount);
		break;
	case Tool::Material: {
		// Las paredes y, después, los techos con forma.
		constexpr int kWalls = static_cast<int>(std::size(kCellMaterials));
		const int current = ceiling != CeilingShape::Flat ? kWalls + static_cast<int>(ceiling) - 1
															   : static_cast<int>(std::find(std::begin(kCellMaterials), std::end(kCellMaterials), material) - std::begin(kCellMaterials));
		const int chosen = next(current, kWalls + kCeilingShapeCount - 1);
		ceiling = chosen < kWalls ? CeilingShape::Flat : static_cast<CeilingShape>(chosen - kWalls + 1);
		material = chosen < kWalls ? kCellMaterials[chosen] : material;
		break;
	}
	case Tool::Corner:
		corner = next(corner, kCornerOptionCount);
		break;
	case Tool::Prop:
		prop = next(prop, kPropKindCount - kLampKindCount); // las lámparas se ponen con Tool::Light
		break;
	case Tool::Light:
		light = next(light, kLightOptionCount);
		break;
	case Tool::Sign:
		signKind = next(signKind, kSignKindCount);
		break;
	case Tool::Trigger:
		effect = next(effect, kEffectCount);
		triggerCell = -1;
		break;
	case Tool::Sound: // el primero de cada lista es «ninguno»: se salta
		if (sound == SoundOption::Music) {
			tune = static_cast<Tune>(1 + (static_cast<int>(tune) - 1 + step + kTuneCount - 1) % (kTuneCount - 1));
		} else {
			noise = static_cast<Noise>(1 + (static_cast<int>(noise) - 1 + step + kNoiseCount - 1) % (kNoiseCount - 1));
		}
		break;
	default:
		break; // las demás no tienen opciones
	}
}

void Editor::setOwnProps(bool isOwn) {
	begin();
	if (isOwn) {
		m_blueprint.props = propsOf(m_blueprint);
	} else {
		m_blueprint.props.reset();
	}
	commit();
}

void Editor::setOwnCharacters(bool isOwn) {
	begin();
	if (isOwn) {
		m_blueprint.characters = charactersOf(m_blueprint);
	} else {
		m_blueprint.characters.reset();
	}
	commit();
}

void Editor::setTexts(const std::string& name, const std::string& tip) {
	begin();
	m_blueprint.name = name;
	m_blueprint.tip = tip;
	commit();
}

void Editor::resize(const Cell& size) {
	if (!isValidSize(size) || m_isDrawing) {
		return;
	}
	begin();
	const Blueprint old = m_blueprint;
	const Maze& from = old.layout;
	Blueprint& plan = m_blueprint;
	plan.layout = createEmptyBlueprint(size).layout;
	clearLayers(plan);
	Maze& to = plan.layout;

	// El número de cada celda cambia con las medidas. Las que ya no caben pasan a ser -1.
	const auto move = [&](int index) {
		if (index < 0) {
			return -1;
		}
		const Cell cell = from.cellOf(index);
		return cell[0] < size[0] && cell[1] < size[1] && cell[2] < size[2] ? to.indexOf(cell) : -1;
	};
	const auto moveInside = [&](int index) {
		const Cell cell = from.cellOf(index);
		return to.indexOf({std::min(cell[0], size[0] - 1), std::min(cell[1], size[1] - 1), std::min(cell[2], size[2] - 1)});
	};
	const auto moveAll = [&](std::vector<int>& cells) {
		for (int& cell : cells) {
			cell = move(cell);
		}
		std::erase(cells, -1);
	};
	const auto moveThings = [&](auto& things) {
		for (auto& thing : things) {
			thing.cell = move(thing.cell);
		}
		std::erase_if(things, [](const auto& thing) { return thing.cell < 0; });
	};

	for (int index = 0; index < to.cellCount(); ++index) {
		const Cell cell = to.cellOf(index);
		const Cell near = {std::min(cell[0], from.size[0] - 1), std::min(cell[1], from.size[1] - 1), std::min(cell[2], from.size[2] - 1)};
		const int source = from.indexOf(near);
		if (near != cell) {
			spreadLayersAt(old, source, plan, index); // una celda nueva: sigue con la pared, la luz... de la más cercana
			continue;
		}
		copyLayersAt(old, source, plan, index);
		for (const int direction : {East, Up, South}) {
			if (from.hasLink(source, direction) && to.neighborOf(index, direction) >= 0) {
				setLink(to, index, direction, true);
			}
		}
		for (const int direction : {East, South}) {
			if (from.hasLowWall(source, direction) && to.neighborOf(index, direction) >= 0) {
				setLowWall(to, index, direction, true);
			}
		}
		setHall(to, index, from.isHall(source));
		setRaise(to, index, from.raiseAt(source));
		setDrop(to, index, from.dropAt(source));
		setStair(to, index, from.stairAt(source), from.isRamp(source));
	}
	for (int z = 0; z <= std::min(size[2], from.size[2]); ++z) {
		for (int x = 0; x <= std::min(size[0], from.size[0]); ++x) {
			setBend(to, x, z, from.bendAt(x, z));
		}
	}
	to.start = moveInside(from.start);
	to.exit = moveInside(from.exit);
	if (to.start == to.exit) {
		to.exit = to.start == to.cellCount() - 1 ? 0 : to.cellCount() - 1;
	}
	moveAll(plan.crystals);
	moveAll(plan.lifts);
	moveAll(plan.hoists);
	for (RaftPlan& other : plan.rafts) {
		other = {move(other.cell), move(other.end)};
	}
	std::erase_if(plan.rafts, [](const RaftPlan& other) { return other.cell < 0 || other.end < 0; });
	moveThings(plan.items);
	moveThings(plan.sounds);
	moveThings(plan.signs);
	for (TriggerPlan& other : plan.triggers) {
		other.cell = move(other.cell);
		other.target = move(other.target);
	}
	std::erase_if(plan.triggers, [](const TriggerPlan& other) { return other.cell < 0 || other.target < 0; });
	plan.flashlight = move(plan.flashlight);
	plan.secretExit = move(plan.secretExit);
	for (TeleportPlan& pair : plan.teleports) {
		pair = {move(pair.one), move(pair.other)};
	}
	if (plan.props) {
		moveThings(*plan.props);
	}
	if (plan.characters) {
		moveThings(*plan.characters);
	}
	for (DoorPlan& other : plan.doors) {
		const int beyond = move(from.neighborOf(other.cell, other.direction));
		other.cell = beyond < 0 ? -1 : move(other.cell);
	}
	std::erase_if(plan.doors, [](const DoorPlan& other) { return other.cell < 0; });
	moveThings(plan.windows); // si al otro lado ya no hay nada, dan afuera
	moveThings(plan.traps);
	for (LockPlan& other : plan.locks) {
		const int beyond = other.hasDoor() ? move(from.neighborOf(other.cell, other.direction)) : -1;
		other.cell = beyond < 0 ? -1 : move(other.cell);
		if (other.keyCell = move(other.keyCell); !other.hasKey()) {
			other.removeKey();
		}
	}
	for (GuardPlan& guard : plan.guards) {
		guard.cell = move(guard.cell);
		moveAll(guard.route);
	}
	std::erase_if(plan.guards, [&](const GuardPlan& guard) { return guard.cell < 0 || guard.cell == to.start; });
	// El inicio y la salida pueden haber caído donde ya había algo.
	removeThings(to.start);
	removeThings(to.exit);
	selectGuard(m_guard);
	commit();
}

void Editor::shufflePassages(const std::string& seed) {
	begin();
	Maze& maze = m_blueprint.layout;
	maze.links = generateMaze(maze.size, seed).links;
	for (const LockPlan& other : m_blueprint.locks) {
		if (other.hasDoor()) {
			setLink(maze, other.cell, other.direction, true);
		}
	}
	for (const DoorPlan& other : m_blueprint.doors) {
		setLink(maze, other.cell, other.direction, true);
	}
	commit();
}

void Editor::clear() {
	begin();
	Blueprint empty = createEmptyBlueprint(m_blueprint.layout.size);
	empty.name = m_blueprint.name;
	empty.tip = m_blueprint.tip;
	empty.seed = m_blueprint.seed;
	empty.gravity = m_blueprint.gravity;
	empty.land = m_blueprint.land;
	empty.music = m_blueprint.music;
	empty.song = m_blueprint.song;
	m_blueprint = empty;
	m_guard = 0;
	commit();
}

} // namespace meshmaze
