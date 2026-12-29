#include "core/ceiling_shape.h"

#include "core/outdoors.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr double kReach = 0.5;		   // lo que tarda una curva en subir del todo, desde la pared
constexpr double kSpring = 0.765;	   // la altura a la que arranca la bóveda
constexpr double kPendant = 0.86;	   // y en una esquina sin pared, donde solo cuelga
constexpr double kCrown = 0.98;		   // y a la que llega
constexpr double kRibDepth = 0.025;	   // lo que sobresale un nervio
constexpr double kArchSpring = 0.74;   // lo mismo, en un arco
constexpr double kArchCrown = 0.955;
constexpr double kArchReach = 1.5;	   // en uno ancho, el centro es recto

// Un cuarto de elipse: a qué altura está a esa distancia de la pared.
double curve(double distance, double reach, double spring, double crown) {
	const double rest = 1 - std::min(distance, reach) / reach;
	return spring + (crown - spring) * std::sqrt(1 - rest * rest);
}

} // namespace

bool fitsCeilingShape(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const bool isOutdoors = blueprint.materials[cell] == Material::Field || blueprint.materials[cell] == Material::OpenAir;
	const bool isOpen = maze.hasLink(cell, Up) || maze.opensHall(cell, Up);
	return (maze.isInUse(cell) || maze.isHollow(cell)) && !isOutdoors && !isOpen && !blueprint.crushers[cell] && !blueprint.lows[cell] && maze.dropAt(cell) == 0;
}

bool hasCeilingShapes(const Blueprint& blueprint) {
	return std::any_of(blueprint.ceilings.begin(), blueprint.ceilings.end(), [](CeilingShape shape) { return shape != CeilingShape::Flat; });
}

CeilingPlan::CeilingPlan(const Blueprint& plan) : m_plan(plan), m_airs(listAirs(plan.layout, plan.materials)) {}

bool CeilingPlan::isPassage(int cell, int direction) const {
	const Maze& maze = m_plan.layout;
	const int beyond = maze.neighborOf(cell, direction);
	if (beyond < 0 || maze.dropAt(cell) != maze.dropAt(beyond)) { // ahí hay un canto: arriba, es como una pared
		return false;
	}
	const DoorPlan* door = m_plan.findDoor(cell, direction);
	const bool isHidden = door && (door->isSecret || door->isCracked || door->isAmbush);
	return (maze.hasLink(cell, direction) && !isHidden) || (!m_airs.empty() && (m_airs[cell] >> direction & 1) != 0);
}

bool CeilingPlan::isDoorway(int cell, int direction) const {
	return m_plan.hasDoor(cell, direction);
}

bool CeilingPlan::isWall(int cell, int direction) const {
	return !isPassage(cell, direction) && !m_plan.findWindow(cell, direction);
}

// Cuántas celdas seguidas hay por ahí sin una puerta ni una pared, contando esta. Con `stopsAtNarrow`, tampoco cuenta el pasillo que sale de una
// habitación.
int CeilingPlan::countRun(int cell, int direction, bool stopsAtNarrow) const {
	const auto isOpen = [&](int at, int way) { return isPassage(at, way) && !isDoorway(at, way); };
	const auto isWide = [&](int at) {
		return axisOf(direction) == 0 ? isOpen(at, South) || isOpen(at, North) : isOpen(at, East) || isOpen(at, West);
	};
	int count = 1;
	for (const int way : {direction, oppositeOf(direction)}) {
		for (int at = cell; isOpen(at, way); ++count) {
			const int next = m_plan.layout.neighborOf(at, way);
			if (stopsAtNarrow && isWide(at) && !isWide(next)) {
				break;
			}
			at = next;
		}
	}
	return count;
}

int CeilingPlan::runOf(int cell) const {
	for (const bool stopsAtNarrow : {true, false}) {
		const int east = countRun(cell, East, stopsAtNarrow);
		const int south = countRun(cell, South, stopsAtNarrow);
		if (east != south) {
			return east > south ? East : South;
		}
	}
	return East;
}

bool CeilingPlan::hasSupport(int x, int floor, int z) const {
	const Maze& maze = m_plan.layout;
	if (x <= 0 || z <= 0 || x >= maze.size[0] || z >= maze.size[2]) {
		return true;
	}
	const int far = maze.indexOf({x - 1, floor, z - 1});
	const int near = maze.indexOf({x, floor, z});
	const std::pair<int, int> edges[] = {{far, East}, {far, South}, {near, West}, {near, North}};
	return std::any_of(std::begin(edges), std::end(edges), [&](const auto& edge) { return !isPassage(edge.first, edge.second) || isDoorway(edge.first, edge.second); });
}

