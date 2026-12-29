// Todos contra todos.
#include "bot.h"
#include "core/arena.h"
#include "core/session.h"
#include "core/trig.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto, con un cuarto en cada punta.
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

Session createMatch(const Blueprint& plan, int players = 2, PartyRules rules = {}) {
	rules.mode = PartyMode::Versus;
	return Session(plan, players, rules);
}

bool send(Session& session, int who, int cell) {
	session.watch(who);
	return Bot(session).goTo(cell);
}

void wait(Session& session, double seconds) {
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step({}, kFrame);
	}
}

int count(const Session& session, int who, GameEvent event) {
	const std::vector<GameEvent>& events = session.player(who).events;
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

// Pone a la primera en una celda y a la segunda en otra, mirándose, cuando ya no las protege nada.
void face(Session& session, int shooterCell, int victimCell) {
	REQUIRE(send(session, 1, victimCell));
	REQUIRE(send(session, 0, shooterCell));
	wait(session, kShieldSeconds);
	const Vec3 way = session.player(1).position - session.player(0).position;
	session.turn(angleOf(way[0], -way[2]) - session.look().yaw, -session.look().pitch);
}

void fire(Session& session, int who = 0) {
	session.watch(who);
	session.step({.fire = true, .aim = true}, kFrame);
}

// Dispara hasta que caiga.
void bringDown(Session& session, int shooterCell = 2, int victimCell = 3) {
	face(session, shooterCell, victimCell);
	const int before = session.player(1).falls;
	for (int shot = 0; shot < 40 && session.player(1).falls == before; ++shot) {
		fire(session);
		wait(session, 0.5);
	}
	REQUIRE(session.player(1).falls == before + 1);
}

} // namespace

TEST_CASE("Todos contra todos: se empieza lejos, con una pistola y a salvo un momento") {
	Session session = createMatch(createCorridor(), 3);
	session.step({}, kFrame);
	CHECK(session.seconds() > 0); // el reloj no espera a que alguien se mueva
	CHECK(session.hasHearts());
	for (int who = 0; who < 3; ++who) {
		const Player& player = session.player(who);
		CHECK(player.hearts == kArenaHearts);
		CHECK(player.hasWeapon[static_cast<int>(Weapon::Pistol)]);
		CHECK(player.ammo[static_cast<int>(Weapon::Pistol)] == 20);
		CHECK(player.shield > 0);
		CHECK(player.points == 0);
	}
	CHECK(std::abs(session.player(0).cell - session.player(1).cell) >= 4);
	CHECK(session.player(2).cell != session.player(0).cell);
	CHECK(session.player(2).cell != session.player(1).cell);
}

TEST_CASE("Quien derriba a otra persona gana un punto, y ella vuelve en otro sitio con lo puesto") {
	Session session = createMatch(createCorridor({{ItemKind::Shotgun, 3}}));
	bringDown(session, 1, 3);
	CHECK(session.player(0).points == 1);
	CHECK(session.player(0).falls == 0);
	const Player& victim = session.player(1);
	CHECK(victim.points == 0);
	CHECK(victim.hearts == kArenaHearts);
	CHECK_FALSE(victim.hasWeapon[static_cast<int>(Weapon::Shotgun)]);
	CHECK(std::abs(victim.cell - session.player(0).cell) >= 4);
	CHECK(count(session, 0, GameEvent::PartnerDowned) == 1);
	CHECK(count(session, 1, GameEvent::DownedByPartner) == 1);
	CHECK(session.standings() == std::vector<int>{0, 1});
	CHECK(victim.downfall.age < 1); // y se ve dónde ha caído
	CHECK(static_cast<int>(victim.downfall.body[0]) == 3);
	REQUIRE(session.falls().size() == 1);
	CHECK(session.falls()[0].culprit == 0);
	CHECK(session.falls()[0].victim == 1);
	CHECK(session.falls()[0].weapon == ItemKind::Pistol);
	wait(session, kFallSeconds);
	CHECK(session.falls().empty());
}

