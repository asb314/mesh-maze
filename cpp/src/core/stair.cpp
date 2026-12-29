#include "core/stair.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

namespace {

// ¿Hay al lado otra igual? Con paso entre las dos, arriba y abajo, forman una más ancha.
bool isWidened(const Maze& maze, int cell, int side) {
	const int beside = maze.neighborOf(cell, side);
	const int above = maze.neighborOf(cell, Up);
	return beside >= 0 && above >= 0 && axisOf(side) != axisOf(maze.stairAt(cell)) && maze.stairAt(beside) == maze.stairAt(cell) && maze.isRamp(beside) == maze.isRamp(cell) && maze.hasLink(cell, side) == maze.hasLink(above, side);
}

} // namespace

bool fitsStair(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const int way = maze.stairAt(cell);
	const int above = maze.neighborOf(cell, Up);
	const bool hasWays = above >= 0 && maze.hasLink(cell, Up) && maze.hasLink(cell, oppositeOf(way)) && maze.hasLink(above, way);
	if (!blueprint.gravity || !hasWays || maze.hasStair(above) || blueprint.hasDoor(cell, Up) || blueprint.hasLift(cell) || blueprint.isInShaft(cell) || blueprint.isInShaft(above)) {
		return false;
	}
	for (int direction = 0; direction < kDirectionCount; ++direction) {
		const bool isBelow = direction == Up || direction == oppositeOf(way);
		const bool isAbove = direction == Down || direction == way;
		const bool isExtra = (maze.hasLink(cell, direction) && !isBelow) || (maze.hasLink(above, direction) && !isAbove);
		if (isExtra && !(axisOf(direction) != 1 && isWidened(maze, cell, direction))) {
			return false;
		}
	}
	const int places[] = {cell, above};
	return std::all_of(std::begin(places), std::end(places), [&](int place) {
		const bool hasGuard = std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& guard) {
			return guard.cell == place || std::find(guard.route.begin(), guard.route.end(), place) != guard.route.end();
		});
		return !hasGuard && !blueprint.burning[place] && !blueprint.lows[place] && !blueprint.isTaken(place) && isClear(blueprint, place);
	});
}

void setStair(Maze& maze, int cell, int direction, bool isRamp) {
	if (direction >= 0) {
		maze.stairs.resize(maze.links.size(), -1);
	}
	if (direction >= 0 && isRamp) {
		maze.ramps.resize(maze.links.size(), false);
	}
	if (!maze.stairs.empty()) {
		maze.stairs[cell] = direction;
	}
	if (!maze.ramps.empty()) {
		maze.ramps[cell] = direction >= 0 && isRamp;
	}
	if (std::none_of(maze.ramps.begin(), maze.ramps.end(), [](bool isOne) { return isOne; })) {
		maze.ramps.clear();
	}
	if (std::all_of(maze.stairs.begin(), maze.stairs.end(), [](int way) { return way < 0; })) {
		maze.stairs.clear(); // así dos planos sin ninguna son iguales
	}
}

bool buildStair(Maze& maze, int cell, int direction, bool isRamp) {
	const int above = maze.neighborOf(cell, Up);
	if (above < 0 || maze.neighborOf(cell, oppositeOf(direction)) < 0 || maze.neighborOf(above, direction) < 0) {
		return false;
	}
	setStair(maze, cell, direction, isRamp);
	for (int side = 0; side < kDirectionCount; ++side) {
		const bool isWide = axisOf(side) != 1 && axisOf(side) != axisOf(direction) && isWidened(maze, cell, side);
		if (maze.neighborOf(cell, side) >= 0) {
			setLink(maze, cell, side, side == Up || side == oppositeOf(direction) || isWide);
		}
		if (maze.neighborOf(above, side) >= 0 && side != Down) {
			setLink(maze, above, side, side == direction || isWide);
		}
	}
	return true;
}

void remakeStair(Maze& maze, int cell, bool isRamp) {
	std::vector<int> flight = {cell};
	for (std::size_t i = 0; i < flight.size(); ++i) {
		for (const int side : {East, West, South, North}) {
			const int beside = maze.neighborOf(flight[i], side);
			if (maze.hasLink(flight[i], side) && isWidened(maze, flight[i], side) && std::find(flight.begin(), flight.end(), beside) == flight.end()) {
				flight.push_back(beside);
			}
		}
	}
	for (const int part : flight) {
		setStair(maze, part, maze.stairAt(part), isRamp);
	}
}

std::vector<Panel> listStairPanels(const Maze& layout, const std::vector<std::uint8_t>& airs) {
	std::vector<Panel> panels;
	for (int cell = 0; cell < layout.cellCount(); ++cell) {
		const int way = layout.stairAt(cell);
		if (way < 0) {
			continue;
		}
		if (layout.isRamp(cell)) {
			panels.push_back(panelAt(layout, cell, Down));
			panels.back().slope = way;
			for (const int side : {East, West, South, North}) {
				if (axisOf(side) != axisOf(way) && !airs.empty() && (airs[cell] >> side & 1) != 0) {
					panels.push_back(panelAt(layout, cell, side));
					panels.back().slope = way;
				}
			}
			continue;
		}
		// De los dos ejes de un panel, por orden, cuál es el que se recorre al subir, en los horizontales, y cuál la altura, en los otros.
		const int run = axisOf(way) == 0 ? 1 : 0;
		const auto rise = [](const Panel& panel) { return panel.axis == 0 ? 0 : 1; };
		for (int step = 0; step < kStairSteps; ++step) {
			const double front = (step + 0.5) / kStairSteps; // medio peldaño más allá: así los pies, que van por una cuesta, quedan en medio
			const double back = std::min(1.0, front + 1.0 / kStairSteps);
			const double low = static_cast<double>(step) / kStairSteps;
			const double high = low + 1.0 / kStairSteps;
			const double from = signOf(way) > 0 ? front : 1 - back;
			const double to = signOf(way) > 0 ? back : 1 - front;

			Panel tread = panelAt(layout, cell, Down);
			tread.shift = high;
			tread.from[run] = from;
			tread.to[run] = to;
			panels.push_back(tread);

			Panel riser = panelAt(layout, cell, way);
			riser.shift = -signOf(way) * (1 - front);
			riser.from[rise(riser)] = low;
			riser.to[rise(riser)] = high;
			panels.push_back(riser);

			for (const int side : {East, West, South, North}) {
				if (axisOf(side) != axisOf(way) && !airs.empty() && (airs[cell] >> side & 1) != 0) {
					Panel flank = panelAt(layout, cell, side);
					flank.from[1 - rise(flank)] = from;
					flank.to[1 - rise(flank)] = to;
					flank.to[rise(flank)] = high;
					panels.push_back(flank);
				}
			}
		}
	}
	return panels;
}

} // namespace meshmaze
