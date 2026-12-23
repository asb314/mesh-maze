#include "core/session.h"

#include "core/random.h"

#include <algorithm>
#include <numbers>
#include <utility>

namespace meshmaze {

namespace {

constexpr double kPi = std::numbers::pi;
// No se deja mirar recto arriba o abajo: ahí «adelante» deja de tener sentido.
constexpr double kPitchLimit = 1.55;
// A esta distancia de su centro se coge un cristal o se alcanza la salida.
constexpr double kReach = 0.48;
constexpr double kHintSeconds = 8;
constexpr double kHintPenalty = 15;
// Distancia entre dos ruidos de pasos.
constexpr double kStrideLength = 0.6;

// Diez segundos de margen y dos por celda del camino, redondeado hacia arriba a múltiplos de cinco.
double targetFor(const Maze& maze) {
	const double steps = static_cast<double>(findPath(maze, maze.start, maze.exit).size()) - 1;
	return std::ceil((10 + 2 * steps) / 5) * 5;
}

} // namespace

Session::Session(const Level& level)
	: m_level(level),
	  m_maze(generateMaze(level.size, level.seed, level.longCorridors)),
	  m_current(m_maze.start),
	  m_visited(m_maze.links.size(), false),
	  m_crossed(m_maze.links.size(), 0),
	  m_targetSeconds(targetFor(m_maze)) {
	m_visited[m_current] = true;
	m_walker.position = standIn(m_maze, m_current);
	m_position = level.gravity ? m_walker.position : centerOf(m_maze.cellOf(m_current));
	m_previous = m_position;
	placeCrystals();
	lookAtOpening();
}

// Los cristales van en callejones sin salida elegidos al azar: así hay motivo para explorarlos.
void Session::placeCrystals() {
	std::vector<int> deadEnds;
	for (int cell = 0; cell < m_maze.cellCount(); ++cell) {
		if (m_maze.linkCount(cell) == 1 && cell != m_maze.start && cell != m_maze.exit) {
			deadEnds.push_back(cell);
		}
	}
	Random random("cristales:" + m_level.seed);
	while (static_cast<int>(m_crystals.size()) < m_level.crystals && !deadEnds.empty()) {
		const int choice = random.below(static_cast<int>(deadEnds.size()));
		m_crystals.push_back({deadEnds[choice]});
		deadEnds.erase(deadEnds.begin() + choice);
	}
}

// Se empieza mirando a un paso y no a una pared. Los horizontales tienen preferencia.
void Session::lookAtOpening() {
	const std::pair<int, Look> options[] = {
		{East, {kPi / 2, 0}},
		{South, {kPi, 0}},
		{West, {-kPi / 2, 0}},
		{North, {0, 0}},
		{Up, {kPi * 0.75, 0.6}}, // hacia la esquina de la trampilla
		{Down, {kPi * 0.75, -0.6}},
	};
	for (const auto& [direction, look] : options) {
		if (m_maze.hasLink(m_current, direction)) {
			m_look = look;
			return;
		}
	}
}

void Session::turn(double yaw, double pitch) {
	m_look.yaw += yaw;
	m_look.pitch = std::clamp(m_look.pitch + pitch, -kPitchLimit, kPitchLimit);
}

void Session::step(const PlayerInput& input, double seconds) {
	m_previous = m_position;
	if (m_finished) {
		return;
	}
	if (m_level.gravity) {
		walk(input, seconds);
	} else {
		fly(input, seconds);
	}
	// El reloj arranca con el primer movimiento, no mientras se lee el consejo.
	m_started = m_started || !input.isIdle();
	if (m_started) {
		m_seconds += seconds;
	}
	m_hintLeft = std::max(0.0, m_hintLeft - seconds);
	enterCell(m_maze.indexAt(m_position));
	touchThings();
}

void Session::walk(const PlayerInput& input, double seconds) {
	// Al andar solo cuenta hacia dónde se mira en horizontal.
	const Basis basis = basisOf({m_look.yaw, 0});
	Vec3 direction = basis.forward * input.forward + basis.right * input.right;
	const double size = length(direction);
	if (size > 1) {
		direction = direction * (1 / size); // en diagonal no se corre más
	}

	const Walker before = m_walker;
	m_walker = stepWalk(m_maze, before, direction[0], direction[2], input.up, input.down, seconds);
	m_position = m_walker.position;

	// Ruidos: un paso cada cierta distancia, tanto por el suelo como por la escalera.
	if (m_walker.grounded && !before.grounded && before.fallSpeed < -1) {
		m_events.push_back(GameEvent::Landed);
	}
	if (m_walker.grounded || m_walker.climbing) {
		m_stepDistance += length(m_position - before.position);
	}
	if (m_stepDistance > kStrideLength) {
		m_stepDistance = 0;
		m_events.push_back(GameEvent::Step);
	}
}

void Session::fly(const PlayerInput& input, double seconds) {
	const Basis basis = basisOf(m_look);
	// Subir y bajar va con la vertical del laberinto, no con la de la mirada.
	const Vec3 vertical = {0, static_cast<double>(input.up) - static_cast<double>(input.down), 0};
	const Vec3 direction = basis.forward * input.forward + basis.right * input.right + vertical;
	const double push = std::min(1.0, std::hypot(input.forward, input.right));
	const double strength = input.up || input.down ? 1 : push;
	m_position = stepFlight(m_maze, m_position, direction, strength, seconds);
}

// Apunta por dónde se ha pasado; lo usan el mapa y las teclas encendidas.
void Session::enterCell(int cell) {
	if (cell == m_current) {
		return;
	}
	// Casi siempre son dos celdas vecinas, pero por una esquina se pueden cruzar dos pasos a la vez.
	const std::vector<int> path = findPath(m_maze, m_current, cell);
	for (std::size_t i = 1; i < path.size(); ++i) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (m_maze.neighborOf(path[i - 1], direction) == path[i]) {
				m_crossed[path[i - 1]] |= static_cast<std::uint8_t>(1 << direction);
				m_crossed[path[i]] |= static_cast<std::uint8_t>(1 << oppositeOf(direction));
			}
		}
		m_visited[path[i]] = true;
	}
	m_current = cell;
}

void Session::touchThings() {
	const auto isNear = [&](int cell) {
		return length(m_position - centerOf(m_maze.cellOf(cell))) < kReach;
	};
	for (Crystal& crystal : m_crystals) {
		if (!crystal.taken && isNear(crystal.cell)) {
			crystal.taken = true;
			m_events.push_back(GameEvent::CrystalTaken);
		}
	}
	if (isNear(m_maze.exit)) {
		m_finished = true;
		m_events.push_back(GameEvent::ExitReached);
	}
}

void Session::showHint() {
	if (m_finished || isHintVisible()) {
		return;
	}
	m_hintLeft = kHintSeconds;
	m_seconds += kHintPenalty;
	m_started = true;
}

std::vector<GameEvent> Session::takeEvents() {
	return std::exchange(m_events, {});
}

int Session::takenCount() const {
	return static_cast<int>(std::count_if(m_crystals.begin(), m_crystals.end(), [](const Crystal& crystal) {
		return crystal.taken;
	}));
}

unsigned Session::stars() const {
	if (!m_finished) {
		return 0;
	}
	unsigned stars = StarExit;
	if (takenCount() == static_cast<int>(m_crystals.size())) {
		stars |= StarCrystals;
	}
	if (m_seconds <= m_targetSeconds) {
		stars |= StarTime;
	}
	return stars;
}

} // namespace meshmaze