TEST_CASE("Recién aparecida no se le puede hacer daño, hasta que dispare") {
	Session session = createMatch(createCorridor());
	face(session, 2, 4);
	bringDown(session, 2, 4);
	CHECK(session.player(1).shield > 0);
	CHECK(session.player(0).shield == 0);

	Session other = createMatch(createCorridor());
	REQUIRE(other.player(1).shield > 0);
	fire(other, 1);
	CHECK(other.player(1).shield == 0);
	CHECK(other.player(0).shield > 0); // cada una, la suya
}

TEST_CASE("Las armas quitan según lo que pesan") {
	const auto heartsLost = [](ItemKind weapon) {
		Session session = createMatch(createCorridor({{weapon, 1}}));
		REQUIRE(send(session, 0, 1));
		face(session, 3, 4);
		while (length(session.player(1).position - session.player(0).position) > 0.6) { // al alcance del hacha
			session.step({1, 0, false, false}, kFrame);
		}
		fire(session);
		return kArenaHearts - session.player(1).hearts;
	};
	CHECK(heartsLost(ItemKind::Medikit) == 1); // la pistola del principio
	CHECK(heartsLost(ItemKind::Axe) == 2);
	CHECK(heartsLost(ItemKind::Shotgun) == kDeadliestShot);
	CHECK(heartsLost(ItemKind::Rifle) == kDeadliestShot); // ni con el rifle cae nadie de un tiro
}

TEST_CASE("Caer por su culpa cuesta un punto") {
	Session session = createMatch(createCorridor({{ItemKind::Launcher, 1}}));
	REQUIRE(send(session, 1, 10));
	REQUIRE(send(session, 0, 1));
	wait(session, kShieldSeconds);
	session.watch(0);
	session.turn(0, -std::numbers::pi / 2);
	for (int shot = 0; shot < 3 && session.player(0).falls == 0; ++shot) {
		fire(session);
		wait(session, 1.2);
	}
	CHECK(session.player(0).falls == 1);
	CHECK(session.player(0).points == -1);
	CHECK(session.player(1).points == 0);
	CHECK(session.falls()[0].culprit == 0);
	CHECK(session.standings() == std::vector<int>{1, 0});
}

TEST_CASE("El barril que enciende una es cosa suya, y al rato vuelve a salir") {
	Session session = createMatch(createCorridor({{ItemKind::Barrel, 6}}));
	REQUIRE(send(session, 1, 6));
	REQUIRE(send(session, 0, 3));
	wait(session, kShieldSeconds);
	const Vec3 way = session.barrels()[0].position - session.player(0).position;
	session.watch(0);
	session.turn(angleOf(way[0], -way[2]) - session.look().yaw, angleOf(way[1], std::hypot(way[0], way[2])) - session.look().pitch);
	for (int shot = 0; shot < 9 && session.player(1).falls == 0 && session.barrels()[0].state != Barrel::State::Gone; ++shot) {
		fire(session);
		wait(session, 0.5);
	}
	wait(session, 1);
	CHECK(session.barrels()[0].state == Barrel::State::Gone);
	const Player& victim = session.player(1);
	CHECK((victim.falls == 1 || victim.foe == 0));
	CHECK((victim.falls == 1 ? session.falls()[0].weapon : victim.foeWeapon) == ItemKind::Barrel);
	wait(session, kBarrelReturn);
	CHECK(session.barrels()[0].state == Barrel::State::Whole);
}

TEST_CASE("Si la remata el fuego poco después, el punto es de quien la hirió") {
	Blueprint plan = createCorridor();
	plan.burning[5] = true;
	for (const bool isRecent : {true, false}) {
		Session session = createMatch(plan);
		face(session, 2, 4);
		fire(session);
		REQUIRE(session.player(1).hearts == kArenaHearts - 1);
		wait(session, isRecent ? 0 : kBlameSeconds);
		session.watch(1);
		while (session.player(1).hearts > 0 && session.player(1).cell < 5) {
			session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
			session.step({1, 0, false, false}, kFrame);
		}
		for (int second = 0; second < 60 && session.player(1).falls == 0; ++second) {
			if (isRecent && session.player(1).hearts > 1) { // le va dando, para que siga siendo reciente
				session.watch(0);
				const Vec3 way = session.player(1).position - session.player(0).position;
				session.turn(angleOf(way[0], -way[2]) - session.look().yaw, 0);
				fire(session);
			}
			wait(session, 1);
		}
		CHECK(session.player(1).falls == 1);
		CHECK(session.player(0).points == (isRecent ? 1 : 0));
		CHECK(session.player(1).points == (isRecent ? 0 : -1));
	}
}

