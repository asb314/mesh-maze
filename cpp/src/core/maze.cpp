#include "core/maze.h"

#include "core/random.h"

#include <algorithm>
#include <bit>

namespace meshmaze {

namespace {

// Probabilidad de seguir cavando desde la última celda: cuanto más alta, más largos los pasillos.
constexpr double kCorridorBias = 0.8;
// Con pasillos largos, probabilidad de seguir recto cuando se puede.
constexpr double kStraightBias = 0.85;

// Resultado de recorrer el laberinto desde una celda, de lo más cercano a lo más lejano.
struct Search {
	struct Stop {
		int cell;
		int previous;	// desde qué parada se llega; -1 en la primera
		int steps;		// a cuántos pasos está
		bool isWalkingIn; // ha entrado andando; si no, ha salido de un teletransporte, o empieza ahí
	};
	std::vector<Stop> stops;
	std::vector<int> firstStop; // la primera parada en cada celda, o -1
};

// Búsqueda en anchura: primero las celdas a un paso, luego las que están a dos, etc. A quien entra andando en un
// teletransporte se lo lleva siempre: de esa celda solo se sale a pie si se ha aparecido en ella. Por eso cada una puede
// tener dos paradas, una de cada manera.
Search searchFrom(const Maze& maze, int from) {
	Search search{{}, std::vector<int>(maze.links.size(), -1)};
	std::vector<bool> isReached(2 * maze.links.size(), false);
	const auto reach = [&](int cell, int previous, bool isWalkingIn) {
		const std::size_t way = 2 * static_cast<std::size_t>(cell) + (isWalkingIn && maze.jumpFrom(cell) >= 0 ? 1 : 0);
		if (isReached[way]) {
			return;
		}
		isReached[way] = true;
		if (search.firstStop[cell] < 0) {
			search.firstStop[cell] = static_cast<int>(search.stops.size());
		}
		search.stops.push_back({cell, previous, previous < 0 ? 0 : search.stops[previous].steps + 1, isWalkingIn});
	};
	reach(from, -1, false);
	for (int i = 0; i < static_cast<int>(search.stops.size()); ++i) {
		const Search::Stop stop = search.stops[i]; // una copia: la lista crece
		if (const int beyond = maze.jumpFrom(stop.cell); beyond >= 0 && stop.isWalkingIn) {
			reach(beyond, i, false);
			continue;
		}
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (maze.hasLink(stop.cell, direction)) {
				reach(maze.neighborOf(stop.cell, direction), i, true);
			}
		}
	}
	return search;
}

// ¿Hay pared en el plano número `plane` del eje `axis`? El plano k separa las celdas k - 1 y k.
// `cell` dice a qué altura del plano se mira; su coordenada en `axis` no cuenta.
bool hasWall(const Maze& maze, int axis, int plane, Cell cell) {
	if (plane <= 0 || plane >= maze.size[axis]) {
		return true; // las paredes de fuera
	}
	cell[axis] = plane - 1;
	return !maze.hasLink(maze.indexOf(cell), axis * 2);
}

// ¿Es el aire de una sala alta, por el que pasa la cabeza de quien está de pie arriba del todo? A una galería no: hay una barandilla.
bool isHallAir(const Maze& maze, int axis, int plane, Cell cell) {
	if (maze.halls.empty() || plane <= 0 || plane >= maze.size[axis]) {
		return false;
	}
	cell[axis] = plane - 1;
	const int index = maze.indexOf(cell);
	return maze.opensHall(index, axis * 2) && (axis == 1 || (maze.isHollow(index) && maze.isHollow(maze.neighborOf(index, axis * 2))));
}

// ¿Está torcida esa pared?
bool isBentAt(const Maze& maze, int axis, int plane, const Cell& cell) {
	return maze.bendAt(axis == 0 ? plane : cell[0], axis == 0 ? cell[2] : plane) != Bend{} || maze.bendAt(axis == 0 ? plane : cell[0] + 1, axis == 0 ? cell[2] + 1 : plane) != Bend{};
}

// ¿Cumple algo alguna de las dos celdas que separa ese panel? En el borde solo hay una. `condition` recibe la celda y hacia
// dónde le queda el panel.
template <typename Condition>
bool isAnySide(const Maze& maze, int axis, int plane, Cell cell, Condition condition) {
	for (const int side : {plane - 1, plane}) {
		cell[axis] = side;
		if (side >= 0 && side < maze.size[axis] && condition(maze.indexOf(cell), axis * 2 + (side < plane ? 0 : 1))) {
			return true;
		}
	}
	return false;
}

// ¿Se llega a ver ese panel? Desde una celda en la que se puede estar, o desde lo alto de una sala; y no si es justo el hueco de la sala, ni si es un
// muro bajo, que se dibuja aparte.
bool isShown(const Maze& maze, int axis, int plane, const Cell& cell) {
	return isAnySide(maze, axis, plane, cell, [&](int index, int) { return maze.isInUse(index) || maze.isHollow(index); }) &&
		   !isAnySide(maze, axis, plane, cell, [&](int index, int direction) { return maze.opensHall(index, direction) || maze.hasLowWall(index, direction); });
}

bool hasWindow(const Maze& maze, int axis, int plane, const Cell& cell) {
	return isAnySide(maze, axis, plane, cell, [&](int index, int direction) { return maze.hasWindow(index, direction); });
}

} // namespace

