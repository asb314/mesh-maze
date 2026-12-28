// Los voladores, y la munición que sueltan los vigilantes al caer.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/cry.h"
#include "core/difficulty.h"
#include "core/hoist.h"
#include "render/figure.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false};
constexpr PlayerInput kFire = {.fire = true};

// Un pasillo recto, con un vigilante al fondo y una pistola al lado del inicio.
Blueprint createCorridor(GuardKind kind, std::vector<ItemPlan> items = {{ItemKind::Pistol, 1}}) {
	constexpr int kLength = 6;
	Blueprint plan = createEmptyBlueprint({kLength, 1, 2});
	plan.gravity = true;
	for (int cell = 0; cell + 1 < kLength; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, 1, South, true);
	plan.layout.exit = kLength + 1;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	plan.guards = {{kLength - 1, Patrol::Still, {}, kind}};
	plan.items = std::move(items);
	return plan;
}

// Una torre: en cada planta, un pasillo de cuatro celdas hacia el este. Por la segunda pasa un montacargas, y en la cuarta hay escaleras.
Blueprint createTower() {
	constexpr int kFloors = 4;
	Blueprint plan = createEmptyBlueprint({4, kFloors, 2});
	plan.gravity = true;
	const Maze& maze = plan.layout;
	for (int floor = 0; floor < kFloors; ++floor) {
		for (int x = 0; x < 3; ++x) {
			setLink(plan.layout, maze.indexOf({x, floor, 0}), East, true);
		}
		if (floor + 1 < kFloors) {
			setLink(plan.layout, maze.indexOf({1, floor, 0}), Up, true);
			setLink(plan.layout, maze.indexOf({3, floor, 0}), Up, true);
			plan.hoists.push_back(maze.indexOf({1, floor, 0}));
		}
	}
	plan.layout.exit = maze.indexOf({3, 0, 1});
	setLink(plan.layout, plan.layout.exit, North, true);
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Dispara hacia el este hasta que cae el vigilante.
void shootDown(Session& session) {
	session.turn(std::numbers::pi / 2 - session.look().yaw, -session.look().pitch);
	for (int frame = 0; frame < 30 * 120 && session.guards()[0].isAlive(); ++frame) {
		session.step(kFire, kFrame);
	}
	REQUIRE_FALSE(session.guards()[0].isAlive());
}

int countAmmo(const Session& session) {
	return static_cast<int>(std::count_if(session.items().begin(), session.items().end(), [](const Item& item) { return item.kind == ItemKind::Ammo; }));
}

} // namespace

TEST_CASE("Quien cae suelta media caja de munición") {
	for (const GuardKind kind : {GuardKind::Plain, GuardKind::Shooter, GuardKind::Hunter}) {
		Session session(createCorridor(kind));
		session.setCheats([] { Cheats cheats; cheats.set(Cheat::God, true); return cheats; }());
		Bot bot(session);
		REQUIRE(bot.goTo(1));
		shootDown(session);
		REQUIRE(countAmmo(session) == 1);
		const Item item = session.items().back();
		CHECK(item.isHalf);
		CHECK(item.cell == session.maze().indexAt(session.guards()[0].position()));
		const int before = session.ammoOf(Weapon::Pistol);
		REQUIRE(bot.goTo(item.cell == 0 ? 1 : item.cell));
		if (!session.hasTaken(session.items().back())) {
			for (int frame = 0; frame < 120; ++frame) { // está a un lado
				const Vec3 way = item.position - session.position();
				session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, 0);
				session.step({1, 0, false, false}, kFrame);
			}
		}
		CHECK(session.hasTaken(session.items().back()));
		CHECK(session.ammoOf(Weapon::Pistol) == before + (traitsOf(Weapon::Pistol).box + 1) / 2);
	}
}

TEST_CASE("No la sueltan ni las arañas ni los voladores, ni nadie donde no sirve") {
	const auto dropsWith = [](GuardKind kind, std::vector<ItemPlan> items) {
		Session session(createCorridor(kind, std::move(items)));
		Cheats cheats;
		cheats.set(Cheat::God, true);
		cheats.set(Cheat::Ammo, true); // con él están todas las armas
		session.setCheats(cheats);
		REQUIRE(Bot(session).goTo(1));
		session.takeOut(Weapon::Pistol);
		shootDown(session);
		return countAmmo(session);
	};
	CHECK(dropsWith(GuardKind::Plain, {{ItemKind::Pistol, 1}}) == 1);
	CHECK(dropsWith(GuardKind::Plain, {{ItemKind::Axe, 1}}) == 0);
	CHECK(dropsWith(GuardKind::Plain, {}) == 0);
	CHECK(dropsWith(GuardKind::Spider, {{ItemKind::Pistol, 1}}) == 0);
	CHECK(dropsWith(GuardKind::Flyer, {{ItemKind::Pistol, 1}}) == 0);
	CHECK(dropsWith(GuardKind::Wraith, {{ItemKind::Pistol, 1}}) == 0);
}

