#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/hearing.h"
#include "core/weapon.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <numbers>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr double kPi = std::numbers::pi;
const Vec3 kEast = {1, 0, 0};

// Un pasillo recto hacia el este, con el inicio en una punta y la salida en la otra. Sin nadie.
Blueprint createCorridor(int length = 9, Light light = Light::Lit) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	plan.layout.exit = length - 1;
	plan.lights.assign(plan.lights.size(), light);
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// El mismo, con esas cosas en la segunda celda y vigilantes quietos en esas otras.
Blueprint createRange(const std::vector<ItemKind>& items, const std::vector<int>& guards, bool areSpiders = false, int length = 9, Light light = Light::Lit) {
	Blueprint plan = createCorridor(length, light);
	for (std::size_t i = 0; i < items.size(); ++i) {
		plan.items.push_back({items[i], static_cast<int>(i) + 1});
	}
	for (const int cell : guards) {
		plan.guards.push_back({cell, Patrol::Still, {}, areSpiders ? GuardKind::Spider : GuardKind::Plain});
	}
	return plan;
}

void run(Session& session, const PlayerInput& input, double seconds) {
	for (double left = seconds; left > 0; left -= kFrame) {
		session.step(input, kFrame);
	}
}

// Quieto, pero con el reloj en marcha.
void wait(Session& session, double seconds) { run(session, {0.001}, seconds); }

// Aprieta el gatillo un instante.
void fire(Session& session) { session.step({.fire = true}, kFrame); }

// Anda hacia el este hasta tener las primeras cosas del pasillo.
void collect(Session& session, int count) {
	session.turn(kPi / 2 - session.look().yaw, 0);
	for (int i = 0; i < 6000 && session.position()[0] < count + 0.5; ++i) { // con tope, por si algo no lo deja llegar
		session.step({1}, kFrame);
	}
	REQUIRE(session.position()[0] >= count + 0.5);
}

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

} // namespace

TEST_CASE("Una bala llega hasta la primera pared, y no pasa por una puerta cerrada ni por el suelo") {
	const Maze maze = createCorridor(9).layout;
	const Hit far = traceShot(maze, true, {0.5, 0.5, 0.5}, kEast, {});
	CHECK(far.target == -1);
	CHECK(far.position[0] == doctest::Approx(9).epsilon(0.01));
	CHECK(far.position[0] < 9); // la chispa se queda a este lado
	const Hit near = traceShot(maze, true, {0.5, 0.5, 0.5}, {0, 0, 1}, {});
	CHECK(near.position[2] == doctest::Approx(1).epsilon(0.05));

	Maze closed = maze; // una puerta cerrada es un paso que falta
	setLink(closed, 3, East, false);
	CHECK(traceShot(closed, true, {0.5, 0.5, 0.5}, kEast, {}).position[0] < 4);

	Maze tower = createEmptyBlueprint({2, 2, 2}).layout;
	setLink(tower, 0, Up, true);
	const Vec3 aim = {0, 1, 0};
	CHECK(traceShot(tower, false, {0.2, 0.5, 0.2}, aim, {}).position[1] > 1.9); // volando no hay suelo
	CHECK(traceShot(tower, true, {0.2, 0.5, 0.2}, aim, {}).position[1] < 1);	// con gravedad, solo por la trampilla
	CHECK(traceShot(tower, true, {kHatchCenter, 0.5, kHatchCenter}, aim, {}).position[1] > 1.9);
}

TEST_CASE("Una bala da al primero que encuentra, y de lejos se perdona algo la puntería") {
	const Maze maze = createCorridor(9).layout;
	const std::vector<Target> targets = {{{6.5, 0.5, 0.5}, 0.3}, {{3.5, 0.5, 0.5}, 0.3}};
	const Hit hit = traceShot(maze, true, {0.5, 0.5, 0.5}, kEast, targets);
	CHECK(hit.target == 1);
	CHECK(hit.position[0] == doctest::Approx(3.2).epsilon(0.01));
	CHECK(traceShot(maze, true, {4.5, 0.5, 0.5}, kEast, targets).target == 0); // el otro queda detrás

	const std::vector<Target> small = {{{6.5, 0.5, 0.75}, 0.17}};
	CHECK(traceShot(maze, true, {0.5, 0.5, 0.5}, kEast, small).target == -1);
	CHECK(traceShot(maze, true, {0.5, 0.5, 0.5}, kEast, small, traitsOf(Weapon::Pistol).help).target == 0);

	// Nunca a través de una pared, por mucho que se perdone.
	Maze closed = maze;
	setLink(closed, 2, East, false);
	CHECK(traceShot(closed, true, {0.5, 0.5, 0.5}, kEast, targets, 1).target == -1);
}

