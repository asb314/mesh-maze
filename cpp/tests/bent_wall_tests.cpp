// Las paredes torcidas: las esquinas de la cuadrícula se apartan de su sitio, y el laberinto sigue siendo el mismo.
#include "bot.h"
#include "core/bent_wall.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/movement.h"
#include "core/pilot.h"
#include "core/progress.h"
#include "core/random.h"
#include "core/recording.h"
#include "core/stair.h"
#include "core/weapon.h"
#include "editor/block.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <set>
#include <string>
#include <vector>

using namespace meshmaze;

namespace {

int countBends(const Maze& maze) {
	return static_cast<int>(std::count_if(maze.bends.begin(), maze.bends.end(), [](const Bend& bend) { return bend != Bend{}; }));
}

Level createLevel(int number, bool gravity, int bends = kMaxBends) {
	Level level;
	level.id = level.seed = "torcido" + std::to_string(number);
	level.size = 4 + number % 3;
	level.gravity = gravity;
	level.bends = bends;
	return level;
}

// Una planta de 6 x 5 con una sala abierta de 4 x 3 en medio, y lo demás, de piedra.
Blueprint createRoom() {
	Blueprint plan = createEmptyBlueprint({6, 1, 5});
	Maze& maze = plan.layout;
	for (int z = 1; z < 4; ++z) {
		for (int x = 1; x < 5; ++x) {
			if (x < 4) {
				setLink(maze, maze.indexOf({x, 0, z}), East, true);
			}
			if (z < 3) {
				setLink(maze, maze.indexOf({x, 0, z}), South, true);
			}
		}
	}
	plan.gravity = true;
	maze.start = maze.indexOf({1, 0, 1});
	maze.exit = maze.indexOf({4, 0, 3});
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// ¿Se puede pasar de una celda a la otra por los pasos que hay, aunque sea cortando por una esquina?
bool canCross(const Maze& maze, int from, int to) {
	return from == to || maze.areLinked(from, to) || std::any_of(std::begin(kSideWays), std::end(kSideWays), [&](int side) {
		return maze.hasLink(from, side) && maze.areLinked(maze.neighborOf(from, side), to);
	});
}

} // namespace

TEST_CASE("Torcer las paredes no cambia el laberinto: ni los pasos, ni lo que hay en él") {
	int bends = 0;
	for (int number = 0; number < 8; ++number) {
		const Level level = createLevel(number, number % 2 == 0);
		Blueprint plan = createBlueprint(level);
		CHECK(createBlueprint(level) == plan); // y siempre sale igual
		bends += countBends(plan.layout);
		for (int z = 0; z <= plan.layout.size[2]; ++z) {
			for (int x = 0; x <= plan.layout.size[0]; ++x) {
				CHECK(fitsBend(plan, x, z, plan.layout.bendAt(x, z)));
			}
		}
		Level straight = level;
		straight.bends = 0;
		plan.layout.bends.clear();
		CHECK(createBlueprint(straight) == plan);
	}
	CHECK(bends > 100);
}

TEST_CASE("Cada punto va a parar a su celda, y se sabe volver") {
	Random random("puntos");
	for (int number = 0; number < 8; ++number) {
		const Maze maze = createBlueprint(createLevel(number, false)).layout;
		for (int i = 0; i < 1500; ++i) {
			const Vec3 flat = {maze.size[0] * random.next(), 0.5, maze.size[2] * random.next()};
			const Vec3 place = maze.bent(flat);
			CHECK(maze.placeOf(place) == Cell{static_cast<int>(flat[0]), 0, static_cast<int>(flat[2])});
			CHECK(length(maze.unbent(place) - flat) < 1e-4);
		}
		for (int cell = 0; cell < maze.cellCount(); ++cell) { // el centro de cada celda sigue siendo suyo
			CHECK(maze.indexAt(centerOf(maze.cellOf(cell))) == cell);
		}
	}
	const Maze straight = createEmptyBlueprint({3, 1, 3}).layout;
	CHECK(straight.bent({1.3, 0.5, 2.1}) == Vec3{1.3, 0.5, 2.1});
	CHECK(straight.unbent({1.3, 0.5, 2.1}) == Vec3{1.3, 0.5, 2.1});
}

TEST_CASE("Una esquina no va a cualquier sitio") {
	Blueprint plan = createRoom();
	CHECK(fitsBend(plan, 1, 1, {kMostBend, kMostBend}));
	CHECK(fitsBend(plan, 1, 1, {-kMostBend, -kMostBend}));
	CHECK_FALSE(fitsBend(plan, 1, 1, {kMostBend + 1, 0})); // llegaría a donde se anda
	CHECK_FALSE(fitsBend(plan, 0, 2, {-1, 0})); // fuera del laberinto
	CHECK(fitsBend(plan, 0, 2, {1, 0}));
	CHECK_FALSE(fitsBend(plan, 6, 5, {0, 1}));

	SUBCASE("ni donde deja una celda con un entrante") {
		setBend(plan.layout, 2, 1, {-kMostBend, -kMostBend});
		setBend(plan.layout, 1, 2, {-kMostBend, -kMostBend});
		CHECK_FALSE(fitsBend(plan, 1, 1, {kMostBend, kMostBend}));
		const Bend near = bendTowards(plan, 1, 1, {1.3, 0, 1.3}); // se queda lo más cerca que puede
		CHECK(near.x > 0);
		CHECK(near.x < kMostBend);
		CHECK(fitsBend(plan, 1, 1, near));
	}
	SUBCASE("ni la de una pared con una puerta, una ventana o un cartel") {
		const int cell = plan.layout.indexOf({2, 0, 1});
		plan.doors.push_back(doorAt(plan.layout, cell, North));
		CHECK_FALSE(fitsBend(plan, 2, 1, {3, 0}));
		CHECK_FALSE(fitsBend(plan, 3, 1, {0, 3}));
		CHECK(fitsBend(plan, 4, 1, {0, 3}));
		plan.doors.clear();
		CHECK(fitsBend(plan, 3, 1, {0, 3}));
		plan.signs.push_back({.cell = cell, .wall = North, .text = "Recta"});
		CHECK_FALSE(fitsBend(plan, 3, 1, {0, 3}));
		plan.signs.clear();
		plan.windows.push_back(windowAt(plan.layout, cell, North, true));
		CHECK_FALSE(fitsBend(plan, 3, 1, {0, 3}));
	}
	SUBCASE("ni la de una celda con prensa o con agua hasta el techo") {
		plan.crushers[plan.layout.indexOf({3, 0, 1})] = true;
		CHECK_FALSE(fitsBend(plan, 3, 1, {0, 3}));
		plan.crushers.assign(plan.crushers.size(), false);
		plan.waters[plan.layout.indexOf({3, 0, 1})] = Water::Pond; // en un estanque, sí
		CHECK(fitsBend(plan, 3, 1, {0, 3}));
		plan.waters[plan.layout.indexOf({3, 0, 1})] = Water::Deep;
		CHECK_FALSE(fitsBend(plan, 3, 1, {0, 3}));
	}
	SUBCASE("y la niebla no asoma por la pared de una celda que no la tiene") {
		setLink(plan.layout, plan.layout.indexOf({2, 0, 1}), East, false);
		CHECK(fitsBend(plan, 3, 1, {0, 3}));
		plan.foggy[plan.layout.indexOf({2, 0, 1})] = true;
		CHECK_FALSE(fitsBend(plan, 3, 1, {0, 3}));
		CHECK(fitsBend(plan, 2, 1, {0, 3})); // lo de al lado es de piedra
	}
	SUBCASE("ni encima de una trampilla") {
		Blueprint tower = createEmptyBlueprint({3, 2, 3});
		tower.gravity = true;
		setLink(tower.layout, tower.layout.indexOf({1, 0, 1}), Up, true);
		CHECK_FALSE(fitsBend(tower, 2, 2, {-1, 0}));
		CHECK_FALSE(fitsBend(tower, 1, 1, {5, 0}));
		CHECK(fitsBend(tower, 1, 1, {4, 4}));
		CHECK(fitsBend(tower, 1, 1, {-1, -8}));
		CHECK_FALSE(fitsBend(tower, 1, 1, {0, -9}));
		CHECK(fitsBend(tower, 2, 2, {kMostBend, kMostBend}));
		tower.gravity = false; // volando, el hueco es la celda entera
		CHECK(fitsBend(tower, 2, 2, {-1, 0}));
	}
}

TEST_CASE("Nadie atraviesa una pared torcida, ni se queda clavado en ella") {
	Random random("paseo");
	for (int number = 0; number < 6; ++number) {
		const bool gravity = number % 2 == 0;
		const Maze maze = createBlueprint(createLevel(number, gravity)).layout;
		for (int start = 0; start < maze.cellCount(); start += 3) {
			Walker walker;
			walker.position = gravity ? standIn(maze, start) : centerOf(maze.cellOf(start));
			REQUIRE(!hitsWall(maze, walker.position, gravity ? kWalkBody : kFlyBody));
			int cell = start;
			Vec3 way = {0, 0, 0};
			for (int step = 0; step < 240; ++step) {
				if (step % 40 == 0) {
					const double angle = 2 * std::numbers::pi * random.next();
					way = {std::cos(angle), 0, std::sin(angle)};
				}
				if (gravity) {
					walker = stepWalk(maze, walker, way[0], way[2], step % 60 < 5, false, 1.0 / 60);
				} else {
					walker.position = moveBody(maze, walker.position, way * 0.03, kFlyBody);
				}
				const int now = maze.indexAt(walker.position);
				CHECK(now >= 0);
				CHECK((gravity || canCross(maze, cell, now)));
				CHECK(!hitsWall(maze, walker.position, gravity ? walker.body() : kFlyBody));
				cell = now;
			}
		}
	}
}

TEST_CASE("Contra una pared torcida se resbala, como contra una recta") {
	Blueprint plan = createRoom();
	setBend(plan.layout, 2, 1, {0, kMostBend}); // la pared del norte baja hacia el sur entre la primera celda y la segunda
	Vec3 place = {1.25, 0.5, 1.4};
	double closest = 1;
	for (int step = 0; step < 90; ++step) {
		place = moveBody(plan.layout, place, {0.02, 0, -0.02}, kFlyBody);
		closest = std::min(closest, plan.layout.lineOf(plan.layout.indexOf({1, 0, 1}), North).distanceTo(place));
		REQUIRE(!hitsWall(plan.layout, place, kFlyBody));
	}
	CHECK(place[0] > 2.6); // ha rodeado el pico
	CHECK(closest < kFlyBody.side + 0.02);
}

TEST_CASE("Los disparos dan en la pared donde se ve") {
	Blueprint plan = createRoom();
	const auto rangeNorth = [&] {
		Session session(plan);
		return session.position()[2] - 1;
	};
	const double straight = rangeNorth();
	setBend(plan.layout, 1, 1, {0, kMostBend});
	setBend(plan.layout, 2, 1, {0, kMostBend});
	const Maze& maze = plan.layout;
	CHECK(straight == doctest::Approx(0.5));
	CHECK(maze.reachTo(maze.start, North, centerOf(maze.cellOf(maze.start)), {0, 0, -1}) == doctest::Approx(0.2));
	CHECK(maze.reachTo(maze.start, North, centerOf(maze.cellOf(maze.start)), {0, 0, 1}) > 1e9); // hacia el otro lado, nunca
	CHECK(spotAhead(plan, centerOf(maze.cellOf(maze.start)), {0, 0, -1}) == Spot{maze.start, North});
	CHECK(spotAhead(plan, centerOf(maze.cellOf(maze.start)), {1, 0, 0}) == Spot{maze.indexOf({4, 0, 1}), East});
}

TEST_CASE("Los laberintos torcidos se acaban igual, andando y volando") {
	for (int number = 0; number < 6; ++number) {
		CAPTURE(number);
		Level level = createLevel(number, number % 2 == 0);
		level.doors = 1;
		level.fountains = 1;
		level.ponds = level.gravity ? 1 : 0;
		const Blueprint plan = createBlueprint(level);
		CHECK(countBends(plan.layout) > 0);
		const std::vector<Problem> problems = checkBlueprint(plan);
		CHECK(std::none_of(problems.begin(), problems.end(), [](const Problem& problem) { return problem.isSerious; }));
		Session session(plan);
		Cheats cheats;
		cheats.set(Cheat::Flight, true);
		session.setCheats(cheats);
		while (!session.isFinished() && session.seconds() < 400) {
			session.step({}, kStepSeconds);
			REQUIRE(!hitsWall(session.walls(), session.position(), kFlyBody));
		}
		CHECK(session.isFinished());

		level.doors = 0;
		Session other(createBlueprint(level));
		Bot bot(other);
		CHECK(bot.goTo(other.maze().exit));
		CHECK(other.isFinished());
	}
}

TEST_CASE("Los vigilantes y los demás personajes siguen su camino entre paredes torcidas") {
	for (int number = 0; number < 6; ++number) {
		CAPTURE(number);
		Level level;
		level.id = level.seed = "ronda" + std::to_string(number);
		level.size = 6;
		level.gravity = number % 2 == 0;
		level.guards = 3;
		level.bends = kMaxBends;
		Session session(level);
		REQUIRE(countBends(session.layout()) > 0);
		std::vector<std::set<int>> guarded(session.guards().size());
		std::vector<std::set<int>> walked(session.characters().size());
		for (int frame = 0; frame < 120 * 40; ++frame) {
			session.step({0.0001, 0, false, false}, 1.0 / 120); // sin salir del inicio, donde no lo persigue nadie
			for (std::size_t i = 0; i < guarded.size(); ++i) {
				guarded[i].insert(session.maze().indexAt(session.guards()[i].position()));
			}
			for (std::size_t i = 0; i < walked.size(); ++i) {
				walked[i].insert(session.maze().indexAt(session.characters()[i].position()));
			}
		}
		for (const std::set<int>& cells : guarded) {
			CHECK(cells.size() >= 4);
		}
		for (const std::set<int>& cells : walked) {
			CHECK(cells.size() >= 2);
		}
	}
}

TEST_CASE("Una sala se redondea, y un zigzag se queda en diagonal") {
	Blueprint plan = createRoom();
	Maze& maze = plan.layout;
	roundRoom(plan, maze.indexOf({1, 0, 1}), maze.indexOf({4, 0, 3}));
	CHECK(countBends(maze) >= 10);
	const auto reach = [&](int x, int z) { // 1 en el óvalo que cabe en ella
		const Vec3 corner = maze.cornerAt(x, z);
		return std::hypot((corner[0] - 3) / 2, (corner[2] - 2.5) / 1.5);
	};
	CHECK(reach(1, 1) < 1.3); // era 1,41
	CHECK(reach(3, 1) > 1.1); // y esta, 1
	CHECK(fitsBend(plan, 1, 1, maze.bendAt(1, 1)));
	dropBends(plan);
	CHECK(countBends(maze) >= 10); // todas valían

	// Una columna en medio se queda como estaba, y no estropea el óvalo.
	Blueprint hall = createEmptyBlueprint({7, 1, 7});
	const auto isFloor = [](int x, int z) { return x >= 1 && z >= 1 && x <= 5 && z <= 5 && (x != 3 || z != 3); };
	for (int z = 1; z <= 5; ++z) {
		for (int x = 1; x <= 5; ++x) {
			for (const int direction : {East, South}) {
				const int nextX = x + (direction == East ? 1 : 0);
				const int nextZ = z + (direction == South ? 1 : 0);
				if (isFloor(x, z) && isFloor(nextX, nextZ)) {
					setLink(hall.layout, hall.layout.indexOf({x, 0, z}), direction, true);
				}
			}
		}
	}
	roundRoom(hall, hall.layout.indexOf({1, 0, 1}), hall.layout.indexOf({5, 0, 5}));
	CHECK(countBends(hall.layout) >= 16);
	for (const auto& [x, z] : {std::pair{3, 3}, {4, 3}, {3, 4}, {4, 4}}) {
		CHECK(hall.layout.bendAt(x, z) == Bend{});
	}

	Blueprint steps = createEmptyBlueprint({6, 1, 6});
	for (int i = 0; i < 4; ++i) { // baja hacia el sureste, a escalones
		setLink(steps.layout, steps.layout.indexOf({i, 0, i}), East, true);
		setLink(steps.layout, steps.layout.indexOf({i + 1, 0, i}), South, true);
	}
	alignCorners(steps, {1.5, 0, 1}, {4.5, 0, 4});
	for (int i = 1; i < 4; ++i) { // las dos filas de esquinas de arriba, en la línea x - z = 0,5
		for (const Vec3& corner : {steps.layout.cornerAt(i + 1, i), steps.layout.cornerAt(i + 1, i + 1)}) {
			CHECK(corner[0] - corner[2] == doctest::Approx(0.5).epsilon(0.06));
		}
	}
}

TEST_CASE("Las esquinas van y vuelven en el texto") {
	for (int number = 0; number < 4; ++number) {
		const Blueprint plan = createBlueprint(createLevel(number, true));
		std::string error;
		const auto read = readBlueprint(writeBlueprint(plan), error);
		REQUIRE(read);
		CHECK(read->layout == plan.layout);
	}
	Blueprint plan = createRoom();
	CHECK(writeBlueprint(plan).find("corners") == std::string::npos); // sin ninguna, el fichero es el de siempre
	setBend(plan.layout, 2, 1, {-3, 5});
	const std::string text = writeBlueprint(plan);
	CHECK(text.find(".. .. jr .. .. .. ..\n") != std::string::npos);
	std::string error;
	REQUIRE(readBlueprint(text, error));
	CHECK(*readBlueprint(text, error) == plan);

	const auto fails = [&](const std::string& from, const std::string& to, const std::string& message) {
		std::string changed = text;
		changed.replace(changed.find(from), from.size(), to);
		error.clear();
		CHECK_FALSE(readBlueprint(changed, error));
		CHECK(error.find(message) != std::string::npos);
	};
	fails(".. .. jr ..", ".. jr ..", "two letters");
	fails(".. .. jr ..", ".. .. jz ..", "two letters");
	fails(".. .. jr ..", ".. .. jr .. ..", "two letters");
	fails(".. .. jr .. .. .. ..\n", "", "a row for each line");
	fails("corners\n.. ..", "corners\nam ..", "corner 1 of this row");
}

TEST_CASE("En el editor se arrastra una esquina, se redondea una sala y se pone una fila en línea") {
	Editor editor(createRoom());
	const Maze& maze = editor.blueprint().layout;
	const auto spotAt = [&](double x, double z) { return Spot{maze.indexOf({std::min(5, static_cast<int>(x)), 0, std::min(4, static_cast<int>(z))}), -1, {x, 0, z}}; };
	editor.tool = Tool::Corner;
	CHECK_FALSE(editor.usesSides());
	editor.press(spotAt(2.1, 1.1), false);
	editor.drag(spotAt(2.0, 1.2));
	editor.drag(spotAt(1.9, 1.6)); // más lejos de lo que puede ir
	editor.release();
	CHECK(maze.bendAt(2, 1) == Bend{-4, kMostBend});
	CHECK(countBends(maze) == 1);

	SUBCASE("se deshace de una vez, y el botón derecho la devuelve") {
		const int cell = editor.undo();
		CHECK(countBends(maze) == 0);
		CHECK(cell == maze.indexOf({2, 0, 1}));
		editor.redo();
		CHECK(countBends(maze) == 1);
		editor.press(spotAt(1.95, 1.25), true);
		editor.release();
		CHECK(maze.bends.empty());
	}
	SUBCASE("una puerta la endereza") {
		editor.tool = Tool::Lock;
		editor.lock = kNoColor;
		editor.press({maze.indexOf({2, 0, 1}), East}, false); // en un paso
		editor.release();
		CHECK(editor.blueprint().hasDoor(maze.indexOf({2, 0, 1}), East));
		CHECK(countBends(maze) == 1); // esa no es de la suya
		editor.press({maze.indexOf({1, 0, 1}), East}, false);
		editor.release();
		CHECK(countBends(maze) == 0);
	}
	SUBCASE("la sala entera") {
		editor.corner = CornerOption::Round;
		editor.press(spotAt(1.5, 1.5), false);
		CHECK(editor.roundArea());
		editor.drag(spotAt(4.5, 3.5));
		CHECK(editor.roundArea()->width == 4);
		editor.release();
		CHECK_FALSE(editor.roundArea());
		CHECK(countBends(maze) >= 10);
	}
	SUBCASE("y en línea") {
		editor.corner = CornerOption::Align;
		editor.press(spotAt(1.1, 1.4), false);
		editor.drag(spotAt(4.9, 1.4));
		REQUIRE(editor.guide());
		CHECK(editor.guide()->from == Vec3{1, 0, 1.5}); // de medio en medio paso
		editor.drag(spotAt(4.9, 1.1));
		editor.release();
		CHECK(countBends(maze) > 0);
	}
	SUBCASE("al cambiar las medidas, las que caben siguen") {
		editor.resize({7, 1, 6});
		CHECK(maze.bendAt(2, 1) == Bend{-4, kMostBend});
		editor.press(spotAt(3, 2), false);
		editor.drag(spotAt(3.2, 2.2));
		editor.release();
		CHECK(countBends(maze) == 2);
		editor.resize({3, 1, 2}); // esa está ahora en el borde, y no puede salirse
		CHECK(countBends(maze) == 1);
		CHECK(maze.bendAt(2, 1) == Bend{-4, kMostBend});
	}
	SUBCASE("la tecla pasa a la siguiente opción") {
		editor.chooseNextOption();
		CHECK(editor.corner == CornerOption::Round);
		editor.chooseNextOption(-1);
		CHECK(editor.corner == CornerOption::Move);
	}
}

TEST_CASE("Al copiar un trozo van sus esquinas, y se giran con él") {
	Blueprint plan = createRoom();
	setBend(plan.layout, 2, 2, {5, -2});
	const Blueprint block = copyBlock(plan, {{1, 0, 1}, 2, 2}); // en medio del trozo: la esquina 1, 1
	CHECK(block.layout.bendAt(1, 1) == Bend{5, -2});
	CHECK(countBends(block.layout) == 1);
	CHECK(mirrorBlock(block).layout.bendAt(1, 1) == Bend{-5, -2});
	CHECK(turnBlock(block).layout.bendAt(1, 1) == Bend{2, 5}); // el este pasa al sur, y el norte, al este
	Blueprint turned = block;
	for (int i = 0; i < 4; ++i) {
		turned = turnBlock(turned);
	}
	CHECK(turned == block);

	Blueprint other = createRoom();
	setBend(other.layout, 4, 2, {1, 1});
	pasteBlock(other, block, {3, 0, 1});
	CHECK(other.layout.bendAt(4, 2) == Bend{5, -2});
	pasteBlock(other, copyBlock(createRoom(), {{1, 0, 1}, 2, 2}), {3, 0, 1}); // uno recto la endereza
	CHECK(other.layout.bends.empty());
}

TEST_CASE("El laberinto al azar guarda si tiene las paredes torcidas") {
	Progress progress;
	CHECK(progress.freeMaze.bends == 0); // hay que pedirlo
	progress.freeMaze.bends = kMaxBends;
	CHECK(Progress::fromText(progress.toText()).freeMaze.bends == kMaxBends);
	for (int bends = 1; bends <= kMaxBends; ++bends) { // con más, más torcidas
		const Maze maze = createBlueprint(createLevel(1, false, bends)).layout;
		int most = 0;
		for (const Bend& bend : maze.bends) {
			most = std::max({most, std::abs(bend.x), std::abs(bend.z)});
		}
		CHECK(most <= kMostBend * bends / kMaxBends + 1);
		CHECK(most > kMostBend * bends / kMaxBends / 2);
	}
}
