#include "core/maze.h"
#include "core/random.h"

#include "doctest/doctest.h"

#include <cstdint>

using namespace meshmaze;

namespace {

// Resume los pasos de un laberinto en un número, para compararlo con uno conocido.
std::uint32_t hashOf(const Maze& maze) {
	std::uint32_t hash = 2166136261u;
	for (const std::uint8_t link : maze.links) {
		hash = (hash ^ link) * 16777619u;
	}
	return hash;
}

} // namespace

TEST_CASE("Cualquier laberinto está entero y sin bucles") {
	for (int size = 3; size <= 12; ++size) {
		for (const bool isLong : {false, true}) {
			const Maze maze = generateMaze({size, size, size}, "prueba", isLong);
			int links = 0;
			for (int cell = 0; cell < maze.cellCount(); ++cell) {
				links += maze.linkCount(cell);
				CHECK(findPath(maze, maze.start, cell).front() == maze.start);
				for (int direction = 0; direction < kDirectionCount; ++direction) {
					if (maze.hasLink(cell, direction)) {
						const int neighbor = maze.neighborOf(cell, direction);
						REQUIRE(neighbor >= 0);
						CHECK(maze.hasLink(neighbor, oppositeOf(direction)));
					}
				}
			}
			// Un árbol tiene un paso menos que celdas; cada paso se cuenta desde sus dos lados.
			CHECK(links == 2 * (maze.cellCount() - 1));
		}
	}
}

TEST_CASE("La misma semilla da el mismo laberinto que la versión web") {
	// Valores sacados de src/maze.js con la misma cuenta.
	struct Known {
		int size;
		const char* seed;
		bool isLong;
		std::uint32_t hash;
		int exit;
	};
	const Known cases[] = {
		{3, "malla", false, 1002021575u, 18},
		{5, "malla", false, 1013450984u, 21},
		{5, "malla", true, 858577407u, 11},
		{8, "a", false, 1097611152u, 247},
		{12, "pasillo", true, 1494131883u, 851},
	};
	for (const Known& known : cases) {
		const Maze maze = generateMaze({known.size, known.size, known.size}, known.seed, known.isLong);
		CHECK(hashOf(maze) == known.hash);
		CHECK(maze.exit == known.exit);
	}
}

TEST_CASE("Un paso une sus dos celdas, se mire desde la que se mire") {
	const Maze maze = generateMaze({3, 3, 3}, "prueba");
	const int cell = maze.indexOf({1, 1, 1});
	for (int direction = 0; direction < kDirectionCount; ++direction) {
		const int neighbor = maze.neighborOf(cell, direction);
		CHECK(maze.joins(cell, direction, cell, neighbor));
		CHECK(maze.joins(cell, direction, neighbor, cell));
		CHECK(maze.joins(neighbor, oppositeOf(direction), cell, neighbor));
		CHECK_FALSE(maze.joins(cell, oppositeOf(direction), cell, neighbor));
		CHECK_FALSE(maze.joins(cell, direction, cell, cell));
	}
}

TEST_CASE("Hay una pared por cada par de celdas sin paso") {
	const Maze maze = generateMaze({5, 5, 5}, "malla");
	const int planes = 3 * 6 * 25;				 // tres ejes, seis planos por eje, 25 paneles por plano
	const int passages = maze.cellCount() - 1; // los de un árbol
	CHECK(static_cast<int>(listWalls(maze).size()) == planes - passages);

	// Donde no hay ningún paso no se ponen, salvo en el inicio: probando un nivel a medias se puede empezar ahí.
	Maze corridor;
	corridor.size = {5, 5, 5};
	corridor.links.assign(125, 0);
	CHECK(listWalls(corridor).size() == 6);
	setLink(corridor, 0, East, true); // un pasillo de dos celdas
	CHECK(listWalls(corridor).size() == 10);
}

TEST_CASE("La caja no atraviesa paredes, por rápido que vaya") {
	const Maze maze = generateMaze({4, 4, 4}, "golpes");
	const Body body = {0.18, 0.18, 0.18, false};
	Random random("golpes");
	Vec3 position = centerOf(maze.cellOf(maze.start));
	for (int i = 0; i < 5000; ++i) {
		const Vec3 delta = {random.next() * 2 - 1, random.next() * 2 - 1, random.next() * 2 - 1};
		position = moveBody(maze, position, delta, body);
		REQUIRE_FALSE(hitsWall(maze, position, body));
	}
}
