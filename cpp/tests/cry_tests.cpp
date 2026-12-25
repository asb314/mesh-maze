#include "bot.h"
#include "core/cry.h"

#include "doctest/doctest.h"

#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto con el inicio en una punta y un vigilante quieto en esa celda.
Blueprint createCorridor(int guard, GuardKind kind = GuardKind::Plain) {
	Blueprint plan = createEmptyBlueprint({20, 1, 3});
	for (int x = 0; x < 19; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = 19;
	plan.guards = {{.cell = guard, .patrol = Patrol::Still, .kind = kind}};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

std::vector<HeardCry> listenFor(CryListener& listener, Session& session, double seconds) {
	std::vector<HeardCry> all;
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
		const std::vector<HeardCry> cries = listener.listen(session, kFrame);
		all.insert(all.end(), cries.begin(), cries.end());
	}
	return all;
}

int count(const std::vector<HeardCry>& cries, Cry cry) {
	return static_cast<int>(std::count_if(cries.begin(), cries.end(), [&](const HeardCry& heard) { return heard.cry == cry; }));
}

Cheats createGodMode() { // para que no lo manden al principio
	Cheats cheats;
	cheats.set(Cheat::God, true);
	return cheats;
}

} // namespace

TEST_CASE("Los gritos: un vigilante gruñe de vez en cuando, y solo se oye si está cerca") {
	Session near(createCorridor(7));
	CryListener listener(near);
	const std::vector<HeardCry> cries = listenFor(listener, near, 60);
	CHECK(count(cries, Cry::Idle) >= 4);
	CHECK(count(cries, Cry::Idle) <= 10);
	CHECK(cries.size() == static_cast<std::size_t>(count(cries, Cry::Idle)));

	Session far(createCorridor(17));
	CryListener other(far);
	CHECK(listenFor(other, far, 60).empty());
}

TEST_CASE("Los gritos: ruge una vez al descubrir al jugador") {
	Session session(createCorridor(5));
	session.setCheats(createGodMode());
	CryListener listener(session);
	REQUIRE(Bot(session).goTo(1)); // en el inicio está a salvo: ahí no lo ve nadie
	CHECK(count(listenFor(listener, session, 3), Cry::Sight) == 1);
}

TEST_CASE("Los gritos: se queja cuando le dan y, al final, muere") {
	Blueprint plan = createCorridor(4);
	plan.items = {{ItemKind::Shotgun, 0}};
	Session session(plan);
	session.setCheats(createGodMode());
	CryListener listener(session);
	std::vector<HeardCry> cries;
	const double aim = basisOf(session.look()).forward[0] > 0.9 ? 0 : std::numbers::pi / 2 - session.look().yaw;
	session.turn(aim, 0);
	for (int frame = 0; frame < 120 * 12; ++frame) {
		session.step({.fire = true}, kFrame);
		const std::vector<HeardCry> now = listener.listen(session, kFrame);
		cries.insert(cries.end(), now.begin(), now.end());
	}
	CHECK(count(cries, Cry::Death) == 1);
	CHECK(count(cries, Cry::Sight) + count(cries, Cry::Pain) >= 1);
	CHECK(cries.back().cry == Cry::Death); // después, silencio
}

TEST_CASE("Los gritos: cada clase de vigilante tiene la suya") {
	const auto beastOfKind = [](GuardKind kind) { return beastOf(Session(createCorridor(8, kind)), 0); };
	CHECK(beastOfKind(GuardKind::Plain) == Beast::Serpent);
	CHECK(beastOfKind(GuardKind::Shooter) == Beast::Trilobite);
	CHECK(beastOfKind(GuardKind::Hunter) == Beast::Soldier);
	CHECK(beastOfKind(GuardKind::Spider) == Beast::Spider);
	CHECK(beastOfKind(GuardKind::Wraith) == Beast::Wraith);
	CHECK(cryFile(Beast::Soldier, Cry::Pain) == "soldier_pain");
	CHECK_FALSE(hasCry(Beast::Spiderling, Cry::Idle));
}