TEST_CASE("Sin arma no se dispara; al coger la primera se saca, y cada tiro gasta uno") {
	Session session(createRange({ItemKind::Pistol}, {}));
	fire(session);
	CHECK(session.takeEvents().empty());
	CHECK_FALSE(session.weapon());

	collect(session, 1);
	CHECK(countEvents(session, GameEvent::WeaponTaken) == 1);
	REQUIRE(session.weapon() == Weapon::Pistol);
	CHECK(session.hasTaken(session.items()[0]));
	CHECK_FALSE(session.hasWeapon(Weapon::Shotgun));
	const int loaded = traitsOf(Weapon::Pistol).loaded;
	CHECK(session.ammoOf(Weapon::Pistol) == loaded);

	fire(session);
	CHECK(session.isFlashing());
	REQUIRE(session.impacts().size() == 1);
	CHECK_FALSE(session.impacts()[0].isBlood);
	fire(session); // aún está cargando
	CHECK(session.ammoOf(Weapon::Pistol) == loaded - 1);
	CHECK(countEvents(session, GameEvent::PistolFired) == 1);
	run(session, {.fire = true}, 1); // con el gatillo apretado, sigue sola
	CHECK(session.ammoOf(Weapon::Pistol) == loaded - 1 - static_cast<int>(1 / traitsOf(Weapon::Pistol).seconds));
	wait(session, 1);
	CHECK_FALSE(session.isFlashing());
	CHECK(session.impacts().empty()); // las chispas se apagan

	run(session, {.fire = true}, 6); // hasta quedarse sin nada
	CHECK(session.ammoOf(Weapon::Pistol) == 0);
	session.takeEvents();
	wait(session, 1);
	fire(session);
	CHECK(countEvents(session, GameEvent::GunEmpty) == 1);
}

TEST_CASE("Una caja lleva munición para todas las armas, y vale aunque aún no se tenga ninguna") {
	Session session(createRange({ItemKind::Ammo, ItemKind::Shotgun, ItemKind::Pistol, ItemKind::Pistol}, {}));
	collect(session, 1);
	CHECK(countEvents(session, GameEvent::AmmoTaken) == 1);
	CHECK_FALSE(session.weapon());
	const WeaponTraits& pistol = traitsOf(Weapon::Pistol);
	const WeaponTraits& shotgun = traitsOf(Weapon::Shotgun);
	CHECK(session.ammoOf(Weapon::Pistol) == pistol.box);
	collect(session, 2);
	CHECK(session.weapon() == Weapon::Shotgun);
	CHECK(session.ammoOf(Weapon::Shotgun) == shotgun.box + shotgun.loaded);
	collect(session, 3);
	CHECK(session.weapon() == Weapon::Pistol);
	session.changeWeapon();
	CHECK(session.weapon() == Weapon::Shotgun);
	session.takeEvents();
	collect(session, 4); // otra pistola: solo son balas, y no la saca
	CHECK(countEvents(session, GameEvent::AmmoTaken) == 1);
	CHECK(session.weapon() == Weapon::Shotgun);
	CHECK(session.ammoOf(Weapon::Pistol) == pistol.box + 2 * pistol.loaded);
}

TEST_CASE("Cambiar de arma lleva un momento, y no sirve para disparar antes") {
	Session session(createRange({ItemKind::Pistol, ItemKind::Shotgun}, {}));
	session.changeWeapon();
	collect(session, 1);
	session.changeWeapon(); // con una sola no hay a cuál cambiar
	CHECK(session.weapon() == Weapon::Pistol);
	collect(session, 2);
	session.takeEvents();
	fire(session);
	REQUIRE(countEvents(session, GameEvent::ShotgunFired) == 1);
	session.changeWeapon();
	CHECK(countEvents(session, GameEvent::WeaponChanged) == 1);
	run(session, {.fire = true}, 0.9); // la escopeta tarda un segundo
	CHECK(countEvents(session, GameEvent::PistolFired) == 0);
	run(session, {.fire = true}, 0.2);
	CHECK(countEvents(session, GameEvent::PistolFired) == 1);

	// Al gastar la que lleva, saca la otra.
	session.changeWeapon();
	run(session, {.fire = true}, 1.1 * traitsOf(Weapon::Shotgun).loaded);
	CHECK(session.ammoOf(Weapon::Shotgun) == 0);
	CHECK(session.weapon() == Weapon::Pistol);
	CHECK(countEvents(session, GameEvent::GunEmpty) == 0);
}

