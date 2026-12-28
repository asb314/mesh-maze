#include "core/follower.h"

namespace meshmaze {

namespace {

constexpr double kFollowSpeed = 2.1;
constexpr double kAsideSpeed = 1.3;
constexpr double kCornerSide = 0.33;
constexpr int kLostSteps = 6; // a más pasos que estos, lo ha perdido

} // namespace

void Follower::comeTo(const Maze& layout, int cell) {
	placeIn(layout, cell);
	m_ownCell = -1;
}

void Follower::follow(const Maze& layout, bool gravity, const Vec3& leader, int trail, double seconds) {
	const int ownCell = layout.indexAt(position());
	const int leaderCell = layout.indexAt(leader);
	if (ownCell != m_ownCell || leaderCell != m_leaderCell) {
		m_ownCell = ownCell;
		m_leaderCell = leaderCell;
		m_steps = stepsFrom(layout, ownCell)[leaderCell];
	}
	const double distance = length(leader - position());
	if (m_steps > kLostSteps) {
		comeTo(layout, trail);
	} else if (m_steps > 1 || distance > kFollowDistance) {
		moveTo(layout, gravity, leaderCell, layout.middleOf(leaderCell), kFollowSpeed * seconds);
	} else if (distance < kElbowRoom) {
		stepAside(layout, gravity, leader, seconds);
	}
}

// A la esquina de su celda que le queda más lejos.
void Follower::stepAside(const Maze& layout, bool gravity, const Vec3& other, double seconds) {
	const int cell = layout.indexAt(position());
	Vec3 place = layout.middleOf(cell);
	for (const int axis : {0, 2}) {
		const bool isAlongStairs = layout.isInStair(cell) && axisOf(layout.flightAt(cell)) == axis; // en unos peldaños, solo hacia un lado
		place[axis] += isAlongStairs ? 0 : other[axis] > place[axis] ? -kCornerSide : kCornerSide;
	}
	moveTo(layout, gravity, cell, place, kAsideSpeed * seconds);
}

} // namespace meshmaze
