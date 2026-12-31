#include "core/guard.h"

#include "core/discovery.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace meshmaze {

namespace {

// Celdas por segundo, sin contar la dificultad. El jugador vuela a 1,9 y anda a 1,7 (movement.cpp): corriendo se escapa.
constexpr double kPatrolSpeed = 0.9;
constexpr double kChaseSpeed = 1.4;
constexpr double kClosest = 0.9 * kGuardReach; // hasta dónde se acerca a quien persigue
// Al descubrir al jugador se queda quieto un momento, según la dificultad: es la ocasión de echar a correr.
constexpr double kAlertPause = 0.6;
// Al dejar de verlo aún lo sigue este tiempo, también según ella: un par de esquinas.
constexpr double kMemorySeconds = 2.5;
constexpr double kPatrolPause = 0.8;
constexpr double kPainSeconds = 0.25;
// Al oír un disparo se vuelve un momento a escuchar y luego va, más despacio que persiguiendo.
constexpr double kHearingPause = 0.5;
constexpr double kSearchSpeed = 1.2;
constexpr double kSearchPause = 1.6; // y al llegar, busca un poco
constexpr double kSpotPause = 0.7;	 // en cada sitio, si tiene varios en los que mirar
constexpr double kFallSpeed = 1.5;
// El que no ve a oscuras va a tientas: a la mitad de lo suyo y, si no persigue a nadie, parándose a cada paso.
constexpr double kGropeShare = 0.5;
constexpr double kGropePause = 0.5;
constexpr double kLongAgo = 1e6; // el que aún no ha salido cuenta como caído hace mucho
// Un tirador se para a apuntar, y brilla: da tiempo a apartarse. Más cerca de esto no dispara: va a por el jugador.
constexpr double kAimSeconds = 0.7;
constexpr double kReloadSeconds = 1.8;
constexpr double kShotDistance = 1.2;
// Un jefe lanza tres seguidas y tarda más en volver a empezar. Es más lento, y ve de más lejos al que está a la luz.
constexpr int kBurstShots = 3;
constexpr double kBurstGap = 0.3;
constexpr double kBossReload = 2.6;
constexpr double kBossSpeed = 1.1;
constexpr int kBossSight = 9;
// Un volador es algo más lento por los pasillos, pero sube y baja casi igual de deprisa.
constexpr double kFlyerSpeed = 1.2;
constexpr double kFlyerClimb = 0.8;
// Un perseguidor anda sin prisa. De ronda, se acerca a estos pasos de donde hay alguien.
constexpr double kPursuerSpeed = 1.1;
constexpr int kNearestTrack = 2;
constexpr int kFarthestTrack = 4;
// Un zombi va arrastrando los pies: el peligro es que vengan varios.
constexpr double kZombieSpeed = 0.8;
constexpr double kZombiePatrol = 0.5;
constexpr double kStubbornMemory = 2; // él y el perseguidor tardan el doble en olvidarse de alguien
// Una pelea entre dos: desde dónde se pegan, cada cuánto y lo que les dura el enfado.
constexpr double kBlowReach = 0.8;
constexpr double kBlowSeconds = 0.8;
constexpr double kAngerSeconds = 8;

} // namespace

std::vector<int> listAhead(const Maze& maze, int cell, int direction, int count) {
	std::vector<int> cells;
	while (static_cast<int>(cells.size()) < count) {
		cell = maze.hasLink(cell, direction) ? maze.neighborOf(cell, direction) : maze.beyondWindow(cell, direction);
		if (cell < 0) {
			break;
		}
		cells.push_back(cell);
	}
	return cells;
}

