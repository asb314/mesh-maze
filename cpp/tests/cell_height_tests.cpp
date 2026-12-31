// La altura de cada celda: suelos a uno, dos o tres escalones, y techos que bajan otros tantos. Con tres entre los dos, hay que agacharse.
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/ceiling_shape.h"
#include "core/cell_height.h"
#include "core/discovery.h"
#include "core/hall.h"
#include "core/low_passage.h"
#include "core/outdoors.h"
#include "core/pilot.h"
#include "core/raised_floor.h"
#include "core/session.h"
#include "core/weapon.h"
#include "editor/block.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo hacia el este, con lo que sube el suelo y lo que baja el techo de cada celda.
Blueprint createCorridor(const std::string& raises, const std::string& drops) {
	const int length = static_cast<int>(raises.size());
	Blueprint plan = createEmptyBlueprint({length, 1, 3});
	plan.gravity = true;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	for (int cell = 0; cell < length; ++cell) {
		if (cell + 1 < length) {
			setLink(plan.layout, cell, East, true);
		}
		setRaise(plan.layout, cell, raises[cell] - '0');
		setDrop(plan.layout, cell, drops[cell] - '0');
	}
	plan.layout.start = 0;
	plan.layout.exit = length - 1;
	return plan;
}

// Hacia el este, y sin meter nunca la cabeza en el techo. Los pies, sí: al subir un escalón van por detrás.
void play(Session& session, double seconds, const PlayerInput& input) {
	session.turn(std::numbers::pi / 2 - session.look().yaw, -session.look().pitch);
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step(input, kFrame);
		Body body = session.walker().body();
		body.below = 0;
		REQUIRE_FALSE(hitsWall(session.walls(), session.position(), body));
	}
}

constexpr PlayerInput kWalk = {1, 0, false, false};
constexpr PlayerInput kJump = {1, 0, true, false};
constexpr PlayerInput kCrawl = {1, 0, false, true};

// ¿Está todo en su sitio y se puede pasar por todas partes?
bool isSettled(const Blueprint& plan) {
	for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
		const int raise = plan.layout.raiseAt(cell);
		const int drop = plan.layout.dropAt(cell);
		if ((raise > 0 && !fitsRaise(plan, cell, raise)) || (drop > 0 && !fitsDrop(plan, cell, drop)) || !hasOpenWays(plan, cell)) {
			return false;
		}
	}
	return true;
}

// Sigue la flecha andando, saltando y agachándose donde haga falta.
bool walksToExit(const Blueprint& plan) {
	Session session(plan);
	Cheats cheats;
	cheats.set(Cheat::Arrow, true);
	cheats.set(Cheat::God, true);
	session.setCheats(cheats);
	const double limit = 60 + 5.0 * session.maze().cellCount();
	while (!session.isFinished() && session.seconds() < limit) {
		const std::vector<int> way = session.hintPath();
		const Vec3 aim = pointAlong(session, way);
		if (way.size() == 1 && session.leverHere() >= 0) {
			session.push();
		}
		const bool isFlat = std::hypot(aim[0], aim[2]) > 0.2;
		if (isFlat) {
			session.turn(std::atan2(aim[0], -aim[2]) - session.look().yaw, -session.look().pitch);
		}
		const bool isLow = way.size() > 1 && session.walls().needsCrouch(session.currentCell(), way[1]);
		session.step({isFlat ? 1.0 : 0.0, 0, aim[1] > 0.2, aim[1] < -0.2 || (isFlat && isLow)}, kFrame);
	}
	return session.isFinished();
}

} // namespace

TEST_CASE("Con el techo uno o dos escalones más bajo se pasa de pie; con tres, agachado") {
	const Blueprint plan = createCorridor("0000000", "0120300");
	CHECK(isSettled(plan));
	CHECK(checkBlueprint(plan).empty());
	CHECK(plan.layout.ceilingOf(1) == doctest::Approx(0.85));
	CHECK(plan.layout.ceilingOf(4) == doctest::Approx(0.55));
	Session session(plan);
	play(session, 6, kWalk);
	CHECK(session.currentCell() == 3); // de pie, da en el canto
	CHECK(session.isByLow());
	CHECK_FALSE(session.isCrouched());
	play(session, 1.1, kCrawl);
	REQUIRE(session.currentCell() == 4);
	CHECK_FALSE(session.isByLow());
	play(session, 0.5, {0, 0, false, false});
	CHECK(session.walker().crouch > 0.4); // dentro no cabe de pie
	play(session, 4, kWalk);
	CHECK(session.currentCell() == 6); // al salir se levanta solo
	CHECK_FALSE(session.isCrouched());
	CHECK(session.isFinished());
}

