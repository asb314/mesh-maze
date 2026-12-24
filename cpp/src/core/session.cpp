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
// A esta distancia se coge un cristal.
constexpr double kReach = 0.48;
constexpr double kHintSeconds = 8;
constexpr double kHintPenalty = 15;
// Distancia entre dos ruidos de pasos.
constexpr double kStrideLength = 0.6;

// Un vigilante que va al azar no se aleja de su sitio más de estos pasos.
constexpr int kPatrolRange = 6;

// Lo que tarda en abrirse una puerta. Solo es dibujo: se puede pasar desde el primer momento.
constexpr double kDoorSeconds = 0.5;

// Diez segundos de margen, dos por celda del camino, quince por vigilante, que obliga a esperar o a dar
// un rodeo, y diez por llave, que hay que encontrar. Redondeado hacia arriba a múltiplos de cinco.
double targetFor(Maze maze, std::vector<Lock> locks, std::size_t guards) {
	// Lo que anda quien se sabe el camino: a por cada llave que haga falta, y a la salida.
	std::size_t steps = 0;
	int cell = maze.start;
	while (cell != maze.exit) {
		const std::vector<int> path = findNextPath(maze, locks, cell);
		if (path.empty()) {
			break; // no se puede terminar
		}
		steps += path.size() - 1;
		cell = path.back();
		for (Lock& lock : locks) {
			lock.hasKey = lock.hasKey || std::find(path.begin(), path.end(), lock.keyCell) != path.end();
			if (!lock.isOpen && lock.hasKey && (cell == lock.cell || cell == maze.neighborOf(lock.cell, lock.direction))) {
				lock.isOpen = true;
				setLink(maze, lock.cell, lock.direction, true);
			}
		}
	}
	const std::size_t total = 10 + 2 * steps + 15 * guards + 10 * locks.size();
	return std::ceil(static_cast<double>(total) / 5) * 5;
}

} // namespace

Session::Session(const Blueprint& blueprint) : m_blueprint(blueprint), m_maze(blueprint.layout) {
	for (int color = 0; color < kMaxDoors; ++color) {
		const LockPlan& lock = blueprint.locks[color];
		if (lock.hasDoor() && lock.hasKey()) {
			m_locks.push_back({color, lock.cell, lock.direction, lock.keyCell});
			setLink(m_maze, lock.cell, lock.direction, false);
		}
	}
	for (const int cell : blueprint.crystals) {
		m_crystals.push_back({cell});
	}
	m_targetSeconds = targetFor(m_maze, m_locks, blueprint.guards.size());
	m_visited.assign(m_maze.links.size(), false);
	m_crossed.assign(m_maze.links.size(), 0);
	m_visited[m_maze.start] = true;
	placeGuards();
	standAtStart();
}

// Al empezar, y cada vez que lo atrapa un vigilante.
void Session::standAtStart() {
	m_current = m_maze.start;
	m_walker = {};
	m_walker.position = standIn(m_maze, m_current);
	m_position = hasGravity() ? m_walker.position : centerOf(m_maze.cellOf(m_current));
	m_previous = m_position;
	lookAtOpening();
}

void Session::placeGuards() {
	const std::vector<int> fromStart = stepsFrom(layout(), m_maze.start);
	for (std::size_t i = 0; i < m_blueprint.guards.size(); ++i) {
		const GuardPlan& plan = m_blueprint.guards[i];
		const std::vector<int> fromHome = stepsFrom(layout(), plan.cell);
		std::vector<int> zone = {plan.cell};
		if (plan.patrol == Patrol::Random) {
			for (int cell = 0; cell < m_maze.cellCount(); ++cell) {
				if (cell != plan.cell && fromHome[cell] <= kPatrolRange && fromStart[cell] > kSafeSteps) {
					zone.push_back(cell);
				}
			}
		} else if (plan.patrol == Patrol::Route) {
			// A un punto al que no se llega no se puede ir: se lo salta.
			std::copy_if(plan.route.begin(), plan.route.end(), std::back_inserter(zone), [&](int cell) {
				return fromHome[cell] < kUnreachable;
			});
		}
		const std::string seed = "vigilante:" + std::to_string(i) + ":" + m_blueprint.seed;
		m_guards.emplace_back(m_maze, plan.cell, zone, seed, plan.patrol == Patrol::Route);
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
	if (hasGravity()) {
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
	touchLocks(seconds);
	if (m_started && !m_finished) {
		stepGuards(seconds);
	}
}

void Session::stepGuards(double seconds) {
	bool isCaught = false;
	for (Guard& guard : m_guards) {
		if (guard.step(layout(), m_maze, hasGravity(), m_position, seconds)) {
			m_events.push_back(GameEvent::GuardAlerted);
		}
		isCaught = isCaught || (m_current != m_maze.start && guard.touches(m_position));
	}
	if (!isCaught) {
		return;
	}
	// De vuelta al principio. Los cristales, lo explorado y el reloj se quedan como estaban.
	++m_timesCaught;
	m_events.push_back(GameEvent::Caught);
	standAtStart();
	for (Guard& guard : m_guards) {
		guard.reset(m_maze);
	}
}

bool Session::isChased() const {
	return std::any_of(m_guards.begin(), m_guards.end(), [](const Guard& guard) { return guard.isChasing(); });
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
	for (Crystal& crystal : m_crystals) {
		if (!crystal.taken && length(m_position - centerOf(m_maze.cellOf(crystal.cell))) < kReach) {
			crystal.taken = true;
			m_events.push_back(GameEvent::CrystalTaken);
		}
	}
	if (m_current == m_maze.exit) {
		m_finished = true;
		m_events.push_back(GameEvent::ExitReached);
	}
}

// Coge las llaves y abre las puertas que tenga al lado.
void Session::touchLocks(double seconds) {
	int blocking = -1;
	for (std::size_t i = 0; i < m_locks.size(); ++i) {
		Lock& lock = m_locks[i];
		if (!lock.hasKey && length(m_position - centerOf(m_maze.cellOf(lock.keyCell))) < kReach) {
			lock.hasKey = true;
			m_events.push_back(GameEvent::KeyTaken);
		}
		if (lock.isOpen) {
			lock.openness = std::min(1.0, lock.openness + seconds / kDoorSeconds);
		} else if (isAtDoor(m_maze, lock, hasGravity(), m_position)) {
			if (lock.hasKey) {
				lock.isOpen = true;
				setLink(m_maze, lock.cell, lock.direction, true);
				m_events.push_back(GameEvent::DoorOpened);
			} else {
				blocking = static_cast<int>(i);
			}
		}
	}
	if (blocking >= 0 && m_blockingLock < 0) {
		m_events.push_back(GameEvent::DoorBlocked); // solo al llegar, no todo el rato
	}
	m_blockingLock = blocking;
}

std::vector<int> Session::hintPath() const {
	return findNextPath(m_maze, m_locks, m_current);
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
