// Las prensas.
#include "bot.h"
#include "core/blueprint_text.h"
#include "core/thing_sound.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false}; // quieto del todo, el reloj no arrancaría

// Un pasillo recto con el inicio en una punta, la salida en la otra y una prensa en esa celda.
Blueprint createCorridor(int crusher = 3, int length = 9) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	plan.layout.exit = length - 1;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	plan.crushers[crusher] = true;
	return plan;
}

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

void play(Session& session, double seconds, const PlayerInput& input = kStay) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step(input, kFrame);
	}
}

void lookEast(Session& session) {
	session.turn(std::numbers::pi / 2 - session.look().yaw, -session.look().pitch);
}

Cheats cheatsWith(Cheat cheat) {
	Cheats cheats;
	cheats.set(cheat, true);
	return cheats;
}

} // namespace

TEST_CASE("Una prensa espera arriba, avisa, cae de golpe y sube despacio") {
	Crusher crusher{0, 0};
	CHECK(crusher.height() == 1);
	CHECK_FALSE(crusher.isShaking());
	CHECK(crusher.secondsLeft() > kCrusherWait);
	int lowFrames = 0;
	int falls = 0;
	double least = 1;
	for (int frame = 0; frame < std::lround(kCrusherPeriod / kFrame); ++frame) {
		const bool wasLow = crusher.isLow();
		const double left = crusher.secondsLeft();
		const bool wasShaking = crusher.isShaking();
		crusher.step(kFrame);
		falls += crusher.isLow() && !wasLow;
		lowFrames += crusher.isLow();
		least = std::min(least, crusher.height());
		CHECK((left > 0) == !wasLow);
		if (crusher.isLow() && !wasLow) {
			CHECK(left <= kFrame + 1e-9); // la cuenta acierta
		}
		CHECK((!wasShaking || !wasLow)); // el aviso es antes
	}
	CHECK(falls == 1);
	CHECK(least < 0.01);
	CHECK(lowFrames * kFrame < 0.4 * kCrusherPeriod); // la mayor parte del tiempo se puede pasar
	crusher.time = kCrusherWait + kCrusherFall;
	CHECK(crusher.isLow());
	crusher.bounce();
	CHECK_FALSE(crusher.isLow());
	CHECK(crusher.secondsLeft() > kCrusherWait);
}

TEST_CASE("Al que se queda debajo lo aplasta, y al que cruza cuando acaba de subir, no") {
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Blueprint plan = createCorridor();
		plan.gravity = gravity;
		plan.crystals = {3}; // el cebo
		Session slow(plan);
		REQUIRE(Bot(slow).goTo(3));
		CHECK(slow.takenCount() == 1);
		slow.takeEvents();
		play(slow, kCrusherPeriod);
		CHECK(slow.timesCaught() == 1);
		CHECK(countEvents(slow, GameEvent::Crushed) == 1);
		CHECK(slow.currentCell() == plan.layout.start);
		CHECK(slow.takenCount() == 1); // lo cogido se queda

		Session quick(plan);
		CHECK(Bot(quick).goTo(plan.layout.exit));
		CHECK(quick.isFinished());
		CHECK(quick.timesCaught() == 0);
	}
}

TEST_CASE("Abajo no deja pasar ni ver, y nadie se queda enganchado en ella") {
	for (const bool gravity : {false, true}) {
		for (int delay = 0; delay < 16; ++delay) { // llega en cada momento de su vuelta
			CAPTURE(gravity);
			CAPTURE(delay);
			Blueprint plan = createCorridor();
			plan.gravity = gravity;
			Session session(plan);
			const Body& body = gravity ? kWalkBody : kFlyBody;
			lookEast(session);
			play(session, delay * kCrusherPeriod / 16);
			for (int frame = 0; frame < 120 * 20 && !session.isFinished(); ++frame) {
				const int before = session.currentCell();
				const bool isLow = session.crushers()[0].isLow();
				session.step({1, 0, false, false}, kFrame);
				CHECK_FALSE(hitsWall(session.walls(), session.position(), body));
				CHECK_FALSE((isLow && before == 2 && session.currentCell() == 3));
				CHECK(canSee(session.walls(), gravity, 2, 4, 5) == !session.crushers()[0].isLow());
			}
			CHECK(session.isFinished()); // andando siempre de frente se llega, aplastado o no
		}
	}
}

