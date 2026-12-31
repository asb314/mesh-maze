// Los zombis: lentos y de oído fino. Quitan un corazón y, si no se los remata, vuelven a levantarse.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/cry.h"
#include "core/hearing.h"
#include "render/figure.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false}; // quieto del todo, el reloj no arrancaría
constexpr PlayerInput kFire = {.fire = true};

// Un pasillo recto, con alguien quieto al fondo y la salida al lado del inicio.
Blueprint createCorridor(int length = 7, GuardKind kind = GuardKind::Zombie) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	plan.gravity = true;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, 0, South, true);
	plan.layout.exit = length;
	plan.guards = {{length - 1, Patrol::Still, {}, kind}};
	return plan;
}

Cheats cheatsWith(std::vector<Cheat> list) {
	Cheats cheats;
	for (const Cheat cheat : list) {
		cheats.set(cheat, true);
	}
	return cheats;
}

int cellOf(const Session& session, const Guard& guard) {
	return session.maze().indexAt(guard.position());
}

void wait(Session& session, double seconds) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step(kStay, kFrame);
	}
}

// Dispara hacia el fondo del pasillo hasta que cae el primero.
void shootDown(Session& session, Weapon weapon) {
	session.takeOut(weapon);
	session.turn(std::numbers::pi / 2 - session.look().yaw, -session.look().pitch);
	for (int frame = 0; frame < 60 * 120 && session.guards()[0].isAlive(); ++frame) {
		session.step(kFire, kFrame);
	}
	REQUIRE_FALSE(session.guards()[0].isAlive());
}

// En el pasillo, con todas las armas y sin que nada le haga daño.
Session createDuel(const Blueprint& plan, int cell = 1) {
	Session session(plan);
	session.setCheats(cheatsWith({Cheat::God, Cheat::Ammo}));
	REQUIRE(Bot(session).goTo(cell));
	return session;
}

} // namespace

TEST_CASE("A tiros de pistola, un zombi cae y se levanta donde ha caído") {
	for (const Weapon weapon : {Weapon::Pistol, Weapon::Plasma}) {
		CAPTURE(static_cast<int>(weapon));
		Session session = createDuel(createCorridor());
		const Guard& zombie = session.guards()[0];
		for (int frame = 0; frame < 10 * 120 && cellOf(session, zombie) > 4; ++frame) { // sale a por el jugador
			session.step(kStay, kFrame);
		}
		shootDown(session, weapon);
		CHECK(zombie.isDown());
		const int cell = cellOf(session, zombie);
		CHECK(cell <= 4);
		wait(session, kZombieDown - 0.5);
		CHECK(zombie.isDown());
		wait(session, 1);
		CHECK(zombie.isAlive());
		CHECK(zombie.health() == kZombieHealth);
		CHECK(cellOf(session, zombie) == cell);
		wait(session, 20);
		CHECK_FALSE(zombie.isDown()); // y sigue: ha vuelto a por él
	}
}

TEST_CASE("Con algo fuerte, un zombi no se levanta más") {
	for (const Weapon weapon : {Weapon::Shotgun, Weapon::DoubleShotgun, Weapon::Rifle, Weapon::Launcher, Weapon::Axe}) {
		CAPTURE(static_cast<int>(weapon));
		Session session = createDuel(createCorridor());
		shootDown(session, weapon);
		const Guard& zombie = session.guards()[0];
		CHECK_FALSE(zombie.isDown());
		wait(session, 3 * kZombieDown);
		CHECK_FALSE(zombie.isAlive());
		CHECK(session.killCount() == 1);
	}
}