int Maze::indexAt(const Vec3& position) const {
	Cell cell = placeOf(position);
	for (int axis = 0; axis < 3; ++axis) {
		cell[axis] = std::clamp(cell[axis], 0, size[axis] - 1);
	}
	return indexOf(cell);
}

int Maze::neighborOf(int index, int direction) const {
	Cell cell = cellOf(index);
	int& coordinate = cell[axisOf(direction)];
	coordinate += signOf(direction);
	return coordinate < 0 || coordinate >= size[axisOf(direction)] ? -1 : indexOf(cell);
}

bool Maze::joins(int index, int direction, int one, int other) const {
	const int neighbor = neighborOf(index, direction);
	return (one == index && other == neighbor) || (one == neighbor && other == index);
}

bool Maze::areLinked(int one, int other) const {
	for (int direction = 0; direction < kDirectionCount; ++direction) {
		if (hasLink(one, direction) && neighborOf(one, direction) == other) {
			return true;
		}
	}
	return false;
}

bool Maze::isOverhead(int index, const Vec3& point) const {
	return (isLow(index) || dropAt(index) > 0) && point[1] - cellOf(index)[1] > ceilingOf(index);
}

bool Maze::isInOpening(int index, int direction, const Vec3& point) const {
	return opensWide(direction == Up ? index : neighborOf(index, Down)) || isInHatch(point);
}

double Maze::slopeIn(int index, const Vec3& point) const {
	const int stair = hasStair(index) ? index : neighborOf(index, Down);
	const int direction = stairs[stair];
	const double along = std::clamp(point[axisOf(direction)] - cellOf(stair)[axisOf(direction)], 0.0, 1.0);
	return cellOf(stair)[1] + (signOf(direction) > 0 ? along : 1 - along);
}

double Maze::raiseOf(int index) const {
	return raiseAt(index) * kRaiseStep;
}

double Maze::ceilingOf(int index) const {
	return isLow(index) ? kLowHeight : 1 - dropAt(index) * kRaiseStep;
}

int Maze::squeezeBetween(int one, int other) const {
	if ((raises.empty() && drops.empty()) || (opensHall(one, Up) && opensHall(other, Up))) {
		return 0;
	}
	return std::max(raiseAt(one), raiseAt(other)) + std::max(dropAt(one), dropAt(other));
}

bool Maze::needsCrouch(int from, int to) const {
	return isLow(to) || squeezeBetween(from, to) >= kCrouchSqueeze;
}

int Maze::standingAt(const Vec3& eyes) const {
	const int index = indexAt(eyes);
	const int below = raises.empty() || !isHollow(index) ? -1 : neighborOf(index, Down);
	return below >= 0 && raiseAt(below) == kTallestRaise ? below : index;
}

double Maze::floorIn(int index, const Vec3& point) const {
	return isInStair(index) ? slopeIn(index, point) : cellOf(index)[1] + raiseOf(index);
}

double Maze::railBase(int index, int direction) const {
	const double own = raiseOf(index);
	const double other = hasLowWall(index, direction) ? raiseOf(neighborOf(index, direction)) : own;
	return cellOf(index)[1] + std::max(std::min(own, other), std::max(own, other) - kRaiseStep);
}

