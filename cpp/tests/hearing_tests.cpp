#include "bot.h"
#include "core/hearing.h"

#include "doctest/doctest.h"

#include <numbers>

using namespace meshmaze;

namespace {

double totalOf(const Hearing& hearing) {
	return hearing.left + hearing.right;
}

} // namespace

TEST_CASE("La salida se oye al acercarse, y por el lado por el que se llega") {
	Session session({"prueba", "", "", 6, "canto"});
	const Maze& maze = session.maze();
	const std::vector<int> path = findPath(maze, maze.start, maze.exit);
	REQUIRE(path.size() > 14);
	CHECK(totalOf(hearExit(session)) == 0); // desde el principio, demasiado lejos

	Bot bot(session);
	double last = 0;
	for (std::size_t i = 1; i + 1 < path.size(); ++i) {
		bot.goTo(path[i]);
		const double now = totalOf(hearExit(session));
		CHECK(now >= last * 0.8); // el reparto entre los oídos cambia un poco la suma
		last = now;
	}
	CHECK(last > 0.5);

	// De espaldas se cambian los oídos.
	const Hearing before = hearExit(session);
	session.turn(std::numbers::pi, 0);
	const Hearing behind = hearExit(session);
	CHECK(behind.left == doctest::Approx(before.right));
	CHECK(behind.right == doctest::Approx(before.left));
}

TEST_CASE("La salida se oye por un teletransporte, aunque en línea recta esté lejos") {
	Blueprint plan = createEmptyBlueprint({14, 1, 2});
	plan.layout.start = 0;
	plan.layout.exit = 13;
	setLink(plan.layout, 0, East, true);
	setLink(plan.layout, 12, East, true);
	plan.teleports[0] = {1, 12};
	const Session session(plan);
	CHECK(totalOf(hearExit(session)) > 0.4); // a tres pasos
}

TEST_CASE("Una puerta cerrada calla la salida") {
	Session session({"prueba", "", "", 4, "callada", false, false, Material::Plain, 3, 0, 1});
	Bot bot(session);
	const Lock& lock = session.locks()[0];
	REQUIRE(bot.sneakTo(lock.cell));
	CHECK(totalOf(hearExit(session)) == 0);
}

TEST_CASE("Resuenan los pasillos largos y rectos, no los recodos") {
	Session session({"prueba", "", "", 8, "eco", false, true, Material::Plain, 3});
	const Maze& maze = session.maze();
	Bot bot(session);
	double least = 1;
	double most = 0;
	for (const int cell : findPath(maze, maze.start, maze.exit)) {
		if (cell == maze.exit) {
			break;
		}
		if (cell != maze.start) {
			bot.goTo(cell);
		}
		const double echo = measureEcho(session);
		CHECK((echo >= 0 && echo <= 1));
		least = std::min(least, echo);
		most = std::max(most, echo);
	}
	CHECK(least < 0.3);
	CHECK(most > 0.7);
}
