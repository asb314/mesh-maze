#include "core/bent_wall.h"

#include "core/fountain.h"
#include "core/raft.h"
#include "core/random.h"
#include "core/sign.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <utility>

namespace meshmaze {

// ---------------------------------------------------------------------------------------------
// Dónde cae cada cosa en un laberinto torcido (Maze)
// ---------------------------------------------------------------------------------------------

bool Maze::isBentWall(int index, int direction) const {
	if (bends.empty() || axisOf(direction) == 1) {
		return false;
	}
	const Cell cell = cellOf(index);
	const int x = cell[0] + (direction == East ? 1 : 0);
	const int z = cell[2] + (direction == South ? 1 : 0);
	return bendAt(x, z) != Bend{} || (axisOf(direction) == 0 ? bendAt(x, z + 1) : bendAt(x + 1, z)) != Bend{};
}

bool Maze::isBentCell(int index) const {
	return isBentWall(index, North) || isBentWall(index, South);
}

double Maze::reachTo(int index, int direction, const Vec3& from, const Vec3& way) const {
	constexpr double kNever = std::numeric_limits<double>::infinity();
	const int axis = axisOf(direction);
	if (!isBentWall(index, direction)) {
		const double plane = cellOf(index)[axis] + (signOf(direction) > 0 ? 1 : 0);
		return signOf(direction) * way[axis] < 1e-9 ? kNever : (plane - from[axis]) / way[axis];
	}
	const WallLine line = lineOf(index, direction);
	const Vec3 along = line.to - line.from;
	const double outward = axis == 0 ? signOf(direction) : -signOf(direction);
	const double pace = outward * (along[2] * way[0] - along[0] * way[2]); // lo que se acerca a ella
	return pace < 1e-9 ? kNever : outward * (along[0] * (from[2] - line.from[2]) - along[2] * (from[0] - line.from[0])) / pace;
}

Vec3 Maze::cornerAt(int x, int z) const {
	const Bend bend = bendAt(x, z);
	return {x + bend.x * kBendStep, 0, z + bend.z * kBendStep};
}

WallLine Maze::lineOf(int index, int direction) const {
	const Cell cell = cellOf(index);
	const int x = cell[0] + (direction == East ? 1 : 0);
	const int z = cell[2] + (direction == South ? 1 : 0);
	WallLine line{cornerAt(x, z), axisOf(direction) == 0 ? cornerAt(x, z + 1) : cornerAt(x + 1, z)};
	line.from[1] = line.to[1] = cell[1];
	return line;
}

Vec3 Maze::pointOnWall(int index, int direction, double along, double height, double out) const {
	const WallLine line = lineOf(index, direction);
	const Vec3 way = line.way();
	const Vec3 normal = axisOf(direction) == 0 ? Vec3{way[2], 0, -way[0]} : Vec3{-way[2], 0, way[0]}; // hacia donde crece la coordenada
	return (line.from + line.to) * 0.5 + way * along + Vec3{0, height, 0} - normal * (signOf(direction) * out);
}

Vec3 Maze::bent(const Vec3& point) const {
	if (bends.empty()) {
		return point;
	}
	// Entre las cuatro esquinas de su celda se reparte lo que se aparta cada una. Fuera del laberinto, como en el borde.
	const double x = std::clamp(point[0], 0.0, static_cast<double>(size[0]));
	const double z = std::clamp(point[2], 0.0, static_cast<double>(size[2]));
	const int column = std::min(static_cast<int>(x), size[0] - 1);
	const int row = std::min(static_cast<int>(z), size[2] - 1);
	const double u = x - column;
	const double v = z - row;
	Vec3 result = point;
	for (const int right : {0, 1}) {
		for (const int back : {0, 1}) {
			const Bend bend = bendAt(column + right, row + back);
			const double share = (right ? u : 1 - u) * (back ? v : 1 - v) * kBendStep;
			result[0] += share * bend.x;
			result[2] += share * bend.z;
		}
	}
	return result;
}

Vec3 Maze::unbent(const Vec3& point) const {
	const int index = bends.empty() ? -1 : indexAt(point);
	if (index < 0 || !isBentCell(index)) {
		return point;
	}
	// Al revés que `bent`: se busca, a tientas y cada vez más cerca, el punto de la celda recta que acaba ahí (el método de Newton).
	const Cell cell = cellOf(index);
	const Vec3 a = cornerAt(cell[0], cell[2]);
	const Vec3 right = cornerAt(cell[0] + 1, cell[2]) - a;
	const Vec3 back = cornerAt(cell[0], cell[2] + 1) - a;
	const Vec3 twist = cornerAt(cell[0] + 1, cell[2] + 1) - a - right - back;
	double u = 0.5;
	double v = 0.5;
	for (int attempt = 0; attempt < 8; ++attempt) {
		const Vec3 miss = a + right * u + back * v + twist * (u * v) - point;
		const Vec3 du = right + twist * v;
		const Vec3 dv = back + twist * u;
		const double scale = du[0] * dv[2] - du[2] * dv[0];
		if (std::abs(scale) < 1e-6) {
			break;
		}
		u = std::clamp(u - (miss[0] * dv[2] - miss[2] * dv[0]) / scale, 0.0, 1.0);
		v = std::clamp(v - (du[0] * miss[2] - du[2] * miss[0]) / scale, 0.0, 1.0);
	}
	return {cell[0] + u, point[1], cell[2] + v};
}

Cell Maze::placeOf(const Vec3& point) const {
	Cell cell;
	for (int axis = 0; axis < 3; ++axis) {
		cell[axis] = static_cast<int>(std::floor(point[axis]));
	}
	const auto isInside = [&](const Cell& place) { return place[0] >= 0 && place[2] >= 0 && place[0] < size[0] && place[2] < size[2]; };
	if (bends.empty() || !isInside(cell)) {
		return cell; // las esquinas del borde solo se mueven hacia dentro
	}
	// ¿Está al otro lado de esa pared de la celda?
	const auto isBeyond = [&](const Cell& place, int direction) {
		const int x = place[0] + (direction == East ? 1 : 0);
		const int z = place[2] + (direction == South ? 1 : 0);
		const Vec3 from = cornerAt(x, z);
		const Vec3 way = (axisOf(direction) == 0 ? cornerAt(x, z + 1) : cornerAt(x + 1, z)) - from;
		const double side = way[0] * (point[2] - from[2]) - way[2] * (point[0] - from[0]);
		return (axisOf(direction) == 0 ? -side : side) * signOf(direction) > 0;
	};
	const auto holds = [&](const Cell& place) { return std::none_of(std::begin(kSideWays), std::end(kSideWays), [&](int direction) { return isBeyond(place, direction); }); };
	if (holds(cell)) {
		return cell;
	}
	for (const int z : {-1, 0, 1}) { // si no, es de una de las de alrededor
		for (const int x : {-1, 0, 1}) {
			if (const Cell other = {cell[0] + x, cell[1], cell[2] + z}; isInside(other) && holds(other)) {
				return other;
			}
		}
	}
	for (const int direction : kSideWays) { // o queda fuera, entre el borde y una pared que se ha metido hacia dentro
		Cell other = cell;
		other[axisOf(direction)] += signOf(direction);
		if (!isInside(other) && isBeyond(cell, direction)) {
			return other;
		}
	}
	return cell;
}

Vec3 WallLine::nearestTo(const Vec3& point) const {
	const Vec3 way = to - from;
	const double share = std::clamp(((point[0] - from[0]) * way[0] + (point[2] - from[2]) * way[2]) / (way[0] * way[0] + way[2] * way[2]), 0.0, 1.0);
	return {from[0] + share * way[0], point[1], from[2] + share * way[2]};
}

double WallLine::distanceTo(const Vec3& point) const {
	return length(point - nearestTo(point));
}

bool Maze::touches(int column, int row, const Vec3& point, double side) const {
	const bool isBent = bendAt(column, row) != Bend{} || bendAt(column + 1, row) != Bend{} || bendAt(column, row + 1) != Bend{} || bendAt(column + 1, row + 1) != Bend{};
	if (!isBent) {
		return point[0] + side > column && point[0] - side < column + 1 && point[2] + side > row && point[2] - side < row + 1;
	}
	const Cell place = placeOf(point);
	if (place[0] == column && place[2] == row) {
		return true;
	}
	const int index = indexOf({column, 0, row});
	return std::any_of(std::begin(kSideWays), std::end(kSideWays), [&](int direction) { return lineOf(index, direction).distanceTo(point) < side; });
}

// ---------------------------------------------------------------------------------------------
// Qué esquinas se mueven, y hasta dónde
// ---------------------------------------------------------------------------------------------

namespace {

constexpr int kCellUnits = 40; // lo que mide una celda, en kBendStep
static_assert(kCellUnits * kBendStep == 1);

// ¿Hay ahí algo hecho a la medida de la celda? En una llena de piedra no hay nada.
bool isRigid(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const int below = maze.neighborOf(cell, Down);
	const bool hasLever = std::any_of(blueprint.locks.begin(), blueprint.locks.end(), [&](const LockPlan& lock) { return lock.isLever && !lock.isTarget && lock.keyCell == cell; });
	return maze.isInStair(cell) || blueprint.isInShaft(cell) || blueprint.hasLift(cell) || (below >= 0 && blueprint.hasLift(below)) || blueprint.crushers[cell] || isDeep(blueprint.waters[cell]) || findRaft(blueprint, cell) || hasLever;
}

// ¿Hay algo en esa pared que la necesite recta?
bool isPinned(const Blueprint& blueprint, int cell, int direction) {
	const int beyond = blueprint.layout.neighborOf(cell, direction);
	const auto isUsed = [&](int side, int way) {
		const bool hasFountain = std::any_of(blueprint.items.begin(), blueprint.items.end(), [side](const ItemPlan& item) { return item.kind == ItemKind::Fountain && item.cell == side; });
		return side >= 0 && (findSign(blueprint, side, way) || (hasFountain && wallOfFountain(blueprint, side) == way));
	};
	// La niebla y el gas llenan la cuadrícula recta: si a un lado hay y al otro no, asomarían por la pared.
	const Maze& maze = blueprint.layout;
	const auto isApart = [&](int other) { return maze.isInUse(cell) && maze.isInUse(other) && (blueprint.foggy[cell] != blueprint.foggy[other] || blueprint.gases[cell] != blueprint.gases[other]); };
	if (beyond >= 0 && !maze.hasLink(cell, direction) && isApart(beyond)) {
		return true;
	}
	return blueprint.hasDoor(cell, direction) || blueprint.findWindow(cell, direction) || blueprint.findTrap(cell, direction) || isUsed(cell, direction) || isUsed(beyond, oppositeOf(direction));
}

// ¿Siguen siendo convexas las cuatro celdas de alrededor de esa esquina, con ella ahí?
bool keepsConvex(const Maze& maze, int x, int z, const Bend& bend) {
	const auto pointAt = [&](int column, int row) {
		const Bend here = column == x && row == z ? bend : maze.bendAt(column, row);
		return std::array{kCellUnits * column + here.x, kCellUnits * row + here.z};
	};
	for (int row = std::max(0, z - 1); row <= std::min(maze.size[2] - 1, z); ++row) {
		for (int column = std::max(0, x - 1); column <= std::min(maze.size[0] - 1, x); ++column) {
			const std::array corners = {pointAt(column, row), pointAt(column + 1, row), pointAt(column + 1, row + 1), pointAt(column, row + 1)};
			for (std::size_t i = 0; i < corners.size(); ++i) {
				const auto& [ax, az] = corners[i];
				const auto& [bx, bz] = corners[(i + 1) % 4];
				const auto& [cx, cz] = corners[(i + 2) % 4];
				if ((bx - ax) * (cz - bz) - (bz - az) * (cx - bx) < 0) {
					return false;
				}
			}
		}
	}
	return true;
}

// ¿Sale de esa esquina alguna pared, en alguna planta?
bool hasWallAt(const Maze& maze, int x, int z) {
	for (int floor = 0; floor < maze.size[1]; ++floor) {
		for (const auto& [column, row, direction] : {std::array{x, z, static_cast<int>(West)}, {x, z - 1, West}, {x, z, North}, {x - 1, z, North}}) {
			if (column < 0 || row < 0 || column > maze.size[0] || row > maze.size[2]) {
				continue;
			}
			const bool isBeyondX = column == maze.size[0]; // la pared del final es de la celda de antes
			const bool isBeyondZ = row == maze.size[2];
			if ((isBeyondX && direction != West) || (isBeyondZ && direction != North)) {
				continue;
			}
			const int index = maze.indexOf({column - isBeyondX, floor, row - isBeyondZ});
			if (!maze.hasLink(index, isBeyondX || isBeyondZ ? oppositeOf(direction) : direction)) {
				return true;
			}
		}
	}
	return false;
}

} // namespace

bool fitsBend(const Blueprint& blueprint, int x, int z, const Bend& bend) {
	const Maze& maze = blueprint.layout;
	if (bend == Bend{}) {
		return true;
	}
	const bool isTooFar = std::abs(bend.x) > kMostBend || std::abs(bend.z) > kMostBend;
	const bool isOutside = (x == 0 && bend.x < 0) || (z == 0 && bend.z < 0) || (x == maze.size[0] && bend.x > 0) || (z == maze.size[2] && bend.z > 0);
	if (isTooFar || isOutside || blueprint.hasFlood() || !keepsConvex(maze, x, z, bend)) {
		return false;
	}
	for (int floor = 0; floor < maze.size[1]; ++floor) {
		for (const int isEastCorner : {0, 1}) { // qué esquina es, para cada celda de las de alrededor
			for (const int isSouthCorner : {0, 1}) {
				const Cell place = {x - isEastCorner, floor, z - isSouthCorner};
				if (place[0] < 0 || place[2] < 0 || place[0] >= maze.size[0] || place[2] >= maze.size[2]) {
					continue;
				}
				const int cell = maze.indexOf(place);
				if (isPinned(blueprint, cell, isEastCorner ? East : West) || isPinned(blueprint, cell, isSouthCorner ? South : North)) {
					return false;
				}
				if (!maze.isInUse(cell)) {
					continue;
				}
				// La trampilla está al sureste, y ese lado de la celda no puede encoger. Los otros dos, un poco: queda el sitio justo para pasar. Y
				// tampoco pueden crecer mucho: quien está ahí parecería estar en la trampilla de la celda de al lado.
				constexpr int kShrink = 4;
				constexpr int kGrow = 8;
				const auto isTightSide = [&](int units, bool isFarSide) { return isFarSide ? units < 0 : units > kShrink || units < -kGrow; };
				const bool isTight = isTightSide(bend.x, isEastCorner) || isTightSide(bend.z, isSouthCorner);
				const bool hasHatch = blueprint.gravity && (maze.hasLink(cell, Up) || maze.hasLink(cell, Down));
				if (isRigid(blueprint, cell) || (hasHatch && isTight)) {
					return false;
				}
			}
		}
	}
	return true;
}

Bend bendTowards(const Blueprint& blueprint, int x, int z, const Vec3& point) {
	const auto unitsOf = [](double away) { return std::clamp(static_cast<int>(std::lround(away / kBendStep)), -kMostBend, kMostBend); };
	const Maze& maze = blueprint.layout;
	const int toEast = std::clamp(unitsOf(point[0] - x), x == 0 ? 0 : -kMostBend, x == maze.size[0] ? 0 : kMostBend);
	const int toSouth = std::clamp(unitsOf(point[2] - z), z == 0 ? 0 : -kMostBend, z == maze.size[2] ? 0 : kMostBend);
	// Si no cabe, un poco menos, y así hasta quedarse en su sitio.
	for (int share = kMostBend; share > 0; --share) {
		const auto scaled = [share](int units) { return static_cast<std::int8_t>(units * share / kMostBend); };
		if (const Bend bend = {scaled(toEast), scaled(toSouth)}; fitsBend(blueprint, x, z, bend)) {
			return bend;
		}
	}
	return {};
}

void setBend(Maze& maze, int x, int z, const Bend& bend) {
	if (bend != Bend{}) {
		maze.bends.resize(static_cast<std::size_t>(maze.size[0] + 1) * (maze.size[2] + 1));
	}
	if (!maze.bends.empty()) {
		maze.bends[x + (maze.size[0] + 1) * z] = bend;
	}
	if (std::all_of(maze.bends.begin(), maze.bends.end(), [](const Bend& one) { return one == Bend{}; })) {
		maze.bends.clear(); // así dos planos sin ninguna son iguales
	}
}

void dropBends(Blueprint& blueprint) {
	Maze& maze = blueprint.layout;
	// Al volver una a su sitio puede estorbar a otra: se repite hasta que valen todas.
	for (bool hasChanged = true; hasChanged;) {
		hasChanged = false;
		for (int z = 0; z <= maze.size[2] && !maze.bends.empty(); ++z) {
			for (int x = 0; x <= maze.size[0] && !maze.bends.empty(); ++x) {
				if (!fitsBend(blueprint, x, z, maze.bendAt(x, z))) {
					setBend(maze, x, z, {});
					hasChanged = true;
				}
			}
		}
	}
}

void roundRoom(Blueprint& blueprint, int one, int other) {
	Maze& maze = blueprint.layout;
	const Cell a = maze.cellOf(one);
	const Cell b = maze.cellOf(other);
	const Cell low = {std::min(a[0], b[0]), a[1], std::min(a[2], b[2])};
	const Cell high = {std::max(a[0], b[0]) + 1, a[1], std::max(a[2], b[2]) + 1};
	const auto isIn = [&](int x, int z) { return x >= low[0] && z >= low[2] && x < high[0] && z < high[2] && maze.isInUse(maze.indexOf({x, a[1], z})); };
	// Lo que queda fuera de la sala, desde el marco de alrededor. Las columnas no están fuera, y se quedan como estaban.
	const int columns = high[0] - low[0] + 2;
	const int rows = high[2] - low[2] + 2;
	std::vector<char> isOutside(columns * rows, 0);
	std::vector<std::pair<int, int>> pending = {{0, 0}};
	isOutside[0] = 1;
	while (!pending.empty()) {
		const auto [column, row] = pending.back();
		pending.pop_back();
		for (const auto& [x, z] : {std::pair{column + 1, row}, {column - 1, row}, {column, row + 1}, {column, row - 1}}) {
			if (x >= 0 && z >= 0 && x < columns && z < rows && !isOutside[z * columns + x] && !isIn(low[0] + x - 1, low[2] + z - 1)) {
				isOutside[z * columns + x] = 1;
				pending.push_back({x, z});
			}
		}
	}
	const auto isOut = [&](int x, int z) { return isOutside[(z - low[2] + 1) * columns + x - low[0] + 1] != 0; };
	const double wide = (high[0] - low[0]) / 2.0;
	const double deep = (high[2] - low[2]) / 2.0;
	const Vec3 center = {low[0] + wide, 0, low[2] + deep};
	// Las esquinas del borde de la sala, y a qué distancia está cada una; un óvalo que midiera lo que ella pasaría a 1.
	struct Corner {
		int x;
		int z;
		double reach;
	};
	std::vector<Corner> corners;
	double nearest = 0;
	double farthest = 0;
	for (int z = low[2]; z <= high[2]; ++z) {
		for (int x = low[0]; x <= high[0]; ++x) {
			const bool isEdge = isOut(x, z) || isOut(x - 1, z) || isOut(x, z - 1) || isOut(x - 1, z - 1);
			if (!isEdge || (!isIn(x, z) && !isIn(x - 1, z) && !isIn(x, z - 1) && !isIn(x - 1, z - 1))) {
				continue;
			}
			corners.push_back({x, z, length({(x - center[0]) / wide, 0, (z - center[2]) / deep})});
			nearest = corners.size() == 1 ? corners.back().reach : std::min(nearest, corners.back().reach);
			farthest = std::max(farthest, corners.back().reach);
		}
	}
	// Si puede, unas salen y otras entran. En el borde del laberinto no pueden salir.
	const bool isAtBorder = low[0] == 0 || low[2] == 0 || high[0] == maze.size[0] || high[2] == maze.size[2];
	const double goal = isAtBorder ? nearest : (nearest + farthest) / 2;
	for (int round = 0; round < 2; ++round) { // la segunda vez, las que no podían porque otra aún no se había movido
		for (const Corner& corner : corners) {
			const Vec3 way = Vec3{static_cast<double>(corner.x), 0, static_cast<double>(corner.z)} - center;
			setBend(maze, corner.x, corner.z, {});
			setBend(maze, corner.x, corner.z, bendTowards(blueprint, corner.x, corner.z, center + way * (goal / std::max(corner.reach, 1e-6))));
		}
	}
}

void alignCorners(Blueprint& blueprint, const Vec3& from, const Vec3& to) {
	Maze& maze = blueprint.layout;
	const Vec3 way = {to[0] - from[0], 0, to[2] - from[2]};
	const double range = length(way);
	if (range < 0.5) {
		return;
	}
	const Vec3 aim = way * (1 / range);
	constexpr double kNear = 0.49; // algo más de lo que se pueden mover: las que no llegan se quedan lo más cerca posible
	for (int round = 0; round < 2; ++round) {
		for (int z = 0; z <= maze.size[2]; ++z) {
			for (int x = 0; x <= maze.size[0]; ++x) {
				const Vec3 corner = {static_cast<double>(x), 0, static_cast<double>(z)};
				const double along = (corner[0] - from[0]) * aim[0] + (corner[2] - from[2]) * aim[2];
				const Vec3 goal = {from[0] + aim[0] * along, 0, from[2] + aim[2] * along};
				const bool isNear = along > -kNear && along < range + kNear && std::abs(goal[0] - x) <= kNear && std::abs(goal[2] - z) <= kNear;
				if (isNear && hasWallAt(maze, x, z)) {
					setBend(maze, x, z, {});
					setBend(maze, x, z, bendTowards(blueprint, x, z, goal));
				}
			}
		}
	}
}

void bendWalls(Blueprint& blueprint, int amount, const std::string& seed) {
	if (amount <= 0) {
		return;
	}
	Maze& maze = blueprint.layout;
	Random random("torcidas:" + seed);
	const double most = kMostBend * kBendStep * amount / kMaxBends;
	for (int z = 0; z <= maze.size[2]; ++z) {
		for (int x = 0; x <= maze.size[0]; ++x) {
			// Cada esquina gasta los mismos números, se mueva o no.
			const double toEast = most * (2 * random.next() - 1);
			const double toSouth = most * (2 * random.next() - 1);
			if (!hasWallAt(maze, x, z)) {
				continue;
			}
			// Si hacia ahí no puede, por haber una trampilla, hacia otro de los cuatro lados. Hacia el sureste puede casi siempre.
			for (const auto& [signX, signZ] : {std::pair{1, 1}, {-1, 1}, {1, -1}, {-1, -1}}) {
				if (const Bend bend = bendTowards(blueprint, x, z, {x + signX * toEast, 0, z + signZ * toSouth}); bend != Bend{}) {
					setBend(maze, x, z, bend);
					break;
				}
			}
		}
	}
}

} // namespace meshmaze
