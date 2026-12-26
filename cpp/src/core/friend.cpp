#include "core/friend.h"

#include "core/random.h"

#include <algorithm>
#include <vector>

namespace meshmaze {

namespace {

constexpr double kFollowSpeed = 2.1; // algo más que el jugador: si se queda atrás, lo alcanza
constexpr double kAsideSpeed = 1.3;
constexpr double kAimSeconds = 0.3;
// Va a esta distancia del jugador, y si se le acerca más que esto otro, se aparta a una esquina.
constexpr double kFollowDistance = 0.95;
constexpr double kElbowRoom = 0.55;
constexpr double kCornerSide = 0.33;
// A más pasos que estos lo ha perdido (un teletransporte, una caída): aparece detrás de él.
constexpr int kLostSteps = 6;
// Al azar espera entre estos pasos del inicio.
constexpr int kNearest = 3;
constexpr int kFarthest = 12;

} // namespace

Friend::Friend(const Maze& layout, int cell) {
	m_traveler.placeIn(layout, cell);
}

void Friend::comeTo(const Maze& layout, int cell) {
	m_traveler.placeIn(layout, cell);
	m_aim = 0;
	m_ownCell = -1;
}

bool Friend::step(const Around& around, double seconds) {
	m_traveler.begin();
	m_reload = std::max(0.0, m_reload - seconds);
	m_shotAge += seconds;
	const bool isShot = m_isFollowing && aim(around, seconds);
	const Vec3 before = position();
	if (m_isFollowing && !isAiming() && !isShot) {
		follow(around, seconds);
	}
	// Andando mira hacia donde va; parado, al jugador o a quien apunta.
	const bool isWalking = position() != before && length(around.player - position()) > kFollowDistance;
	const std::optional<Vec3> gaze = isAiming() || isShot ? around.threat : isWalking ? std::nullopt : std::optional(around.player);
	m_traveler.finish(seconds, gaze);
	return isShot;
}

bool Friend::aim(const Around& around, double seconds) {
	if (!around.threat || m_reload > 0) {
		m_aim = 0;
		return false;
	}
	m_aim += seconds;
	if (m_aim < kAimSeconds) {
		return false;
	}
	m_aim = 0;
	m_reload = kFriendReload;
	m_shotAge = 0;
	return true;
}

void Friend::follow(const Around& around, double seconds) {
	const int ownCell = around.layout.indexAt(position());
	const int playerCell = around.layout.indexAt(around.player);
	if (ownCell != m_ownCell || playerCell != m_playerCell) {
		m_ownCell = ownCell;
		m_playerCell = playerCell;
		m_steps = stepsFrom(around.layout, ownCell)[playerCell];
	}
	const double distance = length(around.player - position());
	if (m_steps > kLostSteps) {
		comeTo(around.layout, around.trail);
	} else if (m_steps > 1 || distance > kFollowDistance) {
		m_traveler.moveTo(around.layout, around.gravity, playerCell, centerOf(around.layout.cellOf(playerCell)), kFollowSpeed * seconds);
	} else if (distance < kElbowRoom) {
		stepAside(around, seconds);
	}
}

// Deja pasar al jugador: a la esquina de su celda que le queda más lejos.
void Friend::stepAside(const Around& around, double seconds) {
	Vec3 place = centerOf(around.layout.cellOf(m_ownCell));
	for (const int axis : {0, 2}) {
		place[axis] += around.player[axis] > place[axis] ? -kCornerSide : kCornerSide;
	}
	m_traveler.moveTo(around.layout, around.gravity, m_ownCell, place, kAsideSpeed * seconds);
}

void placeFriend(Blueprint& blueprint) {
	const Maze maze = layoutWithoutSecrets(blueprint);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	std::vector<int> deadEnds;
	std::vector<int> others;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		const bool hasGuard = std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [cell](const GuardPlan& guard) { return guard.cell == cell; });
		if (steps[cell] >= kNearest && steps[cell] <= kFarthest && !hasGuard && !blueprint.isTaken(cell) && !blueprint.burning[cell] && blueprint.waters[cell] == Water::None) {
			(maze.linkCount(cell) == 1 ? deadEnds : others).push_back(cell);
		}
	}
	const std::vector<int>& places = deadEnds.empty() ? others : deadEnds;
	if (!places.empty()) {
		Random random("amigo:" + blueprint.seed);
		blueprint.items.push_back({ItemKind::Friend, places[random.below(static_cast<int>(places.size()))]});
	}
}

} // namespace meshmaze