TEST_CASE("Al pie de una escalera de mano también se agacha uno, y arriba esa tecla lo baja") {
	Blueprint plan = createEmptyBlueprint({3, 2, 1});
	plan.gravity = true;
	setLink(plan.layout, 0, East, true);
	setLink(plan.layout, 1, East, true);
	setLink(plan.layout, 0, Up, true);
	plan.layout.start = plan.layout.neighborOf(0, Up);
	plan.layout.exit = 2;
	setDrop(plan.layout, 1, 3);
	REQUIRE(isSettled(plan));
	Session session(plan);
	const double hatch = kHatchCenter - 0.5;
	session.turn(std::atan2(hatch, -hatch) - session.look().yaw, -session.look().pitch);
	CHECK(session.canCrouch());
	bool hasClimbed = false;
	for (int frame = 0; frame < 300 && session.walker().feet() > 0.01; ++frame) { // hasta el borde de la trampilla, y abajo
		session.step({frame < 60 ? 1.0 : 0.0, 0, false, true}, kFrame);
		hasClimbed = hasClimbed || session.walker().climbing;
		CHECK((!session.walker().climbing || !session.canCrouch())); // agarrado, la tecla es para bajar
	}
	CHECK(hasClimbed);
	CHECK(session.currentCell() == 0);
	play(session, 0.5, {0, 0, false, true}); // sigue pulsándola
	CHECK(session.canCrouch());
	CHECK(session.isCrouched());
	play(session, 3, kCrawl);
	CHECK(session.isFinished());
	CHECK(walksToExit(plan));
}

TEST_CASE("Se sube de escalón en escalón, y arriba del todo hay que agacharse") {
	const Blueprint plan = createCorridor("01233210", "00000000");
	CHECK(isSettled(plan));
	Session session(plan);
	play(session, 5, kWalk);
	CHECK(session.currentCell() == 2);
	CHECK(session.walker().feet() == doctest::Approx(2 * kRaiseStep).epsilon(0.01));
	play(session, 2.5, kCrawl);
	CHECK(session.currentCell() >= 3);
	CHECK(session.walker().feet() == doctest::Approx(3 * kRaiseStep).epsilon(0.01));
	play(session, 6, kWalk);
	CHECK(session.isFinished());

	Session above(createCorridor("22", "00")); // dos seguidos, de pie
	CHECK_FALSE(above.isCrouched());
}

TEST_CASE("Un escalón debajo de un techo que ha bajado: solo agachado, y sin atravesarlo") {
	const Blueprint plan = createCorridor("0001000", "0002000");
	CHECK(isSettled(plan));
	Session session(plan);
	play(session, 4, kWalk);
	CHECK(session.currentCell() == 2);
	CHECK(session.walker().feet() < 0.02);
	play(session, 1.1, kCrawl);
	CHECK(session.currentCell() == 3);
	CHECK(session.walker().feet() == doctest::Approx(kRaiseStep).epsilon(0.02));
	play(session, 4, kWalk);
	CHECK(session.isFinished());
	// Y si entre los dos suman dos, de pie.
	Session tall(createCorridor("0001000", "0001000"));
	play(tall, 6, kWalk);
	CHECK(tall.isFinished());
}

TEST_CASE("Por dónde no se puede pasar, y qué se queda en menos") {
	CHECK_FALSE(isSettled(createCorridor("0003000", "0000000"))); // tres escalones de una vez
	CHECK_FALSE(isSettled(createCorridor("0002000", "0010000"))); // no hay sitio para saltar
	CHECK_FALSE(isSettled(createCorridor("0002000", "0002000")));
	CHECK_FALSE(isSettled(createCorridor("0012100", "0000200"))); // un hueco de un escalón
	CHECK(isSettled(createCorridor("0020200", "0000000")));

	const auto settle = [](const std::string& raises, const std::string& drops) {
		Blueprint plan = createCorridor(raises, drops);
		settleHeights(plan);
		CHECK(isSettled(plan));
		std::string text;
		for (int cell = 0; cell < static_cast<int>(raises.size()); ++cell) {
			text += static_cast<char>('0' + plan.layout.raiseAt(cell));
			text += static_cast<char>('0' + plan.layout.dropAt(cell));
			text += ' ';
		}
		return text;
	};
	CHECK(settle("00300", "00000") == "00 00 20 00 00 "); // baja el más alto, solo lo que hace falta
	CHECK(settle("00100", "00300") == "00 00 12 00 00 "); // y el techo, antes que el suelo
	CHECK(settle("01310", "00000") == "00 10 20 10 00 "); // a tres solo se llega agachado: desde dos
	CHECK(settle("01232", "00000") == "00 10 20 30 20 ");
	CHECK(settle("0123", "0000") == "00 10 20 20 "); // y la salida no puede estar en un sitio así
}

