#include "core/character.h"

#include "core/guard.h"
#include "core/language.h"
#include "core/trig.h"

#include <algorithm>
#include <iterator>
#include <utility>

namespace meshmaze {

namespace {

// Celdas por segundo.
constexpr double kRunSpeed = 2.2; // el bicho, al huir: más deprisa que el jugador
constexpr double kAsideSpeed = 1.2;
// A esta distancia se para a dejar pasar al jugador, y a esta otra lo da por ido.
constexpr double kMeetReach = 1.3;
constexpr double kLeaveReach = 1.7;
constexpr double kPatienceSeconds = 0.8;
// Lo que una esquina se aparta del centro de la celda.
constexpr double kCornerSide = 0.33;
// Si el jugador se mete en su esquina, se cambia a otra.
constexpr double kElbowRoom = 0.36;

double speedOf(CharacterKind kind) {
	return kind == CharacterKind::Explorer ? 0.6 : kind == CharacterKind::Robot ? 0.5 : 0.7;
}

} // namespace

const char* nameCharacter(CharacterKind kind) {
	const char* names[] = {tr("Explorer"), tr("Robot"), tr("Critter")};
	static_assert(std::size(names) == kCharacterKindCount);
	return names[static_cast<int>(kind)];
}

Character::Character(const CharacterPlan& plan, Maze ground, CornerList takenCorners, bool gravity, const std::string& seed)
	: m_kind(plan.kind), m_ground(std::move(ground)), m_takenCorners(std::move(takenCorners)), m_gravity(gravity), m_random(seed), m_target(plan.cell) {
	const std::vector<int> steps = stepsFrom(m_ground, plan.cell);
	for (int cell = 0; cell < m_ground.cellCount(); ++cell) {
		if (steps[cell] < kUnreachable) {
			m_zone.push_back(cell);
		}
	}
	m_traveler.placeIn(m_ground, plan.cell);
	m_pause = 2 * m_random.next(); // que no echen a andar todos a la vez
}

void Character::step(const Maze& maze, const Vec3& player, double seconds) {
	m_traveler.begin();
	const int playerCell = maze.indexAt(player);
	const double distance = length(player - position());
	const bool isBeside = distance < (m_isMeeting ? kLeaveReach : kMeetReach) && canSee(maze, m_gravity, cell(), playerCell, 2);
	if (isBeside && !m_isMeeting) {
		m_isMeeting = true;
		m_meetingCell = cell();
		m_corner = -1;
		m_refuge = m_kind == CharacterKind::Critter ? findRefuge(maze, playerCell) : -1;
	}
	if (isBeside) {
		m_patience = kPatienceSeconds;
	} else if (m_isMeeting && m_refuge < 0) {
		m_patience -= seconds;
		if (m_patience <= 0) {
			m_isMeeting = false;
			m_pointing.reset();
		}
	}

	if (m_refuge >= 0) {
		const Vec3 goal = centerOf(m_ground.cellOf(m_refuge));
		const bool hasWay = m_traveler.moveTo(m_ground, m_gravity, m_refuge, goal, kRunSpeed * seconds);
		if (position() == goal || !hasWay) {
			m_target = m_refuge;
			m_refuge = -1;
			m_isMeeting = false; // si lo han seguido hasta aquí, vuelve a empezar
			m_pause = 2;
		}
		m_traveler.finish(seconds);
	} else if (m_isMeeting) {
		stepAside(player, seconds);
		m_traveler.finish(seconds, player);
	} else {
		stroll(seconds);
		m_traveler.finish(seconds);
	}
}

void Character::setPassage(int cell, int direction, bool isOpen) {
	const auto isIn = [&](int place) { return std::find(m_zone.begin(), m_zone.end(), place) != m_zone.end(); };
	if (isIn(cell) && isIn(m_ground.neighborOf(cell, direction))) {
		setLink(m_ground, cell, direction, isOpen);
	}
}

// De una celda a otra de las suyas, al azar, con un descanso en cada una.
void Character::stroll(double seconds) {
	if (m_pause > 0) {
		m_pause -= seconds;
		return;
	}
	const Vec3 goal = centerOf(m_ground.cellOf(m_target));
	const bool hasWay = m_traveler.moveTo(m_ground, m_gravity, m_target, goal, speedOf(m_kind) * seconds);
	if (position() == goal || !hasWay) {
		m_target = m_zone[m_random.below(static_cast<int>(m_zone.size()))];
		m_pause = 0.6 + 2.4 * m_random.next();
	}
}

// Se pega a la esquina libre más alejada del jugador: los pasos salen del centro de cada pared, así que ahí no estorba.
void Character::stepAside(const Vec3& player, double seconds) {
	const Vec3 center = centerOf(m_ground.cellOf(m_meetingCell));
	const auto pointOf = [&](int corner) {
		return center + Vec3{corner % 2 == 1 ? kCornerSide : -kCornerSide, 0, corner / 2 == 1 ? kCornerSide : -kCornerSide};
	};
	const auto roomAt = [&](int corner) { return lengthOf(player[0] - pointOf(corner)[0], player[2] - pointOf(corner)[2]); };
	if (m_corner < 0 || roomAt(m_corner) < kElbowRoom) {
		double best = -1;
		for (int corner = 0; corner < 4; ++corner) {
			// Mejor lejos del jugador que en una libre, y mejor libre que ocupada.
			const bool isFree = (m_takenCorners[m_meetingCell] >> corner & 1) == 0;
			const double score = roomAt(corner) + (roomAt(corner) < kElbowRoom ? 0 : isFree ? 20 : 10);
			if (score > best) {
				best = score;
				m_corner = corner;
			}
		}
	}
	m_traveler.moveTo(m_ground, m_gravity, m_meetingCell, pointOf(m_corner), kAsideSpeed * seconds);
}

// A dónde huir: la celda más alejada del jugador de las que alcanza antes que él. -1 si no gana nada con irse.
int Character::findRefuge(const Maze& maze, int playerCell) const {
	const std::vector<int> mine = stepsFrom(m_ground, cell());
	const std::vector<int> theirs = stepsFrom(maze, playerCell);
	int best = cell();
	for (const int place : m_zone) {
		if (mine[place] < theirs[place] && theirs[place] > theirs[best]) {
			best = place;
		}
	}
	return best == cell() ? -1 : best;
}

} // namespace meshmaze
