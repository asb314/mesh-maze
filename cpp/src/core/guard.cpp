#include "core/guard.h"

#include <algorithm>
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
constexpr double kPainSeconds = 0.25;
// Al oír un disparo se vuelve un momento a escuchar y luego va, más despacio que persiguiendo.
constexpr double kHearingPause = 0.5;
constexpr double kSearchSpeed = 1.2;
constexpr double kSearchPause = 1.6; // y al llegar, busca un poco
constexpr double kSpotPause = 0.7;	 // en cada sitio, si tiene varios en los que mirar
constexpr double kFallSpeed = 1.5;
// Un tirador se para a apuntar, y brilla: da tiempo a apartarse. Más cerca de esto no dispara: va a por el jugador.
constexpr double kAimSeconds = 0.7;
constexpr double kReloadSeconds = 1.8;
constexpr double kShotDistance = 1.2;

} // namespace

bool canSee(const Maze& maze, bool gravity, int from, int to, int sight) {
	if (sight < 0) {
		return false; // ni a su lado
	}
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
	int cell = from;
	while (cell != to && cell >= 0) {
		cell = maze.hasLink(cell, direction) ? maze.neighborOf(cell, direction) : maze.beyondWindow(cell, direction);
	}
	return cell >= 0;
}

Guard::Guard(const Maze& maze, int home, std::vector<int> zone, const std::string& seed, bool inOrder, GuardKind kind)
	: m_home(home), m_zone(std::move(zone)), m_inOrder(inOrder), m_random(seed), m_kind(kind), m_health(kind == GuardKind::Spider ? kSpiderHealth : kGuardHealth) {
	reset(maze);
}

void Guard::reset(const Maze& maze) {
	if (!isAlive()) {
		return;
	}
	m_traveler.placeIn(maze, m_home);
	calmDown();
	m_pause = 0;
	m_memory = 0;
	m_rest = 0;
	m_reload = 0;
}

// Vuelve a su ronda.
void Guard::calmDown() {
	m_target = m_home;
	m_turn = 0;
	m_isSearching = false;
	m_isCutting = false;
	m_isLooking = false;
	m_spots.clear();
	m_trail = -1;
	m_aim = 0;
	m_hasShot = false;
}

void Guard::rest(double seconds) {
	m_memory = 0;
	m_rest = seconds;
	calmDown();
}

void Guard::hear(const Maze& layout, int cell) {
	if (goTo(layout, cell)) {
		m_isCutting = false;
		m_isLooking = false;
		m_pause = kHearingPause;
	}
}

void Guard::intercept(const Maze& layout, int cell) {
	if (goTo(layout, cell)) {
		m_isCutting = true;
		m_isLooking = false;
		m_pause = 0;
	}
}

int Guard::takeTrail() {
	return std::exchange(m_trail, -1);
}

void Guard::search(const Maze& layout, const std::vector<int>& spots) {
	if (!spots.empty() && goTo(layout, spots.front())) {
		m_isCutting = false;
		m_isLooking = true;
		m_spots.assign(spots.begin() + 1, spots.end());
	}
}

std::vector<int> Guard::spots() const {
	std::vector<int> all;
	if (isLooking()) {
		all = m_spots;
		all.push_back(m_target);
	}
	return all;
}

// Deja la ronda y va a esa celda. Si no puede o tiene algo mejor que hacer, devuelve false.
bool Guard::goTo(const Maze& layout, int cell) {
	const std::vector<int> path = findPath(layout, layout.indexAt(position()), cell);
	if (!isAlive() || isChasing() || m_rest > 0 || path.empty()) {
		return false;
	}
	m_isSearching = true;
	// Al inicio no entra: es un refugio. Se queda a la puerta.
	m_target = cell == layout.start && path.size() > 1 ? path[path.size() - 2] : cell;
	return true;
}

bool Guard::takeShot() {
	return std::exchange(m_hasShot, false);
}

void Guard::hurt(int damage) {
	if (!isAlive()) {
		return;
	}
	m_health -= damage;
	m_memory = isAlive() ? kMemorySeconds : 0;
	m_pain = isAlive() ? kPainSeconds : 0;
	m_pause = 0;
	m_rest = 0;
	m_isSearching = false;
	m_isCutting = false;
	m_aim = 0;
}

