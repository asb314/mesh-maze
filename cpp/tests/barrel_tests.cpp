#include "bot.h"
#include "core/barrel.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "editor/editor.h"
#include "render/figure.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr double kPi = std::numbers::pi;

// Un pasillo recto hacia el este, con una pistola en la segunda celda, barriles en esas otras y la salida en la otra punta.
// Debajo queda una fila de celdas cerradas.
Blueprint createCorridor(const std::vector<int>& barrels, int length = 9) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	plan.layout.exit = length - 1;
	plan.gravity = true;
	plan.characters = std::vector<CharacterPlan>{};
	plan.props = std::vector<Prop>{};
	plan.items = {{ItemKind::Pistol, 1}};
	for (const int cell : barrels) {
		plan.items.push_back({ItemKind::Barrel, cell});
	}
	return plan;
}

Blueprint withGuard(Blueprint plan, int cell, bool isSpider = false) {
	plan.guards.push_back({cell, Patrol::Still, {}, isSpider ? GuardKind::Spider : GuardKind::Plain});
	return plan;
}

Blueprint withDoor(Blueprint plan, const DoorPlan& door) {
	setLink(plan.layout, door.cell, door.direction, true);
	plan.doors.push_back(door);
	return plan;
}

void wait(Session& session, double seconds) {
	for (double left = seconds; left > 0; left -= kFrame) {
		session.step({0.001}, kFrame);
	}
}

// Anda hacia el este hasta ese punto, cogiendo la pistola por el camino.
void walkTo(Session& session, double x) {
	session.turn(kPi / 2 - session.look().yaw, 0);
	for (int i = 0; i < 6000 && session.position()[0] < x; ++i) {
		session.step({1}, kFrame);
	}
	REQUIRE(session.position()[0] >= x);
	REQUIRE(session.weapon());
}

// Dispara derecho a un barril.
void shootAt(Session& session, const Barrel& barrel) {
	const Vec3 way = barrel.position - session.position();
	session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, 0);
	session.step({.fire = true}, kFrame);
	REQUIRE(barrel.state == Barrel::State::Burning);
}

int countEvents(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

} // namespace

TEST_CASE("Con una bala un barril arde y, al momento, explota. Después ya no está") {
	Session session(createCorridor({5}));
	REQUIRE(session.barrels().size() == 1);
	CHECK(session.items().size() == 1); // no es algo que se coja
	const Barrel& barrel = session.barrels()[0];
	walkTo(session, 1.6);
	CHECK(barrel.state == Barrel::State::Whole);
	session.takeEvents();
	shootAt(session, barrel);
	wait(session, kFuseSeconds - 0.05);
	CHECK(barrel.state == Barrel::State::Burning);
	CHECK(countEvents(session.takeEvents(), GameEvent::Exploded) == 0);
	wait(session, 0.1);
	CHECK(barrel.state == Barrel::State::Gone);
	CHECK(countEvents(session.takeEvents(), GameEvent::Exploded) == 1);
	CHECK(session.hearts() == kHearts); // estaba lejos

	wait(session, 1);
	CHECK_FALSE(session.isOnTarget());
	session.step({.fire = true}, kFrame);
	wait(session, 1);
	CHECK(countEvents(session.takeEvents(), GameEvent::Exploded) == 0);
}

TEST_CASE("La explosión mata a un vigilante que esté al lado, y a una araña grande la deja tocada") {
	for (const bool isSpider : {false, true}) {
		CAPTURE(isSpider);
		Session session(withGuard(createCorridor({6}), 7, isSpider));
		walkTo(session, 1.6);
		shootAt(session, session.barrels()[0]);
		wait(session, kFuseSeconds + 0.02);
		const std::vector<GameEvent> events = session.takeEvents();
		CHECK(session.guards()[0].isAlive() == isSpider);
		CHECK(countEvents(events, GameEvent::EnemyKilled) == 1); // de la araña, alguna de sus hijas
		if (isSpider) {
			CHECK(session.guards()[0].isInPain());
			CHECK(std::any_of(session.spiderlings().begin(), session.spiderlings().end(), [](const Spiderling& s) { return !s.isAlive(); }));
		}
	}
}

