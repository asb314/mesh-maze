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

// Resultado de recorrer el laberinto desde una celda, de la más cercana a la más lejana.
struct Search {
	std::vector<int> order;	   // celdas, en el orden en que se alcanzan
	std::vector<int> previous; // desde qué celda se llega a cada una
};

// Búsqueda en anchura: primero las celdas a un paso, luego las que están a dos, etc.
Search searchFrom(const Maze& maze, int from) {
	Search search{{from}, std::vector<int>(maze.links.size(), -1)};
	search.previous[from] = from;
	for (std::size_t i = 0; i < search.order.size(); ++i) {
		const int index = search.order[i];
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (!maze.hasLink(index, direction)) {
				continue;
			}
			const int neighbor = maze.neighborOf(index, direction);
			if (search.previous[neighbor] < 0) {
				search.previous[neighbor] = index;
				search.order.push_back(neighbor);
			}
		}
		if (const int beyond = maze.jumpFrom(index); beyond >= 0 && search.previous[beyond] < 0) {
			search.previous[beyond] = index;
			search.order.push_back(beyond);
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

bool isInUse(const Maze& maze, int axis, int plane, const Cell& cell) {
	return isAnySide(maze, axis, plane, cell, [&](int index, int) { return maze.isInUse(index); });
}

bool hasWindow(const Maze& maze, int axis, int plane, const Cell& cell) {
	return isAnySide(maze, axis, plane, cell, [&](int index, int direction) { return maze.hasWindow(index, direction); });
}

} // namespace

int Maze::indexAt(const Vec3& position) const {
	Cell cell;
	for (int axis = 0; axis < 3; ++axis) {
		cell[axis] = std::clamp(static_cast<int>(std::floor(position[axis])), 0, size[axis] - 1);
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

int Maze::beyondWindow(int index, int direction) const {
	const int beyond = neighborOf(index, direction);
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

	maze.exit = searchFrom(maze, maze.start).order.back();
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
}

void openLoops(Maze& maze, int count, const std::string& seed) {
	Random random("bucles:" + seed);
	// Si ya se llega al otro lado en unos pocos pasos, el atajo no aporta nada. Entre puertas los tramos
	// son cortos, y se aceptan rodeos más pequeños.
	const bool hasDoors = searchFrom(maze, maze.start).order.size() < maze.links.size();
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
		maze.exit = searchFrom(maze, maze.start).order.back();
	}
}

std::vector<int> stepsFrom(const Maze& maze, int from) {
	const Search search = searchFrom(maze, from);
	std::vector<int> steps(maze.links.size(), kUnreachable);
	for (const int cell : search.order) {
		steps[cell] = cell == from ? 0 : steps[search.previous[cell]] + 1;
	}
	return steps;
}

std::vector<int> findPath(const Maze& maze, int from, int to) {
	const std::vector<int> previous = searchFrom(maze, from).previous;
	if (previous[to] < 0) {
		return {};
	}
	std::vector<int> path = {to};
	while (path.back() != from) {
		path.push_back(previous[path.back()]);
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
					if (hasWall(maze, axis, plane, cell) && isInUse(maze, axis, plane, cell)) {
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

// Suelo que queda alrededor de cada trampilla: cuatro trozos de panel.
std::vector<Panel> listHatchPanels(const Maze& maze) {
	std::vector<Panel> panels;
	for (int index = 0; index < maze.cellCount(); ++index) {
		if (!maze.hasLink(index, Up)) {
			continue;
		}
		Cell corner = maze.cellOf(index);
		corner[1] += 1;
		const std::vector<Panel> parts = cutPanel({1, corner}, {1, corner, {kHatchFrom, kHatchFrom}, {kHatchTo, kHatchTo}});
		panels.insert(panels.end(), parts.begin(), parts.end());
	}
	return panels;
}

// Mira cada plano que la caja atraviesa. En cada uno, cada celda que toca tiene que tener paso.
bool hitsWall(const Maze& maze, const Vec3& position, const Body& body) {
	const Vec3 low = {position[0] - body.side, position[1] - body.below, position[2] - body.side};
	const Vec3 high = {position[0] + body.side, position[1] + body.above, position[2] + body.side};
	const auto toCell = [&](double value, int axis) {
		return std::clamp(static_cast<int>(std::floor(value)), 0, maze.size[axis] - 1);
	};
	for (int axis = 0; axis < 3; ++axis) {
		const int u = (axis + 1) % 3;
		const int v = (axis + 2) % 3;
		for (int plane = static_cast<int>(std::floor(low[axis])) + 1; plane < high[axis]; ++plane) {
			for (int i = toCell(low[u], u); i <= toCell(high[u], u); ++i) {
				for (int j = toCell(low[v], v); j <= toCell(high[v], v); ++j) {
					Cell cell = {0, 0, 0};
					cell[u] = i;
					cell[v] = j;
					if (hasWall(maze, axis, plane, cell)) {
						return true;
					}
					const bool fitsHatch = low[u] >= i + kHatchFrom && high[u] <= i + kHatchTo &&
										   low[v] >= j + kHatchFrom && high[v] <= j + kHatchTo;
					if (body.hatches && axis == 1 && !fitsHatch) {
						return true;
					}
				}
			}
		}
	}
	return false;
}

// Mueve primero en x, luego en y y luego en z. Así, al rozar una pared, el jugador resbala por ella
// en vez de quedarse clavado.
Vec3 moveBody(const Maze& maze, const Vec3& position, const Vec3& delta, const Body& body) {
	Vec3 result = position;
	// Un movimiento largo se parte en trozos cortos, para no saltarse una pared.
	const double longest = std::max({std::abs(delta[0]), std::abs(delta[1]), std::abs(delta[2])});
	const int steps = std::max(1, static_cast<int>(std::ceil(longest / body.side)));
	for (int step = 0; step < steps; ++step) {
		for (int axis = 0; axis < 3; ++axis) {
			double amount = delta[axis] / steps;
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
