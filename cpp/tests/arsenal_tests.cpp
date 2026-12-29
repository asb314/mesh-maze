#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/recording.h"
#include "core/thing_sound.h"
#include "core/weapon.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <numbers>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr double kPi = std::numbers::pi;

// Un pasillo recto hacia el este, con el arma al lado del inicio y vigilantes quietos en esas celdas.
Blueprint createRange(ItemKind weapon, const std::vector<int>& guards, Light light = Light::Lit, int length = 10) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	plan.layout.exit = length - 1;
	plan.lights.assign(plan.lights.size(), light);
	plan.characters = std::vector<CharacterPlan>{};
	plan.props = std::vector<Prop>{};
	plan.items = {{weapon, 1}};
	for (const int cell : guards) {
		plan.guards.push_back({cell, Patrol::Still});
	}
	return plan;
}

void run(Session& session, const PlayerInput& input, double seconds) {
	for (double left = seconds; left > 0; left -= kFrame) {
		session.step(input, kFrame);
	}
}

void wait(Session& session, double seconds) { run(session, {0.001}, seconds); }

void fire(Session& session) { session.step({.fire = true}, kFrame); }

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

// Anda hacia el este hasta esa x.
void walkTo(Session& session, double x) {
	session.turn(kPi / 2 - session.look().yaw, 0);
	while (session.position()[0] < x) {
		session.step({1}, kFrame);
	}
}

} // namespace

TEST_CASE("El hacha solo llega a quien está al lado, no gasta munición y no la oye nadie") {
	Session session(createRange(ItemKind::Axe, {5, 9}, Light::Dark));
	walkTo(session, 1.5);
	REQUIRE(session.weapon() == Weapon::Axe);
	wait(session, 1);
	session.takeEvents();
	fire(session);
	CHECK_FALSE(session.isOnTarget());
	CHECK_FALSE(session.isFlashing()); // no hay fogonazo que lo delate
	std::vector<GameEvent> events = session.takeEvents();
	CHECK(std::count(events.begin(), events.end(), GameEvent::AxeSwung) == 1);
	CHECK(std::count(events.begin(), events.end(), GameEvent::AxeStuck) == 0); // al aire
	wait(session, 1);
	for (const Guard& guard : session.guards()) {
		CHECK_FALSE(guard.isSearching());
	}

	walkTo(session, 4.4); // a su lado, a oscuras: aún no ha reaccionado
	REQUIRE(session.isOnTarget());
	session.takeEvents();
	fire(session);
	events = session.takeEvents();
	CHECK(std::count(events.begin(), events.end(), GameEvent::AxeStuck) == 1);
	CHECK(std::count(events.begin(), events.end(), GameEvent::EnemyKilled) == 1);
	CHECK_FALSE(session.guards()[0].isAlive()); // de un golpe
	wait(session, 1);
	CHECK_FALSE(session.guards()[1].isSearching());
	run(session, {.fire = true}, 30);
	CHECK(countEvents(session, GameEvent::GunEmpty) == 0);
}

TEST_CASE("A quien ya viene hacia el jugador, el hacha tiene que darle dos veces") {
	Session session(createRange(ItemKind::Axe, {5}));
	walkTo(session, 1.5);
	while (!session.isOnTarget()) { // lo ha visto de lejos, y se acerca
		wait(session, kFrame);
	}
	REQUIRE_FALSE(session.guards()[0].isUnready());
	fire(session);
	CHECK(session.guards()[0].health() == kGuardHealth - traitsOf(Weapon::Axe).damage);
	run(session, {.fire = true}, 1);
	CHECK_FALSE(session.guards()[0].isAlive());
	CHECK(session.timesCaught() == 0);
}

