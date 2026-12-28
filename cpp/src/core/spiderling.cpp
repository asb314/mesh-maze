#include "core/spiderling.h"

#include "core/guard.h"
#include "core/trig.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace meshmaze {

namespace {

// Celdas por segundo. Corriendo alcanza al jugador, que va a 1,9 como mucho.
constexpr double kRushSpeed = 2.3;
constexpr double kFollowSpeed = 1.8;
constexpr double kStrollSpeed = 0.35; // ya al lado de su madre
constexpr int kRushSight = 3;		  // celdas a las que se lanza
constexpr double kMemorySeconds = 1.5;
constexpr double kClingReach = 0.3; // a esta distancia salta encima
constexpr double kClingSeconds = 4;
constexpr double kDazzleSeconds = 0.8; // lo que aguanta encima con la linterna encendida
constexpr double kWarySeconds = 5;
constexpr double kNestRadius = 0.32; // lo que se separa de su madre
constexpr double kRushRadius = 0.2;	 // y del jugador al lanzarse: cada una le llega por un lado
constexpr int kFleeSteps = 4;		 // lo lejos que huye
constexpr double kLongAgo = 1e6;	 // la que aún no ha salido cuenta como muerta hace mucho
constexpr double kLaneWidth = 0.16;	 // van en paralelo por el pasillo, a esta distancia unas de otras

} // namespace

Spiderling::Spiderling(const Maze& layout, int home, int number) : m_home(home), m_number(number) {
	reset(layout);
}

void Spiderling::reset(const Maze& layout) {
	if (!m_isAlive) {
		return;
	}
	m_traveler.placeIn(layout, m_home);
	m_age = m_number; // cada una empieza en un punto distinto de su vuelta
	m_clingLeft = 0;
	m_wary = 0;
	m_memory = 0;
	m_refuge = -1;
}

void Spiderling::die() {
	m_isAlive = false;
	m_clingLeft = 0;
}

void Spiderling::hide() {
	die();
	m_dead = kLongAgo;
}

bool Spiderling::isAway() const {
	return !m_isAlive && m_dead >= kLongAgo;
}

void Spiderling::comeAt(const Maze& layout, int cell) {
	m_home = cell;
	m_isAlive = true;
	m_dead = 0;
	reset(layout);
}

bool Spiderling::step(const Surroundings& around, double seconds) {
	m_traveler.begin();
	if (!m_isAlive) {
		m_dead += seconds;
		m_traveler.finish(seconds);
		return false;
	}
	m_age += seconds;
	m_wary = std::max(0.0, m_wary - seconds);
	m_memory = std::max(0.0, m_memory - seconds);
	const int playerCell = around.maze.indexAt(around.player);
	const bool isSafe = playerCell == around.maze.start; // el inicio es un refugio, como con los vigilantes

	if (isClinging()) {
		m_clingLeft = isSafe ? 0 : std::min(m_clingLeft, around.isLit ? kDazzleSeconds : kClingSeconds) - seconds;
		run(around, around.player, 2 * kRushSpeed * seconds);
		if (!isClinging()) {
			flee(around);
		}
		m_traveler.finish(seconds);
		return false;
	}

	if (around.isLit && m_refuge < 0) {
		flee(around);
	} else if (!isSafe && m_wary <= 0 && canSee(around.maze, around.gravity, around.maze.indexAt(position()), playerCell, std::min(kRushSight, around.sight))) {
		m_memory = kMemorySeconds;
	}
	bool isLanding = false;
	if (m_refuge >= 0) {
		const Vec3 goal = centerOf(around.layout.cellOf(m_refuge));
		run(around, goal, kRushSpeed * seconds);
		m_refuge = position() == goal ? -1 : m_refuge;
	} else if (m_memory > 0 && !isSafe) {
		run(around, placeBeside(around.layout, around.player, kRushRadius), kRushSpeed * seconds);
		isLanding = length(around.player - position()) < kClingReach;
		m_clingLeft = isLanding ? kClingSeconds : 0;
	} else if (!around.isLit) { // acorralada por la luz, se queda quieta
		followMother(around, seconds);
	}
	m_traveler.finish(seconds);
	return isLanding;
}

void Spiderling::run(const Surroundings& around, const Vec3& goal, double distance) {
	const double lane = (m_number - (kBroodSize - 1) / 2.0) * kLaneWidth;
	m_traveler.moveTo(around.layout, around.gravity, around.layout.indexAt(goal), goal, distance, lane, true);
}

// Asustada, busca un sitio cercano: el más alejado del jugador de los que alcanza antes que él.
void Spiderling::flee(const Surroundings& around) {
	m_clingLeft = 0;
	m_memory = 0;
	m_wary = kWarySeconds;
	const int here = around.layout.indexAt(position());
	const std::vector<int> mine = stepsFrom(around.layout, here);
	const std::vector<int> theirs = stepsFrom(around.layout, around.layout.indexAt(around.player));
	int best = here;
	for (int cell = 0; cell < around.layout.cellCount(); ++cell) {
		if (mine[cell] <= kFleeSteps && mine[cell] <= theirs[cell] && theirs[cell] > theirs[best]) {
			best = cell;
		}
	}
	m_refuge = best == here ? -1 : best;
}

// Su sitio junto a alguien: cada una el suyo, meciéndose despacio, y sin salirse de la celda en la que está ese alguien.
Vec3 Spiderling::placeBeside(const Maze& layout, const Vec3& center, double radius) const {
	const double angle = m_number * 2 * std::numbers::pi / kBroodSize + 0.5 * sine(m_age);
	const Cell cell = layout.cellOf(layout.indexAt(center));
	Vec3 place = center + Vec3{cosine(angle), 0, sine(angle)} * radius;
	for (const int axis : {0, 2}) {
		place[axis] = std::clamp(place[axis], cell[axis] + 0.15, cell[axis] + 0.85);
	}
	return place;
}

void Spiderling::followMother(const Surroundings& around, double seconds) {
	const Vec3 goal = placeBeside(around.layout, around.mother, kNestRadius);
	const double distance = length(goal - position());
	const double speed = distance > 0.5 ? kFollowSpeed : kStrollSpeed + 2 * distance; // sin tirones al llegar
	run(around, goal, speed * seconds);
}

} // namespace meshmaze