bool canSee(const Maze& maze, bool gravity, int from, int to, int sight, bool isFlying) {
	if (sight < 0) {
		return false; // ni a su lado
	}
	const Cell a = maze.cellOf(from);
	const Cell b = maze.cellOf(to);
	if (gravity && a[1] != b[1] && maze.isHall(a[1] > b[1] ? from : to)) { // en una sala alta, de una galería a lo que hay más abajo, en cualquier dirección
		return std::max({std::abs(a[0] - b[0]), std::abs(a[1] - b[1]), std::abs(a[2] - b[2])}) <= sight && isInSight(maze, gravity, maze.middleOf(from), maze.middleOf(to));
	}
	if (gravity && !maze.stairs.empty() && std::abs(a[1] - b[1]) == 1) { // por el hueco de una escalera, igual
		const Vec3 eye = maze.middleOf(from);
		const Vec3 way = maze.middleOf(to) - eye;
		const int upper = std::max(a[1], b[1]);
		const Vec3 hole = eye + way * ((upper - eye[1]) / way[1]); // por dónde cruza el suelo de la planta de arriba
		const bool isNear = std::max(std::abs(a[0] - b[0]), std::abs(a[2] - b[2])) <= sight;
		if (isNear && maze.isStairwell(maze.indexOf({static_cast<int>(hole[0]), upper, static_cast<int>(hole[2])}))) {
			return isInSight(maze, gravity, eye, eye + way);
		}
	}
	int direction = -1;
	for (int axis = 0; axis < 3; ++axis) {
		if (a[axis] == b[axis]) {
			continue;
		}
		if (direction >= 0 || (gravity && axis == 1 && !isFlying) || std::abs(a[axis] - b[axis]) > sight) {
			return false; // no están en línea, o están demasiado lejos
		}
		direction = axis * 2 + (b[axis] < a[axis] ? 1 : 0);
	}
	const bool isVertical = gravity && a[1] != b[1];
	if (isVertical && maze.platformBetween(from, std::min(a[1], b[1]) + 0.5, std::max(a[1], b[1]) + 0.5)) {
		return false;
	}
	int cell = from;
	int steps = 0;
	bool isThroughMouth = false; // la vista entra en un pasadizo bajo o sale de él
	while (cell != to && cell >= 0) {
		const int before = cell;
		if (isVertical && !maze.hasShaft(direction == Up ? cell : maze.neighborOf(cell, Down))) {
			return false; // una trampilla está en una esquina: por ella no se ve
		}
		cell = maze.hasLink(cell, direction) ? maze.neighborOf(cell, direction) : maze.beyondWindow(cell, direction);
		isThroughMouth = isThroughMouth || (cell >= 0 && maze.isLow(before) != maze.isLow(cell));
		++steps;
	}
	return cell >= 0 && (!isThroughMouth || steps == 1); // por la boca solo ve quien está justo delante
}

Guard::Guard(const Maze& maze, int home, std::vector<int> zone, const std::string& seed, bool inOrder, GuardKind kind, Skill skill, const GuardTraits& traits)
	: m_home(home), m_zone(std::move(zone)), m_inOrder(inOrder), m_random(seed), m_kind(kind), m_own(traits), m_skill(traitsOf(skill)), m_health(fullHealth()) {
	if (kind == GuardKind::Flyer) {
		m_traveler.setClimb(kFlyerClimb);
	}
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
	m_standing = 0;
}

void Guard::rise(const Maze& maze) {
	m_health = fullHealth();
	m_dead = 0;
	m_pain = 0;
	m_isFinished = false;
	reset(maze);
}

void Guard::standUp() {
	m_health = fullHealth();
	m_dead = 0;
	m_pain = 0;
	m_memory = 0;
	m_pause = 0;
	m_standing = kZombieStands;
	calmDown();
}

void Guard::hide() {
	m_health = 0;
	m_dead = kLongAgo;
}

bool Guard::isAway() const {
	return !isAlive() && m_dead >= kLongAgo;
}

void Guard::comeAt(const Maze& maze, int cell) {
	m_home = cell;
	m_zone = {cell};
	rise(maze);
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
	m_thrown = 0;
	m_hasShot = false;
	m_rival = -1;
}

void Guard::rest(double seconds) {
	m_memory = 0;
	m_rest = seconds;
	calmDown();
}

void Guard::hear(const Maze& layout, int cell) {
	const bool isComing = m_isSearching; // si ya iba a mirar, no se vuelve a parar: con un ruido detrás de otro, no llegaría nunca
	if (goTo(layout, cell)) {
		m_isCutting = false;
		m_isLooking = false;
		m_pause = isComing ? std::min(m_pause, kHearingPause) : kHearingPause;
	}
}

void Guard::seek(const Maze& layout, int cell) {
	if (goTo(layout, cell)) {
		m_isCutting = false;
		m_isLooking = false;
	}
}

void Guard::track(const Maze& layout, int cell) {
	const std::vector<int> steps = stepsFrom(layout, cell);
	std::vector<int> spots;
	for (int spot = 0; spot < layout.cellCount(); ++spot) {
		if (steps[spot] >= kNearestTrack && steps[spot] <= kFarthestTrack && spot != layout.start) {
			spots.push_back(spot);
		}
	}
	if (!spots.empty()) {
		seek(layout, spots[m_random.below(static_cast<int>(spots.size()))]);
	}
}

void Guard::intercept(const Maze& layout, int cell) {
	if (goTo(layout, cell)) {
		m_isCutting = true;
		m_isLooking = false;
		m_pause = 0;
	}
}

bool Guard::isStriking() const {
	return isFighting() && m_blow > kBlowSeconds - kPainSeconds;
}

