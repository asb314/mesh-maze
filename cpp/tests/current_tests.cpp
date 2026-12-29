// Las corrientes de agua.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/hearing.h"
#include "core/water.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false}; // quieto del todo, el reloj no arrancaría

// Un tubo inundado que pasa por esas celdas. El inicio va delante, en seco, y la salida, detrás.
Blueprint createPipe(const Cell& size, const std::vector<Cell>& cells, bool gravity) {
	Blueprint plan = createEmptyBlueprint(size);
	Maze& maze = plan.layout;
	for (std::size_t i = 0; i + 1 < cells.size(); ++i) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (maze.neighborOf(maze.indexOf(cells[i]), direction) == maze.indexOf(cells[i + 1])) {
				setLink(maze, maze.indexOf(cells[i]), direction, true);
				plan.currents[maze.indexOf(cells[i])] = direction;
			}
		}
		plan.waters[maze.indexOf(cells[i])] = Water::Deep;
	}
	maze.start = maze.indexOf(cells.front());
	maze.exit = maze.indexOf(cells.back());
	plan.waters[maze.start] = Water::None;
	plan.currents[maze.start] = -1;
	plan.gravity = gravity;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Con vueltas a los lados, hacia abajo y hacia arriba.
const std::vector<Cell> kTwists = {{0, 1, 0}, {0, 0, 0}, {1, 0, 0}, {2, 0, 0}, {2, 0, 1}, {1, 0, 1}, {1, 0, 2}, {2, 0, 2}, {3, 0, 2}, {3, 0, 1}, {3, 1, 1}, {3, 1, 0}};

void turnBack(Blueprint& plan) {
	for (int& direction : plan.currents) {
		direction = direction >= 0 ? oppositeOf(direction) : -1;
	}
}

} // namespace

TEST_CASE("La corriente lleva por todo el tubo a quien no hace nada, sin engancharse en las esquinas") {
	for (const bool gravity : {true, false}) {
		CAPTURE(gravity);
		const Blueprint plan = createPipe({4, 2, 3}, kTwists, gravity);
		Session session(plan);
		REQUIRE(Bot(session).goTo(plan.layout.indexOf({0, 0, 0})));
		CHECK(session.isInCurrent());
		const Body& body = gravity ? kSwimBody : kFlyBody;
		for (int frame = 0; frame < 120 * 20 && !session.isFinished(); ++frame) {
			session.step(kStay, kFrame);
			CHECK_FALSE(hitsWall(session.walls(), session.position(), body));
		}
		CHECK(session.isFinished());
		CHECK(session.hearts() == kHearts);
	}
}

TEST_CASE("A favor se nada mucho más deprisa que en contra, pero en contra se avanza") {
	for (const bool gravity : {true, false}) {
		CAPTURE(gravity);
		std::vector<Cell> straight;
		for (int x = 0; x < 8; ++x) {
			straight.push_back({x, 0, 0});
		}
		const auto secondsWith = [&](int way) {
			Blueprint plan = createPipe({8, 1, 2}, straight, gravity);
			if (way == 0) {
				plan.currents.assign(plan.currents.size(), -1);
			} else if (way < 0) {
				turnBack(plan);
			}
			Session session(plan);
			CHECK(Bot(session).goTo(plan.layout.exit));
			CHECK(session.hearts() == kHearts);
			return session.seconds();
		};
		const double still = secondsWith(0);
		CHECK(secondsWith(1) < 0.75 * still);
		CHECK(secondsWith(-1) > 1.8 * still);
		CHECK(secondsWith(-1) < 3 * still);
	}
}