TEST_CASE("Las armas se cambian en rueda, hacia los dos lados, y también se elige una") {
	Blueprint plan = createRange(ItemKind::Pistol, {});
	for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
		const auto kind = static_cast<Weapon>(weapon);
		CHECK(weaponOf(itemOf(kind)) == kind);
		if (kind != Weapon::Shotgun) { // esa no la tiene
			plan.items.push_back({itemOf(kind), weapon + 1});
		}
	}
	CHECK_FALSE(weaponOf(ItemKind::Ammo));
	std::erase(plan.items, ItemPlan{ItemKind::Pistol, 1});
	plan.items.push_back({ItemKind::Pistol, 1});
	Session session(plan);
	walkTo(session, 5.5);
	CHECK(session.weapon() == Weapon::Launcher); // la última que ha cogido
	session.changeWeapon();
	CHECK(session.weapon() == Weapon::Pistol);
	session.changeWeapon();
	CHECK(session.weapon() == Weapon::Axe); // se salta la que no tiene
	session.changeWeapon(-1);
	session.changeWeapon(-1);
	CHECK(session.weapon() == Weapon::Launcher);
	session.takeOut(Weapon::Shotgun);
	CHECK(session.weapon() == Weapon::Launcher);
	CHECK(giveOrder(session, {Order::Kind::Weapon, static_cast<int>(Weapon::Plasma) + 1}));
	CHECK(session.weapon() == Weapon::Plasma);
	CHECK(giveOrder(session, {Order::Kind::Weapon, -1}));
	CHECK(session.weapon() == Weapon::Axe);

	// Al quedarse sin munición, saca otra; el lanzacohetes, nunca por su cuenta.
	session.takeOut(Weapon::Pistol);
	run(session, {.fire = true}, 0.5 * traitsOf(Weapon::Pistol).loaded);
	CHECK(session.weapon() == Weapon::Plasma);
	run(session, {.fire = true}, 0.2 * traitsOf(Weapon::Plasma).loaded);
	CHECK(session.weapon() == Weapon::Axe);
	CHECK(session.ammoOf(Weapon::Launcher) == traitsOf(Weapon::Launcher).loaded);

	// Con las teclas. Tres de ellas valen para dos armas.
	walkTo(session, 8.5);
	session.takeOut(Weapon::Plasma);
	CHECK(session.weaponOfKey(0) == Weapon::Pistol);
	session.takeOut(Weapon::Pistol);
	CHECK(session.weaponOfKey(0) == Weapon::Pistols);
	session.takeOut(Weapon::Pistols);
	CHECK(session.weaponOfKey(0) == Weapon::Pistol);
	CHECK(session.weaponOfKey(1) == Weapon::DoubleShotgun); // la otra no la tiene
	CHECK(session.weaponOfKey(2) == Weapon::Axe);
	CHECK(session.weaponOfKey(3) == Weapon::Plasma);
	CHECK(session.weaponOfKey(4) == Weapon::Launcher);
}

TEST_CASE("El plasma tarda en llegar, y cada descarga quita un punto; con fuerza, cuatro") {
	for (const bool isStrong : {false, true}) {
		Blueprint plan = createRange(ItemKind::Plasma, {8});
		plan.guards[0].kind = GuardKind::Spider;
		if (isStrong) {
			plan.items.push_back({ItemKind::Strength, 2});
		}
		Session session(plan);
		walkTo(session, 2.5);
		wait(session, 0.5);
		const int before = session.ammoOf(Weapon::Plasma);
		fire(session);
		CHECK(session.ammoOf(Weapon::Plasma) == before - 1);
		REQUIRE(session.missiles().size() == 1);
		CHECK_FALSE(session.missiles()[0].thrower);
		wait(session, 0.1);
		CHECK(session.guards()[0].health() == kSpiderHealth); // va de camino
		wait(session, 1);
		CHECK(session.guards()[0].health() == kSpiderHealth - (isStrong ? kStrength : 1));
		CHECK(session.missiles().empty());
		CHECK(session.guards()[0].isChasing()); // sabe de dónde ha venido
	}
}

TEST_CASE("Un cohete tira la pared agrietada y mata a los que están juntos") {
	Blueprint plan = createRange(ItemKind::Launcher, {});
	plan.guards = {{7, Patrol::Still}, {17, Patrol::Still}}; // uno detrás del otro, doblando la esquina
	setLink(plan.layout, 7, South, true);
	plan.doors.push_back({4, East, true, true});
	Session session(plan);
	REQUIRE(session.weapon() == std::nullopt);
	walkTo(session, 1.5);
	CHECK(session.ammoOf(Weapon::Launcher) == traitsOf(Weapon::Launcher).loaded);
	ThingListener listener(session);
	session.takeEvents();
	int blasts = 0;
	const auto shoot = [&] {
		for (int frame = 0; frame < 240; ++frame) {
			session.step({0.001, 0, false, false, frame == 0}, kFrame);
			const std::vector<GameEvent> events = session.takeEvents();
			const std::vector<HeardThing> sounds = listener.listen(session, events);
			blasts += static_cast<int>(std::count_if(sounds.begin(), sounds.end(), [](const HeardThing& thing) { return thing.sound == ThingSound::Explosion; }));
		}
	};
	shoot();
	CHECK(session.secrets()[0].isFound);
	CHECK(session.hearts() == kHearts); // desde lejos no le pasa nada
	CHECK(blasts == 1);					// y se oye una vez
	shoot();
	CHECK(session.killCount() == 2);
	CHECK(blasts == 2);
}

TEST_CASE("Un cohete de cerca hiere también a quien lo lanza, y puede acabar con él") {
	Session session(createRange(ItemKind::Launcher, {}));
	walkTo(session, 1.5);
	session.turn(kPi / 2, 0); // hacia la pared, a media celda
	session.takeEvents();
	fire(session);
	wait(session, 0.5);
	CHECK(countEvents(session, GameEvent::Blasted) == 1);
	CHECK(session.hearts() == kHearts - 2);
	run(session, {0.001, 0, false, false, true}, 1.5);
	CHECK(session.timesCaught() == 1);
	CHECK(session.currentCell() == session.maze().start);
	CHECK(session.missiles().empty());
}

