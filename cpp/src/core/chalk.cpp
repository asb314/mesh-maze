#include "core/chalk.h"

#include "core/weapon.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr double kInFront = 0.012;		   // lo que se separa de la pared, para que se vea entera
constexpr double kTouch = 0.06;			   // a esto de una pared, es que se ha dado en ella
constexpr double kEdge = kChalkSize + 0.02; // lo que se aparta de las esquinas
constexpr double kSameSpot = 0.26;		   // más cerca que esto de otra, es la misma

// El lado de la celda que tiene justo delante quien llega ahí mirando así, o -1.
int findWallAhead(const Maze& walls, bool gravity, int cell, const Vec3& point, const Vec3& aim) {
	int found = -1;
	double nearest = kTouch;
	for (int direction = 0; direction < kDirectionCount; ++direction) {
		const bool isFlat = axisOf(direction) == 1;
		if (walls.hasLink(cell, direction) && !(gravity && isFlat && !walls.isInOpening(cell, direction, point))) {
			continue; // un paso
		}
		// El suelo puede estar elevado, y el techo, bajo.
		const double shift = !isFlat ? 0 : direction == Down ? walls.raiseOf(cell) : walls.ceilingOf(cell) - 1;
		const Vec3 start = point - Vec3{0, shift, 0};
		if (const double range = walls.reachTo(cell, direction, start, aim); range < nearest) {
			nearest = range;
			found = direction;
		}
	}
	return found;
}

} // namespace

Vec3 ChalkMark::normal() const {
	return {side[1] * up[2] - side[2] * up[1], side[2] * up[0] - side[0] * up[2], side[0] * up[1] - side[1] * up[0]};
}

std::optional<ChalkMark> aimChalk(const Maze& walls, bool gravity, const Vec3& eye, const Look& look) {
	const Basis basis = basisOf(look);
	const Hit hit = traceShot(walls, gravity, eye, basis.forward, {}, 0, kChalkReach);
	if (hit.isMiss || hit.isOutside) {
		return std::nullopt;
	}
	const int cell = walls.indexAt(hit.position);
	const int wall = findWallAhead(walls, gravity, cell, hit.position, basis.forward);
	if (wall < 0 || walls.hasAir(cell, wall)) {
		return std::nullopt;
	}
	const Cell place = walls.cellOf(cell);
	ChalkMark mark = {.cell = cell, .wall = wall};
	if (axisOf(wall) == 1) {
		if (walls.hasStair(cell) || walls.hasLift(cell) || walls.isInShaft(cell)) {
			return std::nullopt;
		}
		const Vec3 ahead = basisOf({look.yaw, 0}).forward;
		mark.position = hit.position;
		mark.position[1] = place[1] + (wall == Down ? walls.raiseOf(cell) + kInFront : walls.ceilingOf(cell) - kInFront);
		for (const int axis : {0, 2}) {
			if (!walls.isBentCell(cell)) {
				mark.position[axis] = std::clamp(mark.position[axis], place[axis] + kEdge, place[axis] + 1 - kEdge);
			}
		}
		mark.side = basis.right;
		mark.up = ahead * (wall == Down ? 1.0 : -1.0); // al mirar arriba, lo de delante queda abajo
		return mark;
	}
	const WallLine line = walls.lineOf(cell, wall);
	const Vec3 way = line.way();
	const double room = std::max(0.0, line.span() / 2 - kEdge);
	const double along = dot(hit.position - (line.from + line.to) * 0.5, way);
	const double low = walls.raiseOf(cell) + kEdge;
	const double height = std::clamp(hit.position[1] - place[1], low, std::max(low, walls.ceilingOf(cell) - kEdge));
	mark.position = walls.pointOnWall(cell, wall, std::clamp(along, -room, room), height, kInFront);
	mark.side = way * (dot(way, basis.right) < 0 ? -1.0 : 1.0);
	mark.up = {0, 1, 0};
	return mark;
}

bool hasWallFor(const Maze& walls, bool gravity, const ChalkMark& mark) {
	return !walls.hasLink(mark.cell, mark.wall) || (gravity && axisOf(mark.wall) == 1 && !walls.isInOpening(mark.cell, mark.wall, mark.position));
}

ChalkChange putChalk(std::vector<ChalkMark>& marks, const ChalkMark& fresh) {
	const auto found = std::find_if(marks.begin(), marks.end(), [&](const ChalkMark& mark) {
		return mark.cell == fresh.cell && mark.wall == fresh.wall && length(mark.position - fresh.position) < kSameSpot;
	});
	if (found == marks.end()) {
		if (marks.size() >= kMostChalk) {
			marks.erase(marks.begin());
		}
		marks.push_back(fresh);
		return ChalkChange::Drawn;
	}
	if (static_cast<int>(found->shape) + 1 == kChalkShapeCount) {
		marks.erase(found);
		return ChalkChange::Erased;
	}
	// Las flechas del suelo giran con quien las mira, y la marca pasa a ser de quien la ha tocado la última.
	const ChalkShape next = static_cast<ChalkShape>(static_cast<int>(found->shape) + 1);
	const Vec3 position = found->position;
	*found = fresh;
	found->position = position;
	found->shape = next;
	return ChalkChange::Changed;
}

} // namespace meshmaze
