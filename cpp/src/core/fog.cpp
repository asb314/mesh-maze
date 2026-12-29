#include "core/fog.h"

#include "core/random.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr int kStartSteps = 3; // los que hay, como poco, del inicio a la primera celda con niebla
constexpr int kBankCells = 9;  // las celdas de un banco, más o menos
constexpr double kEdge = 0.3;  // lo espesa que es en sus orillas

} // namespace

bool isFogBetween(const Blueprint& blueprint, int from, int to) {
	const Maze& maze = blueprint.layout;
	if (blueprint.isMisty(from) || blueprint.isMisty(to)) {
		return true;
	}
	const Cell a = maze.cellOf(from);
	const Cell b = maze.cellOf(to);
	int direction = -1;
	for (int axis = 0; axis < 3; ++axis) {
		if (a[axis] != b[axis]) {
			if (direction >= 0) {
				return false; // no están en línea
			}
			direction = axis * 2 + (b[axis] < a[axis] ? 1 : 0);
		}
	}
	for (int cell = from; cell != to; cell = maze.neighborOf(cell, direction)) {
		if (blueprint.isMisty(cell)) {
			return true;
		}
	}
	return false;
}

std::vector<Mist> thickenFog(const Blueprint& blueprint, const std::vector<double>& smoke) {
	const Maze& maze = blueprint.layout;
	const auto thicknessIn = [&](int cell) { return !smoke.empty() && smoke[cell] > 0 ? smoke[cell] : blueprint.isMisty(cell) ? 1.0 : 0.0; };
	std::vector<Mist> mist(maze.links.size());
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		mist[cell] = {thicknessIn(cell), blueprint.gases[cell]};
		if (blueprint.isMisty(cell)) {
			continue;
		}
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			const int beyond = maze.hasLink(cell, direction) ? maze.neighborOf(cell, direction) : cell;
			const bool isThroughHatch = blueprint.gravity && axisOf(direction) == 1 && !maze.isStairWay(cell, direction); // por una trampilla apenas pasa
			if (const double edge = kEdge * thicknessIn(beyond); edge > mist[cell].thickness && !isThroughHatch) {
				mist[cell] = {edge, blueprint.gases[beyond]};
			}
		}
	}
	return mist;
}

std::vector<int> growBank(const Maze& maze, int first, int most, const std::function<bool(int)>& canJoin) {
	std::vector<int> bank = {first};
	for (std::size_t next = 0; next < bank.size(); ++next) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			const int beyond = maze.hasLink(bank[next], direction) ? maze.neighborOf(bank[next], direction) : -1;
			const bool isNew = beyond >= 0 && std::find(bank.begin(), bank.end(), beyond) == bank.end();
			if (isNew && static_cast<int>(bank.size()) < most && canJoin(beyond)) {
				bank.push_back(beyond);
			}
		}
	}
	return bank;
}

void placeFog(Blueprint& blueprint, int count) {
	const Maze maze = layoutWithoutSecrets(blueprint);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	const auto canBeFoggy = [&](int cell) { return !blueprint.foggy[cell] && steps[cell] >= kStartSteps && steps[cell] < kUnreachable; };
	std::vector<int> places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (canBeFoggy(cell)) {
			places.push_back(cell);
		}
	}
	Random random("niebla:" + blueprint.seed);
	for (; count > 0 && !places.empty(); --count) {
		for (const int cell : growBank(maze, places[random.below(static_cast<int>(places.size()))], kBankCells, canBeFoggy)) {
			blueprint.foggy[cell] = true;
		}
		std::erase_if(places, [&](int cell) { return blueprint.foggy[cell]; });
	}
}

} // namespace meshmaze