TEST_CASE("Con la armadura, el truco de no hacerse daño o un amigo debajo, la prensa vuelve a subir") {
	Blueprint plan = createCorridor();
	plan.items = {{ItemKind::Armor, 1}};
	Session armored(plan);
	REQUIRE(Bot(armored).goTo(3));
	REQUIRE(armored.hasArmor());
	play(armored, kCrusherPeriod);
	CHECK_FALSE(armored.hasArmor());
	CHECK(armored.timesCaught() == 0);
	play(armored, kCrusherPeriod); // solo aguanta una
	CHECK(armored.timesCaught() == 1);

	for (const Cheat cheat : {Cheat::God, Cheat::Walls}) {
		CAPTURE(cheat);
		Session safe(createCorridor());
		REQUIRE(Bot(safe).goTo(3));
		safe.setCheats(cheatsWith(cheat));
		play(safe, 4 * kCrusherPeriod);
		CHECK(safe.timesCaught() == 0);
		CHECK(safe.currentCell() == 3);
	}

	// El vuelo guiado espera delante, y pasa sin tocarla.
	Session pilot(createCorridor());
	pilot.setCheats(cheatsWith(Cheat::Flight));
	for (int frame = 0; frame < 120 * 20 && !pilot.isFinished(); ++frame) {
		pilot.step({}, kFrame);
		CHECK_FALSE((pilot.currentCell() == 3 && pilot.crushers()[0].isLow()));
	}
	CHECK(pilot.isFinished());

	Blueprint both = createCorridor(3, 12);
	both.items = {{ItemKind::Friend, 1}};
	Session session(both);
	Bot bot(session);
	for (int tries = 0; tries < 6; ++tries) { // de un lado a otro, con el amigo detrás
		REQUIRE(bot.goTo(tries % 2 == 0 ? 8 : 1));
		play(session, 5);
		REQUIRE(session.hasCompanion());
		CHECK(length(session.companion()->position() - session.position()) < 2);
	}
	CHECK(session.timesCaught() == 0);
}

TEST_CASE("Los vigilantes de ronda esperan a que suba, y no los pilla nunca") {
	for (const Skill skill : {Skill::Calm, Skill::Normal, Skill::Nightmare}) {
		for (const bool gravity : {false, true}) {
			CAPTURE(gravity);
			Blueprint plan = createCorridor(5, 12);
			plan.crushers[8] = true;
			plan.gravity = gravity;
			plan.skill = skill;
			plan.guards = {{10, Patrol::Route, {3, 7}}};
			Session session(plan);
			int crossings = 0;
			int before = 10;
			for (int frame = 0; frame < 120 * 200; ++frame) {
				session.step(kStay, kFrame);
				const int cell = session.maze().indexAt(session.guards()[0].position());
				crossings += cell != before && (cell == 5 || cell == 8);
				before = cell;
			}
			CHECK(session.guards()[0].isAlive());
			CHECK(crossings >= 12);
		}
	}
}