std::optional<double> Maze::shelfUnder(const Vec3& point, double side) const {
	std::optional<double> highest;
	if (raises.empty()) {
		return highest;
	}
	const int level = cellOf(indexAt(point))[1];
	const double reach = side + (bends.empty() ? 0 : kMostBend * kBendStep); // con las paredes torcidas, puede ser una de más allá
	for (int x = std::max(0, static_cast<int>(std::floor(point[0] - reach))); x < std::min<double>(size[0], point[0] + reach); ++x) {
		for (int z = std::max(0, static_cast<int>(std::floor(point[2] - reach))); z < std::min<double>(size[2], point[2] + reach); ++z) {
			int index = indexOf({x, level, z});
			index = level > 0 && isHollow(index) ? neighborOf(index, Down) : index; // los ojos asoman por encima de su planta
			if (raises[index] > 0 && (bends.empty() || touches(x, z, point, side))) {
				highest = std::max(highest.value_or(0), cellOf(index)[1] + raiseOf(index));
			}
		}
	}
	return highest;
}

double Maze::raiseUnder(const Vec3& point) const {
	constexpr double kRun = 0.15; // a esto del borde empieza la cuesta; justo en él, va a media altura
	const int index = raises.empty() ? -1 : indexAt(point);
	if (index < 0) {
		return 0;
	}
	double raise = raiseOf(index);
	const Vec3 place = unbent(point);
	for (const int direction : {East, West, South, North}) {
		const double along = place[axisOf(direction)] - cellOf(index)[axisOf(direction)];
		const double left = signOf(direction) > 0 ? 1 - along : along;
		if (left < kRun && hasLink(index, direction)) {
			raise += (raiseOf(neighborOf(index, direction)) - raiseOf(index)) * 0.5 * (1 - std::max(0.0, left) / kRun);
		}
	}
	return raise;
}

std::optional<double> Maze::slopeAt(const Vec3& point) const {
	const int index = stairs.empty() ? -1 : indexAt(point);
	return index >= 0 && isInStair(index) ? std::optional(slopeIn(index, point)) : std::nullopt;
}

Vec3 Maze::middleOf(int index) const {
	Vec3 middle = centerOf(cellOf(index));
	middle[1] += raiseOf(index);
	if (const int direction = flightAt(index); direction >= 0) { // abajo está la primera mitad de los peldaños, y arriba, la otra
		middle[axisOf(direction)] += signOf(direction) * (hasStair(index) ? -0.25 : 0.25);
		middle[1] = slopeIn(index, middle) + 0.5;
	}
	return middle;
}

namespace {

// ¿Queda a la vista el lado de esos peldaños que da a `side`? Solo en una sala alta: con pared quedaría un cajón en medio.
bool showsSteps(const Maze& maze, int stair, int side, int direction) {
	return maze.hasStair(stair) && maze.neighborOf(stair, Up) >= 0 && axisOf(maze.stairAt(stair)) != axisOf(direction) && maze.isInUse(side) && maze.isHall(maze.neighborOf(stair, Up)) && maze.isHollow(maze.neighborOf(side, Up));
}

} // namespace

bool Maze::opensHall(int index, int direction) const {
	const int beyond = halls.empty() || hasLink(index, direction) ? -1 : neighborOf(index, direction);
	if (beyond < 0) {
		return false;
	}
	if (axisOf(direction) == 1) { // en la de arriba, si se puede estar, hay suelo; y encima de la piedra también
		const int upper = direction == Up ? beyond : index;
		const int lower = direction == Up ? index : beyond;
		return isHollow(upper) && (isInUse(lower) || isHollow(lower));
	}
	if (stairAt(index) == direction || stairAt(beyond) == oppositeOf(direction)) {
		return false; // lo de detrás de los peldaños es una pared
	}
	const bool isGap = isHollow(index) || isHollow(beyond) || isStairwell(index) || isStairwell(beyond); // entre dos galerías sin paso hay una pared
	return (isHall(index) && isHall(beyond) && isGap) || showsSteps(*this, index, beyond, direction) || showsSteps(*this, beyond, index, direction);
}

const Maze::Platform* Maze::platformBetween(int index, double low, double high) const {
	const auto found = std::find_if(platforms.begin(), platforms.end(), [&](const Platform& platform) {
		const Cell cell = cellOf(platform.cell);
		return cell[0] == cellOf(index)[0] && cell[2] == cellOf(index)[2] && platform.height > low && platform.height < high;
	});
	return found == platforms.end() ? nullptr : &*found;
}

