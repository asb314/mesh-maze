#include "core/friend.h"

#include "core/random.h"

#include <algorithm>
#include <vector>

namespace meshmaze {

namespace {

constexpr double kAimSeconds = 0.3;
// Al azar espera entre estos pasos del inicio.
constexpr int kNearest = 3;
constexpr int kFarthest = 12;

} // namespace

Friend::Friend(const Maze& layout, int cell) {
	m_follower.placeIn(layout, cell);
}

void Friend::comeTo(const Maze& layout, int cell) {
	m_follower.comeTo(layout, cell);
	m_aim = 0;
}

bool Friend::step(const Around& around, double seconds) {
	m_follower.begin();
	m_reload = std::max(0.0, m_reload - seconds);
	m_shotAge += seconds;
	const bool isShot = m_isFollowing && aim(around, seconds);
	const Vec3 before = position();
	if (m_isFollowing && !isAiming() && !isShot) {
		m_follower.follow(around.layout, around.gravity, around.player, around.trail, seconds);
	}
	// Andando mira hacia donde va; parado, al jugador o a quien apunta.
	const bool isWalking = position() != before && length(around.player - position()) > kFollowDistance;
	const std::optional<Vec3> gaze = isAiming() || isShot ? around.threat : isWalking ? std::nullopt : std::optional(around.player);
	m_follower.finish(seconds, gaze);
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