// Lo que corre de verdad, si lo normal de su clase es eso.
double Guard::paceOf(double speed) const {
	return speed * m_skill.speed * speedOf(m_own.pace) * (m_isBlind ? kGropeShare : 1);
}

double Guard::chaseSpeed() const {
	return paceOf(m_kind == GuardKind::Boss ? kBossSpeed : m_kind == GuardKind::Flyer ? kFlyerSpeed : m_kind == GuardKind::Pursuer ? kPursuerSpeed : m_kind == GuardKind::Zombie ? kZombieSpeed : kChaseSpeed);
}

double Guard::patrolSpeed() const {
	return paceOf(m_kind == GuardKind::Zombie ? kZombiePatrol : kPatrolSpeed);
}

// Lo que sigue a alguien sin verlo.
double Guard::memorySeconds() const {
	return kMemorySeconds * m_skill.memory * (m_kind == GuardKind::Pursuer || m_kind == GuardKind::Zombie ? kStubbornMemory : 1);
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
	if (!isAlive() || isChasing() || isFighting() || m_rest > 0 || path.empty()) {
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

void Guard::hurt(int damage, bool isHeavy) {
	if (!isAlive()) {
		return;
	}
	if (isInvincible(m_kind)) {
		m_memory = memorySeconds();
		m_isSearching = false;
		return;
	}
	m_health -= damage;
	m_isFinished = !isAlive() && (isHeavy || damage >= kFinishingBlow);
	m_memory = isAlive() ? memorySeconds() : 0;
	m_pain = isAlive() ? kPainSeconds : 0;
	m_isSearching = false;
	m_isCutting = false;
	m_rival = -1;
	if (m_kind != GuardKind::Boss) { // él sigue con lo que hacía, también si descansa
		m_pause = 0;
		m_rest = 0;
		m_aim = 0;
	}
}

void Guard::fight(int rival) {
	if (!isAlive() || isInvincible(m_kind)) { // ni caso
		return;
	}
	const bool isNew = m_rival != rival;
	calmDown();
	m_memory = 0;
	m_pause = 0;
	m_rest = 0;
	m_blow = isNew ? kBlowSeconds / 2 : m_blow;
	m_rival = rival;
	m_anger = kAngerSeconds;
}

void Guard::makePeace() {
	calmDown();
	m_pause = kSearchPause;
}

bool Guard::duel(const Maze& layout, const Maze& maze, bool gravity, const Vec3& rival, double seconds) {
	m_traveler.begin();
	m_anger -= seconds;
	m_reload = std::max(0.0, m_reload - seconds);
	const bool isStunned = m_pain > 0 && m_kind != GuardKind::Boss;
	m_pain = std::max(0.0, m_pain - seconds);
	bool isBlow = false;
	const int here = layout.indexAt(position());
	const int there = layout.indexAt(rival);
	const bool isBeside = length(rival - position()) < kBlowReach && (here == there || layout.areLinked(here, there));
	if (isBeside && !isStunned) {
		m_blow -= seconds;
		isBlow = m_blow <= 0;
		m_blow = isBlow ? kBlowSeconds : m_blow;
	} else if (!isStunned && !aim(rival, canSee(maze, gravity, here, there, kGuardSight, m_kind == GuardKind::Flyer), seconds)) {
		m_traveler.moveTo(layout, gravity, there, rival, chaseSpeed() * seconds, 0, true);
	}
	m_traveler.finish(seconds, rival);
	if (m_anger <= 0) {
		makePeace();
	}
	return isBlow;
}

bool Guard::step(const Maze& layout, const Maze& maze, bool gravity, const Vec3& player, double seconds, int sight) {
	m_traveler.begin();
	if (!isAlive()) {
		fall(layout, gravity, seconds);
		m_traveler.finish(seconds);
		return false;
	}
	if (m_standing > 0) {
		m_standing = std::max(0.0, m_standing - seconds);
		m_traveler.finish(seconds);
		return false;
	}
	const bool isStunned = m_pain > 0 && m_kind != GuardKind::Boss;
	m_pain = std::max(0.0, m_pain - seconds);
	if (isStunned) {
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
	} else if (!aim(player, m_seesPlayer, seconds)) {
		move(layout, gravity, player, seconds);
	}
	m_traveler.finish(seconds, isChasing() ? std::optional(player) : std::nullopt);
	return isDiscovery;
}

bool Guard::canSpot(const Maze& maze, bool gravity, const Vec3& player, int sight) const {
	const int playerCell = maze.indexAt(player);
	const int clear = m_kind == GuardKind::Boss && sight >= kGuardSight ? kBossSight : sight;
	const auto reach = static_cast<int>(std::lround(clear * m_skill.sight));
	return playerCell != maze.start && canSee(maze, gravity, maze.indexAt(position()), playerCell, reach, m_kind == GuardKind::Flyer);
}

// Busca al jugador con la mirada y decide si lo persigue. Devuelve true si acaba de descubrirlo.
bool Guard::look(const Maze& maze, bool gravity, const Vec3& player, double seconds, int sight) {
	const int playerCell = maze.indexAt(player);
	// La celda de inicio es un refugio: ahí ni lo ve ni lo sigue.
	const bool isSafe = playerCell == maze.start;
	m_seesPlayer = canSpot(maze, gravity, player, sight);
	if (m_seesPlayer) {
		const bool isDiscovery = m_memory <= 0;
		m_memory = memorySeconds();
		m_pause = isDiscovery ? kAlertPause * m_skill.pause : m_pause;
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

// Un tirador que ve a su presa se para a apuntar y le lanza una bola; un jefe, varias. Devuelve true mientras está en ello. Si la
// pierde de vista antes de lanzarla, lo deja.
bool Guard::aim(const Vec3& prey, bool isInView, double seconds) {
	const bool isBoss = m_kind == GuardKind::Boss;
	const bool canThrow = isBoss || m_kind == GuardKind::Shooter || m_kind == GuardKind::Flyer;
	if (!canThrow || !isInView || m_reload > 0 || length(prey - position()) < kShotDistance) {
		m_aim = 0;
		m_thrown = 0;
		return false;
	}
	m_aim += seconds;
	if (m_aim >= kAimSeconds + m_thrown * kBurstGap) {
		m_hasShot = true;
		++m_thrown;
	}
	if (m_thrown == (isBoss ? kBurstShots : 1)) {
		m_aim = 0;
		m_thrown = 0;
		m_reload = isBoss ? kBossReload : kReloadSeconds;
	}
	return true;
}

// Va detrás del jugador o, si no lo persigue, sigue con su ronda.
void Guard::move(const Maze& layout, bool gravity, const Vec3& player, double seconds) {
	if (isChasing()) {
		if (length(player - position()) > kClosest) { // si no le puede hacer nada (acaba de recibir otro golpe, o con trucos), no se le mete encima
			m_traveler.moveTo(layout, gravity, layout.indexAt(player), player, chaseSpeed() * seconds, 0, true);
		}
		return;
	}
	const Vec3 goal = layout.middleOf(m_target);
	const double speed = m_isCutting ? chaseSpeed() : m_isSearching ? std::min(paceOf(kSearchSpeed), chaseSpeed()) : patrolSpeed();
	const int before = layout.indexAt(position());
	const bool hasWay = m_traveler.moveTo(layout, gravity, m_target, goal, speed * seconds);
	if (m_isBlind && layout.indexAt(position()) != before) {
		m_pause = kGropePause;
	}
	if (!hasWay && m_isSearching) { // ha bajado una pared por medio, o ha subido el agua: vuelve a su ronda
		calmDown();
		m_pause = kPatrolPause;
	} else if (position() == goal && isLooking() && !m_spots.empty()) {
		m_target = m_spots.front();
		m_spots.erase(m_spots.begin());
		m_pause = kSpotPause;
	} else if (position() == goal && m_isSearching) {
		const bool isNoise = isSearching() && !isLooking();
		calmDown();
		m_trail = isNoise ? layout.indexAt(goal) : -1;
		m_pause = kSearchPause;
	} else if (position() == goal || !hasWay) {
		m_turn = m_inOrder ? (m_turn + 1) % m_zone.size() : m_random.below(static_cast<int>(m_zone.size()));
		m_target = m_zone[m_turn];
		m_pause = kPatrolPause;
	}
}

// Con gravedad cae hasta el suelo de su celda. Si en medio hay una trampilla, a su lado; y por el hueco de un montacargas, hasta donde se pueda.
void Guard::fall(const Maze& layout, bool gravity, double seconds) {
	m_dead += seconds;
	int cell = layout.indexAt(position());
	const bool isInShaft = gravity && layout.hasLink(cell, Down) && layout.hasShaft(layout.neighborOf(cell, Down));
	cell = isInShaft ? layout.neighborOf(cell, Down) : cell;
	Vec3 place = gravity && !layout.isInStair(cell) ? layout.middleOf(cell) : position(); // en una escalera, se queda en ella
	if (gravity && !layout.isInStair(cell) && layout.hasLink(cell, Down) && !layout.hasShaft(layout.neighborOf(cell, Down))) {
		place = place + Vec3{-0.2, 0, -0.2};
	}
	m_traveler.moveTo(layout, gravity, cell, place, kFallSpeed * seconds);
}

} // namespace meshmaze
