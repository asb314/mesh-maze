#include "core/survivor.h"

#include "core/random.h"

#include <algorithm>
#include <vector>

namespace meshmaze {

namespace {

constexpr double kCourageSeconds = 4;
constexpr double kReturnSpeed = 1; // lo que tarda en ponerse en medio de su celda, asustada
// Al azar, a estos pasos por lo menos del inicio, y unas de otras.
constexpr int kNearest = 5;
constexpr int kApart = 4;

} // namespace

Survivor::Survivor(const Maze& layout, int home) : m_home(home) {
	m_follower.placeIn(layout, home);
}

void Survivor::join() {
	m_courage = isScared() ? kCourageSeconds : 0;
	m_state = State::Following;
}

void Survivor::scare() {
	m_state = State::Scared;
}

void Survivor::step(const Around& around, double seconds) {
	m_follower.begin();
	m_courage = std::max(0.0, m_courage - seconds);
	const Vec3 before = position();
	if (!isFollowing()) {
		const int cell = around.layout.indexAt(before);
		m_follower.moveTo(around.layout, around.gravity, cell, centerOf(around.layout.cellOf(cell)), kReturnSpeed * seconds);
	} else if (length(around.player - before) < kElbowRoom) {
		m_follower.stepAside(around.layout, around.gravity, around.player, seconds);
	} else {
		m_follower.follow(around.layout, around.gravity, around.leader, around.trail, seconds);
	}
	// Andando mira hacia donde va; parada, al jugador.
	const bool isWalking = isFollowing() && position() != before && length(around.player - position()) > kFollowDistance;
	m_follower.finish(seconds, isWalking ? std::nullopt : std::optional(around.player));
}

void placeSurvivors(Blueprint& blueprint, int count) {
	const Maze maze = layoutWithoutSecrets(blueprint);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	std::vector<int> deadEnds;
	std::vector<int> others;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		const bool hasGuard = std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [cell](const GuardPlan& guard) { return guard.cell == cell; });
		const bool isGood = steps[cell] >= kNearest && steps[cell] < kUnreachable && !hasGuard && !blueprint.isTaken(cell);
		if (isGood && !blueprint.burning[cell] && !blueprint.crushers[cell] && blueprint.waters[cell] == Water::None) {
			(maze.linkCount(cell) == 1 ? deadEnds : others).push_back(cell);
		}
	}
	Random random("rescate:" + blueprint.seed);
	for (int number = 0; number < count; ++number) {
		std::vector<int>& places = deadEnds.empty() ? others : deadEnds;
		if (places.empty()) {
			return;
		}
		const int cell = places[random.below(static_cast<int>(places.size()))];
		blueprint.items.push_back({ItemKind::Survivor, cell});
		const std::vector<int> away = stepsFrom(maze, cell);
		for (std::vector<int>* cells : {&deadEnds, &others}) {
			std::erase_if(*cells, [&](int other) { return away[other] < kApart; });
		}
	}
}

} // namespace meshmaze
