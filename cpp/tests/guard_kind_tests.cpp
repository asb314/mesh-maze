// Las clases de vigilante que no son la normal ni la araña: los tiradores y los cazadores.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto con el inicio en una punta, la salida en la otra y un vigilante quieto en `guard`.
Blueprint createCorridor(int length, int guard, GuardKind kind) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	plan.layout.exit = length - 1;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	plan.guards = {{guard, Patrol::Still, {}, kind}};
	return plan;
}

void play(Session& session, double seconds, const PlayerInput& input = {0.001, 0, false, false}) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step(input, kFrame);
	}
}

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

// Deja al jugador en la segunda celda, a cuatro del tirador, que ya lo ha visto.
void enterView(Session& session) {
	REQUIRE(Bot(session).goTo(1));
	play(session, 0.05);
	REQUIRE(session.isChased());
	session.takeEvents();
}

} // namespace

TEST_CASE("Un tirador se para, apunta y lanza una bola de fuego que quita un corazón") {
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Blueprint plan = createCorridor(8, 5, GuardKind::Shooter);
		plan.gravity = gravity;
		Session session(plan);
		CHECK(session.hasHearts());
		enterView(session);
		const Vec3 post = session.guards()[0].position();
		play(session, 0.9); // la sorpresa y apuntar
		CHECK(session.guards()[0].isAiming());
		CHECK(session.fireballs().empty());
		CHECK(session.guards()[0].position() == post); // quieto
		play(session, 0.5);
		REQUIRE(session.fireballs().size() == 1);
		CHECK(countEvents(session, GameEvent::FireballThrown) == 1);
		CHECK_FALSE(session.guards()[0].isAiming());
		CHECK(session.hearts() == kHearts);
		play(session, 1.5);
		CHECK(countEvents(session, GameEvent::Scorched) == 1);
		CHECK(session.hearts() == kHearts - 1);
		CHECK(session.timesCaught() == 0);
	}
}

TEST_CASE("Una bola de fuego se esquiva apartándose, y revienta contra la pared") {
	// A un lado del pasillo y, volando, también hacia arriba o hacia abajo.
	for (const PlayerInput& aside : {PlayerInput{0, 1, false, false}, PlayerInput{0, 0, true, false}, PlayerInput{0, 0, false, true}}) {
		CAPTURE(aside.up);
		CAPTURE(aside.down);
		Session session(createCorridor(8, 5, GuardKind::Shooter));
		enterView(session);
		while (session.fireballs().empty()) {
			session.step({0.001, 0, false, false}, kFrame);
		}
		play(session, 0.25, aside);
		session.takeEvents();
		play(session, 2);
		CHECK(session.hearts() == kHearts);
		CHECK(countEvents(session, GameEvent::FireballBurst) == 1);
	}
}

TEST_CASE("Con tres bolas de fuego se vuelve al principio; en el inicio y con el truco no hacen nada") {
	Session session(createCorridor(8, 5, GuardKind::Shooter));
	const auto stand = [&] { // en la segunda celda, en medio de la línea
		while (session.timesCaught() == 0 && session.seconds() < 60) {
			REQUIRE(Bot(session).goTo(1));
			play(session, 0.2);
		}
	};
	stand();
	CHECK(session.timesCaught() == 1);
	CHECK(session.currentCell() == session.maze().start);
	CHECK(session.hearts() == kHearts);
	CHECK(session.fireballs().empty());

	Session safe(createCorridor(8, 5, GuardKind::Shooter));
	enterView(safe);
	while (safe.fireballs().empty()) {
		safe.step({0.001, 0, false, false}, kFrame);
	}
	REQUIRE(Bot(safe).goTo(0)); // de vuelta al inicio
	play(safe, 3);
	CHECK(safe.hearts() == kHearts);

	Session cheated(createCorridor(8, 5, GuardKind::Shooter));
	Cheats cheats;
	cheats.set(Cheat::God, true);
	cheated.setCheats(cheats);
	enterView(cheated);
	play(cheated, 5);
	CHECK(cheated.hearts() == kHearts);
	CHECK(cheated.timesCaught() == 0);
}

TEST_CASE("Darle a un tirador mientras apunta le estropea el tiro, y de cerca no dispara") {
	Blueprint plan = createCorridor(8, 5, GuardKind::Shooter);
	plan.items = {{ItemKind::Pistol, 0}};
	Session session(plan);
	enterView(session);
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	while (!session.guards()[0].isAiming()) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	play(session, 0.3);
	session.step({0.001, 0, false, false, true}, kFrame);
	CHECK(session.guards()[0].isInPain());
	CHECK_FALSE(session.guards()[0].isAiming());
	CHECK(session.fireballs().empty());

	Guard guard(plan.layout, 5, {5}, "prueba", false, GuardKind::Shooter);
	for (int i = 0; i < 100; ++i) {
		guard.step(plan.layout, plan.layout, false, centerOf(plan.layout.cellOf(4)), kFrame);
		CHECK_FALSE(guard.isAiming()); // va a por él
	}
}

