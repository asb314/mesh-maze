#include "core/movement.h"
#include "core/random.h"

#include "doctest/doctest.h"

#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

double feetOf(const Walker& walker) {
	return walker.position[1] - kWalkBody.below;
}

// Primera celda en la que `isWanted` es verdad.
template <typename Test>
int findCell(const Maze& maze, Test isWanted) {
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (isWanted(cell)) {
			return cell;
		}
	}
	FAIL("no hay ninguna celda así");
	return -1;
}

// Pone al jugador en el centro de la trampilla de una celda, a la altura que se diga.
Walker onHatch(const Maze& maze, int cell, double height) {
	const Cell corner = maze.cellOf(cell);
	Walker walker;
	walker.position = {corner[0] + kHatchCenter, corner[1] + kWalkBody.below + height, corner[2] + kHatchCenter};
	return walker;
}

const Maze kMaze = generateMaze({8, 8, 8}, "malla");

} // namespace

TEST_CASE("Sin tocar nada se queda quieto en el suelo, en cualquier celda") {
	for (int cell = 0; cell < kMaze.cellCount(); ++cell) {
		Walker walker;
		walker.position = standIn(kMaze, cell);
		for (int frame = 0; frame < 60; ++frame) {
			walker = stepWalk(kMaze, walker, 0, 0, false, false, kFrame);
		}
		CHECK(walker.grounded);
		CHECK(kMaze.indexAt(walker.position) == cell);
	}
}

TEST_CASE("Sobre una trampilla se cae a la celda de abajo") {
	const int cell = findCell(kMaze, [](int i) {
		return kMaze.hasLink(i, Down) && !kMaze.hasLink(kMaze.neighborOf(i, Down), Down);
	});
	Walker walker = onHatch(kMaze, cell, 0);
	for (int frame = 0; frame < 240; ++frame) {
		walker = stepWalk(kMaze, walker, 0, 0, false, false, kFrame);
	}
	CHECK(walker.grounded);
	CHECK(feetOf(walker) == doctest::Approx(kMaze.cellOf(cell)[1] - 1).epsilon(0.01));
}

TEST_CASE("En la escalera se queda agarrado al soltar las teclas") {
	Walker walker = onHatch(kMaze, findCell(kMaze, [](int i) { return kMaze.hasLink(i, Up); }), 0.01);
	for (int frame = 0; frame < 48; ++frame) {
		walker = stepWalk(kMaze, walker, 0, 0, true, false, kFrame);
	}
	const double height = walker.position[1];
	for (int frame = 0; frame < 120; ++frame) {
		walker = stepWalk(kMaze, walker, 0, 0, false, false, kFrame);
	}
	CHECK(walker.climbing);
	CHECK(walker.position[1] == height);
}

TEST_CASE("A media trampilla, echar a andar termina de subir") {
	const int cell = findCell(kMaze, [](int i) {
		return kMaze.hasLink(i, Up) && !kMaze.hasLink(kMaze.neighborOf(i, Up), Up);
	});
	Walker walker = onHatch(kMaze, cell, 0.6);
	walker.climbing = true;
	for (int frame = 0; frame < 240; ++frame) {
		walker = stepWalk(kMaze, walker, -0.7, -0.7, false, false, kFrame);
	}
	CHECK(walker.grounded);
	CHECK(feetOf(walker) == doctest::Approx(kMaze.cellOf(cell)[1] + 1).epsilon(0.01));
}

TEST_CASE("Fuera de la escalera, subir es saltar") {
	const int cell = findCell(kMaze, [](int i) { return !kMaze.hasLink(i, Up) && !kMaze.hasLink(i, Down); });
	Walker walker;
	walker.position = standIn(kMaze, cell);
	for (int frame = 0; frame < 30; ++frame) {
		walker = stepWalk(kMaze, walker, 0, 0, false, false, kFrame);
	}
	const double floor = walker.position[1];
	double top = floor;
	walker = stepWalk(kMaze, walker, 0, 0, true, false, kFrame);
	for (int frame = 0; frame < 120; ++frame) {
		walker = stepWalk(kMaze, walker, 0, 0, false, false, kFrame);
		top = std::max(top, walker.position[1]);
	}
	CHECK(top - floor > 0.1);
	CHECK(top - floor < 0.33);
	CHECK(walker.position[1] == doctest::Approx(floor).epsilon(0.01));
}

TEST_CASE("Andando al azar no se atraviesa ninguna pared") {
	for (const char* seed : {"a", "b", "c", "d"}) {
		const Maze maze = generateMaze({5, 5, 5}, seed);
		Random random(seed);
		Walker walker;
		walker.position = standIn(maze, maze.start);
		double x = 0;
		double z = 0;
		bool up = false;
		bool down = false;
		for (int frame = 0; frame < 20000; ++frame) {
			if (frame % 50 == 0) {
				const double angle = random.next() * 2 * std::numbers::pi;
				x = std::cos(angle);
				z = std::sin(angle);
				up = random.next() < 0.4;
				down = random.next() < 0.2;
			}
			walker = stepWalk(maze, walker, x, z, up, down, 0.004 + random.next() * 0.04);
			REQUIRE_FALSE(hitsWall(maze, walker.position, walker.body()));
		}
	}
}
