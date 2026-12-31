// El perseguidor: despacio, siempre cerca, y nada lo hace caer.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/caption.h"
#include "core/cry.h"
#include "core/difficulty.h"
#include "core/thing_sound.h"
#include "render/figure.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false}; // quieto del todo, el reloj no arrancaría
constexpr PlayerInput kFire = {.fire = true};

Blueprint createEmptyPlan(int width, int depth) {
	Blueprint plan = createEmptyBlueprint({width, 1, depth});
	plan.gravity = true;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Un pasillo recto, con alguien quieto al fondo y la salida al lado del inicio.
Blueprint createCorridor(GuardKind kind = GuardKind::Pursuer, int length = 7) {
	Blueprint plan = createEmptyPlan(length, 2);
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, 0, South, true);
	plan.layout.exit = length;
	plan.guards = {{length - 1, Patrol::Still, {}, kind}};
	return plan;
}

// Un pasillo que da la vuelta: 10 celdas de largo y 5 de fondo. El inicio cuelga de una esquina, y la salida, de otra.
Blueprint createRing(GuardKind kind = GuardKind::Pursuer) {
	constexpr int kWidth = 10;
	constexpr int kDepth = 5;
	Blueprint plan = createEmptyPlan(kWidth, kDepth + 2);
	const Maze& maze = plan.layout;
	for (int x = 0; x + 1 < kWidth; ++x) {
		setLink(plan.layout, maze.indexOf({x, 0, 1}), East, true);
		setLink(plan.layout, maze.indexOf({x, 0, kDepth}), East, true);
	}
	for (int z = 1; z < kDepth; ++z) {
		setLink(plan.layout, maze.indexOf({0, 0, z}), South, true);
		setLink(plan.layout, maze.indexOf({kWidth - 1, 0, z}), South, true);
	}
	plan.layout.start = maze.indexOf({0, 0, 0});
	plan.layout.exit = maze.indexOf({0, 0, kDepth + 1});
	setLink(plan.layout, plan.layout.start, South, true);
	setLink(plan.layout, plan.layout.exit, North, true);
	plan.guards = {{maze.indexOf({kWidth - 1, 0, kDepth}), Patrol::Still, {}, kind}};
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

bool isWarned(const Blueprint& plan) {
	const std::vector<Problem> problems = checkBlueprint(plan);
	return std::any_of(problems.begin(), problems.end(), [](const Problem& problem) { return problem.text.find("no way around") != std::string::npos; });
}

} // namespace

TEST_CASE("Nada de lo que se dispara hace caer a un perseguidor, pero se sabe que le ha dado") {
	for (const Weapon weapon : {Weapon::Pistol, Weapon::Shotgun, Weapon::Plasma, Weapon::Launcher, Weapon::Rifle}) {
		CAPTURE(static_cast<int>(weapon));
		Session session(createCorridor());
		session.setCheats(cheatsWith({Cheat::God, Cheat::Ammo}));
		REQUIRE(Bot(session).goTo(1));
		session.takeOut(weapon);
		session.turn(std::numbers::pi / 2 - session.look().yaw, -session.look().pitch);
		session.takeEvents();
		int hits = 0;
		for (int frame = 0; frame < 8 * 120; ++frame) {
			session.step(kFire, kFrame);
			for (const GameEvent event : session.takeEvents()) {
				hits += event == GameEvent::EnemyUnharmed;
				CHECK(event != GameEvent::EnemyHurt);
				CHECK(event != GameEvent::EnemyKilled);
			}
		}
		CHECK((hits > 0 || weapon == Weapon::Launcher)); // un cohete no da: explota
		CHECK(session.guards()[0].isAlive());
		CHECK(session.killCount() == 0);
		CHECK(session.items().empty()); // ni suelta nada
	}
}

TEST_CASE("Ni una prensa, ni el agua, ni otros monstruos pueden con un perseguidor") {
	Blueprint plan = createCorridor();
	plan.crushers[plan.guards[0].cell] = true;
	Session pressed(plan);
	wait(pressed, 3 * kCrusherPeriod);
	CHECK(pressed.guards()[0].isAlive());

	Blueprint wet = createCorridor(GuardKind::Pursuer, 9);
	wet.waters[wet.guards[0].cell] = Water::Deep;
	Session flooded(wet);
	wait(flooded, 20);
	CHECK(flooded.guards()[0].isAlive());

	Blueprint mixed = createCorridor(GuardKind::Shooter, 9);
	mixed.guards.push_back({4, Patrol::Still, {}, GuardKind::Pursuer});
	Session session(mixed);
	session.setCheats(cheatsWith({Cheat::God}));
	REQUIRE(Bot(session).goTo(1));
	wait(session, 20); // las bolas de fuego del de detrás le dan a él
	CHECK(session.guards()[1].isAlive());
	CHECK_FALSE(session.guards()[1].isFighting());
}

