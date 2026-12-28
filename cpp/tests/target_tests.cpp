// Las dianas: palancas a las que también se puede disparar.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/lock.h"
#include "core/pilot.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false};
constexpr PlayerInput kFire = {.fire = true};

// Un pasillo de cinco celdas, y a su lado otras dos sueltas, que se ven por una ventana desde la cuarta y donde está la diana:
//   S . P w E    (w: la ventana, en su lado sur; antes de E, la puerta)
//         T
Blueprint createGallery(std::vector<ItemPlan> items = {{ItemKind::Pistol, 2}}) {
	Blueprint plan = createEmptyBlueprint({5, 1, 3});
	plan.gravity = true;
	const Maze& maze = plan.layout;
	for (int x = 0; x < 4; ++x) {
		setLink(plan.layout, maze.indexOf({x, 0, 0}), East, true);
	}
	setLink(plan.layout, maze.indexOf({3, 0, 1}), South, true);
	plan.layout.exit = maze.indexOf({4, 0, 0});
	plan.windows = {{maze.indexOf({3, 0, 0}), South, true}};
	plan.locks[0] = {.cell = maze.indexOf({3, 0, 0}), .direction = East, .keyCell = maze.indexOf({3, 0, 2}), .isLever = true, .isTarget = true};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	plan.items = std::move(items);
	return plan;
}

void face(Session& session, const Vec3& point) {
	const Vec3 way = point - session.position();
	session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, -session.look().pitch);
}

void run(Session& session, const PlayerInput& input, double seconds) {
	for (int frame = 0; frame * kFrame < seconds; ++frame) {
		session.step(input, kFrame);
	}
}

bool hasEvent(Session& session, GameEvent wanted) {
	const std::vector<GameEvent> events = session.takeEvents();
	return std::find(events.begin(), events.end(), wanted) != events.end();
}

bool hasProblem(const Blueprint& plan, const std::string& part) {
	const std::vector<Problem> problems = checkBlueprint(plan);
	return std::any_of(problems.begin(), problems.end(), [&](const Problem& problem) { return problem.text.find(part) != std::string::npos; });
}

} // namespace

TEST_CASE("Una diana se enciende de un disparo, por una ventana, y abre su puerta") {
	const Blueprint plan = createGallery();
	CHECK(isPlayable(plan));
	Session session(plan);
	const Lock& lock = session.locks()[0];
	const Maze& maze = session.maze();
	CHECK(lock.aims == std::vector<int>{maze.indexOf({3, 0, 2}), maze.indexOf({3, 0, 1}), maze.indexOf({3, 0, 0})});
	CHECK(session.leverPosition(0) == Vec3{3.5, 0.5, 2.5});

	// La pista: primero el arma, después donde la tiene enfrente, y después la salida.
	CHECK(session.hintPath().back() == 2);
	Bot bot(session);
	REQUIRE(bot.goTo(2));
	REQUIRE(session.hasWeapon(Weapon::Pistol));
	CHECK(session.hintPath().back() == 3);
	REQUIRE(bot.goTo(3));
	CHECK(session.targetAhead() == 0);
	CHECK(session.hasShotAt(0));
	CHECK(session.hintPath() == std::vector<int>{3});
	const Vec3 arrow = pointAlong(session, session.hintPath());
	CHECK(arrow[2] > 0.9);

	run(session, kStay, 0.5);
	CHECK(session.blockingLock() == -1);
	face(session, {0, 0.5, 0.5});
	CHECK_FALSE(session.isOnTarget());
	face(session, session.leverPosition(0));
	CHECK(session.isOnTarget());
	session.takeEvents();
	run(session, kFire, 0.1);
	CHECK(lock.isOpen);
	CHECK(hasEvent(session, GameEvent::LeverPulled));
	CHECK(session.lastLever() == 0);
	CHECK(session.targetAhead() == -1);
	CHECK(session.hintPath().back() == maze.exit);
	REQUIRE(bot.goTo(maze.exit));
	CHECK(session.isFinished());
}

