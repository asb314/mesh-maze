#include "bot.h"
#include "core/ambush.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/trigger.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo de ocho celdas con una llave en la sexta. Debajo de la quinta, un vigilante detrás de una pared. La puerta de
// la llave da a la salida.
//     S . . . . a . A E
//             &
//             1
Blueprint createTrap(bool gravity) {
	Blueprint plan = createEmptyBlueprint({9, 1, 2});
	Maze& maze = plan.layout;
	maze.start = 0;
	maze.exit = 8;
	for (int x = 0; x < 8; ++x) {
		setLink(maze, x, East, true);
	}
	const int den = maze.indexOf({4, 0, 1});
	setLink(maze, 4, South, true);
	plan.doors = {doorAt(maze, 4, South, true, false, true)};
	plan.guards = {{den, Patrol::Still}};
	plan.locks[0] = {7, East, 5};
	plan.gravity = gravity;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

void play(Session& session, double seconds) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
}

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

} // namespace

TEST_CASE("Al coger la llave se abre la pared, y sale quien esperaba detrás") {
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Session session(createTrap(gravity));
		REQUIRE(session.secrets().size() == 1);
		const Secret& wall = session.secrets()[0];
		CHECK(wall.isAmbush);
		CHECK(wall.trigger == 5);
		CHECK(session.secretCount() == 0); // no es de los que hay que buscar
		CHECK_FALSE(session.layout().hasLink(4, South));

		// Pasar por delante no la abre, ni empujarla.
		REQUIRE(Bot(session).goTo(4));
		session.turn(std::numbers::pi - session.look().yaw, 0);
		session.takeEvents();
		session.push();
		CHECK(countEvents(session, GameEvent::WallPushed) == 1);
		play(session, 2);
		CHECK_FALSE(wall.isFound);
		CHECK(session.guards()[0].position() == centerOf(session.maze().cellOf(session.maze().indexOf({4, 0, 1}))));

		REQUIRE(Bot(session).goTo(5));
		play(session, 0.3);
		CHECK(session.locks()[0].hasKey);
		CHECK(wall.isFound);
		CHECK(countEvents(session, GameEvent::AmbushSprung) == 1);
		CHECK(session.foundSecrets() == 0);
		play(session, 1.2);
		CHECK(session.layout().hasLink(4, South));
		CHECK(session.guards()[0].isSearching());
		play(session, 4);
		CHECK(session.timesCaught() == 1);
		CHECK(session.locks()[0].hasKey); // la llave se conserva, y la pared sigue abierta
		CHECK(wall.isFound);
		REQUIRE(Bot(session).openDoors()); // hay que pasar corriendo por delante
		REQUIRE(Bot(session).sneakTo(session.maze().exit));
		CHECK(session.isFinished());
	}
}

TEST_CASE("La abre lo que tiene más cerca: una llave, una palanca, un cristal, un arma o el ídolo") {
	Blueprint plan = createTrap(false);
	const DoorPlan wall = plan.doors[0];
	CHECK(triggerOf(plan, wall) == 5);
	plan.crystals = {2}; // más lejos
	CHECK(triggerOf(plan, wall) == 5);
	plan.crystals = {3}; // igual de lejos: antes la llave
	CHECK(triggerOf(plan, wall) == 5);
	plan.items = {{ItemKind::Barrel, 4}, {ItemKind::Idol, 4}}; // un barril no se coge
	CHECK(triggerOf(plan, wall) == 4);
	plan.items = {{ItemKind::Pistol, 4}};
	CHECK(triggerOf(plan, wall) == 4);
	plan.items.clear();
	plan.crystals.clear();
	plan.locks[0] = {};
	CHECK(triggerOf(plan, wall) == -1);
	const std::vector<Problem> problems = checkBlueprint(plan);
	REQUIRE(problems.size() == 1);
	CHECK(problems[0].text.find("nothing to take") != std::string::npos);

	plan = createTrap(false);
	plan.locks[0].isLever = true;
	Session session(plan);
	REQUIRE(Bot(session).goTo(5));
	CHECK_FALSE(session.secrets()[0].isFound);
	session.push();
	CHECK(session.secrets()[0].isFound);
}