TEST_CASE("Donde hay que agacharse no caben ni las cosas, ni la salida, ni un vigilante grande") {
	Blueprint plan = createCorridor("0000000", "0000000");
	CHECK(fitsDrop(plan, 3, 3));
	CHECK_FALSE(fitsDrop(plan, 6, 3)); // la salida
	CHECK(fitsDrop(plan, 6, 2));
	plan.items = {{ItemKind::Medikit, 3}};
	CHECK_FALSE(fitsDrop(plan, 3, 3));
	CHECK(fitsDrop(plan, 3, 2));
	plan.items = {{ItemKind::Camera, 3}};
	CHECK_FALSE(fitsDrop(plan, 3, 1));
	plan.items.clear();
	plan.guards = {{3, Patrol::Still, {}}};
	CHECK_FALSE(fitsDrop(plan, 3, 3));
	plan.guards[0].kind = GuardKind::Spider;
	CHECK(fitsDrop(plan, 3, 3));
	plan.guards.clear();
	plan.crystals = {3}; // un cristal, sí: se coge agachado
	CHECK(fitsDrop(plan, 3, 3));
	setDrop(plan.layout, 3, 3);
	CHECK(middleOf(plan.layout, 3)[1] < 0.3);
	plan.gravity = false;
	CHECK_FALSE(fitsDrop(plan, 3, 1));
	plan.gravity = true;
	plan.materials[2] = Material::OpenAir;
	CHECK_FALSE(fitsDrop(plan, 2, 1));
	plan.waters[4] = Water::Deep;
	CHECK_FALSE(fitsDrop(plan, 4, 1));
	plan.waters[4] = Water::Pond;
	CHECK(fitsDrop(plan, 4, 1));
	plan.windows = {{5, North}};
	CHECK(fitsDrop(plan, 5, 1));
	CHECK_FALSE(fitsDrop(plan, 5, 2)); // la taparía
	CHECK(fitsRaise(plan, 5, 2));
	CHECK_FALSE(fitsRaise(plan, 5, 3));

	// Los vigilantes no pasan por ahí, y las arañas, sí.
	Blueprint guarded = createCorridor("0000000", "0002000");
	setRaise(guarded.layout, 2, 1); // entre las dos, tres escalones
	REQUIRE(isSettled(guarded));
	guarded.guards = {{4, Patrol::Random, {}}};
	CHECK_FALSE(patrolZone(guarded, guarded.guards[0])[1]);
	Maze roads = guarded.layout;
	closeLows(roads, guarded);
	CHECK(findPath(roads, 4, 1).empty());
	CHECK_FALSE(findPath(roads, 6, 3).empty());
	guarded.guards = {{2, Patrol::Route, {2, 3}}}; // y si su ronda pasa, no se puede poner
	CHECK_FALSE(isSettled(guarded));
}

TEST_CASE("En una sala alta, de pie sobre un suelo a tres escalones, se está en su celda") {
	Blueprint plan = createEmptyBlueprint({5, 2, 1});
	plan.gravity = true;
	Maze& maze = plan.layout;
	for (int x = 0; x < 4; ++x) {
		setLink(maze, maze.indexOf({x, 0, 0}), East, true);
	}
	for (int x = 0; x < 5; ++x) {
		setHall(maze, maze.indexOf({x, 1, 0}), true);
	}
	maze.start = maze.indexOf({0, 0, 0});
	maze.exit = maze.indexOf({4, 0, 0});
	const int top = maze.indexOf({2, 0, 0});
	plan.items = {{ItemKind::Medikit, top}};
	setRaise(maze, maze.indexOf({1, 0, 0}), 1);
	setRaise(maze, top, 3);
	setRaise(maze, maze.indexOf({3, 0, 0}), 2);
	CHECK(isSettled(plan)); // hay sitio para saltar, y para las cosas
	CHECK_FALSE(maze.needsCrouch(top));
	Session session(plan);
	play(session, 1.2, kWalk);
	CHECK(session.currentCell() == maze.indexOf({1, 0, 0}));
	play(session, 0.7, kJump);
	play(session, 0.15, {0, 0, false, false});
	CHECK(session.walker().feet() == doctest::Approx(3 * kRaiseStep).epsilon(0.01));
	CHECK(session.position()[1] >= 1); // los ojos ya asoman por encima
	CHECK(session.currentCell() == top);
	CHECK_FALSE(session.isCrouched());
	play(session, 3, kWalk);
	CHECK(session.isFinished());
	CHECK(walksToExit(plan));
}