TEST_CASE("Una pared para la explosión, y más allá de una celda no llega; pero todos la oyen") {
	Blueprint plan = createCorridor({4}, 12);
	plan = withGuard(plan, 12 + 4); // justo debajo, al otro lado de la pared
	plan = withGuard(plan, 7);
	Session session(plan);
	walkTo(session, 1.6);
	shootAt(session, session.barrels()[0]);
	wait(session, kFuseSeconds + 0.05);
	CHECK(session.guards()[0].isAlive());
	CHECK(session.guards()[1].isAlive());
	CHECK((session.guards()[1].isSearching() || session.guards()[1].isChasing()));
}

TEST_CASE("Un barril hace explotar al de al lado, uno tras otro, pero no a uno que esté lejos") {
	Session session(createCorridor({4, 5, 6, 9}, 12));
	const std::vector<Barrel>& barrels = session.barrels();
	walkTo(session, 1.6);
	shootAt(session, barrels[0]);
	int gone = 0;
	int waves = 0;
	for (int frame = 0; frame < 240; ++frame) {
		session.step({0.001}, kFrame);
		const int now = static_cast<int>(std::count_if(barrels.begin(), barrels.end(), [](const Barrel& barrel) { return barrel.state == Barrel::State::Gone; }));
		waves += now > gone;
		gone = now;
	}
	CHECK(gone == 3);
	CHECK(waves == 3); // no todos a la vez
	CHECK(barrels[3].state == Barrel::State::Whole);
}

TEST_CASE("Al jugador le quita dos corazones de cerca y uno de lejos; sin ninguno, vuelve al principio") {
	// A 0,7 celdas del barril, a 1,2 y a 2.
	for (const auto& [gap, lost] : {std::pair{0.7, 2}, {1.2, 1}, {2.0, 0}}) {
		CAPTURE(gap);
		Session session(createCorridor({5}));
		const Barrel& barrel = session.barrels()[0];
		const double side = barrel.position[2] - 0.5;
		walkTo(session, barrel.position[0] - std::sqrt(gap * gap - side * side));
		session.takeEvents();
		shootAt(session, barrel);
		wait(session, kFuseSeconds + 0.02);
		CHECK(session.hearts() == kHearts - lost);
		CHECK(countEvents(session.takeEvents(), GameEvent::Blasted) == (lost > 0 ? 1 : 0));
		CHECK(session.timesCaught() == 0);
	}

	Session session(createCorridor({4, 5}));
	walkTo(session, 4.7);
	session.takeEvents();
	shootAt(session, session.barrels()[0]);
	wait(session, kFuseSeconds + 0.02);
	CHECK(session.hearts() == 1);
	wait(session, kFuseSeconds + 0.02); // y ahora, el segundo
	CHECK(countEvents(session.takeEvents(), GameEvent::BlownUp) == 1);
	CHECK(session.timesCaught() == 1);
	CHECK(session.player(0).downfall.isBurst);
	CHECK(session.currentCell() == session.maze().start);
	CHECK(session.hearts() == kHearts);
	CHECK(session.weapon()); // el arma la conserva

	Session immune(createCorridor({4, 5}));
	Cheats cheats;
	cheats.set(Cheat::God, true);
	immune.setCheats(cheats);
	walkTo(immune, 4.7);
	shootAt(immune, immune.barrels()[0]);
	wait(immune, 1);
	CHECK(immune.hearts() == kHearts);
}