TEST_CASE("Lo que queda encerrado detrás de la pared no la abre, y sí la linterna o algo que esté lejos") {
	Blueprint plan = createTrap(false);
	const DoorPlan wall = plan.doors[0];
	const int den = plan.layout.indexOf({4, 0, 1});
	plan.crystals = {den};
	CHECK(triggerOf(plan, wall) == 5);
	Session session(plan);
	REQUIRE(Bot(session).goTo(5));
	CHECK(session.secrets()[0].isFound);
	plan.locks[0] = {};
	CHECK(triggerOf(plan, wall) == -1);
	CHECK(checkBlueprint(plan).size() == 2); // la pared, que no se abre, y el cristal, que no se puede coger

	plan = createTrap(false);
	plan.flashlight = 4;
	CHECK(triggerOf(plan, wall) == 4);
	Session dark(plan);
	REQUIRE(Bot(dark).goTo(4));
	CHECK(dark.secrets()[0].isFound);

	// A dieciséis pasos: sale igual.
	plan = createEmptyBlueprint({20, 1, 2});
	for (int x = 0; x < 19; ++x) {
		setLink(plan.layout, x, East, true);
	}
	setLink(plan.layout, 2, South, true);
	plan.layout.exit = 19;
	plan.doors = {doorAt(plan.layout, 2, South, true, false, true)};
	plan.guards = {{plan.layout.indexOf({2, 0, 1}), Patrol::Still}};
	plan.crystals = {18};
	Session distant(plan);
	REQUIRE(Bot(distant).goTo(18));
	play(distant, 4);
	CHECK(distant.guards()[0].position()[2] < 1); // ya está en el pasillo
}

TEST_CASE("Dos emboscadas que se esperan una a otra no se abren nunca, y la revisión lo dice") {
	// Un pasillo, y debajo dos cuartos cerrados. En cada uno hay algo, y la pared de uno la abre lo del otro.
	//     S . . . . . . E
	//           &   &
	//           *   *
	Blueprint plan = createEmptyBlueprint({8, 1, 2});
	Maze& maze = plan.layout;
	maze.start = 0;
	maze.exit = 7;
	for (int x = 0; x < 7; ++x) {
		setLink(maze, x, East, true);
	}
	const int one = maze.indexOf({3, 0, 1});
	const int other = maze.indexOf({5, 0, 1});
	setLink(maze, 3, South, true);
	setLink(maze, 5, South, true);
	plan.doors = {doorAt(maze, 3, South, true, false, true), doorAt(maze, 5, South, true, false, true)};
	plan.crystals = {one, other};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	REQUIRE(triggerOf(plan, plan.doors[0]) == other);
	REQUIRE(triggerOf(plan, plan.doors[1]) == one);
	const auto listTexts = [&] {
		std::string all;
		for (const Problem& problem : checkBlueprint(plan)) {
			CHECK_FALSE(problem.isSerious);
			all += problem.text + "\n";
		}
		return all;
	};
	CHECK(listTexts().find("never opens") != std::string::npos);
	CHECK(listTexts().find("rystal") != std::string::npos); // y los cristales no se pueden coger

	// Con algo a mano en el pasillo, salta la primera, y lo de detrás abre la otra.
	plan.crystals.push_back(1);
	REQUIRE(triggerOf(plan, plan.doors[0]) == 1);
	REQUIRE(triggerOf(plan, plan.doors[1]) == one);
	CHECK(listTexts() == "");
}

TEST_CASE("Con el truco de las llaves no salta ninguna emboscada") {
	Session session(createTrap(false));
	Cheats cheats;
	cheats.set(Cheat::Keys, true);
	session.setCheats(cheats);
	play(session, 0.2);
	CHECK(session.locks()[0].hasKey);
	CHECK_FALSE(session.secrets()[0].isFound);
}

