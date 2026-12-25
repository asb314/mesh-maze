#include "core/search.h"

#include <algorithm>
#include <cstddef>

namespace meshmaze {

namespace {

// Hasta cuántos pasos de donde se le perdió se busca.
constexpr int kSpotReach = 4;

} // namespace

std::vector<int> pickSpots(const Maze& maze, int trail, int from, const std::vector<int>& taken) {
	// Se recorren los pasillos desde ahí. Un final es una celda de la que no se sigue: un callejón, o donde se acaba el alcance.
	std::vector<int> steps(maze.links.size(), -1);
	std::vector<int> queue = {trail};
	std::vector<int> ends;
	steps[trail] = 0;
	for (std::size_t i = 0; i < queue.size(); ++i) {
		const int cell = queue[i];
		bool isEnd = true;
		for (int direction = 0; direction < kDirectionCount && steps[cell] < kSpotReach; ++direction) {
			const int next = maze.hasLink(cell, direction) ? maze.neighborOf(cell, direction) : maze.start;
			if (next != maze.start && steps[next] < 0) { // en el inicio no se entra: es un refugio
				steps[next] = steps[cell] + 1;
				queue.push_back(next);
				isEnd = false;
			}
		}
		if (isEnd && std::find(taken.begin(), taken.end(), cell) == taken.end()) {
			ends.push_back(cell);
		}
	}
	std::vector<int> spots;
	while (!ends.empty() && spots.size() < kMaxSpots) {
		// El primero, el más lejano; después, siempre el más cercano al anterior.
		const std::vector<int> away = stepsFrom(maze, spots.empty() ? from : spots.back());
		const auto isNearer = [&](int a, int b) { return away[a] < away[b]; };
		const auto next = spots.empty() ? std::max_element(ends.begin(), ends.end(), isNearer) : std::min_element(ends.begin(), ends.end(), isNearer);
		spots.push_back(*next);
		ends.erase(next);
	}
	return spots;
}

} // namespace meshmaze
