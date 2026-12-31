#include "game/floor_map.h"

#include "view/palette.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr float kTop = 82;
constexpr float kUnder = 72; // lo que deja por debajo
constexpr float kMargin = 18;
constexpr float kFloorWidth = 40;
constexpr Rgba kVeil = {0.008f, 0.012f, 0.028f, 0.88f}; // deja adivinar el laberinto por detrás

int floorOf(const Session& session, int cell) {
	return session.maze().cellOf(cell)[1];
}

// El plano, solo con lo que el jugador sabe: lo que ya ha cogido o abierto tampoco sale.
Blueprint describeKnown(const Session& session, bool showAll) {
	const Discovery& discovery = session.discovery();
	const auto isKnown = [&](int cell) { return showAll || discovery.hasSeenInside(cell); };
	const auto isSideKnown = [&](int cell, int direction) { return showAll || discovery.knowsSide(session.layout(), cell, direction); };

	Blueprint plan = session.now();
	plan.layout = showAll ? plan.layout : session.layout(); // sin las puertas secretas que no ha encontrado
	for (const Shutter& shutter : session.shutters()) {
		setLink(plan.layout, shutter.cell, shutter.direction, !shutter.isShut);
	}
	plan.guards.clear();									// van aparte, donde estén ahora
	plan.crystals.clear();
	for (const Crystal& crystal : session.crystals()) {
		if (!crystal.taken && isKnown(crystal.cell)) {
			plan.crystals.push_back(crystal.cell);
		}
	}
	plan.items.clear();
	for (const Item& item : session.items()) {
		if ((!session.hasTaken(item) || item.kind == ItemKind::Fountain) && isKnown(item.cell)) { // la fuente sigue ahí: PlanView la apaga
			plan.items.push_back({item.kind, item.cell});
		}
	}
	for (const Survivor& survivor : session.survivors()) {
		if (const int cell = session.layout().indexAt(survivor.position()); !survivor.isFollowing() && isKnown(cell)) {
			plan.items.push_back({ItemKind::Survivor, cell});
		}
	}
	for (const Bystander& person : session.bystanders()) {
		if (person.isAlive() && isKnown(person.cell())) {
			plan.items.push_back({ItemKind::Bystander, person.cell()});
		}
	}
	for (const SecurityCamera& camera : session.cameras()) {
		if (!camera.isBroken() && isKnown(camera.cell())) {
			plan.items.push_back({ItemKind::Camera, camera.cell()});
		}
	}
	for (const Cable& cable : session.cables()) {
		if (isKnown(cable.cell)) {
			plan.items.push_back({ItemKind::Cable, cable.cell});
		}
	}
	for (const Barrel& barrel : session.barrels()) {
		if (barrel.state != Barrel::State::Gone && isKnown(barrel.cell)) {
			plan.items.push_back({ItemKind::Barrel, barrel.cell});
		}
	}
	for (TeleportPlan& pair : plan.teleports) {
		pair = pair.isWhole() ? pair : TeleportPlan{}; // los que no tienen pareja, tampoco
		for (const int cell : {pair.one, pair.other}) {
			if (cell >= 0 && !isKnown(cell)) {
				pair.remove(cell);
			}
		}
	}
	if (session.hasFlashlight() || !isKnown(plan.flashlight)) {
		plan.flashlight = -1;
	}
	if (plan.secretExit >= 0 && !isKnown(plan.secretExit)) {
		plan.secretExit = -1;
	}
	plan.locks = {}; // las llaves sin puerta no están en la partida
	for (const Lock& lock : session.locks()) {
		LockPlan& known = plan.locks[lock.color];
		known.isLever = lock.isLever;
		known.isTimed = lock.isTimed();
		known.isTarget = lock.isTarget;
		known.keyCell = !lock.hasKey && isKnown(lock.keyCell) ? lock.keyCell : -1;
		known.cell = !lock.isOpen && isSideKnown(lock.cell, lock.direction) ? lock.cell : -1;
	}
	plan.doors.clear();
	for (const Door& door : session.doors()) {
		if (isSideKnown(door.cell, door.direction)) {
			plan.doors.push_back({door.cell, door.direction});
		}
	}
	for (const Secret& secret : session.secrets()) {
		if (showAll || secret.isFound || (secret.isCracked && isSideKnown(secret.cell, secret.direction))) {
			plan.doors.push_back({secret.cell, secret.direction, true, secret.isCracked, secret.isAmbush});
		}
	}
	plan.windows.clear();
	for (const Window& window : session.windows()) {
		if (isSideKnown(window.cell, window.direction)) {
			plan.windows.push_back({window.cell, window.direction, window.glass == Window::Glass::Whole});
		}
	}
	std::erase_if(plan.traps, [&](const TrapPlan& trap) { return !isSideKnown(trap.cell, oppositeOf(trap.direction)); });
	return plan;
}

} // namespace