TEST_CASE("Anda más despacio que el jugador: se le deja atrás sin correr") {
	Blueprint plan = createCorridor(GuardKind::Pursuer, 16);
	plan.guards[0].cell = 4;
	plan.guards[0].patrol = Patrol::Still;
	for (const auto& [kind, isLeftBehind] : {std::pair{GuardKind::Pursuer, true}, {GuardKind::Hunter, false}}) {
		plan.guards[0].kind = kind;
		plan.layout.start = 7;
		Session session(plan);
		Bot bot(session);
		REQUIRE(bot.goTo(8));
		for (int frame = 0; frame < 20 * 120 && !session.guards()[0].isChasing(); ++frame) {
			session.step(kStay, kFrame);
		}
		REQUIRE(session.guards()[0].isChasing());
		const double before = length(session.guards()[0].position() - session.position());
		REQUIRE(bot.goTo(14));
		const double after = length(session.guards()[0].position() - session.position());
		CHECK(session.timesCaught() == 0);
		CHECK((after > before + 1.6) == isLeftBehind); // al otro también, pero por poco
	}
}

TEST_CASE("Siempre acaba cerca, aunque no haya visto a nadie; los demás se quedan en su sitio") {
	for (const auto& [kind, doesCome] : {std::pair{GuardKind::Pursuer, true}, {GuardKind::Plain, false}}) {
		const Blueprint plan = createRing(kind);
		Session session(plan);
		const Maze& maze = session.maze();
		const int corner = maze.indexOf({0, 0, 1});
		REQUIRE(Bot(session).goTo(corner));
		const int far = findPath(maze, corner, cellOf(session, session.guards()[0])).size();
		REQUIRE(far > 12);
		int nearest = far;
		for (int frame = 0; frame < 40 * 120 && session.timesCaught() == 0; ++frame) {
			session.step(kStay, kFrame);
			nearest = std::min(nearest, static_cast<int>(findPath(maze, corner, cellOf(session, session.guards()[0])).size()));
		}
		CHECK((nearest <= 5) == doesCome);
	}
}

TEST_CASE("Mientras no se sale del inicio, no va a buscar a nadie") {
	Session session(createRing());
	wait(session, 40);
	CHECK(cellOf(session, session.guards()[0]) == session.guards()[0].home());
}

TEST_CASE("El ruido de una botella lo entretiene") {
	Blueprint plan = createRing();
	const int corner = plan.layout.indexOf({0, 0, 1});
	plan.items = {{ItemKind::Bottles, corner}};
	plan.guards[0].cell = plan.layout.indexOf({3, 0, 5}); // a la vuelta de la esquina a la que va la botella
	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.goTo(corner));
	REQUIRE(bot.throwTo({0, 0, 5}));
	CHECK(session.guards()[0].isSearching());
	CHECK_FALSE(session.guards()[0].isChasing());
}

TEST_CASE("Por un pasadizo bajo no cabe, así que quien está dentro está a salvo") {
	Blueprint plan = createRing();
	const Maze& maze = plan.layout;
	const int duct = maze.indexOf({0, 0, 3});
	plan.lows[duct] = true;
	Session session(plan);
	CHECK(session.roadsOf(GuardKind::Pursuer).linkCount(duct) == 0);
	const PlayerInput down = {0.001, 0, false, true};
	REQUIRE(Bot(session).goTo(duct));
	for (int frame = 0; frame < 60 * 120; ++frame) {
		session.step(down, kFrame);
	}
	CHECK(session.currentCell() == duct);
	CHECK(session.timesCaught() == 0);
	CHECK(cellOf(session, session.guards()[0]) != duct);
}