TEST_CASE("Cuatro tiros de pistola tumban a un vigilante, y ya no atrapa a nadie") {
	Session session(createRange({ItemKind::Pistol}, {5}));
	collect(session, 1);
	session.takeEvents();
	int shots = 0;
	while (session.killCount() == 0 && shots < 20) {
		run(session, {.fire = true}, kFrame);
		shots += countEvents(session, GameEvent::PistolFired);
		if (shots == 1 && session.isFlashing()) {
			CHECK(session.guards()[0].isInPain());
			CHECK(session.impacts()[0].isBlood);
		}
	}
	CHECK(shots == kGuardHealth);
	CHECK(session.timesCaught() == 0);
	CHECK_FALSE(session.guards()[0].isAlive());
	CHECK_FALSE(session.isChased());

	// Se le pasa por encima, no se oye, y las balas siguen de largo.
	const Vec3 place = session.guards()[0].position();
	CHECK(hearGuards(session).left == 0);
	fire(session);
	wait(session, 1);
	CHECK(session.guards()[0].secondsDead() > 1);
	CHECK(session.killCount() == 1);
	run(session, {1}, 8);
	CHECK(session.isFinished());
	CHECK(session.timesCaught() == 0);
	CHECK(length(session.guards()[0].position() - place) < 0.01);
}

TEST_CASE("La escopeta mata de un tiro a quien esté al lado, y de lejos no") {
	for (const auto& [cell, isKill] : {std::pair{4, true}, {8, false}}) {
		CAPTURE(cell);
		Blueprint plan = createRange({ItemKind::Pistol, ItemKind::Shotgun}, {cell}, false, 10);
		plan.props = std::vector<Prop>{}; // al romperse levantan polvo, y aquí se cuentan los perdigones
		Session session(plan);
		collect(session, 2);
		session.takeEvents();
		fire(session);
		CHECK(session.killCount() == (isKill ? 1 : 0));
		CHECK(countEvents(session, isKill ? GameEvent::EnemyKilled : GameEvent::EnemyHurt) == 1);
		CHECK(session.impacts().size() == static_cast<std::size_t>(traitsOf(Weapon::Shotgun).pellets));
	}
}

TEST_CASE("El punto de mira se pone rojo solo cuando el tiro daría a alguien") {
	// Desde el inicio, donde no lo atrapan.
	Session session(createRange({}, {2}));
	session.turn(kPi / 2 - session.look().yaw, 0);
	CHECK_FALSE(session.isOnTarget()); // sin arma
	Cheats cheats;
	cheats.set(Cheat::Ammo, true);
	session.setCheats(cheats);
	REQUIRE(session.weapon() == Weapon::Pistol);
	CHECK(session.isOnTarget());
	CHECK(session.impacts().empty()); // apuntar no dispara

	// Un poco a un lado, la pistola falla y la escopeta, que abre, no.
	session.turn(0.3, 0);
	CHECK_FALSE(session.isOnTarget());
	session.changeWeapon();
	CHECK(session.isOnTarget());

	// A un muerto ya no se le apunta.
	session.turn(-0.3, 0);
	for (int i = 0; i < 5 && session.killCount() == 0; ++i) {
		wait(session, 1.1);
		fire(session);
	}
	REQUIRE(session.killCount() == 1);
	CHECK_FALSE(session.isOnTarget());
}

TEST_CASE("Una puerta cerrada también tapa el punto de mira") {
	Blueprint plan = createRange({ItemKind::Pistol}, {6});
	plan.doors.push_back({4, East});
	Session session(plan);
	collect(session, 1);
	CHECK_FALSE(session.isOnTarget());
}