bool Maze::isOpenAt(int index, int direction, const Vec3& point) const {
	const int axis = axisOf(direction);
	if (hasAir(index, direction)) {
		// Por encima de la barandilla de cada una, y de su suelo. Los peldaños solo tapan lo suyo, y lo que tienen al lado no lleva ninguna.
		const auto isClear = [&](int cell, int other) {
			const bool hasRail = cell >= 0 && isInUse(cell) && !(other >= 0 && hasStair(other));
			return !hasRail || point[1] > (isInStair(cell) ? slopeIn(cell, point) : railBase(cell, cell == index ? direction : oppositeOf(direction)) + kRailHeight);
		};
		const int beyond = neighborOf(index, direction);
		return axis == 1 || (isClear(index, beyond) && isClear(beyond, index));
	}
	return hasWindow(index, direction) && isInWindow(point, axis);
}

int Maze::beyondWindow(int index, int direction) const {
	const int beyond = neighborOf(index, direction);
	if (hasAir(index, direction)) {
		return beyond;
	}
	return beyond >= 0 && hasWindow(index, direction) && hasWindow(beyond, oppositeOf(direction)) ? beyond : -1;
}

int Maze::linkCount(int index) const {
	return std::popcount(links[index]);
}

bool Maze::areNeighbors(int one, int other) const {
	return length(centerOf(cellOf(one)) - centerOf(cellOf(other))) < 1.1; // en diagonal son 1,41
}

// Algoritmo del «árbol creciente»: se parte de una celda y se van abriendo pasos hacia celdas sin
// visitar, hasta visitarlas todas. Como nunca se entra en una ya visitada, no se forman bucles.
Maze generateMaze(const Cell& size, const std::string& seed, bool longCorridors) {
	// Un cubo se nombra con un solo número, como en la versión web: así sale el mismo laberinto.
	std::string shape = std::to_string(size[0]);
	if (size[1] != size[0] || size[2] != size[0]) {
		shape += "x" + std::to_string(size[1]) + "x" + std::to_string(size[2]);
	}
	Random random(shape + ":" + seed);
	Maze maze;
	maze.size = size;
	maze.links.assign(static_cast<std::size_t>(size[0]) * size[1] * size[2], 0);

	std::vector<bool> visited(maze.links.size(), false);
	std::vector<int> arrivals(maze.links.size(), -1); // en qué dirección se entró en cada celda
	std::vector<int> active = {0};					  // celdas que aún pueden tener vecinas sin visitar
	visited[0] = true;

	while (!active.empty()) {
		const int activeCount = static_cast<int>(active.size());
		const int position = random.next() < kCorridorBias ? activeCount - 1 : random.below(activeCount);
		const int index = active[position];

		std::vector<int> options; // direcciones que llevan a una celda sin visitar
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			const int neighbor = maze.neighborOf(index, direction);
			if (neighbor >= 0 && !visited[neighbor]) {
				options.push_back(direction);
			}
		}
		if (options.empty()) {
			active.erase(active.begin() + position);
			continue;
		}

		const bool canGoStraight =
			longCorridors && std::find(options.begin(), options.end(), arrivals[index]) != options.end();
		int direction = arrivals[index];
		if (!canGoStraight || random.next() >= kStraightBias) {
			direction = options[random.below(static_cast<int>(options.size()))];
		}

		const int neighbor = maze.neighborOf(index, direction);
		setLink(maze, index, direction, true);
		arrivals[neighbor] = direction;
		visited[neighbor] = true;
		active.push_back(neighbor);
	}

	maze.exit = searchFrom(maze, maze.start).stops.back().cell;
	return maze;
}

void setLink(Maze& maze, int cell, int direction, bool isOpen) {
	const int neighbor = maze.neighborOf(cell, direction);
	const auto here = static_cast<std::uint8_t>(1 << direction);
	const auto there = static_cast<std::uint8_t>(1 << oppositeOf(direction));
	if (isOpen) {
		maze.links[cell] |= here;
		maze.links[neighbor] |= there;
	} else {
		maze.links[cell] &= static_cast<std::uint8_t>(~here);
		maze.links[neighbor] &= static_cast<std::uint8_t>(~there);
	}
	if (!maze.lowWalls.empty()) {
		setLowWall(maze, cell, direction, false);
	}
}

