#include "core/smoke.h"

#include <algorithm>
#include <cstdlib>

namespace meshmaze {

namespace {

constexpr double kFillSeconds = 0.7;
constexpr double kClearSeconds = 3;
constexpr int kSmokeSteps = 2;

} // namespace

double SmokeCloud::thickness() const {
	return std::clamp(std::min(age / kFillSeconds, (kSmokeSeconds - age) / kClearSeconds), 0.0, 1.0);
}

bool SmokeCloud::isGone() const {
	return age >= kSmokeSeconds;
}

std::vector<int> listSmokeCells(const Maze& walls, bool gravity, int cell) {
	const Cell middle = walls.cellOf(cell);
	std::vector<int> cells = {cell};
	std::size_t first = 0;
	for (int step = 0; step < kSmokeSteps; ++step) { // con dos pasos llega a las esquinas de alrededor
		const std::size_t last = cells.size();
		for (; first < last; ++first) {
			for (int direction = 0; direction < kDirectionCount; ++direction) {
				const bool isOpen = walls.hasAir(cells[first], direction) || (walls.hasLink(cells[first], direction) && (!gravity || axisOf(direction) != 1 || walls.isStairWay(cells[first], direction))); // por una trampilla apenas pasa
				const int beyond = isOpen ? walls.neighborOf(cells[first], direction) : -1;
				if (beyond < 0 || std::find(cells.begin(), cells.end(), beyond) != cells.end()) {
					continue;
				}
				const Cell place = walls.cellOf(beyond);
				if (std::abs(place[0] - middle[0]) <= 1 && std::abs(place[1] - middle[1]) <= 1 && std::abs(place[2] - middle[2]) <= 1) {
					cells.push_back(beyond);
				}
			}
		}
	}
	return cells;
}

} // namespace meshmaze