TEST_CASE("Los caminos dan un rodeo por no ir contra la corriente, si merece la pena") {
	// Un anillo de 4 por 2: del inicio a la de al lado hay un paso, o siete por el otro lado.
	Maze ring;
	ring.size = {4, 1, 2};
	ring.links.assign(8, 0);
	for (int x = 0; x < 3; ++x) {
		setLink(ring, ring.indexOf({x, 0, 0}), East, true);
		setLink(ring, ring.indexOf({x, 0, 1}), East, true);
	}
	setLink(ring, ring.indexOf({0, 0, 0}), South, true);
	setLink(ring, ring.indexOf({3, 0, 0}), South, true);
	const int from = ring.indexOf({0, 0, 0});
	const int to = ring.indexOf({3, 0, 0});
	const std::vector<int> direct = findPath(ring, from, to);
	CHECK(direct.size() == 4);
	ring.currents.assign(8, -1);
	CHECK(findPath(ring, from, to) == direct);
	for (int x = 0; x < 4; ++x) {
		ring.currents[ring.indexOf({x, 0, 0})] = West;
	}
	CHECK(ring.effortOf(from, East) == 3);
	CHECK(ring.effortOf(from, South) == 1);
	const std::vector<int> around = findPath(ring, from, to);
	CHECK(around.size() == 6);
	CHECK(findPath(ring, to, from) == std::vector<int>(direct.rbegin(), direct.rend()));
	CHECK(findPath(ring, from, ring.indexOf({1, 0, 0})).size() == 2); // aquí no compensa
	CHECK(findPath(ring, from, from).size() == 1);
	setLink(ring, ring.indexOf({0, 0, 0}), South, false);
	setLink(ring, ring.indexOf({0, 0, 0}), East, false);
	CHECK(findPath(ring, from, to).empty());
}

TEST_CASE("Buscando el camino que menos cuesta se pasa por los teletransportes igual que con el más corto") {
	for (int seed = 0; seed < 20; ++seed) {
		Level level{"saltos", "", "", 5, "saltos" + std::to_string(seed), false};
		level.teleports = 3;
		Session session{level};
		Maze maze = session.maze();
		const std::vector<int> shortest = findPath(maze, maze.start, maze.exit);
		maze.currents.assign(maze.links.size(), -1); // sin ninguna: tiene que salir lo mismo de largo
		const std::vector<int> easiest = findPath(maze, maze.start, maze.exit);
		REQUIRE(easiest.size() == shortest.size());
		for (std::size_t i = 1; i < easiest.size(); ++i) {
			CHECK((maze.areLinked(easiest[i - 1], easiest[i]) || maze.jumpFrom(easiest[i - 1]) == easiest[i]));
		}
	}
}

TEST_CASE("El comprobador avisa si en contra no llega el aire") {
	std::vector<Cell> straight;
	for (int x = 0; x < 12; ++x) {
		straight.push_back({x, 0, 0});
	}
	const auto hasProblem = [](const Blueprint& plan) {
		const std::vector<Problem> problems = checkBlueprint(plan);
		return std::any_of(problems.begin(), problems.end(), [](const Problem& problem) { return problem.text.find("air runs out") != std::string::npos; });
	};
	Blueprint plan = createPipe({12, 1, 2}, straight, false);
	CHECK_FALSE(hasProblem(plan));
	turnBack(plan);
	CHECK(hasProblem(plan));
}

TEST_CASE("Las corrientes se guardan en el fichero") {
	const Blueprint plan = createPipe({4, 2, 3}, kTwists, true);
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("\ncurrent 1\n>>v.\n.v<u\n.>>^\n") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	REQUIRE_MESSAGE(copy, error);
	CHECK(copy->currents == plan.currents);
	CHECK(writeBlueprint(createEmptyBlueprint({3, 1, 3})).find("current") == std::string::npos);

	// Con solo una planta dibujada, las demás se quedan quietas.
	const std::size_t second = text.find("\ncurrent 2\n");
	REQUIRE(second != std::string::npos);
	const std::optional<Blueprint> half = readBlueprint(text.substr(0, second) + "\n", error);
	REQUIRE_MESSAGE(half, error);
	CHECK(half->currents[plan.layout.indexOf({1, 0, 0})] == East);
	CHECK(half->currents[plan.layout.indexOf({3, 1, 1})] == -1);

	Blueprint dry = plan;
	dry.waters.assign(dry.waters.size(), Water::None);
	CHECK_FALSE(readBlueprint(writeBlueprint(dry), error));
	CHECK(error.find("current") != std::string::npos);
}

