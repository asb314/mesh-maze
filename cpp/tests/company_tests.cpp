// Varias personas en la misma partida.
#include "bot.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/level.h"
#include "core/random.h"
#include "core/trig.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto de doce celdas, con el inicio en una punta y la salida en la otra.
Blueprint createCorridor(const std::vector<ItemPlan>& items = {}) {
	Blueprint plan = createEmptyBlueprint({12, 1, 3});
	for (int x = 0; x < 11; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = 11;
	plan.gravity = true;
	plan.items = items;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Lleva a una de las dos hasta esa celda. La otra se queda quieta.
bool send(Session& session, int who, int cell) {
	session.watch(who);
	return Bot(session).goTo(cell);
}

void wait(Session& session, double seconds) {
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
}

bool hasHeard(Session& session, int who, GameEvent event) {
	const std::vector<GameEvent>& events = session.player(who).events;
	return std::find(events.begin(), events.end(), event) != events.end();
}

} // namespace

TEST_CASE("Salen una al lado de la otra, y el laberinto acaba cuando han llegado las dos") {
	Session session(createCorridor(), 2);
	CHECK(session.playerCount() == 2);
	CHECK(session.player(0).cell == session.player(1).cell);
	CHECK(length(session.player(0).position - session.player(1).position) > 0.2);

	REQUIRE(send(session, 1, 11));
	wait(session, 1);
	CHECK_FALSE(session.isFinished());
	CHECK(session.isWaiting());
	CHECK(session.stars() == 0);
	CHECK(hasHeard(session, 1, GameEvent::ExitWaiting));
	CHECK(hasHeard(session, 0, GameEvent::PartnerAtExit));
	CHECK(session.player(0).cell == 0);

	REQUIRE(send(session, 0, 11));
	CHECK(session.isFinished());
	CHECK(hasHeard(session, 0, GameEvent::ExitReached));
	CHECK(hasHeard(session, 1, GameEvent::ExitReached));
	CHECK(session.stars() != 0);
}

TEST_CASE("Si la que esperaba en la salida se va, hay que volver a juntarse") {
	Session session(createCorridor(), 2);
	REQUIRE(send(session, 1, 11));
	REQUIRE(send(session, 1, 9));
	CHECK_FALSE(session.isWaiting());
	REQUIRE(send(session, 0, 11));
	CHECK_FALSE(session.isFinished());
	REQUIRE(send(session, 1, 11));
	CHECK(session.isFinished());
}

TEST_CASE("Cada cosa está para las dos; los cristales y el plano son de todos") {
	Blueprint plan = createCorridor({{ItemKind::Shotgun, 2}, {ItemKind::Plan, 3}});
	plan.crystals = {4};
	Session session(plan, 2);
	REQUIRE(send(session, 0, 6));
	CHECK(session.hasWeapon(Weapon::Shotgun));
	CHECK(session.hasTaken(session.items()[0]));
	CHECK(session.hasTaken(session.items()[1]));
	CHECK(session.takenCount() == 1);
	session.watch(1);
	CHECK_FALSE(session.hasWeapon(Weapon::Shotgun));
	CHECK_FALSE(session.hasTaken(session.items()[0]));
	CHECK(session.hasTaken(session.items()[1])); // solo hay uno
	CHECK(hasHeard(session, 1, GameEvent::CrystalTaken));
	CHECK_FALSE(hasHeard(session, 1, GameEvent::WeaponTaken));
	REQUIRE(send(session, 1, 6));
	CHECK(session.hasWeapon(Weapon::Shotgun));
	CHECK(session.takenCount() == 1);
}

TEST_CASE("La llave que coge una le abre la puerta a la otra") {
	Blueprint plan = createCorridor();
	setLink(plan.layout, 0, South, true); // un cuarto con la llave, al lado del inicio
	plan.locks[0] = {.cell = 5, .direction = East, .keyCell = 12};
	Session session(plan, 2);
	REQUIRE(send(session, 0, 12));
	CHECK(session.locks()[0].hasKey);
	CHECK(hasHeard(session, 1, GameEvent::KeyTaken));
	REQUIRE(send(session, 1, 5));
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	for (int frame = 0; frame < 240; ++frame) {
		session.step({1, 0, false, false}, kFrame);
	}
	CHECK(session.locks()[0].isOpen);
	CHECK(session.player(1).cell > 5);
	CHECK(session.player(0).cell == 12);
}

TEST_CASE("Una puerta con tiempo no se cierra encima de nadie, tampoco de la otra") {
	Blueprint plan = createCorridor();
	setLink(plan.layout, 0, South, true);
	plan.locks[0] = {.cell = 3, .direction = East, .keyCell = 12, .isLever = true, .isTimed = true};
	Session session(plan, 2);
	REQUIRE(send(session, 0, 12));
	session.push();
	REQUIRE(session.locks()[0].isOpen);
	// La segunda se queda justo en el paso, mientras la primera sigue lejos.
	session.watch(1);
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	for (int frame = 0; frame < 1200 && session.position()[0] < 4; ++frame) {
		session.step({1, 0, false, false}, kFrame);
	}
	REQUIRE(session.position()[0] == doctest::Approx(4).epsilon(0.02));
	wait(session, 15);
	CHECK(session.locks()[0].isOpen);
	REQUIRE(send(session, 1, 6));
	wait(session, 10);
	CHECK_FALSE(session.locks()[0].isOpen);
}

TEST_CASE("Al que atrapan vuelve al principio; la otra persona sigue donde estaba") {
	Blueprint plan = createCorridor({{ItemKind::Pistol, 1}});
	plan.guards = {{8, Patrol::Still}};
	Session session(plan, 2);
	REQUIRE(send(session, 1, 2));
	session.watch(0);
	for (int frame = 0; frame < 2400 && session.timesCaught() == 0; ++frame) {
		session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
		session.step({1, 0, false, false}, kFrame);
	}
	CHECK(session.timesCaught() == 1);
	CHECK(session.player(0).cell == 0);
	CHECK(session.player(1).cell == 2);
	CHECK(hasHeard(session, 0, GameEvent::Caught));
	CHECK_FALSE(hasHeard(session, 0, GameEvent::PartnerCaught));
	CHECK(hasHeard(session, 1, GameEvent::PartnerCaught));
	CHECK_FALSE(hasHeard(session, 1, GameEvent::Caught));
	CHECK(session.hasWeapon(Weapon::Pistol)); // lo que lleva encima no lo pierde
}

TEST_CASE("Un vigilante va a por quien ve, y a quien espera en la salida no lo ve") {
	Blueprint plan = createCorridor();
	plan.layout.exit = 5;
	plan.guards = {{9, Patrol::Still}};
	Session session(plan, 2);
	// La segunda espera en la salida, más cerca del vigilante que la primera, que está en el inicio: ninguna corre peligro.
	REQUIRE(send(session, 1, 5));
	wait(session, 20);
	REQUIRE(session.isWaiting());
	CHECK(session.timesCaught() == 0);
	CHECK_FALSE(session.isChased());
	// En cuanto sale de ahí hacia él, la persigue a ella y no a la otra.
	session.watch(1);
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	bool isAfterHer = false;
	for (int frame = 0; frame < 600 && session.timesCaught() == 0; ++frame) {
		session.step({1, 0, false, false}, kFrame);
		isAfterHer = isAfterHer || session.isChased();
		session.watch(0);
		CHECK_FALSE(session.isChased());
		session.watch(1);
	}
	CHECK(isAfterHer);
	CHECK(session.timesCaught() == 1);
	CHECK(session.player(1).cell == 0);
}

TEST_CASE("El ídolo solo se pierde si atrapan a quien lo lleva, y si se acaba el tiempo vuelven las dos") {
	Blueprint plan = createCorridor({{ItemKind::Idol, 3}});
	plan.burning[6] = true;
	Session session(plan, 2);
	REQUIRE(send(session, 0, 4));
	REQUIRE(session.isEscaping());
	// La otra se quema hasta que la mandan al principio.
	REQUIRE(send(session, 1, 6));
	for (int frame = 0; frame < 120 * 60 && session.timesCaught() == 0; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	REQUIRE(session.timesCaught() == 1);
	REQUIRE(session.player(1).cell == 0);
	CHECK(session.isEscaping());
	for (int frame = 0; frame < 120 * 300 && session.isEscaping(); ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	CHECK(session.needsIdol());
	CHECK(session.player(0).cell == 0);
	CHECK(session.player(1).cell == 0);
	CHECK(hasHeard(session, 0, GameEvent::TimeOut));
	CHECK(hasHeard(session, 1, GameEvent::TimeOut));
}

TEST_CASE("Un ascensor lleva a las dos a la vez, y también a una sola") {
	Blueprint plan = createEmptyBlueprint({4, 2, 2});
	Maze& maze = plan.layout;
	for (int x = 0; x < 3; ++x) {
		setLink(maze, maze.indexOf({x, 0, 0}), East, true);
		setLink(maze, maze.indexOf({x, 1, 0}), East, true);
	}
	const int shaft = maze.indexOf({3, 0, 0});
	setLink(maze, shaft, Up, true);
	maze.exit = maze.indexOf({0, 1, 0});
	plan.lifts = {shaft};
	plan.gravity = true;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	Session session(plan, 2);
	// Van las dos hacia él a la vez, cada una por su lado del pasillo.
	std::vector<PlayerInput> inputs(2);
	double highest = 0;
	for (int frame = 0; frame < 120 * 12; ++frame) {
		for (int who = 0; who < 2; ++who) {
			session.watch(who);
			const Vec3 way = Vec3{3.5, 0, who == 0 ? 0.4 : 0.6} - session.position();
			session.turn(angleOf(way[0], -way[2]) - session.look().yaw, 0);
			inputs[who] = {std::min(1.0, lengthOf(way[0], way[2]) / 0.05), 0, false, false};
		}
		session.stepAll(inputs, kFrame);
		highest = std::max(highest, std::min(session.player(0).position[1], session.player(1).position[1]));
		if (session.lifts()[0].isMoving()) {
			CHECK(session.player(0).position[1] == doctest::Approx(session.player(1).position[1]));
		}
	}
	CHECK(highest > 1); // han subido juntas
	// La que sale puede volver a bajar sin la otra: el ascensor obedece a quien va encima.
	session.watch(1);
	REQUIRE(session.position()[1] > 1);
	REQUIRE(send(session, 0, maze.indexOf({1, 1, 0})));
	CHECK(session.player(1).position[1] > 1);
	session.watch(1);
	for (int frame = 0; frame < 240; ++frame) {
		session.step({0, 0, false, true}, kFrame);
	}
	CHECK(session.player(1).position[1] < 1);
	CHECK(session.player(0).position[1] > 1);
}

TEST_CASE("Cada persona rescatada sigue a quien la encuentra") {
	Session session(createCorridor({{ItemKind::Survivor, 3}, {ItemKind::Survivor, 7}}), 2);
	REQUIRE(send(session, 0, 5));
	REQUIRE(session.player(0).line.size() == 1);
	CHECK(session.isExitClosed());
	REQUIRE(send(session, 1, 9));
	CHECK(session.player(0).line == std::vector<int>{0});
	CHECK(session.player(1).line == std::vector<int>{1});
	CHECK_FALSE(session.isExitClosed());
	const auto cellOf = [&](int number) { return session.layout().indexAt(session.survivors()[number].position()); };
	CHECK(std::abs(cellOf(0) - session.player(0).cell) <= 1);
	CHECK(std::abs(cellOf(1) - session.player(1).cell) <= 1);
}

TEST_CASE("Un barril que explota le quita vida a las dos") {
	Blueprint plan = createCorridor({{ItemKind::Pistol, 1}});
	plan.items.push_back({ItemKind::Barrel, 5});
	Session session(plan, 2, {.hasFriendlyFire = false}); // sin fuego amigo: la segunda está en medio, y pararía los tiros
	REQUIRE(send(session, 1, 4));
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	while (session.position()[0] < 4.6) {
		session.step({1, 0, false, false}, kFrame);
	}
	REQUIRE(send(session, 0, 3));
	const Vec3 way = session.barrels()[0].position - session.position();
	session.turn(angleOf(way[0], -way[2]) - session.look().yaw, angleOf(way[1], lengthOf(way[0], way[2])) - session.look().pitch);
	for (int shot = 0; shot < 10 && session.barrels()[0].state != Barrel::State::Gone; ++shot) {
		session.step({.fire = true}, kFrame);
		wait(session, 0.6);
	}
	REQUIRE(session.barrels()[0].state == Barrel::State::Gone);
	CHECK(session.player(1).hearts < session.fullHearts());
	CHECK(hasHeard(session, 0, GameEvent::Exploded));
	CHECK(hasHeard(session, 1, GameEvent::Exploded));
}

TEST_CASE("Caben cuatro, cada una en su sitio, y el laberinto acaba cuando han llegado todas") {
	Session session(createCorridor(), kMostPlayers);
	for (int one = 0; one < kMostPlayers; ++one) {
		CHECK(session.player(one).cell == 0);
		for (int other = 0; other < one; ++other) {
			CAPTURE(one);
			CAPTURE(other);
			CHECK(length(session.player(one).position - session.player(other).position) > 0.2);
		}
	}
	for (const int who : {2, 0, 3}) {
		REQUIRE(send(session, who, 11));
		CHECK_FALSE(session.isFinished());
		CHECK(session.player(1).newsFrom == who);
	}
	REQUIRE(send(session, 1, 11));
	CHECK(session.isFinished());
}

TEST_CASE("Si alguien se va, los demás siguen: ya no lo esperan, ni lo persigue nadie") {
	Blueprint plan = createCorridor({{ItemKind::Survivor, 2}, {ItemKind::Idol, 3}});
	plan.guards = {{9, Patrol::Still}};
	Session session(plan, 3);
	REQUIRE(send(session, 1, 4));
	REQUIRE(session.player(1).line.size() == 1);
	REQUIRE(session.isEscaping());
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	for (int frame = 0; frame < 600 && !session.isChased(); ++frame) {
		session.step({1, 0, false, false}, kFrame);
	}
	REQUIRE(session.isChased());

	session.watch(1);
	session.leave();
	CHECK(session.player(1).isGone);
	CHECK_FALSE(session.isChased());
	CHECK(session.isEscaping()); // el ídolo no se pierde
	CHECK(session.player(0).line.size() + session.player(2).line.size() == 1);
	CHECK(hasHeard(session, 0, GameEvent::PartnerGone));
	CHECK(session.player(0).newsFrom == 1);
	const Vec3 left = session.player(1).position;
	session.watch(0);
	wait(session, 2);
	CHECK(session.player(1).position == left);
	CHECK(session.timesCaught() == 0);

	session.leave(); // quien ha creado la partida no se puede ir de ella
	CHECK_FALSE(session.player(0).isGone);
}

TEST_CASE("Quien se va no deja a los demás esperando en la salida") {
	Session session(createCorridor(), 3);
	REQUIRE(send(session, 0, 11));
	REQUIRE(send(session, 1, 11));
	CHECK_FALSE(session.isFinished());
	session.watch(2);
	session.leave();
	session.watch(0);
	wait(session, 0.1);
	CHECK(session.isFinished());
}

namespace {

// La primera persona, con esa arma, a una celda de la segunda y mirándola; las dos, lejos del inicio.
Session createDuel(ItemKind weapon, bool hasFriendlyFire = true) {
	Session session(createCorridor({{weapon, 2}, {ItemKind::Ammo, 1}}), 2, {.hasFriendlyFire = hasFriendlyFire});
	REQUIRE(send(session, 1, 5));
	REQUIRE(send(session, 0, 4));
	const Vec3 way = session.player(1).position - session.position();
	session.turn(angleOf(way[0], -way[2]) - session.look().yaw, -session.look().pitch);
	return session;
}

void fire(Session& session) {
	session.watch(0);
	session.step({.fire = true}, kFrame);
}

} // namespace

TEST_CASE("Una persona puede herir a otra, y derribarla") {
	Session session = createDuel(ItemKind::Pistol);
	CHECK(session.hasHearts()); // aquí solo los quita eso
	CHECK_FALSE(session.isOnTarget()); // la mira no se pone roja con quien va contigo
	fire(session);
	CHECK(session.player(1).hearts == kHearts - 1);
	CHECK(session.player(0).hearts == kHearts);
	CHECK(hasHeard(session, 1, GameEvent::HurtByPartner));
	CHECK(session.player(1).newsFrom == 0);
	CHECK(hasHeard(session, 0, GameEvent::PartnerHurt));
	CHECK(session.player(0).newsFrom == 1);

	wait(session, 0.5);
	fire(session); // en la tregua no cuenta
	CHECK(session.player(1).hearts == kHearts - 1);
	for (int shot = 0; shot < 2; ++shot) {
		wait(session, 1.1);
		fire(session);
	}
	CHECK(session.player(1).cell == 0);
	CHECK(session.player(1).hearts == kHearts);
	CHECK(session.timesCaught() == 1);
	CHECK(hasHeard(session, 1, GameEvent::DownedByPartner));
	CHECK(hasHeard(session, 0, GameEvent::PartnerDowned));
}

TEST_CASE("Un disparo fuerte quita dos corazones, la armadura para uno y el cohete hiere a quien pille") {
	Session close = createDuel(ItemKind::Shotgun);
	fire(close);
	CHECK(close.player(1).hearts == kHearts - 2);

	Session burst = createDuel(ItemKind::Plasma);
	for (int frame = 0; frame < 110; ++frame) { // siete descargas, y dentro de la misma tregua
		fire(burst);
	}
	CHECK(burst.player(1).hearts == kHearts - 1);

	Session rocket = createDuel(ItemKind::Launcher);
	fire(rocket);
	wait(rocket, 0.5);
	CHECK(rocket.player(1).hearts == kHearts - 2);

	Session shielded(createCorridor({{ItemKind::Pistol, 2}, {ItemKind::Armor, 5}}), 2);
	REQUIRE(send(shielded, 1, 6));
	REQUIRE(send(shielded, 0, 4));
	shielded.turn(std::numbers::pi / 2 - shielded.look().yaw, 0);
	REQUIRE(shielded.player(1).hasArmor);
	fire(shielded);
	CHECK(shielded.player(1).hearts == kHearts);
	CHECK_FALSE(shielded.player(1).hasArmor);
}

TEST_CASE("Sin fuego amigo, los disparos pasan de largo y los cohetes solo hieren a quien los lanza") {
	for (const ItemKind weapon : {ItemKind::Pistol, ItemKind::Plasma, ItemKind::Axe}) {
		Session session = createDuel(weapon, false);
		CHECK_FALSE(session.hasHearts());
		fire(session);
		wait(session, 0.5);
		CHECK(session.player(1).hearts == kHearts);
	}
	Session session = createDuel(ItemKind::Launcher, false);
	session.turn(0, -std::numbers::pi / 3); // al suelo
	fire(session);
	wait(session, 0.5);
	CHECK(session.player(0).hearts < kHearts);
	CHECK(session.player(1).hearts == kHearts);
}

TEST_CASE("En el inicio y esperando en la salida no se puede herir a nadie") {
	Session session(createCorridor({{ItemKind::Pistol, 1}}), 3);
	REQUIRE(send(session, 0, 1));
	REQUIRE(send(session, 1, 11));
	for (const int victim : {2, 1}) { // la que sigue en el inicio, y la que espera
		REQUIRE(send(session, 0, victim == 2 ? 1 : 10));
		const Vec3 way = session.player(victim).position - session.position();
		session.turn(angleOf(way[0], -way[2]) - session.look().yaw, 0);
		fire(session);
		wait(session, 0.5);
		CHECK(session.player(victim).hearts == kHearts);
	}
	CHECK_FALSE(hasHeard(session, 0, GameEvent::PartnerHurt));
}

TEST_CASE("Apuntando a un vigilante no se le da a quien está a su lado") {
	Blueprint plan = createCorridor({{ItemKind::Pistol, 1}});
	plan.guards = {{7, Patrol::Still}};
	Session session(plan, 2);
	REQUIRE(send(session, 1, 4));
	REQUIRE(send(session, 0, 2));
	// A la persona, por un lado: la puntería que se perdona con los vigilantes, con ella no.
	const Vec3 way = session.player(1).position - session.position();
	session.turn(angleOf(way[0], -way[2]) + 0.13 - session.look().yaw, 0);
	fire(session);
	CHECK(session.player(1).hearts == kHearts);
}

TEST_CASE("La partida sale igual se mire a quien se mire") {
	// Es lo que hace falta para jugar en red: cada ordenador mira a su persona y las dos partidas tienen que ser la misma.
	const std::vector<Level>& levels = campaignLevels();
	for (std::size_t number = 0; number < levels.size(); number += 5) {
		CAPTURE(levels[number].id);
		Session here(createBlueprint(levels[number]), 2);
		Session there(createBlueprint(levels[number]), 2);
		here.watch(0);
		there.watch(1);
		Random random("company-" + levels[number].id);
		PlayerInput inputs[2];
		double yaw[2] = {};
		bool isSame = true;
		for (int step = 0; step < 120 * 20 && isSame; ++step) {
			for (int who = 0; who < 2; ++who) {
				if (step % 40 == 0) {
					inputs[who] = {random.next() < 0.85 ? 1.0 : -0.5, 0, random.next() < 0.3, random.next() < 0.2, random.next() < 0.3};
					yaw[who] = (random.next() - 0.5) * 0.08;
				}
				const bool pushes = step % 40 == 0 && random.next() < 0.3;
				for (Session* session : {&here, &there}) {
					const int watched = session->watched();
					session->watch(who);
					session->turn(yaw[who], 0);
					if (pushes) {
						session->push();
						session->throwBottle();
					}
					session->watch(watched);
				}
			}
			here.stepAll(inputs, kFrame);
			there.stepAll(inputs, kFrame);
			for (int who = 0; who < 2; ++who) {
				isSame = isSame && here.player(who).position == there.player(who).position && here.player(who).hearts == there.player(who).hearts;
			}
			for (std::size_t i = 0; i < here.guards().size(); ++i) {
				isSame = isSame && here.guards()[i].position() == there.guards()[i].position();
			}
			if (step % 10 == 0) {
				here.takeEvents();
				there.takeEvents();
			}
		}
		CHECK(isSame);
		CHECK(here.timesCaught() == there.timesCaught());
		CHECK(here.isFinished() == there.isFinished());
		CHECK(here.watched() == 0);
		CHECK(there.watched() == 1);
	}
}
