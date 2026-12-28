#include "core/sign.h"

#include "core/blueprint.h"
#include "core/fountain.h"
#include "core/language.h"
#include "core/outdoors.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

namespace {

constexpr double kReadingDistance = 1.3; // en celdas, y lo derecho que hay que mirarlo
constexpr double kReadingAim = 0.85;
constexpr double kReadingFacing = 0.45; // y su pared: al pasar de largo por un pasillo no salta

Vec3 centerOfSign(const Maze& maze, const SignPlan& sign) {
	const Cell cell = maze.cellOf(sign.cell);
	Vec3 center = centerOf(cell);
	center[1] = cell[1] + kSignHeight;
	center[axisOf(sign.wall)] += 0.5 * signOf(sign.wall);
	return center;
}

} // namespace

const char* nameSign(SignKind kind) {
	const char* names[] = {tr("Wooden sign"), tr("Note"), tr("Plaque")};
	static_assert(std::size(names) == kSignKindCount);
	return names[static_cast<int>(kind)];
}

bool fitsSign(const Blueprint& blueprint, int cell, int wall) {
	const Maze& maze = blueprint.layout;
	const bool hasLadder = wall == East && maze.hasLink(cell, Up); // la escalera está en la pared del este
	if (axisOf(wall) == 1 || !maze.isInUse(cell) || maze.hasLink(cell, wall) || hasLadder || blueprint.findWindow(cell, wall) || blueprint.findTrap(cell, wall)) {
		return false;
	}
	if (blueprint.crushers[cell] || blueprint.isInShaft(cell) || maze.hasStair(cell)) {
		return false;
	}
	const std::vector<std::uint8_t> airs = listAirs(maze, blueprint.materials);
	if (!airs.empty() && (airs[cell] >> wall & 1) != 0 && maze.hasLink(cell, Down)) {
		return false; // no hay ni pared ni suelo
	}
	const bool hasFountain = std::any_of(blueprint.items.begin(), blueprint.items.end(), [&](const ItemPlan& item) { return item.kind == ItemKind::Fountain && item.cell == cell; });
	return !hasFountain || wallOfFountain(blueprint, cell) != wall;
}

const SignPlan* findSign(const Blueprint& blueprint, int cell, int wall) {
	const auto found = std::find_if(blueprint.signs.begin(), blueprint.signs.end(), [&](const SignPlan& sign) { return sign.cell == cell && (wall < 0 || sign.wall == wall); });
	return found == blueprint.signs.end() ? nullptr : &*found;
}

const SignPlan* findSignAhead(const Blueprint& blueprint, const Maze& maze, const Vec3& eye, const Vec3& forward) {
	const SignPlan* best = nullptr;
	double bestAim = kReadingAim;
	for (const SignPlan& sign : blueprint.signs) {
		const Vec3 way = centerOfSign(maze, sign) - eye;
		const double distance = length(way);
		if (distance > kReadingDistance) {
			continue;
		}
		const int here = maze.indexAt(eye);
		const double aim = dot(way, forward) / std::max(distance, 1e-6);
		const double facing = forward[axisOf(sign.wall)] * signOf(sign.wall);
		if (aim > bestAim && facing > kReadingFacing && (here == sign.cell || maze.areLinked(here, sign.cell))) {
			best = &sign;
			bestAim = aim;
		}
	}
	return best;
}

} // namespace meshmaze