TEST_CASE("Una emboscada se guarda en el fichero con su letra, y en un suelo no cabe") {
	const Blueprint plan = createTrap(true);
	std::string error;
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("+-&-+") != std::string::npos);
	CHECK(text.find("# & an ambush") != std::string::npos);
	const auto read = readBlueprint(text, error);
	INFO(error);
	REQUIRE(read);
	CHECK(read->doors == plan.doors);
	CHECK(checkBlueprint(*read).empty());
	Blueprint plain = plan;
	plain.doors[0].isAmbush = false;
	CHECK(writeBlueprint(plain).find("ambush") == std::string::npos);
	CHECK_FALSE(readBlueprint("mesh-maze 1\n\nfloor 1\n+---+---+\n|S & *  |\n+---+---+\n|      E|\n+---+---+\n\nfloor 2\n+---+---+\n|       |\n+---+---+\n|       |\n+---+---+\n", error));
	CHECK(error.find("not in a floor") != std::string::npos);
}

TEST_CASE("En el editor se pone como las demás puertas, y al quitarla queda la pared") {
	Editor editor(createEmptyBlueprint({3, 1, 3}));
	editor.tool = Tool::Lock;
	editor.lock = kAmbushColor;
	editor.press({0, East}, false);
	editor.release();
	REQUIRE(editor.blueprint().doors.size() == 1);
	CHECK(editor.blueprint().doors[0] == DoorPlan{0, East, true, false, true});
	editor.press({1, West}, true);
	editor.release();
	CHECK(editor.blueprint().doors.empty());
	CHECK_FALSE(editor.blueprint().layout.hasLink(0, East));
}

TEST_CASE("Al azar, esperan en callejones vacíos junto a una llave o un cristal, y el laberinto se puede terminar") {
	int placed = 0;
	for (int number = 0; number < 40; ++number) {
		CAPTURE(number);
		Level level = {"libre", "", "", 5 + number % 4, "trampa" + std::to_string(number), number % 2 == 0};
		level.doors = number % 3;
		level.secrets = 1;
		level.guards = level.doors == 0 && number % 4 == 3 ? 1 : 0; // entre puertas, uno de ronda a veces no deja pasar
		level.ambushes = 2;
		const Blueprint plan = createBlueprint(level);
		CHECK(createBlueprint(level).doors == plan.doors);
		CHECK(checkBlueprint(plan).empty());
		CHECK(plan.guards.size() <= static_cast<std::size_t>(kMaxGuards));
		const Maze maze = layoutWithoutSecrets(plan);
		for (const DoorPlan& door : plan.doors) {
			if (!door.isAmbush) {
				continue;
			}
			++placed;
			const int beyond = maze.neighborOf(door.cell, door.direction);
			const int den = maze.linkCount(door.cell) == 0 ? door.cell : beyond;
			CHECK(maze.linkCount(den) == 0);
			CHECK_FALSE(plan.isTaken(den));
			for (int direction = 0; direction < kDirectionCount; ++direction) {
				CHECK_FALSE(plan.findWindow(den, direction)); // se le vería esperar
			}
			CHECK(std::any_of(plan.guards.begin(), plan.guards.end(), [&](const GuardPlan& guard) { return guard.cell == den; }));
		}
		std::string error;
		REQUIRE(readBlueprint(writeBlueprint(plan), error));
		Session session(plan);
		REQUIRE(Bot(session).openDoors());
		REQUIRE(Bot(session).sneakTo(session.maze().exit));
	}
	CHECK(placed >= 15);
	MESSAGE("emboscadas: " << placed);
}

TEST_CASE("En los niveles del juego, ninguna emboscada la abre un botiquín, una armadura ni una caja de munición") {
	int count = 0;
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		const Blueprint plan = createBlueprint(level);
		for (const DoorPlan& door : plan.doors) {
			if (door.isAmbush && !findOpener(plan, door.cell, door.direction)) { // a las demás las abre un disparador
				++count;
				const int trigger = triggerOf(plan, door);
				CHECK(std::none_of(plan.items.begin(), plan.items.end(), [&](const ItemPlan& item) {
					return item.cell == trigger && (item.kind == ItemKind::Medikit || item.kind == ItemKind::Armor || item.kind == ItemKind::Ammo);
				}));
			}
		}
	}
	CHECK(count > 0);
}