bool CeilingPlan::hasPendant(int x, int floor, int z) const {
	const Maze& maze = m_plan.layout;
	const int cells[] = {maze.indexOf({x - 1, floor, z - 1}), maze.indexOf({x, floor, z - 1}), maze.indexOf({x - 1, floor, z}), maze.indexOf({x, floor, z})};
	return std::none_of(std::begin(cells), std::end(cells), [&](int cell) { return maze.raiseAt(cell) > 0; }); // desde ahí, los ojos la tocarían
}

bool CeilingPlan::hasPilaster(int x, int floor, int z) const {
	const Maze& maze = m_plan.layout;
	if (!hasSupport(x, floor, z)) {
		return false;
	}
	for (const auto& [cell, sides] : {std::pair{Cell{x - 1, floor, z - 1}, std::array{East, South}}, std::pair{Cell{x, floor, z}, std::array{West, North}}}) {
		if (cell[0] < 0 || cell[2] < 0 || cell[0] >= maze.size[0] || cell[2] >= maze.size[2]) {
			continue;
		}
		for (const int side : sides) {
			const DoorPlan* door = m_plan.findDoor(maze.indexOf(cell), side);
			if (door && (door->isSecret || door->isCracked || door->isAmbush)) {
				return false;
			}
		}
	}
	return true;
}

double CeilingPlan::vaultAt(int cell, double x, double z) const {
	const Cell place = m_plan.layout.cellOf(cell);
	const bool isEast = x > 0.5;
	const bool isSouth = z > 0.5;
	const double fromX = isEast ? 1 - x : x;
	const double fromZ = isSouth ? 1 - z : z;
	const bool isWalledX = isWall(cell, isEast ? East : West);
	const bool isWalledZ = isWall(cell, isSouth ? South : North);
	if (isWalledX || isWalledZ) {
		return curve(isWalledX && isWalledZ ? std::min(fromX, fromZ) : isWalledX ? fromX : fromZ, kReach, kSpring, kCrown);
	}
	const int cornerX = place[0] + (isEast ? 1 : 0);
	const int cornerZ = place[2] + (isSouth ? 1 : 0);
	const bool isHeld = hasSupport(cornerX, place[1], cornerZ);
	if (!isHeld && !hasPendant(cornerX, place[1], cornerZ)) {
		return kCrown;
	}
	return curve(std::max(fromX, fromZ), kReach, isHeld ? kSpring : kPendant, kCrown);
}

std::vector<CeilingArch> CeilingPlan::listArches() const {
	const Maze& maze = m_plan.layout;
	std::vector<CeilingArch> arches;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (const int direction : {East, South}) {
			if (!isPassage(cell, direction)) {
				continue;
			}
			const int beyond = maze.neighborOf(cell, direction);
			const auto isEither = [&](const auto& test) { return test(cell) || test(beyond); };
			CeilingArch arch = {cell, direction};
			arch.isVaulted = isEither([&](int at) { return m_plan.ceilings[at] == CeilingShape::Vault; });
			if (!arch.isVaulted && !isEither([&](int at) { return m_plan.ceilings[at] == CeilingShape::Arches && runOf(at) == direction; })) {
				continue;
			}
			// Sus dos puntas, y hasta dónde sigue por cada lado antes de dar con una pared.
			const int side = direction == East ? South : East;
			const Cell place = maze.cellOf(cell);
			Cell low = place; // la esquina que tiene hacia el oeste o hacia el norte
			++low[axisOf(direction)];
			Cell high = low;
			++high[axisOf(side)];
			arch.hasLowPilaster = hasPilaster(low[0], low[1], low[2]);
			arch.hasHighPilaster = hasPilaster(high[0], high[1], high[2]);
			arch.hasRaise = isEither([&](int at) { return maze.raiseAt(at) > 0; });
			for (int at = cell; !arch.isVaulted && !hasSupport(low[0], low[1], low[2]); --low[axisOf(side)]) {
				at = maze.neighborOf(at, oppositeOf(side));
				arch.hasRaise = arch.hasRaise || maze.raiseAt(at) > 0 || maze.raiseAt(maze.neighborOf(at, direction)) > 0;
				++arch.place;
				++arch.span;
			}
			for (int at = cell; !arch.isVaulted && !hasSupport(high[0], high[1], high[2]); ++high[axisOf(side)]) {
				at = maze.neighborOf(at, side);
				arch.hasRaise = arch.hasRaise || maze.raiseAt(at) > 0 || maze.raiseAt(maze.neighborOf(at, direction)) > 0;
				++arch.span;
			}
			arches.push_back(arch);
		}
	}
	return arches;
}

double CeilingPlan::archAt(const CeilingArch& arch, double along) const {
	if (arch.isVaulted) {
		return (arch.direction == East ? vaultAt(arch.cell, 1, along) : vaultAt(arch.cell, along, 1)) - kRibDepth;
	}
	const double across = arch.place + along;
	const double reach = std::min(arch.span / 2.0, arch.hasRaise ? kReach : kArchReach);
	return curve(std::min(across, arch.span - across), reach, kArchSpring, kArchCrown);
}

} // namespace meshmaze