TEST_CASE("Desde el borde de la celda el marco de la ventana la tapa, y la flecha lleva antes al medio") {
	Session session(createGallery());
	Bot bot(session);
	REQUIRE(bot.goTo(3));
	face(session, {0, 0.5, session.position()[2]});
	while (session.position()[0] > 3.05) {
		session.step({0.2, 0, false, false}, kFrame);
	}
	CHECK(session.targetAhead() == 0);
	CHECK_FALSE(session.hasShotAt(0));
	CHECK(pointAlong(session, session.hintPath())[0] > 0.8);
	face(session, session.leverPosition(0));
	run(session, kFire, 0.1);
	CHECK_FALSE(session.locks()[0].isOpen);
}

TEST_CASE("También valen una botella, un cohete y pulsarla de cerca; un hacha, no") {
	for (const ItemKind kind : {ItemKind::Shotgun, ItemKind::Plasma, ItemKind::Launcher, ItemKind::Bottles, ItemKind::Axe}) {
		CAPTURE(static_cast<int>(kind));
		const Blueprint plan = createGallery({{kind, 2}});
		CHECK(isPlayable(plan) == (kind != ItemKind::Axe));
		CHECK(hasProblem(plan, "target can't be reached") == (kind == ItemKind::Axe));
		Session session(plan);
		REQUIRE(Bot(session).goTo(3));
		face(session, session.leverPosition(0));
		if (kind == ItemKind::Bottles) {
			session.throwBottle();
		}
		run(session, kFire, 1);
		CHECK(session.locks()[0].isOpen == (kind != ItemKind::Axe));
	}

	Blueprint open = createGallery({});
	open.windows.clear();
	setLink(open.layout, 3, South, true); // se llega andando
	CHECK(isPlayable(open));
	Session session(open);
	CHECK(session.hintPath().back() == session.locks()[0].keyCell);
	CHECK(session.listArms().cells.empty());
	Bot bot(session);
	REQUIRE(bot.goTo(session.locks()[0].keyCell));
	CHECK(session.leverHere() == 0);
	session.push();
	CHECK(session.locks()[0].isOpen);
}

TEST_CASE("La enciende también una explosión cercana, pero no la bola de fuego de un tirador") {
	Blueprint plan = createGallery({{ItemKind::Barrel, 13}});
	plan.items[0].cell = plan.layout.indexOf({3, 0, 1});
	plan.items.push_back({ItemKind::Pistol, 2});
	Session session(plan);
	REQUIRE(Bot(session).goTo(3));
	face(session, session.barrels()[0].position);
	run(session, kFire, 0.1);
	run(session, kStay, 3);
	CHECK(session.locks()[0].isOpen);

	Blueprint range = createGallery({});
	range.windows.clear();
	setLink(range.layout, 3, South, true);
	range.guards = {{range.layout.indexOf({3, 0, 2}), Patrol::Still, {}, GuardKind::Shooter}};
	range.locks[0].keyCell = range.layout.indexOf({3, 0, 1});
	Session other(range);
	REQUIRE(Bot(other).goTo(3));
	bool hasShot = false;
	for (int frame = 0; frame < 5 * 120 && other.timesCaught() == 0; ++frame) {
		other.step(kStay, kFrame);
		hasShot = hasShot || !other.missiles().empty();
	}
	CHECK(hasShot);
	CHECK_FALSE(other.locks()[0].isOpen);
}

