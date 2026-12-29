#include "core/barrel.h"

#include "core/random.h"

#include <algorithm>

namespace meshmaze {

namespace {

// Lo que se aparta del centro de la celda, en x y en z.
constexpr double kCornerSide = 0.32;
// Uno por cada tantas celdas, y cuántas veces tiene otro al lado: así, uno hace explotar al otro.
constexpr int kCellsPerBarrel = 40;
constexpr double kPairChance = 0.35;

bool contains(const std::vector<int>& cells, int cell) {
	return std::find(cells.begin(), cells.end(), cell) != cells.end();
}

} // namespace

void Barrel::ignite(int who) {
	if (state == State::Whole) {
		state = State::Burning;
		seconds = 0;
		culprit = who;
	}
}

std::vector<int> listBlastCells(const Maze& maze, int cell) {
	std::vector<int> cells = {cell};
	for (int direction = 0; direction < kDirectionCount; ++direction) {
		if (maze.hasLink(cell, direction) || maze.hasAir(cell, direction)) {
			cells.push_back(maze.neighborOf(cell, direction));
		}
	}
	return cells;
}

bool isInBlast(const Maze& maze, const std::vector<int>& cells, int wallCell, int direction) {
	return contains(cells, wallCell) || contains(cells, maze.neighborOf(wallCell, direction));
}

Vec3 standInCorner(const Maze& layout, int cell, int takenCorners) {
	int best = 0;
	int bestScore = -1;
	for (int turn = 0; turn < 4; ++turn) {
		const int corner = (cell + turn) % 4; // si empatan, no siempre la misma
		const bool isEast = corner % 2 == 1;
		const bool isSouth = corner / 2 == 1;
		const int walls = (layout.hasLink(cell, isEast ? East : West) ? 0 : 1) + (layout.hasLink(cell, isSouth ? South : North) ? 0 : 1);
		const int score = walls + ((takenCorners & cornerBit(isEast, isSouth)) != 0 ? 0 : 3);
		if (score > bestScore) {
			best = corner;
			bestScore = score;
		}
	}
	return centerOf(layout.cellOf(cell)) + Vec3{best % 2 == 1 ? kCornerSide : -kCornerSide, layout.raiseOf(cell), best / 2 == 1 ? kCornerSide : -kCornerSide};
}

void placeBarrels(Blueprint& blueprint) {
	const Maze maze = layoutWithoutSecrets(blueprint);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	const auto isFree = [&](int cell) { return steps[cell] >= kSafeSteps && steps[cell] < kUnreachable && !blueprint.isTaken(cell); };
	const auto add = [&](int cell) { blueprint.items.push_back({ItemKind::Barrel, cell}); };

	// La última de las secretas a la que le quepa un barril. En el lado al que se llega antes, para verlos a la vez.
	for (auto door = blueprint.doors.rbegin(); door != blueprint.doors.rend(); ++door) {
		int here = door->cell;
		int beyond = maze.neighborOf(door->cell, door->direction);
		if (steps[beyond] < steps[here]) {
			std::swap(here, beyond);
		}
		if (door->isSecret && (isFree(here) || isFree(beyond))) {
			door->isCracked = true;
			add(isFree(here) ? here : beyond);
			break;
		}
	}

	Random random("barriles:" + blueprint.seed);
	std::vector<int> cells;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (isFree(cell)) {
			cells.push_back(cell);
		}
	}
	for (int left = maze.cellCount() / kCellsPerBarrel; left > 0 && !cells.empty(); --left) {
		const int cell = cells[random.below(static_cast<int>(cells.size()))];
		add(cell);
		std::vector<int> nearby = listBlastCells(maze, cell);
		if (random.next() < kPairChance) {
			const auto partner = std::find_if(nearby.begin(), nearby.end(), isFree); // el suyo ya no lo está
			if (partner != nearby.end()) {
				add(*partner);
				const std::vector<int> others = listBlastCells(maze, *partner);
				nearby.insert(nearby.end(), others.begin(), others.end());
			}
		}
		std::erase_if(cells, [&](int other) { return contains(nearby, other); });
	}
}

} // namespace meshmaze