TEST_CASE("Una pared agrietada no se abre empujando: la tira un barril, y queda un paso para siempre") {
	// Entre la celda 5 y la cerrada de debajo.
	const Blueprint plan = withDoor(createCorridor({5}), {5, South, true, true});
	Session session(plan);
	const Maze& maze = session.maze();
	const int beyond = maze.neighborOf(5, South);
	REQUIRE(session.secrets().size() == 1);
	CHECK(session.secrets()[0].isCracked);
	CHECK(findPath(maze, maze.start, beyond).empty());

	walkTo(session, 5.5);
	session.turn(kPi / 2, 0); // hacia el sur
	session.takeEvents();
	session.push();
	wait(session, 2);
	std::vector<GameEvent> events = session.takeEvents();
	CHECK(countEvents(events, GameEvent::CrackPushed) == 1);
	CHECK(countEvents(events, GameEvent::SecretFound) == 0);
	CHECK(session.foundSecrets() == 0);

	session.turn(kPi / 2, 0); // y de vuelta al oeste
	for (int i = 0; i < 6000 && session.position()[0] > 2.5; ++i) {
		session.step({1}, kFrame);
	}
	shootAt(session, session.barrels()[0]);
	wait(session, kFuseSeconds + 0.02);
	events = session.takeEvents();
	CHECK(countEvents(events, GameEvent::SecretFound) == 1);
	CHECK(session.foundSecrets() == 1);
	CHECK(session.secrets()[0].openness == 1);
	CHECK_FALSE(session.impacts().empty()); // el polvo
	for (const Maze* one : {&session.maze(), &session.walls(), &session.layout()}) {
		CHECK(one->hasLink(5, South));
	}
	REQUIRE(Bot(session).goTo(beyond));
	CHECK(session.currentCell() == beyond);
}

TEST_CASE("Una explosión abre las agrietadas de las celdas de al lado, pero no una puerta secreta ni una lejana") {
	Blueprint plan = createCorridor({5});
	plan = withDoor(plan, {5, South, true});	   // secreta: esa solo se empuja
	plan = withDoor(plan, {4, South, true, true}); // en la celda de al lado
	plan = withDoor(plan, {7, South, true, true}); // demasiado lejos
	Session session(plan);
	walkTo(session, 1.6);
	shootAt(session, session.barrels()[0]);
	wait(session, 1);
	CHECK_FALSE(session.secrets()[0].isFound);
	CHECK(session.secrets()[1].isFound);
	CHECK_FALSE(session.secrets()[2].isFound);
}

TEST_CASE("Una explosión rompe los vidrios que tiene cerca") {
	Blueprint plan = createCorridor({5});
	plan.windows = {{5, North}, {8, North}};
	Session session(plan);
	walkTo(session, 1.6);
	session.takeEvents();
	shootAt(session, session.barrels()[0]);
	wait(session, kFuseSeconds + 0.02);
	CHECK(session.windows()[0].glass == Window::Glass::Broken);
	CHECK(session.windows()[1].glass == Window::Glass::Whole);
	CHECK(countEvents(session.takeEvents(), GameEvent::GlassBroken) == 1);
}

TEST_CASE("Se puede apuntar a un barril que esté al lado de un vigilante") {
	const Maze maze = createCorridor({}).layout;
	const double help = traitsOf(Weapon::Pistol).help;
	const Vec3 from = {0.5, 0.5, 0.5};
	const std::vector<Target> targets = {{{5.5, 0.5, 0.5}, 0.3}, {{5.5, 0.5, 0.88}, 0.17}};
	const auto aimAt = [&](double z) {
		const Vec3 way = Vec3{5.5, 0.5, z} - from;
		return traceShot(maze, true, from, way * (1 / length(way)), targets, help).target;
	};
	CHECK(aimAt(0.5) == 0);
	CHECK(aimAt(0.9) == 1);	 // aunque, perdonando la puntería, también le daría al vigilante
	CHECK(aimAt(0.12) == 0); // y aquí se perdona
}

TEST_CASE("Un barril se pone en una esquina libre, entre paredes, y nunca en la trampilla") {
	Blueprint plan = createEmptyBlueprint({3, 2, 3});
	const int middle = plan.layout.indexOf({1, 1, 1});
	plan.gravity = true;
	setLink(plan.layout, middle, Down, true);
	setLink(plan.layout, middle, West, true);
	setLink(plan.layout, middle, North, true);
	// La única esquina entre dos paredes es la del sureste, y ahí está el hueco de bajar.
	const Vec3 center = centerOf({1, 1, 1});
	const Vec3 aside = standInCorner(plan.layout, middle, listTakenCorners(plan)[middle]) - center;
	CHECK((aside[0] < 0 || aside[2] < 0));
	CHECK(aside[1] == 0);
	const Vec3 corner = standInCorner(plan.layout, middle, 0) - center;
	CHECK(corner[0] > 0);
	CHECK(corner[2] > 0);
}