TEST_CASE("El que se levanta y vuelve a caer no suelta más") {
	Blueprint plan = createCorridor(GuardKind::Plain);
	plan.skill = Skill::Nightmare;
	Session session(plan);
	Cheats cheats;
	cheats.set(Cheat::God, true);
	cheats.set(Cheat::Ammo, true);
	session.setCheats(cheats);
	REQUIRE(Bot(session).goTo(1));
	session.takeOut(Weapon::Pistol);
	shootDown(session);
	for (int frame = 0; frame < 120 * 120 && !session.guards()[0].isAlive(); ++frame) {
		session.step(kStay, kFrame);
	}
	REQUIRE(session.guards()[0].isAlive());
	shootDown(session);
	CHECK(countAmmo(session) == 1);
}

TEST_CASE("Un volador quita un corazón y luego descansa") {
	Session session(createCorridor(GuardKind::Flyer));
	CHECK(session.blueprint().takesHearts());
	CHECK(session.guards()[0].health() == kFlyerHealth);
	REQUIRE(Bot(session).goTo(3));
	bool isBitten = false;
	bool hasShot = false;
	for (int frame = 0; frame < 30 * 120 && session.timesCaught() == 0; ++frame) {
		session.step(kStay, kFrame);
		for (const GameEvent event : session.takeEvents()) {
			hasShot = hasShot || event == GameEvent::FireballThrown;
			if (event == GameEvent::Gnawed) {
				isBitten = true;
				CHECK(session.guards()[0].isResting());
			}
		}
	}
	CHECK(isBitten);
	CHECK(hasShot); // y antes, desde lejos, dispara
	CHECK(session.timesCaught() == 1);
}

TEST_CASE("Un volador va por el hueco de un montacargas; los demás, por las escaleras") {
	const Blueprint plan = createTower();
	const Maze& maze = plan.layout;
	const int bottom = maze.indexOf({1, 0, 0});
	const int top = maze.indexOf({1, 3, 0});
	Session session(plan);
	CHECK(findPath(session.roadsOf(GuardKind::Flyer), bottom, top).size() == 4);
	CHECK(findPath(session.roadsOf(GuardKind::Plain), maze.indexOf({2, 0, 0}), maze.indexOf({2, 3, 0})).size() == 6);
	CHECK(findPath(session.roadsOf(GuardKind::Plain), bottom, top).empty());

	// La plataforma no lo deja pasar: con ella en la tercera planta, de la segunda a la tercera tiene que ir por las escaleras.
	Bot bot(session);
	REQUIRE(bot.goTo(maze.indexOf({2, 2, 0})));
	const double height = session.hoists()[0].height;
	for (int floor = 0; floor < 3; ++floor) {
		CHECK(session.roadsOf(GuardKind::Flyer).hasLink(maze.indexOf({1, floor, 0}), Up) == (height != floor + 1));
	}

	// Y lo recorre de ronda, de abajo arriba.
	Blueprint patrolled = plan;
	patrolled.guards = {{top, Patrol::Route, {bottom}, GuardKind::Flyer}};
	Session other(patrolled);
	double lowest = 9;
	double highest = 0;
	for (int frame = 0; frame < 30 * 120; ++frame) {
		other.step(kStay, kFrame);
		const Vec3& position = other.guards()[0].position();
		lowest = std::min(lowest, position[1]);
		highest = frame > 10 * 120 ? std::max(highest, position[1]) : highest;
		CHECK(position[0] == doctest::Approx(1.5));
	}
	CHECK(lowest == doctest::Approx(0.5));
	CHECK(highest == doctest::Approx(3.5));
}