TEST_CASE("Lo que coge una no está para las demás, hasta que vuelve a salir") {
	Session session = createMatch(createCorridor({{ItemKind::Shotgun, 5}}));
	REQUIRE(send(session, 0, 5));
	CHECK(session.hasWeapon(Weapon::Shotgun));
	session.watch(1);
	CHECK(session.hasTaken(session.items()[0]));
	REQUIRE(send(session, 0, 1));
	wait(session, secondsToReturn(ItemKind::Shotgun));
	CHECK_FALSE(session.hasTaken(session.items()[0]));
	REQUIRE(send(session, 1, 5));
	CHECK(session.hasWeapon(Weapon::Shotgun));
}

TEST_CASE("Gana quien llega a los puntos") {
	Session session = createMatch(createCorridor({{ItemKind::Ammo, 1}, {ItemKind::Ammo, 5}}), 2, {.goal = 2, .minutes = 0});
	bringDown(session);
	CHECK_FALSE(session.isFinished());
	bringDown(session);
	CHECK(session.isFinished());
	CHECK(session.player(0).points == 2);
	CHECK(count(session, 0, GameEvent::MatchOver) == 1);
	CHECK(count(session, 1, GameEvent::MatchOver) == 1);
	wait(session, 1);
	CHECK(count(session, 1, GameEvent::MatchOver) == 1);
}

TEST_CASE("Al acabarse el tiempo gana quien va primera; con empate, se sigue") {
	Session session = createMatch(createCorridor(), 2, {.goal = 10, .minutes = 1});
	wait(session, 61);
	CHECK_FALSE(session.isFinished());
	CHECK(session.isSuddenDeath());
	CHECK(session.isTied());
	CHECK(count(session, 1, GameEvent::EscapeTick) == 10);
	bringDown(session);
	CHECK(session.isFinished());
	CHECK_FALSE(session.isSuddenDeath());
	CHECK(session.standings().front() == 0);

	Session ahead = createMatch(createCorridor(), 2, {.goal = 10, .minutes = 1});
	bringDown(ahead);
	CHECK_FALSE(ahead.isFinished());
	wait(ahead, ahead.secondsLeft() + 0.1);
	CHECK(ahead.isFinished());
}

TEST_CASE("Si solo queda una persona, se acaba") {
	Session session = createMatch(createCorridor(), 3);
	session.watch(1);
	session.leave();
	wait(session, 0.1);
	CHECK_FALSE(session.isFinished());
	CHECK(session.standings().back() == 1);
	session.watch(2);
	session.leave();
	wait(session, 0.1);
	CHECK(session.isFinished());
	CHECK(session.standings().front() == 0);
}

TEST_CASE("Todos contra todos no hay salida ni inicio que proteja, y la mira avisa de las demás") {
	Session session = createMatch(createCorridor());
	face(session, 1, 0);
	CHECK(session.isOnTarget());
	fire(session);
	CHECK(session.player(1).hearts == kArenaHearts - 1);
	wait(session, 2);
	CHECK(session.player(1).hearts == kArenaHearts - 1); // ni cura
	REQUIRE(send(session, 1, 11));
	REQUIRE(send(session, 0, 11));
	wait(session, 0.5);
	CHECK_FALSE(session.isFinished());
	CHECK_FALSE(session.isWaiting());
	session.showHint();
	CHECK_FALSE(session.isHintVisible());
}

TEST_CASE("Al repetir la misma arena no se aparece donde la otra vez, y con la misma ronda, sí") {
	const Blueprint plan = createArena(listArenas()[0]);
	std::vector<int> starts;
	for (int round = 1; round <= 6; ++round) {
		const Session session = createMatch(plan, 4, {.round = round});
		const Session same = createMatch(plan, 4, {.round = round});
		CHECK(session.player(3).position == same.player(3).position);
		starts.push_back(session.player(0).cell);
	}
	CHECK(std::adjacent_find(starts.begin(), starts.end(), std::not_equal_to<>()) != starts.end());
}