TEST_CASE("El aviso sale con un barril entero a la vista y un arma en la mano") {
	Session session(createCorridor({6}));
	CHECK_FALSE(session.isByBarrel()); // sin arma
	walkTo(session, 1.4);
	CHECK_FALSE(session.isByBarrel()); // lejos
	walkTo(session, 3.5);
	CHECK(session.isByBarrel());
	shootAt(session, session.barrels()[0]);
	CHECK_FALSE(session.isByBarrel());
}

TEST_CASE("Los barriles y las paredes agrietadas se guardan en el fichero, y solo se explican si los hay") {
	const Blueprint plain = createCorridor({});
	const Blueprint plan = withDoor(createCorridor({5}), {5, South, true, true});
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("# O a barrel") != std::string::npos);
	CHECK(text.find("# % a cracked wall") != std::string::npos);
	CHECK(text.find("# ? a secret door") == std::string::npos);
	CHECK(text.find("-%-") != std::string::npos);
	const std::string plainText = writeBlueprint(plain);
	CHECK(plainText.find("# O a barrel") == std::string::npos);
	CHECK(plainText.find("# % a cracked wall") == std::string::npos);

	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	CHECK(error == "");
	REQUIRE(copy);
	CHECK(copy->items == plan.items);
	CHECK(copy->doors == plan.doors);
	CHECK(copy->layout == plan.layout);
}

TEST_CASE("La revisión avisa de los barriles sin arma y de las paredes agrietadas sin barril") {
	const auto listProblems = [](const Blueprint& plan) {
		std::vector<std::string> texts;
		for (const Problem& problem : checkBlueprint(plan)) {
			CHECK_FALSE(problem.isSerious);
			texts.push_back(problem.text);
		}
		return texts;
	};
	Blueprint plan = withDoor(createCorridor({5}), {5, South, true, true});
	CHECK(listProblems(plan).empty());
	plan.items.back().cell = 6; // en la celda de al lado también vale
	CHECK(listProblems(plan).empty());
	plan.items.back().cell = 7;
	CHECK(listProblems(plan) == std::vector<std::string>{"There is a cracked wall, but no barrel next to it, no rocket launcher and no grenades"});
	plan.items = {{ItemKind::Barrel, 5}};
	CHECK(listProblems(plan) == std::vector<std::string>{"There are barrels, but no weapon to shoot them"});

	// Con una puerta sin llave en medio, la explosión no llega.
	plan = withDoor(withDoor(createCorridor({5}), {5, South, true, true}), {5, East});
	plan.items.back().cell = 6;
	CHECK(listProblems(plan) == std::vector<std::string>{"There is a cracked wall, but no barrel next to it, no rocket launcher and no grenades"});

	// Si solo se sale por ahí, no vale: podría quedarse sin munición.
	Blueprint blocked = createCorridor({4});
	setLink(blocked.layout, 5, East, false);
	blocked = withDoor(blocked, {5, East, true, true});
	const std::vector<Problem> problems = checkBlueprint(blocked);
	REQUIRE(!problems.empty());
	CHECK(problems[0].isSerious);
}

TEST_CASE("El editor pone barriles y paredes agrietadas, y al quitar una queda la pared") {
	Editor editor(createEmptyBlueprint({4, 2, 2}));
	const auto click = [&](const Spot& spot, bool isErasing = false) {
		editor.press(spot, isErasing);
		editor.release();
	};
	editor.tool = Tool::Crystal;
	editor.item = ItemKind::Barrel;
	click({1, -1});
	CHECK(editor.blueprint().items == std::vector<ItemPlan>{{ItemKind::Barrel, 1}});
	click({1, -1}, true);
	CHECK(editor.blueprint().items.empty());

	editor.tool = Tool::Lock;
	editor.lock = kCrackColor;
	click({1, West});
	CHECK(editor.blueprint().doors == std::vector<DoorPlan>{{0, East, true, true}});
	CHECK(editor.blueprint().layout.hasLink(0, East));
	click({1, Up}); // en un suelo no
	CHECK(editor.blueprint().doors.size() == 1);
	editor.lock = kSecretColor; // encima, la cambia
	click({0, East});
	CHECK(editor.blueprint().doors == std::vector<DoorPlan>{{0, East, true, false}});
	click({0, East}, true);
	CHECK(editor.blueprint().doors.empty());
	CHECK_FALSE(editor.blueprint().layout.hasLink(0, East));
}

