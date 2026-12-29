#include "core/raft.h"

#include "core/random.h"
#include "core/water.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace meshmaze {

namespace {

constexpr double kStepAbove = 0.3; // a qué altura de la plataforma deja de llevar a quien salta
constexpr double kStepBelow = 0.05;
constexpr int kStartSteps = 3; // los que hay, como poco, del inicio a la primera
constexpr int kLeastCells = 3; // lo que miden las que se ponen solas
constexpr int kMostCells = 5;

Vec3 floorOf(const Maze& maze, int cell) {
	return centerOf(maze.cellOf(cell)) - Vec3{0, 0.5, 0};
}

// ¿Puede pasar una por esa celda?
bool fitsHere(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const bool isOver = blueprint.burning[cell] || isShallow(blueprint.waters[cell]);
	const bool isTall = !blueprint.lows[cell] && !blueprint.crushers[cell] && maze.dropAt(cell) == 0 && !maze.hasLink(cell, Up) && !maze.hasLink(cell, Down);
	return isOver && isTall && !blueprint.hasTeleport(cell) && std::none_of(blueprint.items.begin(), blueprint.items.end(), [&](const ItemPlan& item) {
		return item.cell == cell && (item.kind == ItemKind::Barrel || item.kind == ItemKind::Friend || item.kind == ItemKind::Survivor);
	});
}

} // namespace

bool Raft::passes(int cell) const {
	return std::find(row.begin(), row.end(), cell) != row.end();
}

double Raft::secondsPerTurn() const {
	return 2 * (kRaftRest + static_cast<double>(row.size() - 1) / kRaftSpeed);
}

Vec3 Raft::centerAt(double age) const {
	const auto length = static_cast<double>(row.size() - 1);
	const double half = secondsPerTurn() / 2; // una parada y un viaje
	const double now = std::fmod(age, 2 * half);
	const double reach = std::clamp((std::fmod(now, half) - kRaftRest) * kRaftSpeed, 0.0, length);
	return from + way * (now < half ? reach : length - reach);
}

std::vector<int> listRow(const Maze& maze, const RaftPlan& plan) {
	const Cell from = maze.cellOf(plan.cell);
	const Cell to = maze.cellOf(plan.end);
	for (const int direction : {East, West, South, North}) {
		const int length = (to[axisOf(direction)] - from[axisOf(direction)]) * signOf(direction);
		std::vector<int> row = {plan.cell};
		while (static_cast<int>(row.size()) <= length && maze.hasLink(row.back(), direction)) {
			row.push_back(maze.neighborOf(row.back(), direction));
		}
		if (row.size() > 1 && row.back() == plan.end) {
			return row;
		}
	}
	return {};
}

bool fitsRaft(const Blueprint& blueprint, const RaftPlan& plan) {
	const std::vector<int> row = listRow(blueprint.layout, plan);
	if (!blueprint.gravity || row.empty() || !std::all_of(row.begin(), row.end(), [&](int cell) { return fitsHere(blueprint, cell); })) {
		return false;
	}
	for (std::size_t i = 1; i < row.size(); ++i) {
		for (const int direction : {East, West, South, North}) {
			if (blueprint.layout.neighborOf(row[i - 1], direction) == row[i] && blueprint.hasDoor(row[i - 1], direction)) {
				return false;
			}
		}
	}
	return true;
}

std::optional<RaftPlan> findRun(const Blueprint& blueprint, int cell, int direction) {
	RaftPlan run{cell, cell};
	const auto extend = [&](int& end, int way) {
		for (int next = blueprint.layout.neighborOf(end, way); next >= 0 && fitsRaft(blueprint, {cell, next}); next = blueprint.layout.neighborOf(next, way)) {
			end = next;
		}
	};
	extend(run.cell, oppositeOf(direction));
	extend(run.end, direction);
	return run.cell == run.end ? std::nullopt : std::optional(run);
}

bool doMeet(const Maze& maze, const RaftPlan& one, const RaftPlan& other) {
	const std::vector<int> row = listRow(maze, one);
	const std::vector<int> cells = listRow(maze, other);
	return std::any_of(cells.begin(), cells.end(), [&](int cell) { return std::find(row.begin(), row.end(), cell) != row.end(); });
}