TEST_CASE("Un volador ve y dispara por el hueco, si no está en medio la plataforma, y cae hasta abajo") {
	const Maze maze = createTower().layout;
	const int bottom = maze.indexOf({1, 0, 0});
	const int top = maze.indexOf({1, 3, 0});
	const auto play = [&](GuardKind kind) {
		Blueprint plan = createTower();
		plan.guards = {{top, Patrol::Still, {}, kind}};
		plan.items = {{ItemKind::Pistol, plan.layout.start + 2}};
		Session session(plan);
		Bot bot(session);
		REQUIRE(bot.goTo(maze.indexOf({2, 0, 0})));
		REQUIRE(bot.goTo(bottom));
		return session;
	};
	Session session = play(GuardKind::Flyer);
	const Guard& flyer = session.guards()[0];
	bool hasShot = false;
	for (int frame = 0; frame < 4 * 120 && !hasShot; ++frame) {
		session.step(kStay, kFrame);
		hasShot = !session.missiles().empty();
	}
	CHECK(flyer.isChasing());
	REQUIRE(hasShot);
	CHECK(session.missiles()[0].direction[1] < -0.95);

	// Se le puede dar desde abajo, y cae encima del montacargas.
	Cheats cheats;
	cheats.set(Cheat::God, true);
	session.setCheats(cheats);
	for (int frame = 0; frame < 60 * 120 && flyer.isAlive(); ++frame) {
		const Vec3 way = flyer.position() - session.position();
		session.turn(0, std::atan2(way[1], std::hypot(way[0], way[2])) - session.look().pitch);
		if (std::hypot(way[0], way[2]) > 0.05) {
			session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, 0);
		}
		session.step(session.ammoOf(Weapon::Pistol) > 0 ? kFire : kStay, kFrame);
	}
	CHECK_FALSE(flyer.isAlive());
	for (int frame = 0; frame < 4 * 120; ++frame) {
		session.step(kStay, kFrame);
	}
	CHECK(flyer.position()[1] == doctest::Approx(0.5));

	// Por una trampilla no: está en una esquina, y no en medio.
	CHECK(canSee(session.walls(), true, top, bottom, 5, true));
	CHECK_FALSE(canSee(session.walls(), true, top, bottom, 5));
	CHECK_FALSE(canSee(session.walls(), true, top, bottom, 2, true));
	CHECK_FALSE(canSee(session.walls(), true, maze.indexOf({3, 1, 0}), maze.indexOf({3, 0, 0}), 5, true));
	Maze blocked = session.walls();
	blocked.platforms[0].height = 2;
	CHECK_FALSE(canSee(blocked, true, top, bottom, 5, true));
	CHECK(canSee(blocked, true, maze.indexOf({1, 1, 0}), bottom, 5, true));

	Session other = play(GuardKind::Shooter);
	for (int frame = 0; frame < 4 * 120; ++frame) {
		other.step(kStay, kFrame);
	}
	CHECK_FALSE(other.guards()[0].isChasing());
}

TEST_CASE("Un volador va en el fichero, y su ronda puede pasar por un montacargas") {
	Blueprint plan = createTower();
	const Maze& maze = plan.layout;
	plan.guards = {{maze.indexOf({2, 3, 0}), Patrol::Route, {maze.indexOf({1, 1, 0})}, GuardKind::Flyer}};
	CHECK(fitsShaft(plan, listShafts(plan)[0]));
	const auto hasProblem = [](const Blueprint& blueprint) {
		const std::vector<Problem> problems = checkBlueprint(blueprint);
		return std::any_of(problems.begin(), problems.end(), [](const Problem& problem) { return problem.text.find("Guard 1") != std::string::npos; });
	};
	CHECK_FALSE(hasProblem(plan));
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("flyer 1: route") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE(read);
	CHECK(read->guards == plan.guards);
	CHECK(read->hoists == plan.hoists);
	CHECK(writeBlueprint(*read) == text);

	plan.guards[0].kind = GuardKind::Plain;
	CHECK_FALSE(fitsShaft(plan, listShafts(plan)[0]));
	CHECK(hasProblem(plan));
}

TEST_CASE("Un volador tiene su voz y su dibujo, y al caer llega al suelo") {
	Session session(createCorridor(GuardKind::Flyer));
	CHECK(beastOf(session, 0) == Beast::Flyer);
	CHECK(std::string(planOf(sheetOf({.kind = FigureKind::Flyer})).file) == std::string("monster_") + nameBeast(Beast::Flyer));
	CHECK(sheetOf({.kind = FigureKind::Flyer, .age = 1}) == Sheet::FlyerDeath);
	const auto footOf = [](double age) {
		const Figure figure = {.kind = FigureKind::Flyer, .stance = {.position = {0.5, 0.5, 0.5}}, .age = age};
		return placeBoard(figure, 1, {0.5, 0.5, 3.5}, {}, 0).corners[0][1];
	};
	CHECK(footOf(-1) > 0.1);
	CHECK(footOf(1) < 0.1);
}

TEST_CASE("Un laberinto al azar puede tener voladores") {
	Level level = createRandomLevel(Difficulty::Hard, "voladores");
	level.guards = 3;
	level.spiders = level.ambushes = 0;
	level.shooters = 1;
	level.hunters = 0;
	level.flyers = 1;
	const Blueprint plan = createBlueprint(level);
	REQUIRE(plan.guards.size() == 3);
	CHECK(plan.guards[0].kind == GuardKind::Shooter);
	CHECK(plan.guards[1].kind == GuardKind::Flyer);
	CHECK(plan.guards[2].kind == GuardKind::Plain);
	CHECK(isPlayable(plan));
}