TEST_CASE("Al azar hay barriles si hay armas, lejos del inicio, y una de las secretas se agrieta junto a uno") {
	int cracked = 0;
	for (int i = 0; i < 40; ++i) {
		Level level;
		level.seed = "barriles" + std::to_string(i);
		level.size = 4 + i % 4;
		level.gravity = i % 2 == 0;
		level.guards = i % 3;
		level.secrets = i % 4;
		CAPTURE(level.seed);
		const Blueprint without = createBlueprint(level);
		CHECK_FALSE(without.hasItem(ItemKind::Barrel));
		CHECK(std::none_of(without.doors.begin(), without.doors.end(), [](const DoorPlan& door) { return door.isCracked; }));
		level.weapons = 1 + i % 2;
		const Blueprint plan = createBlueprint(level);
		CHECK(plan == createBlueprint(level)); // la misma semilla, los mismos sitios
		CHECK(plan.layout == without.layout);
		CHECK(checkBlueprint(plan).empty());
		CHECK(plan.hasItem(ItemKind::Barrel));
		const std::vector<int> steps = stepsFrom(layoutWithoutSecrets(plan), plan.layout.start);
		for (const ItemPlan& item : plan.items) {
			CHECK((item.kind != ItemKind::Barrel || (steps[item.cell] >= kSafeSteps && steps[item.cell] < kUnreachable)));
		}
		const auto count = std::count_if(plan.doors.begin(), plan.doors.end(), [](const DoorPlan& door) { return door.isCracked; });
		const auto secrets = std::count_if(plan.doors.begin(), plan.doors.end(), [](const DoorPlan& door) { return door.isSecret; });
		CHECK(count <= 1);
		CHECK((count == 0) == (secrets == 0));
		cracked += static_cast<int>(count);
	}
	CHECK(cracked > 20);
}

TEST_CASE("La lámina de un barril: parpadea entero, y al explotar pasa por todos sus dibujos") {
	Figure figure{.kind = FigureKind::Barrel};
	const auto columnAt = [&](double age, double time) {
		figure.age = age;
		return placeBoard(figure, 1.28, {3, 0.5, 0}, {}, time).column;
	};
	CHECK(sheetOf(figure) == Sheet::Barrel);
	CHECK(columnAt(-1, 0) == 0);
	CHECK(columnAt(-1, 0.7) == 1);
	const int last = planOf(Sheet::Barrel).columns - 1;
	CHECK(columnAt(0, 0) == 2);
	CHECK(columnAt(kBlastSeconds * 0.99, 0) == last);
	CHECK(columnAt(5, 0) == last);
}

TEST_CASE("En «El polvorín», un tiro desde el inicio del pasillo mata al que duerme y abre el atajo") {
	const auto level = std::find_if(campaignLevels().begin(), campaignLevels().end(), [](const Level& l) { return l.id == "h16"; });
	REQUIRE(level != campaignLevels().end());
	Session session(*level);
	Bot bot(session);
	const Maze& maze = session.maze();
	const std::size_t longWay = findPath(maze, maze.start, maze.exit).size();
	REQUIRE(bot.follow({{0, 0, 4}, {0, 0, 3}}));
	const int place = maze.indexOf({3, 0, 3});
	const auto barrel = std::find_if(session.barrels().begin(), session.barrels().end(), [&](const Barrel& other) { return other.cell == place; });
	REQUIRE(barrel != session.barrels().end());
	shootAt(session, *barrel);
	wait(session, 1);
	CHECK_FALSE(session.guards()[0].isAlive());
	CHECK(session.foundSecrets() == 1);
	CHECK(session.hearts() == kHearts);
	CHECK(findPath(maze, maze.start, maze.exit).size() + 5 <= longWay);
}