TEST_CASE("Una bola de fuego rompe el vidrio y sigue, enciende un barril y no atraviesa una puerta cerrada") {
	// La ventana, entre la tercera celda y la cuarta: no hay paso, pero se ve.
	Blueprint plan = createCorridor(8, 5, GuardKind::Shooter);
	setLink(plan.layout, 2, East, false);
	plan.windows = {windowAt(plan.layout, 2, East, true)};
	Session glass(plan);
	enterView(glass);
	play(glass, 3);
	CHECK(glass.windows()[0].glass == Window::Glass::Broken);
	CHECK(glass.hearts() == kHearts - 1);

	plan = createCorridor(8, 5, GuardKind::Shooter);
	plan.doors = {doorAt(plan.layout, 2, East)};
	Session door(plan);
	REQUIRE(Bot(door).goTo(1));
	play(door, 4);
	CHECK(door.fireballs().empty()); // no lo ve

	// El jugador se arrima al lado del barril, que está detrás, y se aparta cuando la bola ya viene.
	plan = createCorridor(8, 5, GuardKind::Shooter);
	plan.items = {{ItemKind::Barrel, 1}};
	Session barrel(plan);
	REQUIRE(Bot(barrel).goTo(2));
	const Vec3 side = barrel.barrels()[0].position - centerOf(plan.layout.cellOf(1));
	const double toward = side[2] > 0 ? 1 : -1; // mirando al este, la derecha es el sur
	barrel.turn(std::numbers::pi / 2 - barrel.look().yaw, 0);
	play(barrel, 0.4, {0, toward, false, false});
	while (barrel.fireballs().empty()) {
		barrel.step({0.001, 0, false, false}, kFrame);
	}
	play(barrel, 0.4, {0, -toward, false, false});
	CHECK(barrel.hearts() == kHearts);
	play(barrel, 1.2);
	CHECK(barrel.barrels()[0].state != Barrel::State::Whole);
}

TEST_CASE("Un cazador va a esperar al jugador más adelante cuando otro lo persigue") {
	// Dos pasillos paralelos que se juntan en las puntas: el jugador va por el de arriba, con uno detrás, y el cazador,
	// que está en el de abajo, sale por delante.
	Blueprint plan = createEmptyBlueprint({10, 1, 3});
	Maze& maze = plan.layout;
	for (int x = 0; x < 9; ++x) {
		setLink(maze, maze.indexOf({x, 0, 0}), East, true);
		setLink(maze, maze.indexOf({x, 0, 2}), East, true);
	}
	for (const int x : {0, 5, 9}) {
		setLink(maze, maze.indexOf({x, 0, 0}), South, true);
		setLink(maze, maze.indexOf({x, 0, 1}), South, true);
	}
	maze.start = maze.indexOf({0, 0, 2});
	maze.exit = maze.indexOf({9, 0, 0});
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	const int den = maze.indexOf({6, 0, 2});
	plan.guards = {{maze.indexOf({3, 0, 0}), Patrol::Still}, {den, Patrol::Still, {}, GuardKind::Hunter}};
	for (const GuardKind kind : {GuardKind::Hunter, GuardKind::Plain}) {
		plan.guards[1].kind = kind;
		Session session(plan);
		REQUIRE(Bot(session).goTo(maze.indexOf({0, 0, 0}))); // aquí lo ve el primero
		play(session, 0.7);
		CHECK(session.guards()[0].isChasing());
		CHECK(session.guards()[1].isCutting() == (kind == GuardKind::Hunter));
		CHECK_FALSE(session.guards()[1].isSearching()); // no es que haya oído un disparo
		play(session, 0.6);
		CHECK((session.guards()[1].position() != centerOf(maze.cellOf(den))) == (kind == GuardKind::Hunter));
	}
}

TEST_CASE("Un cazador que ve al jugador va a por él, y si nadie lo persigue sigue con su ronda") {
	const Blueprint plan = createCorridor(9, 7, GuardKind::Hunter);
	Session session(plan);
	REQUIRE(Bot(session).goTo(1));
	play(session, 2);
	CHECK_FALSE(session.guards()[0].isCutting()); // de tan lejos no lo ve, y no hay nadie que lo avise
	CHECK(session.guards()[0].position() == centerOf(plan.layout.cellOf(7)));
	REQUIRE(Bot(session).goTo(3));
	play(session, 0.1);
	CHECK(session.guards()[0].isChasing());
	CHECK_FALSE(session.guards()[0].isCutting());
}

TEST_CASE("La clase de cada vigilante se guarda en el fichero y se elige en el editor") {
	Blueprint plan = createCorridor(8, 5, GuardKind::Shooter);
	plan.guards.push_back({7 + 8, Patrol::Random, {}, GuardKind::Hunter});
	setLink(plan.layout, 7, South, true);
	std::string error;
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("shooter 1: still") != std::string::npos);
	CHECK(text.find("hunter 2: random") != std::string::npos);
	const auto read = readBlueprint(text, error);
	INFO(error);
	REQUIRE(read);
	CHECK(read->guards == plan.guards);

	Editor editor(plan);
	editor.tool = Tool::Guard;
	editor.selectGuard(0);
	editor.setGuardKind(GuardKind::Hunter);
	CHECK(editor.blueprint().guards[0].kind == GuardKind::Hunter);
	editor.undo();
	CHECK(editor.blueprint().guards[0].kind == GuardKind::Shooter);
}

TEST_CASE("Al azar, los tiradores y los cazadores son algunos de los vigilantes, y el laberinto se puede terminar") {
	for (int number = 0; number < 24; ++number) {
		CAPTURE(number);
		Level level = {"libre", "", "", 6 + number % 2, "clases" + std::to_string(number), number % 2 == 0};
		level.guards = 1 + number % kMaxGuards;
		level.shooters = number % 4 % (level.guards + 1);
		level.hunters = level.guards - level.shooters;
		const Blueprint plan = createBlueprint(level);
		const auto count = [&](GuardKind kind) {
			return std::count_if(plan.guards.begin(), plan.guards.end(), [&](const GuardPlan& guard) { return guard.kind == kind; });
		};
		CHECK(count(GuardKind::Shooter) == level.shooters);
		CHECK(count(GuardKind::Hunter) == level.hunters);
		Session session(plan);
		REQUIRE(Bot(session).sneakTo(session.maze().exit));
	}
}