TEST_CASE("En el editor, la corriente va hacia donde se arrastra, y con un clic gira") {
	Blueprint plan = createEmptyBlueprint({5, 1, 3});
	for (int x = 0; x < 4; ++x) {
		setLink(plan.layout, plan.layout.indexOf({x, 0, 1}), East, true);
	}
	Editor editor(plan);
	const auto at = [&](int x) { return plan.layout.indexOf({x, 0, 1}); };
	editor.tool = Tool::Hatch;
	editor.way = kCurrentWay;
	editor.press({.cell = at(3)}, false);
	editor.drag({.cell = at(1)});
	editor.release();
	for (const int x : {1, 2, 3}) {
		CHECK(editor.blueprint().currents[at(x)] == West);
		CHECK(editor.blueprint().waters[at(x)] == Water::Deep); // de paso, la inunda
	}
	CHECK(editor.blueprint().currents[at(4)] == -1);
	editor.press({.cell = at(2)}, false);
	editor.release();
	CHECK(editor.blueprint().currents[at(2)] == East); // los pasos que tiene son dos
	editor.press({.cell = at(2)}, true);
	editor.release();
	CHECK(editor.blueprint().currents[at(2)] == -1);
	CHECK(editor.blueprint().waters[at(2)] == Water::Deep);
	editor.undo();
	CHECK(editor.blueprint().currents[at(2)] == East);

	editor.press({.cell = plan.layout.start}, false); // en el inicio no puede haber agua
	editor.release();
	CHECK(editor.blueprint().currents[plan.layout.start] == -1);
	editor.way = kWaterWay;
	editor.press({.cell = at(3)}, true); // sin agua no hay corriente
	editor.release();
	CHECK(editor.blueprint().currents[at(3)] == -1);
	editor.resize({6, 2, 3});
	CHECK(editor.blueprint().currents[editor.blueprint().layout.indexOf({1, 0, 1})] == West);
}

TEST_CASE("Se oye el agua que corre") {
	const Blueprint plan = createPipe({4, 2, 3}, kTwists, true);
	CHECK_FALSE(isSilent(hearCurrent(Session(plan))));
	Blueprint still = plan;
	still.currents.assign(still.currents.size(), -1);
	CHECK(isSilent(hearCurrent(Session(still))));
}

TEST_CASE("En los rincones con corriente de los laberintos al azar da tiempo a entrar y a salir") {
	int inward = 0;
	int outward = 0;
	for (int seed = 0; seed < 60; ++seed) {
		Level level{"corrientes", "", "", 4 + seed % 4, "corrientes" + std::to_string(seed), seed % 2 == 0};
		level.pools = kMaxPools;
		const Blueprint before = createBlueprint(level);
		CHECK_FALSE(before.hasCurrents());
		level.currents = kMaxPools;
		const Blueprint plan = createBlueprint(level);
		CHECK(plan.layout == before.layout);
		CHECK(plan.waters == before.waters);
		CAPTURE(seed);
		for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
			if (plan.currents[cell] < 0) {
				continue;
			}
			REQUIRE(isDeep(plan.waters[cell]));
			REQUIRE(plan.layout.hasLink(cell, plan.currents[cell]));
			const bool isMouth = plan.layout.hasLink(cell, Up) && !isDeep(plan.waters[plan.layout.neighborOf(cell, Up)]);
			outward += isMouth && plan.currents[cell] == Up;
			inward += isMouth && plan.currents[cell] != Up;
			Session session(plan);
			Bot bot(session);
			REQUIRE(bot.goTo(cell));
			REQUIRE(bot.goTo(plan.layout.start));
			CHECK(session.hearts() == kHearts);
			CHECK(session.timesCaught() == 0);
		}
	}
	CHECK(inward > 5);
	CHECK(outward > 5);
}