void FloorMap::open(const Session& session) {
	m_playerFloor = floorOf(session, session.currentCell());
	m_floor = m_playerFloor;
}

void FloorMap::changeFloor(const Session& session, int steps) {
	m_floor = std::clamp(m_floor + steps, 0, session.maze().size[1] - 1);
}

float FloorMap::marginOf(const Maze& maze) {
	return maze.size[1] > 1 ? kMargin + kFloorWidth + 10 : kMargin;
}

void FloorMap::draw(Canvas& canvas, const Session& session, const std::vector<int>& hint, bool showAll) {
	if (floorOf(session, session.currentCell()) != m_playerFloor) {
		open(session);
	}
	const Maze& maze = session.maze();
	canvas.fillRect({0, 0, canvas.width(), canvas.height()}, kVeil);
	const float side = marginOf(maze); // a los dos lados, para que quede centrado
	m_plan.place({side, kTop, canvas.width() - 2 * side, canvas.height() - kUnder - kTop}, maze);

	PlanView::Marks marks;
	marks.session = &session;
	marks.isRestShown = showAll;
	marks.lights = session.plannedLights();
	marks.reachable.assign(maze.links.size(), true);
	marks.wayOut = hint;
	marks.wayColor = palette::kGold;
	// Los vigilantes, solo cuando pasan por donde ya ha estado; aguantando oleadas, siempre: hay que dar con el último. El jugador se dibuja
	// después, para que nada lo tape.
	for (const Guard& guard : session.guards()) {
		if (guard.isAlive() && (showAll || session.isHorde() || (!guard.isUnseen() && session.hasVisited(maze.indexAt(guard.position()))))) {
			marks.arrows.push_back({guard.position(), guard.stanceAt(1).yaw, palette::kRed});
		}
	}
	for (int number = 0; number < session.playerCount(); ++number) {
		const Color3& color = palette::kPlayers[number];
		if (number != session.watched() && !session.player(number).isAway() && !session.isVersus()) { // contra las demás, no se dice dónde están
			marks.arrows.push_back({session.player(number).position, session.player(number).look.yaw, {color[0], color[1], color[2]}});
		}
	}
	marks.arrows.push_back({session.position(), session.look().yaw, {1, 1, 1}});
	m_plan.draw(canvas, describeKnown(session, showAll), m_floor, marks);
	if (maze.size[1] > 1) {
		drawFloors(canvas, session, showAll);
	}
}

// Las plantas, como los botones de un ascensor. Un punto blanco dice en cuál está el jugador, y uno dorado, la salida.
void FloorMap::drawFloors(Canvas& canvas, const Session& session, bool showAll) const {
	const Maze& maze = session.maze();
	std::vector<bool> isKnown(maze.size[1], showAll);
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (session.discovery().knows(cell)) {
			isKnown[floorOf(session, cell)] = true;
		}
	}
	constexpr float kGap = 5;
	const auto count = static_cast<float>(maze.size[1]);
	const float bottom = canvas.height() - kUnder;
	const float height = std::min(36.0f, (bottom - kTop) / count - kGap);
	float y = (kTop + bottom - count * (height + kGap) + kGap) / 2;
	for (int floor = maze.size[1] - 1; floor >= 0; --floor) {
		const Rect rect = {kMargin, y, kFloorWidth, height};
		canvas.fillRect(rect, floor == m_floor ? palette::kButtonSelected : palette::kButton, 7);
		canvas.drawTextIn(rect, std::to_string(floor + 1), std::min(18.0f, height * 0.7f), isKnown[floor] ? palette::kText : palette::kTextOff);
		constexpr float kDot = 7;
		if (floor == m_playerFloor) {
			canvas.fillRect({rect.x + 3, y + (height - kDot) / 2, kDot, kDot}, {1, 1, 1}, kDot / 2);
		}
		if (floor == floorOf(session, maze.exit) && !session.isArena()) {
			canvas.fillRect({rect.x + rect.w - kDot - 3, y + (height - kDot) / 2, kDot, kDot}, palette::kGold, kDot / 2);
		}
		y += height + kGap;
	}
}

} // namespace meshmaze