TEST_CASE("Al vigilante que corre detrás del jugador se le puede llevar debajo") {
	// El jugador sale del inicio en distintos momentos y espera al otro lado. En alguno tiene que salir bien.
	int kills = 0;
	for (int delay = 0; delay < 24; ++delay) {
		Blueprint plan = createCorridor(3, 9);
		plan.guards = {{5, Patrol::Still, {}}};
		Session session(plan);
		play(session, delay * kCrusherPeriod / 24);
		REQUIRE(Bot(session).goTo(2));
		session.takeEvents();
		play(session, 5);
		kills += session.killCount();
		if (session.killCount() > 0) {
			CHECK(countEvents(session, GameEvent::EnemyKilled) == 1);
		}
	}
	CHECK(kills > 0);

	// Un jefe es más duro que ella.
	Blueprint plan = createCorridor(3, 9);
	plan.guards = {{7, Patrol::Still, {}, GuardKind::Boss}};
	int hits = 0;
	for (int delay = 0; delay < 24; ++delay) {
		Session session(plan);
		play(session, delay * kCrusherPeriod / 24);
		REQUIRE(Bot(session).goTo(2));
		play(session, 6);
		CHECK(session.guards()[0].isAlive());
		hits += session.guards()[0].health() < kBossHealth;
	}
	CHECK(hits > 0);
}

TEST_CASE("Una botella que se rompe debajo lleva al vigilante a la prensa") {
	int kills = 0;
	for (int tries = 0; tries < 8; ++tries) {
		Blueprint plan = createCorridor(4, 9);
		plan.guards = {{7, Patrol::Still, {}}};
		plan.lights.assign(plan.lights.size(), Light::Dark); // no lo ve
		plan.items = {{ItemKind::Bottles, 1}};
		Session session(plan);
		Session quiet(plan); // sin botella, no pasa nada
		play(quiet, 12 + tries * kCrusherPeriod / 8);
		CHECK(quiet.killCount() == 0);
		play(session, tries * kCrusherPeriod / 8);
		REQUIRE(Bot(session).goTo(1));
		lookEast(session);
		session.throwThing();
		play(session, 12);
		kills += session.killCount();
	}
	CHECK(kills > 0);
}

TEST_CASE("En la campaña, las prensas, las luces que fallan y las puertas con tiempo están en la fábrica y en unos pocos de los últimos niveles") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		const Blueprint plan = createBlueprint(level);
		const bool isFactory = level.id == "h40";
		CHECK(plan.hasCrushers() == (isFactory || level.id == "h46" || level.id == "h47" || level.id == "h56" || level.id == "h64" || level.id == "h75" || level.id == "h78"));
		CHECK((std::count(plan.lights.begin(), plan.lights.end(), Light::Flickering) > 0) == (isFactory || level.id == "h45" || level.id == "h73" || level.id == "h76" || level.id == "h77" || level.id == "h79" || level.id == "h80"));
		CHECK(std::any_of(plan.locks.begin(), plan.locks.end(), [](const LockPlan& lock) { return lock.isTimed; }) == (isFactory || level.id == "h46"));
	}
}

TEST_CASE("En la fábrica, al vigilante de arriba se le puede llevar debajo de la prensa de la entrada") {
	const auto level = std::find_if(campaignLevels().begin(), campaignLevels().end(), [](const Level& l) { return l.id == "h40"; });
	REQUIRE(level != campaignLevels().end());
	Blueprint plan = createBlueprint(*level);
	plan.layout.start = plan.layout.indexOf({10, 1, 1});
	int kills = 0;
	for (int delay = 0; delay < 10; ++delay) {
		Session session(plan);
		play(session, delay);
		REQUIRE(Bot(session).goTo(plan.layout.indexOf({10, 1, 0}))); // se deja ver, y espera
		for (int frame = 0; frame < 120 * 40 && session.killCount() + session.timesCaught() == 0; ++frame) {
			session.step(kStay, kFrame);
		}
		kills += session.killCount();
	}
	CHECK(kills >= 5);
}

TEST_CASE("Las prensas suenan al temblar y al caer, y se anuncian al acercarse") {
	Session session(createCorridor());
	CHECK_FALSE(session.isByCrusher());
	REQUIRE(Bot(session).goTo(2));
	CHECK(session.isByCrusher());
	ThingListener listener(session);
	int shakes = 0;
	int falls = 0;
	for (int frame = 0; frame < std::lround(2 * kCrusherPeriod / kFrame); ++frame) {
		session.step(kStay, kFrame);
		for (const HeardThing& thing : listener.listen(session, session.takeEvents())) {
			shakes += thing.sound == ThingSound::CrusherShake;
			falls += thing.sound == ThingSound::CrusherFall;
		}
	}
	CHECK(shakes == 2);
	CHECK(falls == 2);
}

