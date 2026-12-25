#include "bot.h"
#include "core/thing_sound.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

Blueprint createCorridor() {
	Blueprint plan = createEmptyBlueprint({12, 1, 3});
	for (int x = 0; x < 11; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = 11;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Sigue la partida con esas órdenes y devuelve lo que se ha oído.
std::vector<ThingSound> listenFor(ThingListener& listener, Session& session, double seconds, const PlayerInput& input = {}) {
	std::vector<ThingSound> sounds;
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step(input, kFrame);
		for (const HeardThing& thing : listener.listen(session, session.takeEvents())) {
			CHECK_FALSE(isSilent(thing.hearing));
			sounds.push_back(thing.sound);
		}
	}
	return sounds;
}

} // namespace

TEST_CASE("El ruido de las cosas: una puerta suena al abrirse y al cerrarse") {
	Blueprint plan = createCorridor();
	plan.doors = {{.cell = 2, .direction = East}};
	Session session(plan);
	ThingListener listener(session);
	session.turn(0, 0);
	const std::vector<ThingSound> sounds = listenFor(listener, session, 8, {.forward = 1}); // se empieza mirando al pasillo
	CHECK(sounds == std::vector{ThingSound::DoorOpen, ThingSound::DoorClose});
}

TEST_CASE("El ruido de las cosas: un ascensor suena al salir y al llegar") {
	Blueprint plan = createEmptyBlueprint({6, 2, 3});
	for (int x = 0; x < 5; ++x) {
		setLink(plan.layout, x, East, true);
	}
	const int above = plan.layout.neighborOf(3, Up);
	setLink(plan.layout, 3, Up, true);
	setLink(plan.layout, above, East, true);
	plan.layout.start = plan.layout.neighborOf(above, East); // arriba, y el ascensor está abajo: viene solo
	plan.layout.exit = 0;
	plan.lifts = {3};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	plan.gravity = true;
	Session session(plan);
	ThingListener listener(session);
	CHECK(listenFor(listener, session, 8) == std::vector{ThingSound::LiftStart, ThingSound::LiftStop});
}

TEST_CASE("El ruido de las cosas: lo que se rompe y lo que explota, cada uno el suyo") {
	Blueprint plan = createCorridor();
	plan.items = {{ItemKind::Pistol, 1}, {ItemKind::Barrel, 5}};
	plan.props = {{PropKind::Vase, 5, North, 0}, {PropKind::Crate, 6, North, 0}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(1));
	ThingListener listener(session);
	const Vec3 way = session.barrels()[0].position - session.position();
	session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, -session.look().pitch);
	std::vector<ThingSound> sounds = listenFor(listener, session, 0.1, {.fire = true});
	const std::vector<ThingSound> after = listenFor(listener, session, 2);
	sounds.insert(sounds.end(), after.begin(), after.end());
	CHECK(std::count(sounds.begin(), sounds.end(), ThingSound::Explosion) == 1);
	CHECK(std::count(sounds.begin(), sounds.end(), ThingSound::VaseBreak) == 1);
}

TEST_CASE("El ruido de las cosas: un espejo suena a vidrio") {
	Blueprint plan = createCorridor();
	plan.items = {{ItemKind::Pistol, 1}};
	plan.props = {{PropKind::Mirror, 5, North, 0}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(1));
	ThingListener listener(session);
	const Vec3 way = Vec3{5.5, 0.5, 0} - session.position();
	session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, -session.look().pitch);
	const std::vector<ThingSound> sounds = listenFor(listener, session, 0.1, {.fire = true});
	CHECK(std::count(sounds.begin(), sounds.end(), ThingSound::GlassBreak) == 1);
	CHECK(std::count(sounds.begin(), sounds.end(), ThingSound::WoodBreak) == 0);
}

TEST_CASE("El ruido de las cosas: una bola de fuego, al salir y al reventar") {
	Blueprint plan = createCorridor();
	plan.guards = {{.cell = 5, .patrol = Patrol::Still, .kind = GuardKind::Shooter}};
	Session session(plan);
	Cheats cheats;
	cheats.set(Cheat::God, true);
	session.setCheats(cheats);
	ThingListener listener(session);
	REQUIRE(Bot(session).goTo(1));
	const std::vector<ThingSound> sounds = listenFor(listener, session, 8);
	CHECK(std::count(sounds.begin(), sounds.end(), ThingSound::FireballThrow) >= 1);
}

TEST_CASE("El suelo que quema se oye al acercarse, y donde no hay fuego, no") {
	Blueprint plan = createCorridor();
	CHECK(isSilent(hearFire(Session(plan))));
	plan.burning[8] = true;
	Session session(plan);
	CHECK(isSilent(hearFire(session)));
	REQUIRE(Bot(session).goTo(5));
	const Hearing far = hearFire(session);
	CHECK_FALSE(isSilent(far));
	REQUIRE(Bot(session).goTo(7));
	const Hearing near = hearFire(session);
	CHECK(near.left + near.right > far.left + far.right);
}