TEST_CASE("A un zombi derribado se lo remata en el suelo, con un hacha o un puñal, si está al alcance") {
	for (const Weapon weapon : {Weapon::Axe, Weapon::Knife}) {
		CAPTURE(static_cast<int>(weapon));
		Session session = createDuel(createCorridor());
		shootDown(session, Weapon::Pistol);
		const Guard& zombie = session.guards()[0];
		session.takeOut(weapon);
		CHECK_FALSE(session.isOnTarget());
		session.step(kFire, kFrame); // desde lejos no llega
		CHECK(zombie.isDown());
		REQUIRE(Bot(session).goTo(cellOf(session, zombie) - 1));
		for (int frame = 0; frame < 3 * 120 && !session.isOnTarget(); ++frame) { // hasta tenerlo delante
			session.turn(std::numbers::pi / 2 - session.look().yaw, -session.look().pitch);
			session.step({.forward = 1}, kFrame);
		}
		CHECK(session.isOnTarget());
		session.takeEvents();
		for (int frame = 0; frame < 120 && zombie.isDown(); ++frame) {
			session.step(kFire, kFrame);
		}
		const std::vector<GameEvent> events = session.takeEvents();
		CHECK(std::find(events.begin(), events.end(), GameEvent::EnemyKilled) != events.end());
		wait(session, 2 * kZombieDown);
		CHECK_FALSE(zombie.isAlive());
	}
}

TEST_CASE("Una granada remata también a los que están en el suelo") {
	Session session = createDuel(createCorridor(9));
	shootDown(session, Weapon::Pistol);
	const Guard& zombie = session.guards()[0];
	REQUIRE(zombie.isDown());
	session.takeOut(Weapon::Launcher);
	for (int frame = 0; frame < 5 * 120 && zombie.isDown(); ++frame) { // el cohete pasa por encima y explota al fondo: hay que acercarse
		const Vec3 way = zombie.position() - Vec3{0, 0.45, 0} - session.position();
		session.turn(std::numbers::pi / 2 - session.look().yaw, std::atan2(way[1], way[0]) - session.look().pitch);
		session.step(kFire, kFrame);
	}
	CHECK_FALSE(zombie.isDown());
	CHECK_FALSE(zombie.isAlive());
}

TEST_CASE("Mientras hay alguien encima, un zombi no se levanta") {
	Session session = createDuel(createCorridor());
	shootDown(session, Weapon::Pistol);
	const Guard& zombie = session.guards()[0];
	REQUIRE(Bot(session).goTo(cellOf(session, zombie)));
	for (int frame = 0; frame < 120 && length(session.position() - zombie.position()) > 0.3; ++frame) {
		const Vec3 way = zombie.position() - session.position();
		session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, 0);
		session.step({.forward = 0.5}, kFrame);
	}
	wait(session, 2 * kZombieDown);
	CHECK(zombie.isDown());
	REQUIRE(Bot(session).goTo(0));
	wait(session, 0.1);
	CHECK(zombie.isAlive());
}

TEST_CASE("Varios zombis a la vez quitan los corazones de uno en uno") {
	Blueprint plan = createCorridor();
	plan.guards = {{3, Patrol::Still, {}, GuardKind::Zombie}, {3, Patrol::Still, {}, GuardKind::Zombie}, {3, Patrol::Still, {}, GuardKind::Zombie}};
	CHECK(plan.takesHearts()); // los botiquines sirven de algo
	Session session(plan);
	CHECK(session.hasHearts());
	REQUIRE(Bot(session).goTo(1));
	const int hearts = session.hearts();
	int bites = 0;
	double last = -10;
	for (double time = 0; time < 30 && session.timesCaught() == 0; time += kFrame) {
		session.step(kStay, kFrame);
		for (const GameEvent event : session.takeEvents()) {
			if (event == GameEvent::Grabbed) {
				CHECK(time - last > 0.9);
				last = time;
				++bites;
			}
		}
	}
	CHECK(bites == hearts - 1); // y con el último, al inicio
	CHECK(session.timesCaught() == 1);
}