void setLowWall(Maze& maze, int cell, int direction, bool isLowWall) {
	if (isLowWall) {
		maze.lowWalls.resize(maze.links.size(), 0);
	} else if (maze.lowWalls.empty()) {
		return;
	}
	for (const auto& [side, way] : {std::pair{cell, direction}, {maze.neighborOf(cell, direction), oppositeOf(direction)}}) {
		const auto bit = static_cast<std::uint8_t>(1 << way);
		maze.lowWalls[side] = static_cast<std::uint8_t>(isLowWall ? maze.lowWalls[side] | bit : maze.lowWalls[side] & ~bit);
	}
	if (std::all_of(maze.lowWalls.begin(), maze.lowWalls.end(), [](std::uint8_t sides) { return sides == 0; })) {
		maze.lowWalls.clear(); // así dos laberintos sin ninguno son iguales
	}
}

void sealCell(Maze& maze, int cell) {
	for (int direction = 0; direction < kDirectionCount; ++direction) {
		if (maze.hasLink(cell, direction)) {
			setLink(maze, cell, direction, false);
		}
	}
}

void openLoops(Maze& maze, int count, const std::string& seed) {
	Random random("bucles:" + seed);
	// Si ya se llega al otro lado en unos pocos pasos, el atajo no aporta nada. Entre puertas los tramos
	// son cortos, y se aceptan rodeos más pequeños.
	const bool hasDoors = searchFrom(maze, maze.start).stops.size() < maze.links.size();
	const std::size_t tooShort = hasDoors ? 4 : maze.longestSide();
	// Se prueban paredes al azar. No todas sirven, y por eso hay un tope de intentos.
	for (int attempt = 0; attempt < count * 60 && count > 0; ++attempt) {
		const int index = random.below(maze.cellCount());
		const int direction = random.below(kDirectionCount);
		const int neighbor = maze.neighborOf(index, direction);
		if (neighbor < 0 || maze.hasLink(index, direction) || maze.linkCount(index) == 1 || maze.linkCount(neighbor) == 1) {
			continue;
		}
		if (findPath(maze, index, neighbor).size() <= tooShort) {
			continue; // también si no se llega (camino vacío), porque hay una puerta en medio
		}
		setLink(maze, index, direction, true);
		--count;
	}
	if (!hasDoors) {
		maze.exit = searchFrom(maze, maze.start).stops.back().cell;
	}
}

std::vector<int> stepsFrom(const Maze& maze, int from) {
	const Search search = searchFrom(maze, from);
	std::vector<int> steps(maze.links.size(), kUnreachable);
	for (std::size_t cell = 0; cell < steps.size(); ++cell) {
		if (const int stop = search.firstStop[cell]; stop >= 0) {
			steps[cell] = search.stops[stop].steps;
		}
	}
	return steps;
}

int Maze::effortOf(int index, int direction) const {
	const int against = oppositeOf(direction);
	return 1 + (currentAt(index) == against) + (currentAt(neighborOf(index, direction)) == against);
}

namespace {

// Lo mismo que searchFrom, pero donde hay corrientes: el camino que menos cuesta, aunque tenga más celdas.
std::vector<int> findEasiestPath(const Maze& maze, int from, int to) {
	// Dos paradas por celda, como allí: la impar, para quien entra andando en un teletransporte.
	std::vector<int> effort(2 * maze.links.size(), kUnreachable);
	std::vector<int> previous(effort.size(), -1);
	std::vector<int> queue = {2 * from};
	effort[2 * from] = 0;
	const auto reach = [&](int stop, int before, int cost) {
		if (effort[before] + cost < effort[stop]) {
			effort[stop] = effort[before] + cost;
			previous[stop] = before;
			queue.push_back(stop);
		}
	};
	for (std::size_t i = 0; i < queue.size(); ++i) {
		const int stop = queue[i];
		const int cell = stop / 2;
		if (stop % 2 == 1) {
			reach(2 * maze.jumpFrom(cell), stop, 1);
			continue;
		}
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (maze.hasLink(cell, direction)) {
				const int beyond = maze.neighborOf(cell, direction);
				reach(2 * beyond + (maze.jumpFrom(beyond) >= 0 ? 1 : 0), stop, maze.effortOf(cell, direction));
			}
		}
	}
	std::vector<int> path;
	const int last = effort[2 * to + 1] < effort[2 * to] ? 2 * to + 1 : 2 * to;
	for (int stop = effort[last] < kUnreachable ? last : -1; stop >= 0; stop = previous[stop]) {
		path.push_back(stop / 2);
	}
	std::reverse(path.begin(), path.end());
	return path;
}

} // namespace