TEST_CASE("Una araña grande aguanta el doble, y las pequeñas mueren de un tiro") {
	Session session(createRange({ItemKind::Pistol, ItemKind::Shotgun, ItemKind::Ammo}, {7}, true));
	collect(session, 3);
	session.takeEvents();
	const auto livingLittleOnes = [&] {
		return std::count_if(session.spiderlings().begin(), session.spiderlings().end(), [](const Spiderling& spiderling) { return spiderling.isAlive(); });
	};
	int shots = 0;
	while (session.killCount() == 0 && shots < 9) {
		run(session, {.fire = true}, kFrame);
		shots += countEvents(session, GameEvent::ShotgunFired);
	}
	CHECK(shots >= 2);
	CHECK(session.killCount() == 1);
	CHECK(session.timesCaught() == 0);
	CHECK(livingLittleOnes() < kBroodSize); // alguna estaba por el medio
	for (const Spiderling& spiderling : session.spiderlings()) {
		if (!spiderling.isAlive()) {
			CHECK_FALSE(spiderling.isClinging());
			CHECK(spiderling.secondsDead() >= 0);
		}
	}
	run(session, {1}, 10); // y muerta, ni pica ni suelta más
	CHECK(session.isFinished());
	CHECK(session.hearts() == kHearts);
}

TEST_CASE("Un disparo lo oyen los que están cerca, que van a mirar; los demás, no") {
	// Un pasillo largo con un codo: nadie ve al jugador.
	Blueprint plan = createEmptyBlueprint({12, 1, 3});
	const Maze& maze = plan.layout;
	for (int x = 0; x < 11; ++x) {
		setLink(plan.layout, maze.indexOf({x, 0, 1}), East, true);
	}
	setLink(plan.layout, maze.indexOf({0, 0, 0}), South, true);
	setLink(plan.layout, maze.indexOf({0, 0, 0}), East, true);
	plan.layout.start = maze.indexOf({1, 0, 0});
	plan.layout.exit = maze.indexOf({5, 0, 2});
	plan.items = {{ItemKind::Pistol, maze.indexOf({0, 0, 0})}};
	const int near = maze.indexOf({4, 0, 1});
	const int far = maze.indexOf({11, 0, 1});
	plan.guards = {{near, Patrol::Still}, {far, Patrol::Still}};
	plan.characters = std::vector<CharacterPlan>{};

	Session session(plan);
	Bot(session).goTo(maze.indexOf({0, 0, 0}));
	REQUIRE(session.weapon());
	session.turn(-kPi / 2 - session.look().yaw, 0); // hacia la pared
	fire(session);
	CHECK(session.guards()[0].isSearching());
	CHECK_FALSE(session.guards()[0].isChasing());
	CHECK_FALSE(session.guards()[1].isSearching());
	// Espera en el inicio, a salvo: el que lo ha oído llega hasta donde sonó, no lo encuentra y se vuelve.
	Bot(session).goTo(maze.start);
	bool hasCome = false;
	for (int i = 0; i < 120 * 30; ++i) {
		wait(session, kFrame);
		hasCome = hasCome || session.guards()[0].position()[0] < 1;
	}
	CHECK(hasCome);
	CHECK(session.timesCaught() == 0);
	CHECK(length(session.guards()[1].position() - centerOf(maze.cellOf(far))) < 0.01);

	// La escopeta la oyen los dos.
	plan.items[0].kind = ItemKind::Shotgun;
	Session loud(plan);
	Bot(loud).goTo(maze.indexOf({0, 0, 0}));
	fire(loud);
	CHECK(loud.guards()[0].isSearching());
	CHECK(loud.guards()[1].isSearching());
}

TEST_CASE("Con un ruido detrás de otro, quien los oye no se queda clavado") {
	Blueprint plan = createRange({ItemKind::Pistol}, {6});
	plan.doors.push_back({3, East}); // no lo ve
	Session session(plan);
	collect(session, 1);
	session.turn(0, -1.5); // al suelo
	const double before = session.guards()[0].position()[0];
	const int full = session.ammoOf(Weapon::Pistol);
	for (int i = 0; i < 120 * 3 && session.guards()[0].position()[0] > before - 1.5; ++i) {
		session.step({.fire = true}, kFrame);
	}
	CHECK(session.guards()[0].position()[0] <= before - 1.5);
	CHECK(session.ammoOf(Weapon::Pistol) <= full - 3); // lo ha oído varias veces
}

TEST_CASE("Quien oye un disparo en el inicio no entra: se queda a la puerta") {
	Blueprint plan = createRange({ItemKind::Pistol}, {6});
	plan.doors.push_back({3, East}); // no lo ve
	Session session(plan);
	collect(session, 1);
	run(session, {-1}, 1.5);
	REQUIRE(session.currentCell() == plan.layout.start);
	fire(session);
	REQUIRE(session.guards()[0].isSearching());
	for (int i = 0; i < 120 * 12; ++i) {
		wait(session, kFrame);
		CHECK(session.maze().indexAt(session.guards()[0].position()) != plan.layout.start);
	}
	CHECK(session.timesCaught() == 0);
}