const RaftPlan* findRaft(const Blueprint& blueprint, int cell) {
	const auto found = std::find_if(blueprint.rafts.begin(), blueprint.rafts.end(), [&](const RaftPlan& plan) {
		const std::vector<int> row = listRow(blueprint.layout, plan);
		return std::find(row.begin(), row.end(), cell) != row.end();
	});
	return found == blueprint.rafts.end() ? nullptr : &*found;
}

std::vector<Raft> listRafts(const Blueprint& blueprint) {
	std::vector<Raft> rafts;
	for (const RaftPlan& plan : blueprint.gravity ? blueprint.rafts : std::vector<RaftPlan>{}) {
		Raft raft;
		raft.row = listRow(blueprint.layout, plan);
		if (raft.row.size() < 2) {
			continue;
		}
		raft.from = floorOf(blueprint.layout, plan.cell);
		raft.way = floorOf(blueprint.layout, raft.row[1]) - raft.from;
		raft.center = raft.from;
		rafts.push_back(raft);
	}
	return rafts;
}

bool isAboard(const Raft& raft, const Walker& walker) {
	const double rise = walker.feet() - raft.center[1];
	return std::abs(walker.position[0] - raft.center[0]) < 0.5 && std::abs(walker.position[2] - raft.center[2]) < 0.5 && rise > -kStepBelow && rise < kStepAbove;
}

double waitAlong(const std::vector<Raft>& rafts, const std::vector<int>& path) {
	double seconds = 0;
	for (std::size_t i = 1; i < path.size(); ++i) {
		for (const Raft& raft : rafts) {
			seconds += raft.passes(path[i]) && !raft.passes(path[i - 1]) ? raft.secondsPerTurn() : 0;
		}
	}
	return seconds;
}

void placeRafts(Blueprint& blueprint, int count) {
	const Maze& maze = blueprint.layout;
	const std::vector<int> steps = stepsFrom(layoutWithoutSecrets(blueprint), maze.start);
	const auto isCalm = [&](int cell) { // donde se puede esperar
		return !blueprint.burning[cell] && !blueprint.crushers[cell] && !blueprint.lows[cell] && blueprint.waters[cell] == Water::None && blueprint.gases[cell] == Gas::None && !blueprint.hasTeleport(cell) && !blueprint.isInShaft(cell) && !maze.hasLink(cell, Down);
	};
	const auto hasGuard = [&](int cell) { return std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& guard) { return guard.cell == cell; }); };
	// Un tramo de pasillo recto, de `size` celdas sin nada, y con dónde esperar antes y después.
	const auto fits = [&](const RaftPlan& plan) {
		const std::vector<int> row = listRow(maze, plan);
		const int direction = maze.neighborOf(plan.cell, East) == row[1] ? East : South;
		if (!maze.hasLink(plan.cell, oppositeOf(direction)) || !maze.hasLink(plan.end, direction)) {
			return false;
		}
		const bool isStraight = std::all_of(row.begin(), row.end(), [&](int cell) {
			return maze.linkCount(cell) == 2 && steps[cell] >= kStartSteps && steps[cell] < kUnreachable && isCalm(cell) && isClear(blueprint, cell) && !blueprint.isTaken(cell) && !hasGuard(cell) && !blueprint.hasDoor(cell, direction) && !blueprint.hasDoor(cell, oppositeOf(direction));
		});
		return isStraight && isCalm(maze.neighborOf(plan.cell, oppositeOf(direction))) && isCalm(maze.neighborOf(plan.end, direction));
	};
	std::vector<RaftPlan> places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (const int direction : {East, South}) {
			RaftPlan plan{cell, cell};
			for (int size = 2; size <= kMostCells && maze.hasLink(plan.end, direction); ++size) {
				plan.end = maze.neighborOf(plan.end, direction);
				if (size >= kLeastCells && fits(plan)) {
					places.push_back(plan);
				}
			}
		}
	}
	Random random("balsas:" + blueprint.seed);
	for (int number = 0; number < count && !places.empty(); ++number) {
		const RaftPlan chosen = places[random.below(static_cast<int>(places.size()))];
		const bool isFire = random.next() < 0.5;
		for (const int cell : listRow(maze, chosen)) {
			blueprint.burning[cell] = isFire;
			blueprint.waters[cell] = isFire ? Water::None : Water::ToxicPond;
		}
		blueprint.rafts.push_back(chosen);
		std::erase_if(places, [&](const RaftPlan& plan) { return !fits(plan); });
	}
}

} // namespace meshmaze