std::vector<int> findPath(const Maze& maze, int from, int to) {
	if (!maze.currents.empty()) {
		return findEasiestPath(maze, from, to);
	}
	const Search search = searchFrom(maze, from);
	std::vector<int> path;
	for (int stop = search.firstStop[to]; stop >= 0; stop = search.stops[stop].previous) {
		path.push_back(search.stops[stop].cell);
	}
	std::reverse(path.begin(), path.end());
	return path;
}

Panel panelAt(const Maze& maze, int cell, int direction) {
	Panel panel{axisOf(direction), maze.cellOf(cell)};
	panel.corner[panel.axis] += signOf(direction) > 0 ? 1 : 0;
	return panel;
}

std::vector<Panel> cutPanel(const Panel& panel, const Panel& hole) {
	const auto& [u0, v0] = hole.from;
	const auto& [u1, v1] = hole.to;
	return {
		{panel.axis, panel.corner, {0, 0}, {1, v0}},
		{panel.axis, panel.corner, {0, v1}, {1, 1}},
		{panel.axis, panel.corner, {0, v0}, {u0, v1}},
		{panel.axis, panel.corner, {u1, v0}, {1, v1}},
	};
}

Panel windowIn(const Panel& panel) {
	// En las paredes de eje x, la primera medida es la altura; en las de eje z, la segunda.
	const bool isHeightFirst = panel.axis == 0;
	Panel hole = panel;
	hole.from = isHeightFirst ? std::array{kWindowLow, kWindowFrom} : std::array{kWindowFrom, kWindowLow};
	hole.to = isHeightFirst ? std::array{kWindowHigh, kWindowTo} : std::array{kWindowTo, kWindowHigh};
	return hole;
}

std::vector<Panel> listWalls(const Maze& maze) {
	std::vector<Panel> walls;
	for (int axis = 0; axis < 3; ++axis) {
		const int u = (axis + 1) % 3; // los otros dos ejes, los que recorren el plano
		const int v = (axis + 2) % 3;
		for (int plane = 0; plane <= maze.size[axis]; ++plane) {
			for (int i = 0; i < maze.size[u]; ++i) {
				for (int j = 0; j < maze.size[v]; ++j) {
					Cell cell = {0, 0, 0};
					cell[u] = i;
					cell[v] = j;
					if (hasWall(maze, axis, plane, cell) && isShown(maze, axis, plane, cell)) {
						const bool isPierced = hasWindow(maze, axis, plane, cell);
						cell[axis] = plane;
						walls.push_back({axis, cell, {0, 0}, {1, 1}, isPierced});
					}
				}
			}
		}
	}
	return walls;
}

// Suelo que queda alrededor de cada trampilla: cuatro trozos de panel. En el hueco de un montacargas o de una escalera no queda nada.
std::vector<Panel> listHatchPanels(const Maze& maze) {
	std::vector<Panel> panels;
	for (int index = 0; index < maze.cellCount(); ++index) {
		if (!maze.hasLink(index, Up) || maze.opensWide(index)) {
			continue;
		}
		Cell corner = maze.cellOf(index);
		corner[1] += 1;
		std::vector<Panel> parts = cutPanel({1, corner}, {1, corner, {kHatchFrom, kHatchFrom}, {kHatchTo, kHatchTo}});
		for (int rim = 0; rim < 4 && maze.isBentCell(index); ++rim) {
			parts[rim].rim = rim;
		}
		panels.insert(panels.end(), parts.begin(), parts.end());
	}
	return panels;
}

std::array<std::array<double, 2>, 4> rimCorners(int rim) {
	constexpr double kNear = kHatchFrom;
	constexpr double kFar = kHatchTo;
	switch (rim) { // en el mismo orden que cutPanel
	case 0:
		return {{{0, 0}, {1, 0}, {kFar, kNear}, {kNear, kNear}}};
	case 1:
		return {{{0, 1}, {1, 1}, {kFar, kFar}, {kNear, kFar}}};
	case 2:
		return {{{0, 0}, {0, 1}, {kNear, kFar}, {kNear, kNear}}};
	default:
		return {{{1, 0}, {1, 1}, {kFar, kFar}, {kFar, kNear}}};
	}
}