TEST_CASE("Sin nada que disparar y con una diana por encender, vuelve a salir munición") {
	Session session(createGallery({{ItemKind::Pistol, 2}, {ItemKind::Ammo, 1}}));
	Bot bot(session);
	REQUIRE(bot.goTo(2));
	face(session, {0, 0.5, 0.5});
	while (session.ammoOf(Weapon::Pistol) > 0) {
		session.step(kFire, kFrame);
	}
	session.takeEvents();
	run(session, kStay, 1.1);
	CHECK(hasEvent(session, GameEvent::ArmsBack));
	CHECK(session.hasTaken(session.items()[0]));
	CHECK_FALSE(session.hasTaken(session.items()[1])); // solo la caja
	CHECK(session.hintPath().back() == 1);
	REQUIRE(bot.goTo(1));
	CHECK(session.ammoOf(Weapon::Pistol) > 0);
	run(session, kStay, 1.1);
	CHECK(session.hasTaken(session.items()[1])); // ya hay con qué
	REQUIRE(bot.openDoors());
	face(session, {0, 0.5, 0.5});
	while (session.ammoOf(Weapon::Pistol) > 0) {
		session.step(kFire, kFrame);
	}
	run(session, kStay, 1.1);
	CHECK(session.hasTaken(session.items()[1])); // y ya no hace falta
}

TEST_CASE("Solo se le da desde su planta y desde enfrente, y las puertas y los pasadizos bajos la tapan") {
	Blueprint plan = createEmptyBlueprint({5, 2, 2});
	plan.gravity = true;
	for (int x = 0; x < 4; ++x) {
		setLink(plan.layout, x, East, true);
	}
	const auto aimsOf = [](const Blueprint& blueprint) {
		Blueprint locked = blueprint;
		locked.locks[0] = {.cell = 3, .direction = East, .keyCell = 0, .isLever = true, .isTarget = true};
		return Session(locked).locks()[0].aims;
	};
	CHECK(aimsOf(plan) == std::vector<int>{0, 1, 2, 3});
	Blueprint doored = plan;
	doored.doors = {{1, East}};
	CHECK(aimsOf(doored) == std::vector<int>{0, 1});
	Blueprint low = plan;
	low.lows[2] = true;
	CHECK(aimsOf(low).size() < 4);
}

TEST_CASE("El vuelo guiado le da desde lejos, y el que sigue la pista también llega") {
	const Blueprint plan = createGallery();
	Session session(plan);
	Cheats cheats;
	cheats.set(Cheat::Flight, true);
	session.setCheats(cheats);
	for (int frame = 0; frame < 30 * 120 && !session.isFinished(); ++frame) {
		session.step({}, kFrame);
	}
	CHECK(session.isFinished());

	const Session start(plan);
	const std::vector<int> way = findWayOut(start.maze(), start.locks(), -1, {}, armsOf(plan));
	CHECK(way == std::vector<int>{0, 1, 2, 3, 4});
	CHECK(findWayOut(start.maze(), start.locks(), -1).empty()); // sin nada que disparar, no
}

TEST_CASE("Una diana va en el fichero, y no lleva tiempo") {
	const Blueprint plan = createGallery();
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("\ntargets: a\n") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE(read);
	CHECK(read->locks == plan.locks);
	CHECK(writeBlueprint(*read) == text);
	std::string timed = text;
	timed.replace(timed.find("\ntargets: a"), 11, "\ntimed: a\ntargets: a");
	CHECK_FALSE(readBlueprint(timed, error));
}

TEST_CASE("Las dianas de un laberinto al azar no estorban para terminarlo") {
	int targets = 0;
	for (int number = 0; number < 12; ++number) {
		const Level level = createRandomLevel(Difficulty::Hard, "dianas " + std::to_string(number));
		CHECK(level.targets + level.levers <= level.doors);
		CHECK((level.targets == 0 || level.weapons > 0));
		const Blueprint plan = createBlueprint(level);
		CHECK(isPlayable(plan));
		const auto count = std::count_if(plan.locks.begin(), plan.locks.end(), [](const LockPlan& lock) { return lock.isTarget; });
		CHECK(count == level.targets);
		CHECK(std::none_of(plan.locks.begin(), plan.locks.end(), [](const LockPlan& lock) { return lock.isTarget && (lock.isTimed || !lock.isLever); }));
		targets += static_cast<int>(count);
		const Session session(plan);
		CHECK_FALSE(findWayOut(session.maze(), session.locks(), plan.idolCell(), plan.survivorCells(), armsOf(plan)).empty());
	}
	CHECK(targets > 0);
}
