#include "core/guard.h"

#include <algorithm>
#include <utility>

namespace meshmaze {

namespace {

// Celdas por segundo. El jugador vuela a 1,9 y anda a 1,7 (movement.cpp): corriendo se escapa.
constexpr double kPatrolSpeed = 0.9;
constexpr double kChaseSpeed = 1.4;
// Con gravedad, por las trampillas va a la mitad: el jugador trepa a 1,3 y tiene que poder escapar también
// por las escaleras.
constexpr double kHatchShare = 0.5;
// Al descubrir al jugador se queda quieto un momento: es la ocasión de echar a correr.
constexpr double kAlertPause = 0.6;
// Al dejar de verlo aún lo sigue este tiempo: un par de esquinas.
constexpr double kMemorySeconds = 2.5;
constexpr double kPatrolPause = 0.8;

// Punto al que ir para pasar de una celda a la vecina: el centro de la puerta, o un poco más allá
// para que cambie de celda.
Vec3 gateOf(const Maze& maze, bool gravity, int cell, int next, const Vec3& position) {
	const Vec3 center = centerOf(maze.cellOf(cell));
	const Vec3 step = centerOf(maze.cellOf(next)) - center;
	if (!gravity || step[1] == 0) {
		return center + step * 0.55;
	}
	// Por una trampilla: primero se pone debajo (o encima) y luego sube o baja.
	const Vec3 hatch = {center[0] - 0.5 + kHatchCenter, position[1], center[2] - 0.5 + kHatchCenter};
	return length(hatch - position) > 0.01 ? hatch : hatch + Vec3{0, center[1] + step[1] * 0.55 - position[1], 0};
}

} // namespace

bool canSee(const Maze& maze, bool gravity, int from, int to, int sight) {
	const Cell a = maze.cellOf(from);
	const Cell b = maze.cellOf(to);
	int direction = -1;
	for (int axis = 0; axis < 3; ++axis) {
		if (a[axis] == b[axis]) {
			continue;
		}
		if (direction >= 0 || (gravity && axis == 1) || std::abs(a[axis] - b[axis]) > sight) {
			return false; // no están en línea, o están demasiado lejos
		}
		direction = axis * 2 + (b[axis] < a[axis] ? 1 : 0);
	}
	for (int cell = from; cell != to; cell = maze.neighborOf(cell, direction)) {
		if (!maze.hasLink(cell, direction)) {
			return false;
		}
	}
	return true;
}

Guard::Guard(const Maze& maze, int home, std::vector<int> zone, const std::string& seed, bool inOrder)
	: m_home(home), m_zone(std::move(zone)), m_inOrder(inOrder), m_random(seed) {
	reset(maze);
}

void Guard::reset(const Maze& maze) {
	m_position = centerOf(maze.cellOf(m_home));
	m_previous = m_position;
	m_target = m_home;
	m_turn = 0;
	m_pause = 0;
	m_memory = 0;
}

bool Guard::step(const Maze& layout, const Maze& maze, bool gravity, const Vec3& player, double seconds, int sight) {
	m_previous = m_position;
	const int playerCell = maze.indexAt(player);
	// La celda de inicio es un refugio: ahí ni lo ve ni lo sigue.
	const bool isSafe = playerCell == maze.start;
	bool isDiscovery = false;
	if (!isSafe && canSee(maze, gravity, maze.indexAt(m_position), playerCell, sight)) {
		isDiscovery = m_memory <= 0;
		m_memory = kMemorySeconds;
	} else if (m_memory > 0) {
		m_memory = isSafe ? 0 : m_memory - seconds;
		if (m_memory <= 0) {
			m_pause = kPatrolPause; // lo ha perdido: se para a mirar y vuelve a la ronda
			m_target = m_home;
			m_turn = 0;
		}
	}
	if (isDiscovery) {
		m_pause = kAlertPause;
	}
	if (m_pause > 0) {
		m_pause -= seconds;
		return isDiscovery;
	}

	if (m_memory > 0) {
		moveTo(layout, gravity, playerCell, player, kChaseSpeed * seconds);
		return isDiscovery;
	}
	const Vec3 goal = centerOf(maze.cellOf(m_target));
	moveTo(layout, gravity, m_target, goal, kPatrolSpeed * seconds);
	if (m_position == goal) {
		m_turn = m_inOrder ? (m_turn + 1) % m_zone.size() : m_random.below(static_cast<int>(m_zone.size()));
		m_target = m_zone[m_turn];
		m_pause = kPatrolPause;
	}
	return isDiscovery;
}

// Da un paso hacia un punto de esa celda. Mientras no esté en ella, va hacia la siguiente puerta.
void Guard::moveTo(const Maze& layout, bool gravity, int cell, const Vec3& point, double distance) {
	Vec3 goal = point;
	const int current = layout.indexAt(m_position);
	if (current != cell) {
		if (m_routeFrom != current || m_routeTo != cell) {
			const std::vector<int> path = findPath(layout, current, cell);
			if (path.empty()) {
				return; // el jugador, con el truco de las paredes, se ha metido donde no se llega
			}
			m_routeFrom = current;
			m_routeTo = cell;
			m_routeNext = path[1];
		}
		goal = gateOf(layout, gravity, current, m_routeNext, m_position);
	}
	const Vec3 way = goal - m_position;
	const double left = length(way);
	if (gravity && std::abs(way[1]) > 0.9 * left) {
		distance *= kHatchShare; // va casi en vertical: está en una trampilla
	}
	m_position = left <= distance ? goal : m_position + way * (distance / left);
}

} // namespace meshmaze