TEST_CASE("A oscuras, el fogonazo descubre al jugador") {
	Blueprint plan = createRange({ItemKind::Pistol}, {5}, false, 9, Light::Dark);
	Session session(plan);
	collect(session, 1);
	wait(session, 1);
	CHECK(session.isHidden());
	CHECK_FALSE(session.isChased());
	session.turn(kPi, 0); // dispara a la otra pared: no le da
	fire(session);
	CHECK_FALSE(session.isHidden());
	wait(session, kFrame);
	CHECK(session.isChased());
}

TEST_CASE("A quien le dan se para un instante, y sabe de dónde ha venido") {
	Session session(createRange({ItemKind::Pistol}, {8}, false, 10));
	collect(session, 1);
	wait(session, 1);
	REQUIRE_FALSE(session.isChased()); // está más lejos de lo que ve
	fire(session);
	CHECK(session.guards()[0].isInPain());
	const Vec3 before = session.guards()[0].position();
	wait(session, 0.2);
	CHECK(length(session.guards()[0].position() - before) < 0.01);
	wait(session, 0.5);
	CHECK(session.guards()[0].isChasing());
	CHECK(session.guards()[0].position()[0] < before[0]);
}

TEST_CASE("Los muertos siguen muertos aunque otro atrape al jugador, y los heridos no se curan") {
	Session session(createRange({ItemKind::Pistol}, {5, 8}, false, 10));
	collect(session, 1);
	while (session.killCount() == 0) {
		run(session, {.fire = true}, kFrame);
	}
	const int ammo = session.ammoOf(Weapon::Pistol) + (traitsOf(Weapon::Pistol).box + 1) / 2; // la que ha soltado quien ha caído, que está de camino
	for (int i = 0; i < 120 * 60 && session.timesCaught() == 0; ++i) {
		run(session, {session.position()[0] < 5 ? 1.0 : 0.001}, kFrame);
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK(session.currentCell() == session.maze().start);
	CHECK(session.killCount() == 1);
	CHECK(session.ammoOf(Weapon::Pistol) == ammo); // conserva el arma y la munición
	CHECK(session.weapon() == Weapon::Pistol);
}

TEST_CASE("Un muerto no abre las puertas sin llave, y con gravedad acaba en el suelo") {
	Blueprint plan = createRange({ItemKind::Pistol, ItemKind::Shotgun}, {4});
	plan.gravity = true;
	plan.doors.push_back({4, East});
	Session session(plan);
	collect(session, 2);
	while (session.killCount() == 0) {
		run(session, {.fire = true}, kFrame);
	}
	wait(session, 5);
	CHECK_FALSE(session.doors()[0].isOpen);
	CHECK(session.guards()[0].position()[1] == doctest::Approx(0.5));
}

TEST_CASE("Munición sin límite: todas las armas desde el principio, y no se gastan") {
	Session session(createCorridor());
	Cheats cheats;
	cheats.set(Cheat::Ammo, true);
	session.setCheats(cheats);
	CHECK(session.weapon() == Weapon::Pistol);
	session.changeWeapon();
	CHECK(session.weapon() == Weapon::Shotgun);
	run(session, {.fire = true}, 20);
	CHECK(countEvents(session, GameEvent::ShotgunFired) > 15);
	CHECK(session.weapon() == Weapon::Shotgun);
	CHECK(session.hasCheated());
	session.setCheats({});
	CHECK_FALSE(session.weapon()); // y al quitarlo, se van
}

TEST_CASE("Las armas se escriben en el fichero, y si no hay no cambia nada") {
	const Blueprint plain = createCorridor();
	CHECK(writeBlueprint(plain).find("pistol") == std::string::npos);
	const Blueprint plan = createRange({ItemKind::Pistol, ItemKind::Shotgun, ItemKind::Ammo}, {6});
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("|S   P   G   !  ") != std::string::npos);
	CHECK(text.find("# P a pistol") != std::string::npos);
	std::string error;
	const auto copy = readBlueprint(text, error);
	CAPTURE(error);
	REQUIRE(copy);
	CHECK(copy->items == plan.items);
	CHECK(copy->hasWeapons());
}

