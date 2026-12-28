// El jefe.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/cry.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false};

Blueprint createCorridor(int length, int guard) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, 1, South, true);
	plan.layout.exit = length + 1;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	plan.guards = {{guard, Patrol::Still, {}, GuardKind::Boss}};
	plan.items = {{ItemKind::Pistol, 1}};
	return plan;
}

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

} // namespace

TEST_CASE("Mientras el jefe está en pie, la salida está cerrada; al caer, se abre") {
	Blueprint plan = createCorridor(9, 7);
	Session session(plan);
	Cheats cheats;
	cheats.set(Cheat::God, true);
	cheats.set(Cheat::Ammo, true);
	session.setCheats(cheats);
	REQUIRE(session.boss());
	CHECK(session.isExitClosed());
	CHECK(session.goal() == session.maze().exit);
	CHECK(session.targetSeconds() >= 60);
	REQUIRE(Bot(session).stepTo(1));
	REQUIRE(Bot(session).stepTo(session.maze().exit));
	CHECK_FALSE(session.isFinished());
	CHECK(countEvents(session, GameEvent::ExitBlocked) == 1);

	REQUIRE(Bot(session).stepTo(1));
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	int shots = 0;
	for (int frame = 0; frame < 60 * 120 && session.boss(); ++frame) {
		session.step({0.001, 0, false, false, true}, kFrame);
		shots += static_cast<int>(countEvents(session, GameEvent::PistolFired));
	}
	CHECK_FALSE(session.boss());
	CHECK(shots >= kBossHealth);
	CHECK(session.killCount() == 1);
	CHECK_FALSE(session.isExitClosed());
	REQUIRE(Bot(session).goTo(session.maze().exit));
	CHECK(session.isFinished());
}

TEST_CASE("Con el truco de volar hacia la salida no hace falta derribarlo") {
	Session session(createCorridor(9, 7));
	Cheats cheats;
	cheats.set(Cheat::Flight, true);
	session.setCheats(cheats);
	CHECK_FALSE(session.isExitClosed());
	for (int frame = 0; frame < 20 * 120 && !session.isFinished(); ++frame) {
		session.step({}, kFrame);
	}
	CHECK(session.isFinished());
}

TEST_CASE("Lanza tres bolas seguidas, ve de lejos, y un golpe suyo quita dos corazones") {
	Session session(createCorridor(10, 9));
	REQUIRE(Bot(session).goTo(1)); // a ocho celdas
	int thrown = 0;
	for (int frame = 0; frame < 3 * 120 && session.timesCaught() == 0; ++frame) {
		session.step(kStay, kFrame);
		thrown += countEvents(session, GameEvent::FireballThrown);
	}
	CHECK(thrown == 3);

	Session close(createCorridor(6, 4));
	Cheats cheats;
	cheats.set(Cheat::God, true);
	close.setCheats(cheats);
	REQUIRE(Bot(close).goTo(3)); // a su lado no dispara: va a por él
	close.setCheats({});
	const int before = close.hearts();
	REQUIRE(before == kHearts);
	bool isMauled = false;
	for (int frame = 0; frame < 3 * 120 && !isMauled; ++frame) {
		close.step(kStay, kFrame);
		isMauled = countEvents(close, GameEvent::Mauled) > 0;
	}
	CHECK(isMauled);
	CHECK(close.hearts() == kHearts - 2);
	CHECK(close.guards()[0].isResting());
	CHECK(close.timesCaught() == 0);
	for (int frame = 0; frame < 6 * 120 && close.timesCaught() == 0; ++frame) {
		close.step(kStay, kFrame);
	}
	CHECK(close.timesCaught() == 1); // con uno no aguanta otro
}

TEST_CASE("A un jefe el dolor no lo para, y las heridas no se le curan") {
	const Blueprint plan = createCorridor(9, 7);
	Guard boss(plan.layout, 7, {7}, "prueba", false, GuardKind::Boss);
	const Vec3 player = centerOf(plan.layout.cellOf(3));
	const Vec3 before = boss.position();
	for (int i = 0; i < 120 && !boss.isAiming(); ++i) {
		boss.step(plan.layout, plan.layout, false, player, kFrame);
	}
	REQUIRE(boss.isAiming());
	boss.hurt(1);
	CHECK(boss.isInPain());
	CHECK(boss.isAiming());
	CHECK(boss.position() == before);
	boss.hurt(5);
	boss.reset(plan.layout);
	CHECK(boss.health() == kBossHealth - 6);
	boss.hurt(kBossHealth);
	CHECK_FALSE(boss.isAlive());
	CHECK(boss.health() == 0);
}

TEST_CASE("El jefe se guarda en el fichero, y se avisa si no se puede con él") {
	Blueprint plan = createCorridor(9, 7);
	std::string error;
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("boss 1: still") != std::string::npos);
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->guards == plan.guards);
	CHECK(checkBlueprint(plan).empty());

	plan.items.clear();
	REQUIRE(checkBlueprint(plan).size() == 1);
	CHECK_FALSE(checkBlueprint(plan)[0].isSerious);
	plan.items = {{ItemKind::Pistol, 1}};
	setLink(plan.layout, 6, East, false); // encerrado
	REQUIRE_FALSE(checkBlueprint(plan).empty());
	CHECK(checkBlueprint(plan)[0].isSerious);
}

TEST_CASE("La guarida cierra el séptimo nivel, y solo hay jefes en ella, en el torneo, en el volcán y en la fortaleza") {
	const std::vector<Level>& levels = campaignLevels();
	CHECK(levels[7 * kMazesPerChapter - 1].id == "h32");
	for (const Level& level : levels) {
		CAPTURE(level.id);
		CHECK(createBlueprint(level).hasGuard(GuardKind::Boss) == (level.id == "h32" || level.id == "h54" || level.id == "h68" || level.id == "h78"));
	}
}

TEST_CASE("El jefe tiene su voz") {
	Session session(createCorridor(9, 7));
	CHECK(beastOf(session, 0) == Beast::Colossus);
	CryListener listener(session);
	REQUIRE(Bot(session).goTo(1));
	bool isHeard = false;
	for (int frame = 0; frame < 60; ++frame) {
		session.step(kStay, kFrame);
		for (const HeardCry& cry : listener.listen(session, kFrame)) {
			isHeard = isHeard || (cry.beast == Beast::Colossus && cry.cry == Cry::Sight);
		}
	}
	CHECK(isHeard);
}