TEST_CASE("Un techo más bajo para las balas y la vista, y a quien vuela") {
	const Blueprint plan = createCorridor("0000000", "0003000");
	const Session session(plan);
	const Maze& walls = session.walls();
	CHECK(traceShot(walls, true, {1.5, 0.7, 0.5}, {1, 0, 0}, {}).position[0] < 3.01); // da en el canto
	CHECK(traceShot(walls, true, {1.5, 0.5, 0.5}, {1, 0, 0}, {}).position[0] > 6.9);
	const double slant = std::sqrt(0.5);
	CHECK(traceShot(walls, true, {3.1, 0.3, 0.5}, {slant, slant, 0}, {}).position[1] == doctest::Approx(0.54).epsilon(0.05));
	CHECK(isInSight(walls, true, {1.5, 0.5, 0.5}, {5.5, 0.5, 0.5}));
	CHECK_FALSE(isInSight(walls, true, {1.5, 0.7, 0.5}, {5.5, 0.7, 0.5}));
	CHECK(hitsWall(walls, {3.5, 0.5, 0.5}, kFlyBody));
	CHECK_FALSE(hitsWall(walls, {3.5, 0.35, 0.5}, kFlyBody));
}

TEST_CASE("Se dibuja el techo a su altura, y sus cantos hasta el de al lado") {
	const std::vector<Panel> panels = listDropPanels(createCorridor("00000", "01300").layout, {});
	REQUIRE(panels.size() == 5); // dos techos y tres cantos
	const auto heightOf = [](const Panel& panel) { return std::pair{panel.from[panel.axis == 0 ? 0 : 1], panel.to[panel.axis == 0 ? 0 : 1]}; };
	CHECK(panels[0].shift == doctest::Approx(-kRaiseStep));
	CHECK(heightOf(panels[1]).first == doctest::Approx(0.85));
	CHECK(heightOf(panels[1]).second == doctest::Approx(1));
	CHECK(panels[2].shift == doctest::Approx(-3 * kRaiseStep));
	const auto shortEdge = std::count_if(panels.begin(), panels.end(), [&](const Panel& panel) { return panel.axis == 0 && std::abs(heightOf(panel).second - 0.85) < 1e-9; });
	CHECK(shortEdge == 1); // el que da al que solo ha bajado uno
	CHECK(listDropPanels(createCorridor("000", "000").layout, {}).empty());
}

TEST_CASE("Las alturas van en el fichero, con su bloque") {
	const Blueprint plan = createCorridor("0123200", "0100030");
	REQUIRE_FALSE(isSettled(plan));
	Blueprint good = createCorridor("0122200", "0100030");
	settleHeights(good);
	const std::string text = writeBlueprint(good);
	CHECK(text.find("\nlowered 1\n") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->layout == good.layout);
	CHECK(writeBlueprint(*read) == text);
	CHECK(writeBlueprint(createCorridor("0120000", "0000000")).find("lowered") == std::string::npos);
	CHECK_FALSE(readBlueprint(writeBlueprint(plan), error)); // por ahí no se pasa
	CHECK(error.find("get through") != std::string::npos);
	Blueprint busy = createCorridor("0000000", "0003000");
	busy.items = {{ItemKind::Medikit, 3}};
	CHECK_FALSE(readBlueprint(writeBlueprint(busy), error));
	CHECK(error.find("no room") != std::string::npos);
}