bool Guard::step(const Maze& layout, const Maze& maze, bool gravity, const Vec3& player, double seconds, int sight) {
	m_traveler.begin();
	if (!isAlive()) {
		fall(layout, gravity, seconds);
		m_traveler.finish(seconds);
		return false;
	}
	if (m_pain > 0) {
		m_pain -= seconds;
		m_traveler.finish(seconds, player);
		return false;
	}
	if (m_rest > 0) {
		m_rest -= seconds;
		m_traveler.finish(seconds);
		return false;
	}
	const bool isDiscovery = look(maze, gravity, player, seconds, sight);
	m_reload = std::max(0.0, m_reload - seconds);
	if (m_pause > 0) {
		m_pause -= seconds;
	} else if (!aim(player, seconds)) {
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
	m_seesPlayer = !isSafe && canSee(maze, gravity, maze.indexAt(position()), playerCell, sight);
	if (m_seesPlayer) {
		const bool isDiscovery = m_memory <= 0;
		m_memory = kMemorySeconds;
		m_pause = isDiscovery ? kAlertPause : m_pause;
		m_isSearching = false;
		m_isCutting = false;
		return isDiscovery;
	}
	if (m_memory > 0) {
		m_memory = isSafe ? 0 : m_memory - seconds;
		if (m_memory <= 0) {
			m_pause = kPatrolPause; // lo ha perdido: se para a mirar y vuelve a la ronda
			m_target = m_home;
			m_turn = 0;
			m_trail = isSafe ? -1 : playerCell;
		}
	}
	return false;
}

// Un tirador que ve al jugador se para a apuntar y le lanza una bola. Devuelve true mientras está en ello. Si lo pierde de
// vista antes de lanzarla, lo deja.
bool Guard::aim(const Vec3& player, double seconds) {
	if (m_kind != GuardKind::Shooter || !m_seesPlayer || m_reload > 0 || length(player - position()) < kShotDistance) {
		m_aim = 0;
		return false;
	}
	m_aim += seconds;
	if (m_aim >= kAimSeconds) {
		m_aim = 0;
		m_reload = kReloadSeconds;
		m_hasShot = true;
	}
	return true;
}

// Va detrás del jugador o, si no lo persigue, sigue con su ronda.
void Guard::move(const Maze& layout, bool gravity, const Vec3& player, double seconds) {
	if (isChasing()) {
		m_traveler.moveTo(layout, gravity, layout.indexAt(player), player, kChaseSpeed * seconds);
		return;
	}
	const Vec3 goal = centerOf(layout.cellOf(m_target));
	m_traveler.moveTo(layout, gravity, m_target, goal, (m_isCutting ? kChaseSpeed : m_isSearching ? kSearchSpeed : kPatrolSpeed) * seconds);
	if (position() == goal && isLooking() && !m_spots.empty()) {
		m_target = m_spots.front();
		m_spots.erase(m_spots.begin());
		m_pause = kSpotPause;
	} else if (position() == goal && m_isSearching) {
		const bool isNoise = isSearching() && !isLooking();
		calmDown();
		m_trail = isNoise ? layout.indexAt(goal) : -1;
		m_pause = kSearchPause;
	} else if (position() == goal) {
		m_turn = m_inOrder ? (m_turn + 1) % m_zone.size() : m_random.below(static_cast<int>(m_zone.size()));
		m_target = m_zone[m_turn];
		m_pause = kPatrolPause;
	}
}

// Con gravedad cae hasta el suelo de su celda. Si en medio hay una trampilla, a su lado.
void Guard::fall(const Maze& layout, bool gravity, double seconds) {
	m_dead += seconds;
	const int cell = layout.indexAt(position());
	Vec3 place = gravity ? centerOf(layout.cellOf(cell)) : position();
	if (gravity && layout.hasLink(cell, Down)) {
		place = place + Vec3{-0.2, 0, -0.2};
	}
	m_traveler.moveTo(layout, gravity, cell, place, kFallSpeed * seconds);
}

} // namespace meshmaze