TEST_CASE("El plasma y los cohetes rompen el espejo en el que acaban") {
	for (const ItemKind weapon : {ItemKind::Plasma, ItemKind::Launcher}) {
		Blueprint plan = createRange(weapon, {});
		plan.props = {{PropKind::Mirror, 9, East, 0}, {PropKind::Mirror, 5, North, 0}};
		Session session(plan);
		walkTo(session, 1.5);
		session.takeEvents();
		fire(session);
		wait(session, 3);
		CHECK(countEvents(session, GameEvent::PropBroken) == 1);
		CHECK(session.fragileProps()[0].isBroken); // el del fondo del pasillo
		CHECK_FALSE(session.fragileProps()[1].isBroken); // por delante de este solo ha pasado
	}
}

TEST_CASE("Un cohete enciende los barriles, y si sale por una ventana se pierde") {
	Blueprint plan = createRange(ItemKind::Launcher, {});
	plan.items.push_back({ItemKind::Barrel, 8});
	Session session(plan);
	walkTo(session, 1.5);
	fire(session);
	wait(session, 3);
	CHECK(session.barrels()[0].state == Barrel::State::Gone);

	plan = createRange(ItemKind::Launcher, {});
	plan.windows.push_back({9, East, true});
	Session open(plan);
	walkTo(open, 1.5);
	open.takeEvents();
	fire(open);
	wait(open, 3);
	const std::vector<GameEvent> events = open.takeEvents();
	CHECK(std::count(events.begin(), events.end(), GameEvent::GlassBroken) == 1);
	CHECK(std::count(events.begin(), events.end(), GameEvent::Exploded) == 0);
	CHECK(open.missiles().empty());
}

TEST_CASE("Con todas las armas, un laberinto al azar las trae todas, y lo demás no cambia") {
	for (int i = 0; i < 24; ++i) {
		Level level;
		level.id = "prueba";
		level.seed = "arsenal" + std::to_string(i);
		level.size = 5 + i % 5;
		level.gravity = i % 2 == 0;
		level.guards = 1 + i % 3;
		level.doors = i % 3;
		level.weapons = 2;
		CAPTURE(level.seed);
		const Blueprint two = createBlueprint(level);
		level.weapons = kMostWeapons;
		const Blueprint all = createBlueprint(level);
		CHECK(all.layout.links == two.layout.links);
		CHECK(checkBlueprint(all).empty());
		std::set<int> cells;
		for (const ItemPlan& item : all.items) {
			CHECK(cells.insert(item.cell).second);
		}
		for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
			CHECK(all.hasItem(itemOf(static_cast<Weapon>(weapon))));
		}
	}
}

TEST_CASE("Las armas nuevas se escriben en el fichero, y sin ellas sigue igual que antes") {
	Blueprint plan = createRange(ItemKind::Pistol, {});
	CHECK(writeBlueprint(plan).find("# P a pistol, G a shotgun, ! a box of ammunition for both.\n") != std::string::npos);
	CHECK(writeBlueprint(plan).find("rocket") == std::string::npos);
	plan.items = {{ItemKind::Axe, 1}, {ItemKind::Plasma, 2}, {ItemKind::Launcher, 3}};
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("|S   X   Z   J ") != std::string::npos);
	std::string error;
	const auto copy = readBlueprint(text, error);
	CAPTURE(error);
	REQUIRE(copy);
	CHECK(copy->items == plan.items);
	CHECK(copy->hasWeapons());
	CHECK(copy->usesAmmo());
}

TEST_CASE("La revisión sabe lo que hace cada arma") {
	const auto textOf = [](const Blueprint& plan) {
		const std::vector<Problem> problems = checkBlueprint(plan);
		return problems.empty() ? std::string() : problems[0].text;
	};
	Blueprint plan = createRange(ItemKind::Axe, {4});
	CHECK(textOf(plan).empty()); // está en el único camino, pero con un hacha siempre se puede con él
	plan.items.push_back({ItemKind::Ammo, 2});
	CHECK(textOf(plan).find("no weapon that uses it") != std::string::npos);
	plan.items = {{ItemKind::Launcher, 1}};
	plan.guards.clear();
	setLink(plan.layout, 12, East, true);
	plan.doors.push_back({2, South, true, true});
	setLink(plan.layout, 2, South, true);
	CHECK(textOf(plan).empty());
	plan.items[0].kind = ItemKind::Shotgun;
	CHECK(textOf(plan).find("no rocket launcher") != std::string::npos);
	plan.items[0] = {ItemKind::Plasma, 15}; // en la fila cerrada
	plan.doors.clear();
	setLink(plan.layout, 2, South, false);
	CHECK(textOf(plan).find("a weapon or a box") != std::string::npos);
}

TEST_CASE("Una grabación no admite un arma que no existe") {
	Recording recording;
	recording.blueprint = createRange(ItemKind::Axe, {});
	recording.add({Order::Kind::Weapon, kWeaponCount});
	recording.add({Order::Kind::Weapon, -1});
	recording.add({Order::Kind::Weapon});
	recording.add({Order::Kind::Step});
	CHECK(recording.toText().find("\nw\n") != std::string::npos); // como en las grabaciones de antes
	REQUIRE(Recording::fromText(recording.toText()));
	CHECK(Recording::fromText(recording.toText())->orders == recording.orders);
	recording.add({Order::Kind::Weapon, kWeaponCount + 1});
	CHECK_FALSE(Recording::fromText(recording.toText()));
}