TEST_CASE("El editor sube suelos y baja techos hasta donde quepan, y los copia") {
	Editor editor(createCorridor("0000000", "0000000"));
	const Maze& maze = editor.blueprint().layout;
	const auto click = [&](int way, int cell, bool isErasing = false) {
		editor.tool = Tool::Hatch;
		editor.way = way;
		editor.press({cell, -1}, isErasing);
		editor.release();
	};
	click(kDropWay + 2, 3);
	CHECK(maze.dropAt(3) == 3);
	click(kRaiseWay + 2, 3); // lo último que se pone manda: el suelo sube, y el techo se quita
	CHECK(maze.raiseAt(3) == 2); // pero a tres de una vez no se sube
	CHECK(maze.dropAt(3) == 0);
	click(kRaiseWay + 1, 2);
	click(kRaiseWay + 2, 3);
	CHECK(maze.raiseAt(3) == 2); // y hay que poder bajar por el otro lado
	click(kRaiseWay + 1, 4);
	click(kRaiseWay + 2, 3);
	CHECK(maze.raiseAt(3) == 3);
	CHECK(editor.undo() >= 0);
	CHECK(maze.raiseAt(3) == 2);
	editor.redo();
	click(kRaiseWay, 4, true); // al quitar el de al lado, este baja
	CHECK(maze.raiseAt(4) == 0);
	CHECK(maze.raiseAt(3) == 2);
	click(kDropWay, 5);
	const Blueprint block = copyBlock(editor.blueprint(), {{3, 0, 0}, 3, 1});
	Blueprint pasted = createCorridor("0000000", "0000000");
	pasteBlock(pasted, block, {1, 0, 0});
	CHECK(pasted.layout.raiseAt(1) == 2);
	CHECK(pasted.layout.dropAt(3) == 1);
	editor.resize({8, 1, 4});
	CHECK(maze.dropAt(maze.indexOf({5, 0, 0})) == 1);
	editor.setGravity(false);
	CHECK(maze.raises.empty());
	CHECK(maze.drops.empty());
}

TEST_CASE("Bajo un techo más bajo solo hay lo que cabe, y no hay ni vigas ni bóvedas") {
	Blueprint plan = createCorridor("0000000", "0120000");
	const auto fits = [&](PropKind kind, int cell) { return fitsProp(plan.layout, {kind, cell, fixedWallOf(kind) >= 0 ? fixedWallOf(kind) : North, 0}); };
	CHECK(fits(PropKind::Lamp, 1));
	CHECK_FALSE(fits(PropKind::Lamp, 2));
	CHECK(fits(PropKind::Barrel, 2));
	CHECK_FALSE(fits(PropKind::Banner, 1));
	CHECK(fits(PropKind::Banner, 3));
	CHECK(fits(PropKind::Sconce, 1));
	CHECK_FALSE(fits(PropKind::Sconce, 2));
	CHECK_FALSE(fitsCeilingShape(plan, 1));
	CHECK(fitsCeilingShape(plan, 3));
	for (CeilingShape& shape : plan.ceilings) {
		shape = CeilingShape::Arches;
	}
	plan.ceilings[1] = plan.ceilings[2] = CeilingShape::Flat;
	const CeilingPlan ceilings(plan);
	for (const CeilingArch& arch : ceilings.listArches()) {
		CHECK(plan.layout.dropAt(arch.cell) == plan.layout.dropAt(plan.layout.neighborOf(arch.cell, arch.direction)));
	}
}

TEST_CASE("Al azar, los suelos y los techos cambian y se sigue llegando a todas partes") {
	Level level;
	level.gravity = true;
	level.size = 5;
	level.doors = 1;
	level.guards = 2;
	int raised = 0;
	int lowered = 0;
	int tight = 0;
	for (int number = 0; number < 40; ++number) {
		CAPTURE(number);
		level.id = level.seed = "alturas" + std::to_string(number);
		level.heights = 0;
		const Blueprint flat = createBlueprint(level);
		CHECK(flat.layout.raises.empty());
		CHECK(flat.layout.drops.empty());
		for (level.heights = 1; level.heights <= kMaxHeights; ++level.heights) {
			CAPTURE(level.heights);
			level.bends = number % 4 == 0 ? kMaxBends : 0;
			const Blueprint plan = createBlueprint(level);
			CHECK(isSettled(plan));
			CHECK(plan.layout.links == flat.layout.links);
			std::string error;
			const std::optional<Blueprint> read = readBlueprint(writeBlueprint(plan), error);
			REQUIRE_MESSAGE(read, error);
			CHECK(read->layout == plan.layout);
			for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
				raised += plan.layout.raiseAt(cell) > 0 ? 1 : 0;
				lowered += plan.layout.dropAt(cell) > 0 ? 1 : 0;
				tight += plan.layout.needsCrouch(cell) ? 1 : 0;
				CHECK((level.heights > 1 || !plan.layout.needsCrouch(cell)));
			}
			if (number < 20) {
				CHECK(walksToExit(plan));
			}
		}
	}
	CHECK(raised > 200);
	CHECK(lowered > 200);
	CHECK(tight > 20);
}
