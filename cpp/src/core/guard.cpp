#include "core/guard.h"

#include <utility>

namespace meshmaze {

namespace {

// Celdas por segundo. El jugador vuela a 1,9 y anda a 1,7 (movement.cpp): corriendo se escapa.
constexpr double kPatrolSpeed = 0.9;
constexpr double kChaseSpeed = 1.4;
// Al descubrir al jugador se queda quieto un momento: es la ocasión de echar a correr.
constexpr double kAlertPause = 0.6;
// Al dejar de verlo aún lo sigue este tiempo: un par de esquinas.
constexpr double kMemorySeconds = 2.5;
constexpr double kPatrolPause = 0.8;
constexpr double kRestSeconds = 2.5;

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
	m_traveler.placeIn(maze, m_home);
	m_target = m_home;
	m_turn = 0;
	m_pause = 0;
	m_memory = 0;
	m_rest = 0;
}

void Guard::rest() {
	m_memory = 0;
	m_rest = kRestSeconds;
	m_target = m_home;
	m_turn = 0;
}

bool Guard::step(const Maze& layout, const Maze& maze, bool gravity, const Vec3& player, double seconds, int sight) {
	m_traveler.begin();
	if (m_rest > 0) {
		m_rest -= seconds;
		m_traveler.finish(seconds);
		return false;
	}
	const bool isDiscovery = look(maze, gravity, player, seconds, sight);
	if (m_pause > 0) {
		m_pause -= seconds;
	} else {
		move(layout, gravity, player, seconds);
	}
	m_traveler.finish(seconds, isChasing() ? std::optional(player) : std::nullopt);
	return isDiscovery;
}

// Busca al jugador con la mirada y decide si lo persigue. Devuelve true si acaba de descubrirlo.
bool Guard::look(const Maze& maze, bool gravity, const Vec3& player, double seconds, int sight) {
	const int playerCell = maze.indexAt(player);
	// La celda de inicio es un refugio: ahí ni lo ve ni lo sigue.
	const bool isSafe = playerCell == maze.start;
	if (!isSafe && canSee(maze, gravity, maze.indexAt(position()), playerCell, sight)) {
		const bool isDiscovery = m_memory <= 0;
		m_memory = kMemorySeconds;
		m_pause = isDiscovery ? kAlertPause : m_pause;
		return isDiscovery;
	}
	if (m_memory > 0) {
		m_memory = isSafe ? 0 : m_memory - seconds;
		if (m_memory <= 0) {
			m_pause = kPatrolPause; // lo ha perdido: se para a mirar y vuelve a la ronda
			m_target = m_home;
			m_turn = 0;
		}
	}
	return false;
}

// Va detrás del jugador o, si no lo persigue, sigue con su ronda.
void Guard::move(const Maze& layout, bool gravity, const Vec3& player, double seconds) {
	if (isChasing()) {
		m_traveler.moveTo(layout, gravity, layout.indexAt(player), player, kChaseSpeed * seconds);
		return;
	}
	const Vec3 goal = centerOf(layout.cellOf(m_target));
	m_traveler.moveTo(layout, gravity, m_target, goal, kPatrolSpeed * seconds);
	if (position() == goal) {
		m_turn = m_inOrder ? (m_turn + 1) % m_zone.size() : m_random.below(static_cast<int>(m_zone.size()));
		m_target = m_zone[m_turn];
		m_pause = kPatrolPause;
	}
}

} // namespace meshmaze
