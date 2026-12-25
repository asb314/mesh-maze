// Las peleas entre monstruos.
#include "bot.h"
#include "core/blueprint_check.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto, con el inicio en una punta y la salida en la otra.
Blueprint createCorridor(int length, const std::vector<GuardPlan>& guards) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	plan.layout.exit = length - 1;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	plan.guards = guards;
	return plan;
}

GuardPlan stand(int cell, GuardKind kind) {
	return {cell, Patrol::Still, {}, kind};
}

// El jugador se asoma a la segunda celda y vuelve al inicio cuando el tirador ha lanzado la bola: así, le da a quien esté en medio.
void provoke(Session& session) {
	REQUIRE(Bot(session).goTo(1));
	while (session.fireballs().empty() && session.seconds() < 10) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	REQUIRE(!session.fireballs().empty());
	REQUIRE(Bot(session).goTo(0));
}

// Espera hasta que pase algo. Devuelve si ha pasado.
template <typename Done>
bool wait(Session& session, Done isDone, double seconds = 20) {
	for (double time = 0; time < seconds; time += kFrame) {
		if (isDone()) {
			return true;
		}
		session.step({0.001, 0, false, false}, kFrame);
	}
	return isDone();
}

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

} // namespace

TEST_CASE("Si una bola de fuego da a otro monstruo, se pelean hasta que cae uno, y no se fijan en el jugador") {
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Blueprint plan = createCorridor(9, {stand(5, GuardKind::Shooter), stand(4, GuardKind::Plain)});
		plan.gravity = gravity;
		Session session(plan);
		const std::vector<Guard>& guards = session.guards();
		provoke(session);
		REQUIRE(wait(session, [&] { return guards[1].isFighting(); }, 5));
		CHECK(guards[1].rival() == 0);
		CHECK(guards[1].health() == kGuardHealth - 1);
		CHECK_FALSE(guards[1].isChasing());
		CHECK(countEvents(session, GameEvent::GuardsFighting) == 1);

		// Va a por él y, al primer golpe, el otro le contesta.
		REQUIRE(wait(session, [&] { return guards[0].isFighting(); }, 6));
		CHECK(guards[0].rival() == 1);
		CHECK(countEvents(session, GameEvent::GuardStruck) >= 1);
		REQUIRE(Bot(session).goTo(2));
		CHECK_FALSE(session.isChased());
		CHECK_FALSE(guards[0].touches(guards[0].position()));

		REQUIRE(wait(session, [&] { return session.killCount() == 1; }));
		REQUIRE(wait(session, [&] { return std::none_of(guards.begin(), guards.end(), [](const Guard& guard) { return guard.isFighting(); }); }, 1));
		CHECK(session.timesCaught() == 0);
	}
}

TEST_CASE("A los de su clase, las bolas no les hacen nada") {
	Session session(createCorridor(9, {stand(5, GuardKind::Shooter), stand(4, GuardKind::Shooter)}));
	provoke(session);
	wait(session, [] { return false; }, 5);
	for (const Guard& guard : session.guards()) {
		CHECK(guard.health() == kGuardHealth);
		CHECK_FALSE(guard.isFighting());
	}
}

TEST_CASE("Un disparo del jugador le devuelve el enfado, y al que ha ganado se le pasa") {
	Blueprint plan = createCorridor(9, {stand(5, GuardKind::Plain), stand(6, GuardKind::Hunter)});
	const Vec3 rival = centerOf(plan.layout.cellOf(6));
	Guard guard(plan.layout, 5, {5}, "prueba");
	guard.fight(1);
	CHECK(guard.isFighting());
	guard.hurt(1);
	CHECK_FALSE(guard.isFighting());
	CHECK(guard.isChasing());

	guard.fight(1);
	CHECK_FALSE(guard.isChasing());
	int blows = 0;
	for (int i = 0; i < 480; ++i) {
		blows += guard.duel(plan.layout, plan.layout, false, rival, kFrame);
	}
	CHECK(blows >= 4);
	CHECK(blows <= 6);
	CHECK(length(guard.position() - rival) > 0.5); // sin meterse encima del otro
	guard.makePeace();
	CHECK_FALSE(guard.isFighting());
	CHECK_FALSE(guard.isChasing());

	// Si no llega hasta él, también se le pasa.
	Maze closed = plan.layout;
	setLink(closed, 5, East, false);
	Guard shut(closed, 5, {5}, "prueba");
	shut.fight(1);
	for (int i = 0; i < 20 * 120 && shut.isFighting(); ++i) {
		CHECK_FALSE(shut.duel(closed, closed, false, rival, kFrame));
	}
	CHECK_FALSE(shut.isFighting());
	guard.fight(1);
	guard.reset(plan.layout);
	CHECK_FALSE(guard.isFighting());
}

TEST_CASE("Un vigilante quieto en el único paso no es un problema si se lo puede hacer pelear") {
	Blueprint plan = createCorridor(9, {stand(5, GuardKind::Plain), stand(6, GuardKind::Plain)});
	CHECK(checkBlueprint(plan).size() == 2);
	plan.guards[1].kind = GuardKind::Shooter;
	CHECK(checkBlueprint(plan).empty());
	plan.guards[0].kind = GuardKind::Shooter; // entre ellos no se pelean
	CHECK(checkBlueprint(plan).size() == 2);
}

TEST_CASE("Al volver al principio se acaban las peleas, y quien pelea no acude a los ruidos") {
	Session session(createCorridor(9, {stand(5, GuardKind::Shooter), stand(4, GuardKind::Plain)}));
	provoke(session);
	REQUIRE(wait(session, [&] { return session.guards()[1].isFighting(); }, 5));
	Guard angry = session.guards()[1];
	angry.hear(session.layout(), 1);
	angry.intercept(session.layout(), 1);
	angry.search(session.layout(), {1});
	CHECK_FALSE(angry.isSearching());
	CHECK(angry.isFighting());
}