TEST_CASE("De un zombi se escapa andando, y oye desde más lejos que los demás") {
	Session chase(createCorridor(16));
	REQUIRE(Bot(chase).goTo(11));
	for (int frame = 0; frame < 5 * 120 && !chase.guards()[0].isChasing(); ++frame) {
		chase.step(kStay, kFrame);
	}
	REQUIRE(chase.guards()[0].isChasing());
	const double before = length(chase.guards()[0].position() - chase.position());
	REQUIRE(Bot(chase).goTo(2));
	CHECK(length(chase.guards()[0].position() - chase.position()) > before + 2);

	// La pistola se oye a 6 pasos; un zombi, a 9.
	for (const auto& [kind, distance, doesHear] : {std::tuple{GuardKind::Plain, 6, true}, {GuardKind::Plain, 8, false}, {GuardKind::Zombie, 9, true}, {GuardKind::Zombie, 10, false}}) {
		CAPTURE(static_cast<int>(kind));
		CAPTURE(distance);
		Session session = createDuel(createCorridor(2 + distance, kind));
		session.takeOut(Weapon::Pistol);
		session.turn(-std::numbers::pi / 2 - session.look().yaw, 0); // hacia el otro lado
		session.step(kFire, kFrame);
		CHECK(session.guards()[0].isSearching() == doesHear);
	}
}

TEST_CASE("A oscuras, un zombi tampoco ve") {
	Blueprint plan = createCorridor();
	std::fill(plan.lights.begin(), plan.lights.end(), Light::Dark);
	Session session(plan);
	REQUIRE(Bot(session).goTo(3));
	wait(session, 3);
	CHECK_FALSE(session.guards()[0].isChasing());
	CHECK(session.guards()[0].isGroping());
}

TEST_CASE("Una prensa remata a los zombis, de pie o en el suelo") {
	Blueprint plan = createCorridor();
	plan.crushers[plan.guards[0].cell] = true;
	Session session(plan);
	session.step(kStay, kFrame);
	wait(session, 3 * kCrusherPeriod);
	CHECK_FALSE(session.guards()[0].isAlive());
	CHECK_FALSE(session.guards()[0].isDown());
}

TEST_CASE("Un zombi no zumba como los demás: gime, y cada uno tiene su aspecto") {
	Blueprint plan = createCorridor(5);
	plan.guards = {{4, Patrol::Still, {}, GuardKind::Zombie}, {4, Patrol::Still, {}, GuardKind::Zombie}, {4, Patrol::Still, {}, GuardKind::Zombie}, {4, Patrol::Still, {}, GuardKind::Zombie}};
	Session session(plan);
	CHECK(strengthOf(hearGuards(session)) == 0);
	CHECK(beastOf(session, 0) == Beast::Guest);
	CHECK(beastOf(session, 1) == Beast::Bellhop);
	CHECK(beastOf(session, 2) == Beast::Cook);
	CHECK(beastOf(session, 3) == Beast::Guest);
	CryListener listener(session);
	int groans = 0;
	for (double time = 0; time < 20; time += kFrame) {
		for (const HeardCry& cry : listener.listen(session, kFrame)) {
			groans += cry.cry == Cry::Idle;
		}
	}
	CHECK(groans >= 4);

	Figure figure = {.kind = FigureKind::Zombie, .variant = 4};
	CHECK(sheetOf(figure) == Sheet::Bellhop);
	figure.age = 1;
	CHECK(sheetOf(figure) == Sheet::BellhopDeath);
	figure.isBurst = true;
	CHECK(sheetOf(figure) == Sheet::BellhopBurst);
}

TEST_CASE("Nueve vigilantes caben en un nivel, y se guardan en su fichero") {
	Blueprint plan = createCorridor(20);
	plan.guards.clear();
	for (int cell = 5; cell < 5 + 2 * kMaxPlacedGuards; cell += 2) {
		plan.guards.push_back({cell, Patrol::Random, {}, GuardKind::Zombie});
	}
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("zombie 9: random") != std::string::npos);
	CHECK(text.find("# 4 to 9 more guards") != std::string::npos);
	std::string error;
	const auto read = readBlueprint(text, error);
	REQUIRE(read);
	CHECK(read->guards == plan.guards);
	CHECK(findProblem(*read).empty());
}
