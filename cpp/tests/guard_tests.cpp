#include "bot.h"
#include "core/hearing.h"

#include "doctest/doctest.h"

#include <numbers>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

std::vector<Level> guardLevels() {
	std::vector<Level> levels;
	for (const Level& level : campaignLevels()) {
		if (level.guards > 0) {
			levels.push_back(level);
		}
	}
	return levels;
}

// Un pasillo recto de cinco celdas en x, y otra celda al final, doblando la esquina.
Maze straightMaze() {
	Maze maze;
	maze.size = {5, 5, 5};
	maze.links.assign(125, 0);
	const auto open = [&](int cell, int direction) {
		maze.links[cell] |= static_cast<std::uint8_t>(1 << direction);
		maze.links[maze.neighborOf(cell, direction)] |= static_cast<std::uint8_t>(1 << oppositeOf(direction));
	};
	for (int cell = 0; cell < 4; ++cell) {
		open(cell, East);
	}
	open(4, Up);
	return maze;
}

} // namespace

TEST_CASE("Con vigilantes hay caminos alternativos, y el resto del laberinto no cambia") {
	for (const Level& level : guardLevels()) {
		const Maze tree = generateMaze({level.size, level.size, level.size}, level.seed, level.longCorridors);
		const Session session(level);
		int added = 0;
		for (int cell = 0; cell < tree.cellCount(); ++cell) {
			CHECK((session.layout().links[cell] & tree.links[cell]) == tree.links[cell]); // no se cierra nada
			added += session.layout().linkCount(cell) - tree.linkCount(cell);
			if (tree.linkCount(cell) == 1) {
				CHECK(session.layout().linkCount(cell) == 1); // los callejones siguen siéndolo
			}
		}
		CHECK(added / 2 >= level.size * level.size / 2);
	}
}

TEST_CASE("Un vigilante ve por un pasillo recto, y no a través de las paredes ni del suelo") {
	const Maze maze = straightMaze();
	CHECK(canSee(maze, false, 0, 0));
	CHECK(canSee(maze, false, 0, 4));
	CHECK(canSee(maze, false, 4, 0));
	CHECK_FALSE(canSee(maze, false, 0, maze.neighborOf(4, Up))); // tras la esquina
	CHECK_FALSE(canSee(maze, false, 0, maze.neighborOf(0, Up))); // al lado, pero con pared
	CHECK(canSee(maze, false, 4, maze.neighborOf(4, Up)));
	CHECK_FALSE(canSee(maze, true, 4, maze.neighborOf(4, Up))); // con gravedad, el suelo tapa
}

TEST_CASE("Descubre una vez, espera un momento, persigue y al perder de vista vuelve a la ronda") {
	const Maze maze = straightMaze();
	Guard guard(maze, 0, {0}, "prueba");
	const Vec3 seen = centerOf(maze.cellOf(3));
	const Vec3 hidden = centerOf(maze.cellOf(maze.neighborOf(4, Up)));

	CHECK_FALSE(guard.step(maze, maze, false, hidden, kFrame));
	CHECK_FALSE(guard.isChasing());
	CHECK(guard.step(maze, maze, false, seen, kFrame));
	CHECK(guard.isChasing());
	const Vec3 before = guard.position();
	for (int frame = 0; frame < 48; ++frame) {
		CHECK_FALSE(guard.step(maze, maze, false, seen, kFrame)); // no avisa dos veces
	}
	CHECK(guard.position() == before);
	for (int frame = 0; frame < 48; ++frame) {
		guard.step(maze, maze, false, seen, kFrame);
	}
	CHECK(guard.position()[0] > before[0] + 0.2);

	guard.reset(maze);
	guard.step(maze, maze, false, seen, kFrame);
	for (int frame = 0; frame < 2.4 / kFrame; ++frame) {
		guard.step(maze, maze, false, hidden, kFrame);
	}
	CHECK(guard.isChasing());
	for (int frame = 0; frame < 0.2 / kFrame; ++frame) {
		guard.step(maze, maze, false, hidden, kFrame);
	}
	CHECK_FALSE(guard.isChasing());
}

TEST_CASE("Con gravedad, un vigilante sube más despacio de lo que trepa el jugador") {
	// Un pozo de tres plantas. Se mide la de en medio entera: desde que entran en ella hasta que salen.
	Maze maze = straightMaze();
	maze.start = 0;
	const int bottom = 4;
	const int middle = maze.neighborOf(bottom, Up);
	const int top = maze.neighborOf(middle, Up);
	setLink(maze, middle, Up, true);

	Guard guard(maze, bottom, {bottom}, "prueba");
	double guardSeconds = 0;
	for (int frame = 0; frame < 10 / kFrame && maze.indexAt(guard.position()) != top; ++frame) {
		guard.step(maze, maze, true, guard.position(), 0); // como si lo viera: así no se olvida a medio camino
		guard.step(maze, maze, true, centerOf(maze.cellOf(top)), kFrame);
		guardSeconds += maze.indexAt(guard.position()) == middle ? kFrame : 0;
	}

	Walker walker;
	walker.position = standIn(maze, bottom);
	double playerSeconds = 0;
	for (int frame = 0; frame < 10 / kFrame && maze.indexAt(walker.position) != top; ++frame) {
		const double x = 4 + kHatchCenter - walker.position[0];
		const double z = kHatchCenter - walker.position[2];
		const double away = std::max(std::hypot(x, z), 0.05);
		walker = stepWalk(maze, walker, x / away, z / away, true, false, kFrame);
		playerSeconds += maze.indexAt(walker.position) == middle ? kFrame : 0;
	}
	CAPTURE(guardSeconds);
	CAPTURE(playerSeconds);
	REQUIRE(maze.indexAt(guard.position()) == top);
	REQUIRE(maze.indexAt(walker.position) == top);
	CHECK(guardSeconds > playerSeconds * 1.2);
}

