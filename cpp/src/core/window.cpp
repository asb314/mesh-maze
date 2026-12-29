#include "core/window.h"

#include "core/outdoors.h"
#include "core/random.h"

#include <algorithm>
#include <cstdlib>

namespace meshmaze {

namespace {

// Los pasos que hay, como poco, hasta el otro lado de una ventana que da al laberinto. Más cerca no enseña nada nuevo.
constexpr int kDetourSteps = 5;
// Y las celdas que separan una de otra.
constexpr int kWindowGap = 2;
// Cuántas llevan vidrio.
constexpr double kGlassOutside = 0.7;
constexpr double kGlassInside = 0.5;

int distanceBetween(const Maze& maze, int one, int other) {
	const Cell a = maze.cellOf(one);
	const Cell b = maze.cellOf(other);
	return std::abs(a[0] - b[0]) + std::abs(a[1] - b[1]) + std::abs(a[2] - b[2]);
}

} // namespace

Sky skyOf(const Blueprint& blueprint) {
	const std::vector<Space> spaces = spacesOf(blueprint.layout, blueprint.materials);
	const auto isOutside = [&](int cell) { return blueprint.layout.isInUse(cell) && spaces[cell] == Space::Open; };
	bool hasOutside = false;
	bool isDarkOutside = false;
	for (int cell = 0; cell < blueprint.layout.cellCount(); ++cell) {
		hasOutside = hasOutside || isOutside(cell);
		isDarkOutside = isDarkOutside || (isOutside(cell) && blueprint.lights[cell] == Light::Dark);
	}
	if (hasOutside ? isDarkOutside : blueprint.hasDark()) {
		return Sky::Night;
	}
	return Random("cielo:" + blueprint.seed).next() < 0.6 ? Sky::Day : Sky::Sunset;
}

bool fitsWindow(const Blueprint& blueprint, int cell, int direction) {
	const Maze& maze = blueprint.layout;
	const WindowPlan place = windowAt(maze, cell, direction);
	const bool isLadder = blueprint.gravity && place.direction == East && maze.hasLink(place.cell, Up) && !blueprint.hasHoist(place.cell);
	if (axisOf(direction) == 1 || maze.hasLink(cell, direction) || isLadder || maze.opensHall(cell, direction) || maze.hasLowWall(cell, direction)) {
		return false;
	}
	const int beyond = maze.neighborOf(cell, direction);
	if (maze.hasStair(cell) || (beyond >= 0 && maze.hasStair(beyond))) {
		return false; // la taparían los peldaños
	}
	if (!hasOutdoors(blueprint.materials)) {
		return true;
	}
	// Con zonas al aire libre, donde solo hay aire no hay dónde ponerla, y si detrás hay piedra maciza no se vería nada.
	const std::vector<Space> spaces = spacesOf(maze, blueprint.materials);
	const auto isSolid = [&](int side) { return side >= 0 && spaces[side] == Space::Inside && !maze.isInUse(side) && !maze.isHollow(side); };
	return !isAirAt(maze, blueprint.materials, cell, direction) && !isSolid(cell) && !isSolid(maze.neighborOf(cell, direction));
}

void openWindows(Maze& maze, const Blueprint& blueprint) {
	const Maze& layout = blueprint.layout;
	maze.windows.assign(maze.links.size(), 0);
	const std::vector<Space> spaces = spacesOf(layout, blueprint.materials);
	const auto isPlace = [&](int cell) { return layout.isInUse(cell) || layout.isHollow(cell) || spaces[cell] == Space::Open; }; // por el aire se sigue viendo
	for (const WindowPlan& window : blueprint.windows) {
		const int beyond = layout.neighborOf(window.cell, window.direction);
		const bool isInside = beyond >= 0 && isPlace(beyond);
		// Si solo se puede estar en uno de los lados, da afuera, y se apunta solo en ese.
		if (isPlace(window.cell) || !isInside) {
			maze.windows[window.cell] |= static_cast<std::uint8_t>(1 << window.direction);
		}
		if (isInside) {
			maze.windows[beyond] |= static_cast<std::uint8_t>(1 << oppositeOf(window.direction));
		}
	}
}

std::vector<WindowPlan> placeWindows(const Blueprint& blueprint) {
	const Maze& maze = blueprint.layout;
	const std::vector<Prop> props = propsOf(blueprint);
	const auto isFree = [&](int cell, int direction) {
		return cell < 0 || std::none_of(props.begin(), props.end(), [&](const Prop& prop) { return prop.cell == cell && prop.wall == direction; });
	};
	// Las paredes que sirven, mejor con un paso enfrente: así se ven al llegar.
	std::vector<WindowPlan> outside;
	std::vector<WindowPlan> inside;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (const int direction : {East, West, South, North}) {
			const int beyond = maze.neighborOf(cell, direction);
			const bool isRepeated = beyond >= 0 && signOf(direction) < 0; // es la misma pared, vista desde la otra celda
			const bool isInFront = maze.hasLink(cell, oppositeOf(direction)) || (beyond >= 0 && maze.hasLink(beyond, direction));
			if (!isRepeated && isInFront && fitsWindow(blueprint, cell, direction) && isFree(cell, direction) && isFree(beyond, oppositeOf(direction))) {
				(beyond < 0 ? outside : inside).push_back({cell, direction});
			}
		}
	}

	Random random("ventanas:" + blueprint.seed);
	const Maze closed = layoutWithoutSecrets(blueprint);
	const std::vector<int> fromStart = stepsFrom(closed, closed.start);
	const std::size_t count = 1 + maze.size[0] * maze.size[2] / 4;
	std::vector<WindowPlan> windows;
	const auto add = [&](std::vector<WindowPlan>& options, std::size_t choice, double glass) {
		windows.push_back(options[choice]);
		windows.back().hasGlass = random.next() < glass;
		std::erase_if(options, [&](const WindowPlan& other) { return distanceBetween(maze, other.cell, windows.back().cell) < kWindowGap; });
	};
	if (!outside.empty()) {
		// La primera, la más cercana al inicio: que se vea pronto lo que hay fuera.
		const auto nearest = std::min_element(outside.begin(), outside.end(), [&](const WindowPlan& a, const WindowPlan& b) { return fromStart[a.cell] < fromStart[b.cell]; });
		add(outside, nearest - outside.begin(), 1);
	}
	// Una de cada, por turnos.
	for (bool isInside = true; windows.size() < count && !(outside.empty() && inside.empty()); isInside = !isInside) {
		std::vector<WindowPlan>& options = isInside ? inside : outside;
		if (options.empty()) {
			continue;
		}
		const std::size_t choice = random.below(static_cast<int>(options.size()));
		const WindowPlan window = options[choice];
		const bool isFar = !isInside || stepsFrom(closed, window.cell)[maze.neighborOf(window.cell, window.direction)] >= kDetourSteps;
		const bool isApart = std::none_of(windows.begin(), windows.end(), [&](const WindowPlan& other) { return distanceBetween(maze, other.cell, window.cell) < kWindowGap; });
		if (isFar && isApart) {
			add(options, choice, isInside ? kGlassInside : kGlassOutside);
		} else {
			options.erase(options.begin() + static_cast<std::ptrdiff_t>(choice));
		}
	}
	return windows;
}

} // namespace meshmaze