namespace {

// Las paredes torcidas que puede tocar un cuerpo que está ahí. `visit` recibe cada una, y si devuelve true no se mira ninguna más.
template <typename Visit>
bool visitBentWalls(const Maze& maze, const Vec3& position, const Body& body, Visit visit) {
	const double reach = body.side + kMostBend * kBendStep;
	const auto clampTo = [&](double value, int axis) { return std::clamp(static_cast<int>(std::floor(value)), 0, maze.size[axis] - 1); };
	for (int y = clampTo(position[1] - body.below, 1); y <= clampTo(position[1] + body.above, 1); ++y) {
		for (int z = clampTo(position[2] - reach, 2); z <= clampTo(position[2] + reach, 2); ++z) {
			for (int x = clampTo(position[0] - reach, 0); x <= clampTo(position[0] + reach, 0); ++x) {
				const int index = maze.indexOf({x, y, z});
				for (const int direction : kSideWays) {
					const bool isMine = signOf(direction) > 0 || maze.neighborOf(index, direction) < 0; // las demás son de la celda de antes
					const bool isAir = body.hatches && maze.isHollow(index) && maze.opensHall(index, direction) && maze.isHollow(maze.neighborOf(index, direction));
					if (isMine && !isAir && !maze.hasLink(index, direction) && maze.isBentWall(index, direction) && visit(maze.lineOf(index, direction))) {
						return true;
					}
				}
			}
		}
	}
	return false;
}

// ¿Toca alguna? Aquí el cuerpo cuenta como si fuera redondo: así se separa lo mismo de una pared en cualquier ángulo.
bool hitsBentWall(const Maze& maze, const Vec3& position, const Body& body) {
	return visitBentWalls(maze, position, body, [&](const WallLine& line) { return line.distanceTo(position) < body.side; });
}

// ¿Se mete la caja en lo que hay encima de un pasadizo bajo, o de un techo que ha bajado?
bool hitsLowCeiling(const Maze& maze, const Vec3& position, double side, const Vec3& low, const Vec3& high) {
	if (!maze.bends.empty()) {
		const double reach = side + kMostBend * kBendStep;
		for (int x = std::max(0, static_cast<int>(std::floor(position[0] - reach))); x < std::min<double>(maze.size[0], position[0] + reach); ++x) {
			for (int z = std::max(0, static_cast<int>(std::floor(position[2] - reach))); z < std::min<double>(maze.size[2], position[2] + reach); ++z) {
				for (int y = std::max(0, static_cast<int>(std::floor(low[1]))); y < std::min<double>(maze.size[1], high[1]); ++y) {
					if (maze.isOverhead(maze.indexOf({x, y, z}), high) && maze.touches(x, z, position, side)) {
						return true;
					}
				}
			}
		}
		return false;
	}
	for (int x = static_cast<int>(std::floor(low[0])); x < high[0]; ++x) {
		for (int y = static_cast<int>(std::floor(low[1])); y < high[1]; ++y) {
			for (int z = static_cast<int>(std::floor(low[2])); z < high[2]; ++z) {
				const bool isInside = x >= 0 && y >= 0 && z >= 0 && x < maze.size[0] && y < maze.size[1] && z < maze.size[2];
				if (isInside && maze.isOverhead(maze.indexOf({x, y, z}), high)) {
					return true;
				}
			}
		}
	}
	return false;
}

} // namespace