TEST_CASE("Atrapa como los demás, y con la armadura solo descansa un momento") {
	Blueprint plan = createCorridor(GuardKind::Pursuer, 5);
	Session session(plan);
	REQUIRE(Bot(session).goTo(1));
	for (int frame = 0; frame < 30 * 120 && session.timesCaught() == 0; ++frame) {
		session.step(kStay, kFrame);
	}
	CHECK(session.timesCaught() == 1);

	plan.items = {{ItemKind::Armor, 1}};
	Session armored(plan);
	REQUIRE(Bot(armored).goTo(1));
	for (int frame = 0; frame < 120 && !armored.hasArmor(); ++frame) {
		armored.step(kStay, kFrame);
	}
	REQUIRE(armored.hasArmor());
	for (int frame = 0; frame < 30 * 120 && armored.hasArmor(); ++frame) {
		armored.step(kStay, kFrame);
	}
	CHECK_FALSE(armored.hasArmor());
	CHECK(armored.timesCaught() == 0);
	CHECK(armored.guards()[0].isResting());
	CHECK(armored.guards()[0].isAlive());
}

TEST_CASE("Se le oye andar antes de verlo, más fuerte cuanto más cerca, y también queda escrito") {
	Session session(createRing());
	REQUIRE(Bot(session).goTo(session.maze().indexOf({0, 0, 1})));
	ThingListener listener(session);
	int steps = 0;
	double first = 0;
	double last = 0;
	for (int frame = 0; frame < 60 * 120 && session.timesCaught() == 0 && !session.guards()[0].isChasing(); ++frame) {
		session.step(kStay, kFrame);
		for (const HeardThing& thing : listener.listen(session, session.takeEvents())) {
			if (thing.sound == ThingSound::HeavyStep) {
				const double volume = thing.hearing.left + thing.hearing.right;
				first = steps++ == 0 ? volume : first;
				last = volume;
			}
		}
	}
	CHECK(steps > 5);
	CHECK(last > first);

	Session quiet(createRing(GuardKind::Plain));
	ThingListener other(quiet);
	wait(quiet, 1);
	CHECK(other.listen(quiet, quiet.takeEvents()).empty());
}

TEST_CASE("Un perseguidor tiene su voz y su dibujo") {
	Session session(createCorridor());
	CHECK(beastOf(session, 0) == Beast::Pursuer);
	CHECK(std::string(planOf(sheetOf({.kind = FigureKind::Pursuer})).file) == std::string("monster_") + nameBeast(Beast::Pursuer));
}

TEST_CASE("Un perseguidor va en el fichero, y se avisa si no hay por dónde rodearlo") {
	const Blueprint plan = createRing();
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("pursuer 1: still") != std::string::npos);
	CHECK(text.find("nothing brings it down") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE(read);
	CHECK(read->guards == plan.guards);
	CHECK(writeBlueprint(*read) == text);

	CHECK_FALSE(isWarned(plan));
	CHECK(isWarned(createCorridor()));
	CHECK_FALSE(isWarned(createCorridor(GuardKind::Plain)));
}

TEST_CASE("En la comisaría y en el hotel, los perseguidores no están hasta que se coge la llave") {
	for (const Level& level : campaignLevels()) {
		const Blueprint plan = createBlueprint(level);
		const auto isPursuer = [](const GuardPlan& guard) { return guard.kind == GuardKind::Pursuer; };
		const bool hasPursuer = std::any_of(plan.guards.begin(), plan.guards.end(), isPursuer);
		CAPTURE(level.name);
		CHECK(hasPursuer == (level.id == "h79" || level.id == "h80"));
		if (!hasPursuer) {
			continue;
		}
		CHECK_FALSE(isWarned(plan));
		CHECK(std::count(plan.lows.begin(), plan.lows.end(), true) > 1); // dónde esconderse
		Session session(plan);
		const auto isAnyOut = [&] {
			return std::any_of(session.guards().begin(), session.guards().end(), [](const Guard& guard) { return guard.kind() == GuardKind::Pursuer && !guard.isAway(); });
		};
		CHECK_FALSE(isAnyOut());
		REQUIRE(Bot(session).sneakTo(session.locks()[0].keyCell));
		wait(session, 1);
		CHECK(isAnyOut());
	}
}

TEST_CASE("En los laberintos al azar no hay perseguidores: podrían tapar el único camino") {
	for (int seed = 0; seed < 40; ++seed) {
		const Blueprint plan = createBlueprint(createRandomLevel(Difficulty::Extreme, "perseguidor" + std::to_string(seed)));
		CHECK(std::none_of(plan.guards.begin(), plan.guards.end(), [](const GuardPlan& guard) { return guard.kind == GuardKind::Pursuer; }));
	}
}