TEST_CASE("La revisión avisa de un arma a la que no se llega y de la munición sin arma") {
	const auto textOf = [](const Blueprint& plan) {
		const std::vector<Problem> problems = checkBlueprint(plan);
		CHECK((problems.empty() || !problems[0].isSerious)); // sin armas también se termina
		return problems.empty() ? std::string() : problems[0].text;
	};
	Blueprint plan = createRange({ItemKind::Pistol, ItemKind::Ammo}, {});
	CHECK(textOf(plan).empty());
	plan.items[0].cell = 12; // en la fila cerrada
	CHECK(textOf(plan).find("can't be reached") != std::string::npos);
	plan.items.erase(plan.items.begin());
	CHECK(textOf(plan).find("no weapon") != std::string::npos);
}

TEST_CASE("Al azar, las armas van en celdas libres a las que se llega: la pistola, cerca del inicio") {
	for (int i = 0; i < 40; ++i) {
		Level level;
		level.id = "prueba";
		level.seed = "armas" + std::to_string(i);
		level.size = 4 + i % 5;
		level.gravity = i % 2 == 0;
		level.crystals = 3;
		level.guards = 1 + i % 3;
		level.doors = i % 4;
		level.secrets = i % 3;
		level.weapons = 0;
		CAPTURE(level.seed);
		const Blueprint without = createBlueprint(level);
		CHECK(without.items.empty());
		level.weapons = 1 + i % 2;
		const Blueprint plan = createBlueprint(level);
		CHECK(plan.layout.links == without.layout.links); // lo demás no cambia
		CHECK(plan.crystals == without.crystals);
		CHECK(checkBlueprint(plan).empty());

		std::set<int> cells;
		int boxes = 0;
		for (const ItemPlan& item : plan.items) {
			CHECK(cells.insert(item.cell).second);
			boxes += item.kind == ItemKind::Ammo;
			Blueprint rest = plan;
			std::erase(rest.items, item);
			CHECK_FALSE(rest.isTaken(item.cell));
		}
		REQUIRE(!plan.items.empty());
		CHECK(plan.items[0].kind == ItemKind::Pistol);
		CHECK(stepsFrom(layoutWithoutSecrets(plan), plan.layout.start)[plan.items[0].cell] <= 4);
		CHECK(boxes == level.guards + level.weapons);
		CHECK(plan.hasItem(ItemKind::Shotgun) == (level.weapons == 2));
		CHECK(plan.hasItem(ItemKind::Barrel));
	}
}

TEST_CASE("En «El cuartel» se llega a la llave sin despertar a nadie, y un tiro los despierta a los tres") {
	const auto level = std::find_if(campaignLevels().begin(), campaignLevels().end(), [](const Level& l) { return l.id == "h14"; });
	REQUIRE(level != campaignLevels().end());
	Session quiet(*level);
	const Maze& maze = quiet.maze();
	Bot bot(quiet);
	const auto cell = [&](int x, int z) { return maze.indexOf({x - 1, 0, z - 1}); };
	REQUIRE(bot.follow({maze.cellOf(cell(6, 2)), maze.cellOf(cell(6, 4)), maze.cellOf(cell(6, 5)), maze.cellOf(cell(5, 6))}));
	CHECK(quiet.locks()[0].hasKey);
	CHECK(quiet.timesCaught() == 0);
	for (const Guard& guard : quiet.guards()) {
		CHECK(length(guard.position() - centerOf(maze.cellOf(maze.indexAt(guard.position())))) < 0.01); // siguen en su sitio
		CHECK_FALSE(guard.isChasing());
	}

	Session noisy(*level);
	REQUIRE(Bot(noisy).follow({maze.cellOf(cell(3, 4))}));
	REQUIRE(noisy.weapon() == Weapon::Pistol);
	fire(noisy);
	CHECK(std::count_if(noisy.guards().begin(), noisy.guards().end(), [](const Guard& guard) { return guard.isSearching(); }) == 0); // desde aquí no llega
	Cheats cheats;
	cheats.set(Cheat::Ammo, true);
	noisy.setCheats(cheats);
	noisy.changeWeapon();
	REQUIRE(Bot(noisy).follow({maze.cellOf(cell(1, 1))}));
	fire(noisy);
	CHECK(std::all_of(noisy.guards().begin(), noisy.guards().end(), [](const Guard& guard) { return guard.isSearching(); }));
}