// Mira cada plano que la caja atraviesa. En cada uno, cada celda que toca tiene que tener paso.
bool hitsWall(const Maze& maze, const Vec3& position, const Body& body) {
	const Vec3 low = {position[0] - body.side, position[1] - body.below, position[2] - body.side};
	const Vec3 high = {position[0] + body.side, position[1] + body.above, position[2] + body.side};
	if ((!maze.lows.empty() || !maze.drops.empty()) && hitsLowCeiling(maze, position, body.side, low, high)) {
		return true;
	}
	const bool isBent = !maze.bends.empty();
	if (isBent && hitsBentWall(maze, position, body)) {
		return true;
	}
	// Una plataforma cuenta desde que el medio está en su hueco: en el borde aún lo sostiene el suelo.
	if (body.hatches && !maze.platforms.empty() && maze.platformBetween(maze.indexAt(position), low[1], high[1])) {
		return true;
	}
	if (const std::optional<double> shelf = maze.shelfUnder(position, body.side); shelf && low[1] < *shelf) {
		return true;
	}
	// Quien vuela no atraviesa los peldaños. A quien anda lo llevan (stepWalk, en movement.cpp).
	if (const std::optional<double> slope = body.hatches ? std::nullopt : maze.slopeAt(position); slope && low[1] < *slope) {
		return true;
	}
	const auto toCell = [&](double value, int axis) {
		return std::clamp(static_cast<int>(std::floor(value)), 0, maze.size[axis] - 1);
	};
	for (int axis = 0; axis < 3; ++axis) {
		const int u = (axis + 1) % 3;
		const int v = (axis + 2) % 3;
		for (int plane = static_cast<int>(std::floor(low[axis])) + 1; plane < high[axis]; ++plane) {
			// Con las paredes torcidas, el suelo que se pisa puede ser el de una celda de más allá.
			const double extra = isBent && axis == 1 ? kMostBend * kBendStep : 0;
			for (int i = toCell(low[u] - extra, u); i <= toCell(high[u] + extra, u); ++i) {
				for (int j = toCell(low[v] - extra, v); j <= toCell(high[v] + extra, v); ++j) {
					Cell cell = {0, 0, 0};
					cell[u] = i;
					cell[v] = j;
					if (isBent && (axis == 1 ? !maze.touches(cell[0], cell[2], position, body.side) : isBentAt(maze, axis, plane, cell))) {
						continue; // ni la toca, o ya se ha mirado
					}
					if (body.hatches && isHallAir(maze, axis, plane, cell)) {
						continue;
					}
					if (hasWall(maze, axis, plane, cell)) {
						return true;
					}
					const bool fitsHatch = low[u] >= i + kHatchFrom && high[u] <= i + kHatchTo &&
										   low[v] >= j + kHatchFrom && high[v] <= j + kHatchTo;
					cell[axis] = plane - 1;
					if (body.hatches && axis == 1 && !fitsHatch && !maze.opensWide(maze.indexOf(cell))) {
						return true;
					}
				}
			}
		}
	}
	return false;
}

namespace {

// Con paredes torcidas, el movimiento en horizontal va entero y, si se mete en alguna, ella lo aparta lo justo: así resbala a lo largo, y rodea
// los picos. Devuelve si ha podido.
bool slide(const Maze& maze, Vec3& position, const Vec3& way, const Body& body) {
	Vec3 next = position + way;
	for (int round = 0; round < 3; ++round) { // al apartarlo una lo puede meter en otra
		const Vec3 before = next;
		visitBentWalls(maze, next, body, [&](const WallLine& line) {
			const Vec3 aside = next - line.nearestTo(next);
			const double gap = length(aside);
			if (gap < body.side && gap > 1e-6) {
				next = next + aside * ((body.side + 1e-6) / gap - 1);
			}
			return false;
		});
		if (next == before) {
			break;
		}
	}
	if (hitsWall(maze, next, body)) {
		return false;
	}
	position = next;
	return true;
}

} // namespace

// Mueve primero en x, luego en y y luego en z. Así, al rozar una pared, el jugador resbala por ella
// en vez de quedarse clavado.
Vec3 moveBody(const Maze& maze, const Vec3& position, const Vec3& delta, const Body& body) {
	Vec3 result = position;
	// Un movimiento largo se parte en trozos cortos, para no saltarse una pared.
	const double longest = std::max({std::abs(delta[0]), std::abs(delta[1]), std::abs(delta[2])});
	const int steps = std::max(1, static_cast<int>(std::ceil(longest / body.side)));
	for (int step = 0; step < steps; ++step) {
		const bool hasSlid = !maze.bends.empty() && (delta[0] != 0 || delta[2] != 0) && slide(maze, result, Vec3{delta[0], 0, delta[2]} * (1.0 / steps), body);
		for (int axis = 0; axis < 3; ++axis) {
			double amount = hasSlid && axis != 1 ? 0 : delta[axis] / steps;
			// Si no cabe, se prueba con la mitad, y así hasta quedar casi pegado a la pared.
			for (int attempt = 0; attempt < 6 && amount != 0; ++attempt) {
				Vec3 candidate = result;
				candidate[axis] += amount;
				if (!hitsWall(maze, candidate, body)) {
					result = candidate;
					break;
				}
				amount /= 2;
			}
		}
	}
	return result;
}

} // namespace meshmaze