TEST_CASE("Las prensas se guardan en el fichero y se ponen en el editor, donde caben") {
	Blueprint plan = createCorridor();
	CHECK(writeBlueprint(createEmptyBlueprint({3, 1, 3})).find("ceiling") == std::string::npos);
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("ceiling 1\n...v.....\n") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	REQUIRE_MESSAGE(copy, error);
	CHECK(copy->crushers == plan.crushers);
	std::string wrong = text;
	wrong.replace(wrong.find("...v"), 4, "v...");
	CHECK_FALSE(readBlueprint(wrong, error)); // en el inicio, no
	CHECK(error.find("crusher") != std::string::npos);

	plan.crushers[3] = false;
	Editor editor(plan);
	editor.tool = Tool::Hatch;
	editor.way = kCrusherWay;
	const auto click = [&](int cell, bool isErasing = false) {
		editor.press({.cell = cell}, isErasing);
		editor.release();
	};
	click(0);
	CHECK_FALSE(editor.blueprint().hasCrushers());
	click(4);
	click(5); // al lado de otra
	click(6);
	CHECK(editor.blueprint().crushers[4]);
	CHECK_FALSE(editor.blueprint().crushers[5]);
	CHECK(editor.blueprint().crushers[6]);
	click(6, true);
	CHECK_FALSE(editor.blueprint().crushers[6]);
	editor.way = kLadderWay;
	Editor taller(plan);
	taller.resize({9, 2, 2});
	taller.tool = Tool::Hatch;
	taller.way = kCrusherWay;
	taller.press({.cell = taller.blueprint().layout.indexOf({4, 0, 0})}, false);
	taller.release();
	CHECK(taller.blueprint().hasCrushers());
	taller.way = kLadderWay; // con una trampilla ya no tiene techo
	taller.press({.cell = taller.blueprint().layout.indexOf({4, 0, 0})}, false);
	taller.release();
	CHECK_FALSE(taller.blueprint().hasCrushers());
}

TEST_CASE("Las prensas al azar dejan llegar a todo, y debajo no hay nada que se rompa") {
	for (int seed = 0; seed < 24; ++seed) {
		Level level{"prensas", "", "", 3 + seed % 5, "prensas" + std::to_string(seed), seed % 2 == 0};
		level.crystals = 3;
		level.traps = seed % 3;
		level.levers = level.timedLevers = level.doors = seed % 3 == 1 ? 1 : 0;
		const Blueprint before = createBlueprint(level);
		level.crushers = kMaxCrushers;
		const Blueprint plan = createBlueprint(level);
		CAPTURE(seed);
		CHECK(plan.layout == before.layout);
		CHECK(plan.crystals == before.crystals);
		const std::vector<int> steps = stepsFrom(plan.layout, plan.layout.start);
		for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
			if (plan.crushers[cell]) {
				CHECK(fitsCrusher(plan, cell));
				CHECK(steps[cell] > 2);
			}
		}
		for (const Prop& prop : propsOf(plan)) {
			CHECK_FALSE(plan.crushers[prop.cell]);
		}
		for (const CharacterPlan& character : charactersOf(plan)) {
			const Maze ground = groundOf(plan, character);
			for (int cell = 0; cell < ground.cellCount(); ++cell) {
				CHECK((!plan.crushers[cell] || ground.linkCount(cell) == 0));
			}
		}
		Session session(plan);
		Bot bot(session);
		REQUIRE(bot.openDoors());
		for (const int crystal : plan.crystals) {
			REQUIRE(bot.sneakTo(crystal));
		}
		REQUIRE(bot.sneakTo(plan.layout.exit));
		CHECK(session.isFinished());
		CHECK(session.timesCaught() == 0);
	}
}