TEST_CASE("Los vigilantes se mueven siempre por los pasos, y nunca atraviesan una pared") {
	for (const Level& level : guardLevels()) {
		CAPTURE(level.name);
		Session session(level);
		const Maze& maze = session.layout();
		std::vector<int> cells;
		for (const Guard& guard : session.guards()) {
			cells.push_back(maze.indexAt(guard.position()));
		}
		session.step({0.01, 0, false, false}, kFrame); // echa a andar el reloj
		std::set<int> visited;
		for (int frame = 0; frame < 90 / kFrame; ++frame) {
			session.step({}, kFrame);
			for (std::size_t i = 0; i < cells.size(); ++i) {
				const Guard& guard = session.guards()[i];
				const int cell = maze.indexAt(guard.position());
				if (cell != cells[i]) {
					REQUIRE(findPath(maze, cells[i], cell).size() == 2); // siempre a la de al lado
					const Vec3& at = guard.position();
					if (level.gravity && maze.cellOf(cell)[1] != maze.cellOf(cells[i])[1]) {
						CHECK(at[0] - std::floor(at[0]) == doctest::Approx(kHatchCenter).epsilon(0.02)); // por la trampilla
						CHECK(at[2] - std::floor(at[2]) == doctest::Approx(kHatchCenter).epsilon(0.02));
					}
					cells[i] = cell;
				}
				visited.insert(cell);
			}
		}
		CHECK(session.timesCaught() == 0); // el inicio es un refugio
		CHECK(static_cast<int>(visited.size()) > 8 * level.guards); // patrullan de verdad
	}
}

TEST_CASE("Cualquier laberinto libre admite vigilantes, hasta el más pequeño") {
	for (int size = 3; size <= 12; ++size) {
		for (const bool gravity : {false, true}) {
			CAPTURE(size);
			Session session({"libre", "", "", size, "prueba", gravity, !gravity, Material::Plain, size, kMaxGuards});
			REQUIRE(static_cast<int>(session.guards().size()) == kMaxGuards);
			for (int frame = 0; frame < 5 / kFrame; ++frame) {
				session.step({0.001, 0, false, false}, kFrame);
				const Hearing hearing = hearGuards(session);
				REQUIRE((hearing.left >= 0 && hearing.left <= 1 && hearing.right >= 0 && hearing.right <= 1));
			}
			CHECK(session.timesCaught() == 0);
		}
	}
}

TEST_CASE("Si atrapa al jugador, vuelve al inicio con sus cristales y lo explorado") {
	Level level = guardLevels()[0];
	Session session(level);
	const Maze& maze = session.maze();
	Bot bot(session);
	REQUIRE(bot.sneakTo(session.crystals()[0].cell));
	const int taken = session.takenCount();
	const int before = session.timesCaught();
	REQUIRE(taken > 0);
	session.takeEvents();
	// Va derecho hacia el vigilante hasta que lo atrapa.
	for (int i = 0; i < 200 && session.timesCaught() == before; ++i) {
		const int target = maze.indexAt(session.guards()[0].position());
		const std::vector<int> path = findPath(maze, session.currentCell(), target);
		if (path.size() > 1) {
			bot.goTo(path[1]);
		} else {
			session.step({}, kFrame);
		}
	}
	REQUIRE(session.timesCaught() == before + 1);
	CHECK(session.currentCell() == maze.start);
	CHECK(session.positionAt(0) == session.positionAt(1)); // sin dejar rastro al volver
	CHECK(session.takenCount() == taken);
	CHECK(session.hasVisited(session.crystals()[0].cell));
	CHECK_FALSE(session.isChased());
	int alerts = 0;
	int catches = 0;
	for (const GameEvent event : session.takeEvents()) {
		alerts += event == GameEvent::GuardAlerted;
		catches += event == GameEvent::Caught;
	}
	CHECK(alerts >= 1);
	CHECK(catches == 1);
}

TEST_CASE("Se oye más fuerte de cerca y por el lado por el que viene") {
	Session session(guardLevels()[0]);
	const Maze& maze = session.maze();
	const Hearing far = hearGuards(session);
	Bot(session).goTo(findPath(maze, maze.start, maze.indexAt(session.guards()[0].position()))[2]);
	const Hearing near = hearGuards(session);
	CHECK(near.left + near.right > far.left + far.right);

	// De espaldas se cambian los oídos.
	session.turn(std::numbers::pi, 0);
	const Hearing behind = hearGuards(session);
	CHECK(behind.left == doctest::Approx(near.right));
	CHECK(behind.right == doctest::Approx(near.left));
	CHECK(hearGuards(Session(campaignLevels()[0])).left == 0); // sin vigilantes, silencio
}
