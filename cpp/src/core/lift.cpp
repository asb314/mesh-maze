#include "core/lift.h"

#include "core/random.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr double kLiftSpeed = 1.1; // celdas por segundo
constexpr double kLiftWait = 0.5;  // lo que espera antes de salir
constexpr double kPullSpeed = 1.7; // a lo que pone en el medio a quien no cabe
// Lo que pueden separarse los pies de la plataforma y seguir encima.
constexpr double kFootGap = 0.03;

double feetOf(const Vec3& position) {
	return position[1] - kWalkBody.below;
}

} // namespace

bool fitsLift(const Blueprint& blueprint, int cell) {
	return blueprint.layout.hasLink(cell, Up) && !blueprint.layout.hasLink(cell, Down) && !blueprint.hasDoor(cell, Up);
}

void markLifts(Maze& maze, const Blueprint& blueprint) {
	for (const int cell : blueprint.lifts) {
		maze.lifts.resize(maze.links.size(), false);
		maze.lifts[cell] = true;
	}
}

double platformOf(const Maze& maze, const Lift& lift) {
	return maze.cellOf(lift.cell)[1] + lift.height;
}

bool isInShaft(const Maze& maze, const Lift& lift, const Vec3& position) {
	const int here = maze.indexAt(position);
	return isInHatch(position) && (here == lift.cell || here == maze.neighborOf(lift.cell, Up));
}

bool isAboard(const Maze& maze, const Lift& lift, const Vec3& position) {
	return isInShaft(maze, lift, position) && std::abs(feetOf(position) - platformOf(maze, lift)) < kFootGap;
}

void stepLift(Lift& lift, const Maze& maze, std::span<const LiftUser> users, double seconds) {
	std::vector<Walker*> riders;
	bool isInside = false; // hay alguien en su hueco: saltar encima no es bajarse
	int call = 0;
	bool up = false;
	bool down = false;
	for (const LiftUser& user : users) {
		isInside = isInside || isInShaft(maze, lift, user.walker.position);
		call = call != 0 ? call : user.call;
		if (isAboard(maze, lift, user.walker.position)) {
			riders.push_back(&user.walker);
			up = up || user.up;
			down = down || user.down;
		}
	}
	const bool hasRider = !riders.empty();
	lift.hasCarried = lift.hasCarried && isInside;
	lift.aboard = hasRider ? lift.aboard + seconds : 0;
	if (hasRider && up != down) {
		lift.isUp = up;
		lift.hasCarried = true;
	} else if (hasRider && lift.aboard > kLiftWait && !lift.hasCarried && !lift.isMoving()) {
		lift.isUp = !lift.isUp;
		lift.hasCarried = true;
	} else if (!hasRider && call != 0) {
		lift.isUp = call > 0;
	}

	const double target = lift.isUp ? 1 : 0;
	const double rise = std::clamp(target - lift.height, -kLiftSpeed * seconds, kLiftSpeed * seconds);
	if (rise != 0) {
		const auto fits = [&](const Walker* rider) { return std::abs(moveBody(maze, rider->position, {0, rise, 0}, kWalkBody)[1] - rider->position[1] - rise) <= 1e-9; };
		const bool doAllFit = std::all_of(riders.begin(), riders.end(), fits);
		for (Walker* rider : riders) {
			Vec3 way = {0, rise, 0};
			if (!doAllFit) {
				way = {0, 0, 0};
				for (const int axis : {0, 2}) {
					const double center = std::floor(rider->position[axis]) + kHatchCenter;
					way[axis] = std::clamp(center - rider->position[axis], -kPullSpeed * seconds, kPullSpeed * seconds);
				}
			}
			rider->position = moveBody(maze, rider->position, way, kWalkBody);
		}
		if (!doAllFit) {
			return;
		}
	}
	lift.height = std::abs(target - lift.height) <= std::abs(rise) ? target : lift.height + rise;
}

void placeLifts(Blueprint& blueprint, int count) {
	std::vector<int> places;
	for (int cell = 0; cell < blueprint.layout.cellCount(); ++cell) {
		if (fitsLift(blueprint, cell)) {
			places.push_back(cell);
		}
	}
	Random random("ascensores:" + blueprint.seed);
	for (int number = 0; number < count && !places.empty(); ++number) {
		const int cell = places[random.below(static_cast<int>(places.size()))];
		blueprint.lifts.push_back(cell);
		std::erase(places, cell);
	}
	std::sort(blueprint.lifts.begin(), blueprint.lifts.end());
}

} // namespace meshmaze
