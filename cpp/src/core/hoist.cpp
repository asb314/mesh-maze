#include "core/hoist.h"

#include "core/random.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr double kHoistSpeed = 1.3; // celdas por segundo
constexpr double kPullSpeed = 1.7;	// a lo que aparta del borde a quien no cabe por el hueco
// Lo que pueden separarse los pies de la plataforma y seguir encima.
constexpr double kFootGap = 0.03;
constexpr double kSkin = 0.001;

// ¿Está en su hueco, a la altura que sea?
bool isInColumn(const Maze& maze, const Hoist& hoist, const Vec3& position) {
	const Cell cell = maze.cellOf(hoist.cell);
	return static_cast<int>(std::floor(position[0])) == cell[0] && static_cast<int>(std::floor(position[2])) == cell[2];
}

} // namespace

std::vector<HoistShaft> listShafts(const Blueprint& blueprint) {
	std::vector<HoistShaft> shafts;
	for (const int cell : blueprint.hoists) {
		const int below = blueprint.layout.neighborOf(cell, Down);
		if (below >= 0 && blueprint.hasHoist(below)) {
			continue; // empieza más abajo
		}
		HoistShaft shaft{cell};
		for (int next = blueprint.layout.neighborOf(cell, Up); next >= 0 && blueprint.hasHoist(next); next = blueprint.layout.neighborOf(next, Up)) {
			++shaft.floors;
		}
		shafts.push_back(shaft);
	}
	return shafts;
}

bool fitsShaft(const Blueprint& blueprint, const HoistShaft& shaft) {
	const Maze& maze = blueprint.layout;
	const auto isFreeWay = [&](int direction) { return maze.hasLink(shaft.cell, direction) && !blueprint.hasDoor(shaft.cell, direction); };
	const bool hasWayOut = isFreeWay(East) || isFreeWay(West) || isFreeWay(South) || isFreeWay(North);
	if (!blueprint.gravity || !hasWayOut || maze.hasLink(shaft.cell, Down)) {
		return false;
	}
	int cell = shaft.cell;
	for (int floor = 0; floor <= shaft.floors; ++floor) {
		const bool isTop = floor == shaft.floors;
		const bool isOpenAbove = maze.hasLink(cell, Up) && !blueprint.hasDoor(cell, Up) && !blueprint.hasLift(cell);
		const bool hasGuard = std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& guard) {
			return guard.kind != GuardKind::Flyer && (guard.cell == cell || std::find(guard.route.begin(), guard.route.end(), cell) != guard.route.end());
		});
		if ((isTop ? maze.hasLink(cell, Up) : !isOpenAbove) || hasGuard || blueprint.burning[cell] || blueprint.lows[cell] || !isClear(blueprint, cell)) {
			return false;
		}
		cell = maze.neighborOf(cell, Up);
	}
	return true;
}

void markShafts(Maze& maze, const Blueprint& blueprint) {
	for (const int cell : blueprint.hoists) {
		maze.shafts.resize(maze.links.size(), false);
		maze.shafts[cell] = true;
	}
}

void closeShafts(Maze& maze, const Blueprint& blueprint) {
	for (const int cell : blueprint.hoists) {
		sealCell(maze, cell);
		sealCell(maze, maze.neighborOf(cell, Up));
	}
}

double platformOf(const Maze& maze, const Hoist& hoist) {
	return maze.cellOf(hoist.cell)[1] + hoist.height;
}

bool isAboard(const Maze& maze, const Hoist& hoist, const Walker& walker) {
	return isInColumn(maze, hoist, walker.position) && std::abs(walker.feet() - platformOf(maze, hoist)) < kFootGap;
}

void stepHoist(Hoist& hoist, Maze& walls, Maze::Platform& platform, std::span<const HoistUser> users, double seconds) {
	const auto isRider = [&](const HoistUser& user) { return isAboard(walls, hoist, user.walker); };
	const bool up = std::any_of(users.begin(), users.end(), [&](const HoistUser& user) { return user.up && isRider(user); });
	const bool down = std::any_of(users.begin(), users.end(), [&](const HoistUser& user) { return user.down && isRider(user); });
	if (up != down && !hoist.isMoving()) {
		hoist.target = std::clamp(hoist.target + (up ? 1 : -1), 0, hoist.floors);
	} else if (up != down && up != (hoist.target > hoist.height)) { // da la vuelta
		hoist.target = static_cast<int>(up ? std::ceil(hoist.height) : std::floor(hoist.height));
	}
	hoist.isBlocked = false;
	if (!hoist.isMoving()) {
		return;
	}

	const double left = hoist.target - hoist.height;
	const double next = std::abs(left) <= kHoistSpeed * seconds ? hoist.target : hoist.height + std::copysign(kHoistSpeed * seconds, left);
	const double base = walls.cellOf(hoist.cell)[1];
	std::vector<Walker*> riders;
	for (const HoistUser& user : users) {
		const Walker& walker = user.walker;
		const double feet = walker.feet() - base;
		const double head = walker.position[1] + walker.body().above - base;
		if (isRider(user) || (isInColumn(walls, hoist, walker.position) && left > 0 && feet >= hoist.height && feet < next + kSkin)) {
			riders.push_back(&user.walker); // también a quien pilla por el camino, al subir
		} else if (isInColumn(walls, hoist, walker.position) && left < 0 && feet < hoist.height && head > next) {
			hoist.isBlocked = true;
			return;
		}
	}
	// Mientras los mueve, la plataforma está donde no les estorba: al bajar, ya abajo.
	platform.height = base + std::min(hoist.height, next);
	const auto wayOf = [&](const Walker& rider) { return Vec3{0, base + next + kSkin - rider.feet(), 0}; };
	const bool doAllFit = std::all_of(riders.begin(), riders.end(), [&](const Walker* rider) {
		return !hitsWall(walls, rider->position + wayOf(*rider), rider->body());
	});
	for (Walker* rider : riders) {
		Vec3 way = wayOf(*rider);
		if (!doAllFit) { // alguien pisa a la vez el suelo de la planta: lo lleva hacia el medio antes de seguir
			for (const int axis : {0, 2}) {
				way[axis] = std::clamp(std::floor(rider->position[axis]) + 0.5 - rider->position[axis], -kPullSpeed * seconds, kPullSpeed * seconds);
			}
			way[1] = 0;
		}
		rider->position = moveBody(walls, rider->position, way, rider->body());
	}
	hoist.height = doAllFit ? next : hoist.height;
	platform.height = platformOf(walls, hoist);
}

void placeHoists(Blueprint& blueprint, int count) {
	// Todas las subidas seguidas que hay, de punta a punta.
	const Maze& maze = blueprint.layout;
	std::vector<HoistShaft> places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		HoistShaft shaft{cell, 0};
		for (int next = cell; maze.hasLink(next, Up); next = maze.neighborOf(next, Up)) {
			++shaft.floors;
		}
		if (shaft.floors > 0 && fitsShaft(blueprint, shaft)) {
			places.push_back(shaft);
		}
	}
	Random random("montacargas:" + blueprint.seed);
	for (int number = 0; number < count && !places.empty(); ++number) {
		const int chosen = random.below(static_cast<int>(places.size()));
		int cell = places[chosen].cell;
		for (int floor = 0; floor < places[chosen].floors; ++floor) {
			blueprint.hoists.push_back(cell);
			cell = maze.neighborOf(cell, Up);
		}
		places.erase(places.begin() + chosen);
	}
	std::sort(blueprint.hoists.begin(), blueprint.hoists.end());
}

} // namespace meshmaze
