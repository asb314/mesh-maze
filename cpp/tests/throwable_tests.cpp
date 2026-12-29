#include "core/arena.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/fog.h"
#include "core/recording.h"
#include "core/session.h"
#include "core/thing_sound.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr double kPi = std::numbers::pi;

// Un pasillo recto hacia el este, con eso en la segunda celda y vigilantes quietos en las que se digan. La salida, al sur del inicio.
Blueprint createRange(const std::vector<ItemKind>& items, const std::vector<int>& guards, int length = 16) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, 0, South, true);
	plan.layout.exit = length;
	plan.gravity = true;
	plan.characters = std::vector<CharacterPlan>{};
	plan.props = std::vector<Prop>{};
	for (const ItemKind kind : items) {
		plan.items.push_back({kind, 1});
	}
	for (const int cell : guards) {
		plan.guards.push_back({cell, Patrol::Still});
	}
	return plan;
}

void run(Session& session, const PlayerInput& input, double seconds) {
	for (int frame = 0; frame * kFrame < seconds; ++frame) {
		session.step(input, kFrame);
	}
}

void wait(Session& session, double seconds) { run(session, {}, seconds); }

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

void look(Session& session, double yaw, double pitch = 0) { session.turn(yaw - session.look().yaw, pitch - session.look().pitch); }

// Coge lo que hay en la segunda celda y se queda ahí, mirando al este.
void takeAll(Session& session) {
	look(session, kPi / 2);
	for (int frame = 0; frame < 600 && session.position()[0] < 1.5; ++frame) {
		session.step({1}, kFrame);
	}
	session.takeEvents();
}

// Espera a que reviente lo último que se ha lanzado. Devuelve cuánto ha tardado, y deja dónde ha sido.
double waitForBurst(Session& session, Vec3& place) {
	for (int frame = 1; frame < 600; ++frame) {
		session.step({}, kFrame);
		if (session.missiles().empty() || !session.missiles().back().isFlying()) {
			place = session.missiles().empty() ? Vec3{0, 0, 0} : session.missiles().back().position;
			return frame * kFrame;
		}
	}
	return -1;
}

} // namespace

TEST_CASE("Una granada va en arco, bota y explota a los dos segundos") {
	Session session(createRange({ItemKind::Grenades}, {}));
	CHECK_FALSE(session.throwable());
	takeAll(session);
	REQUIRE(session.countOf(Throwable::Grenade) == kThrowablesFound);
	CHECK(session.throwable() == Throwable::Grenade);
	session.throwHeld();
	CHECK(session.countOf(Throwable::Grenade) == 1);
	session.throwHeld(); // hasta dentro de un momento, no puede lanzar otra
	CHECK(session.missiles().size() == 1);

	double lowest = 1;
	for (int frame = 0; frame < 120; ++frame) {
		session.step({}, kFrame);
		lowest = std::min(lowest, session.missiles()[0].position[1]);
	}
	CHECK(lowest < 0.1);
	CHECK(lowest > 0);
	CHECK(countEvents(session, GameEvent::GrenadeBounced) >= 1);
	Vec3 place;
	CHECK(waitForBurst(session, place) + 1 == doctest::Approx(kGrenadeSeconds).epsilon(0.02));
	CHECK(countEvents(session, GameEvent::Exploded) == 1);
	CHECK(place[0] > 1.5 + kBlastReach + 1); // tan lejos que a quien la lanza no le hace nada
	CHECK(place[0] < 9);
	CHECK(session.hearts() == session.fullHearts());
	wait(session, 1);
	CHECK(session.missiles().empty());
}

TEST_CASE("Una granada explota antes si da a alguien, y a sus pies le hace daño a quien la lanza") {
	Session session(createRange({ItemKind::Grenades}, {4, 9}));
	takeAll(session);
	session.throwHeld();
	Vec3 place;
	CHECK(waitForBurst(session, place) < 1);
	CHECK_FALSE(session.guards()[0].isAlive());
	CHECK(session.guards()[1].isAlive());

	Session careless(createRange({ItemKind::Grenades}, {}));
	takeAll(careless);
	look(careless, kPi / 2, -1.5);
	careless.throwHeld();
	wait(careless, kGrenadeSeconds + 0.1);
	CHECK(careless.hearts() < careless.fullHearts());
	CHECK(countEvents(careless, GameEvent::Blasted) == 1);
}

TEST_CASE("Una granada tira una pared agrietada, rompe los cristales que cruza y prende un barril") {
	Blueprint plan = createRange({ItemKind::Grenades}, {}, 8);
	plan.layout.exit = 8;
	// Al fondo, en la séptima celda, una pared agrietada: detrás está la octava.
	plan.doors.push_back({6, East, true, true});
	plan.items.push_back({ItemKind::Barrel, 5});
	Session session(plan);
	REQUIRE(session.secrets().size() == 1);
	takeAll(session);
	session.throwHeld();
	wait(session, kGrenadeSeconds + 0.2);
	CHECK(session.secrets()[0].isFound);
	CHECK(session.barrels()[0].state != Barrel::State::Whole);

	// Por una ventana con vidrio, a otro pasillo.
	Blueprint cellar = createRange({ItemKind::Grenades}, {}, 8);
	setLink(cellar.layout, 8 + 1, East, true);
	cellar.windows = {windowAt(cellar.layout, 1, South, true)};
	Session thief(cellar);
	takeAll(thief);
	look(thief, kPi);
	thief.throwHeld();
	Vec3 place;
	CHECK(waitForBurst(thief, place) > 1.9);
	CHECK(place[2] > 1);
	CHECK(thief.windows()[0].glass == Window::Glass::Broken);
}

TEST_CASE("Lo que va en arco no atraviesa nada, tire a donde tire quien lo lanza") {
	for (const bool gravity : {true, false}) {
		for (int seed = 0; seed < 12; ++seed) {
			Level level;
			level.size = 5;
			level.gravity = gravity;
			level.seed = "granadas" + std::to_string(seed);
			level.weapons = 0;
			const Blueprint plan = createBlueprint(level);
			const Maze& maze = plan.layout;
			Random random("lanzar" + std::to_string(seed));
			for (int toss = 0; toss < 25; ++toss) {
				const int first = random.below(maze.cellCount());
				Missile missile;
				missile.kind = MissileKind::Grenade;
				missile.position = maze.middleOf(first);
				const Look aim = {random.next() * 2 * kPi, (random.next() - 0.5) * 3};
				missile.velocity = lobTowards(basisOf(aim).forward, gravity);
				int cell = first;
				for (int frame = 0; frame < 240; ++frame) {
					const Bounce bounce = stepLob(maze, gravity, false, missile, kFrame);
					if (bounce.isOutside) {
						break;
					}
					const int next = maze.indexAt(missile.position);
					CAPTURE(seed);
					CAPTURE(toss);
					CAPTURE(frame);
					const std::vector<int> steps = next == cell ? std::vector<int>{} : stepsFrom(maze, cell);
					REQUIRE((next == cell || steps[next] <= 2 || !bounce.windows.empty() || !plan.windows.empty()));
					cell = next;
				}
				for (int frame = 0; frame < 480; ++frame) {
					stepLob(maze, gravity, false, missile, kFrame);
				}
				CHECK(length(missile.velocity) < (gravity ? 0.3 : 1)); // al cabo de seis segundos, está parada
			}
		}
	}
}

TEST_CASE("Una granada cae por una trampilla, y sin gravedad flota") {
	Blueprint plan = createEmptyBlueprint({4, 2, 1});
	for (int x = 0; x < 3; ++x) {
		setLink(plan.layout, x, East, true);
		setLink(plan.layout, plan.layout.indexOf({x, 1, 0}), East, true);
	}
	const int above = plan.layout.indexOf({2, 1, 0});
	setLink(plan.layout, above, Down, true);
	plan.gravity = true;
	Missile missile;
	missile.kind = MissileKind::Grenade;
	missile.position = centerOf({2, 1, 0});
	for (int frame = 0; frame < 300; ++frame) {
		stepLob(plan.layout, true, false, missile, kFrame);
	}
	CHECK(plan.layout.indexAt(missile.position) == plan.layout.indexOf({2, 0, 0}));
	CHECK(missile.position[1] < 0.1);

	missile = {};
	missile.kind = MissileKind::Grenade;
	missile.position = centerOf({2, 1, 0});
	for (int frame = 0; frame < 120; ++frame) {
		stepLob(plan.layout, false, false, missile, kFrame);
	}
	CHECK(missile.position == centerOf({2, 1, 0}));
}

TEST_CASE("Una bomba de humo se abre al caer: tapa a los dos lados, y al rato se va") {
	const auto createWatched = [] {
		Blueprint plan = createRange({ItemKind::SmokeBombs}, {7});
		plan.guards[0].patrol = Patrol::Still;
		return plan;
	};
	Session session(createWatched());
	takeAll(session);
	REQUIRE(session.countOf(Throwable::SmokeBomb) == kThrowablesFound);
	look(session, kPi / 2, -0.6); // a dos o tres celdas
	session.throwHeld();
	Vec3 place;
	CHECK(waitForBurst(session, place) < 1.3);
	CHECK(countEvents(session, GameEvent::SmokeReleased) == 1);
	const int middle = session.maze().indexAt(place);
	REQUIRE(middle > 1);
	REQUIRE(middle < 6);
	CHECK(session.hearts() == session.fullHearts());

	wait(session, 1.5);
	REQUIRE(session.smoke().size() == static_cast<std::size_t>(session.maze().cellCount()));
	CHECK(session.smoke()[middle] == 1);
	CHECK(session.smoke()[middle + 1] == 1);
	CHECK(session.smoke()[middle - 1] == 1);
	CHECK(session.smoke()[middle + 2] == 0);
	CHECK(isFogBetween(session.now(), 1, 7));
	CHECK_FALSE(session.blueprint().foggy[middle]); // el plano no cambia
	const std::vector<Mist> mist = thickenFog(session.now(), session.smoke());
	CHECK(mist[middle].thickness == 1);
	CHECK(mist[middle + 2].thickness > 0); // en la orilla queda algo
	CHECK(mist[middle + 2].thickness < 0.5);

	wait(session, kSmokeSeconds);
	CHECK(session.smoke().empty());
	CHECK_FALSE(isFogBetween(session.now(), 1, 7));
}

TEST_CASE("A través del humo no lo ven, y si lo perseguían lo pierden") {
	// El vigilante está a cinco celdas: lo ve en cuanto llega. Con el humo en medio, no.
	for (const bool hasSmoke : {false, true}) {
		Session session(createRange({ItemKind::SmokeBombs}, {8}));
		takeAll(session); // a siete celdas
		if (hasSmoke) {
			look(session, kPi / 2, -0.2);
			session.throwHeld();
			wait(session, 2);
		}
		look(session, kPi / 2);
		for (int frame = 0; frame < 600 && session.position()[0] < 3.6; ++frame) {
			session.step({1}, kFrame);
		}
		wait(session, 0.1);
		CHECK(session.isChased() == !hasSmoke);
	}

	// Y al que ya viene, le corta el paso de la vista: al cabo de un rato vuelve a su sitio.
	Session session(createRange({ItemKind::SmokeBombs}, {13}, 24));
	takeAll(session);
	CHECK_FALSE(session.isInSmoke());
	look(session, kPi / 2, -1.4);
	session.throwHeld(); // a sus pies
	wait(session, 1.5);
	CHECK(session.isInSmoke());
	CHECK(session.isHidden());
}

TEST_CASE("Se elige lo que se lanza entre lo que se tiene, y lo acabado se salta") {
	Session session(createRange({ItemKind::Bottles, ItemKind::Grenades, ItemKind::SmokeBombs}, {}));
	session.pickThrowable(1); // sin nada, no pasa nada
	takeAll(session);
	CHECK(session.throwable() == Throwable::Bottle); // lo primero que cogió
	session.pickThrowable(1);
	CHECK(session.throwable() == Throwable::Grenade);
	CHECK(countEvents(session, GameEvent::ThrowableChanged) == 1);
	session.pickThrowable(1);
	CHECK(session.throwable() == Throwable::SmokeBomb);
	session.pickThrowable(-1);
	session.pickThrowable(-1);
	session.pickThrowable(-1);
	CHECK(session.throwable() == Throwable::SmokeBomb);
	for (int i = 0; i < kThrowablesFound; ++i) {
		session.throwHeld();
		wait(session, kThrowSeconds + kFrame);
	}
	CHECK(session.countOf(Throwable::SmokeBomb) == 0);
	CHECK(session.throwable() == Throwable::Bottle);

	Cheats cheats;
	cheats.set(Cheat::Ammo, true);
	Session rich(createRange({}, {}));
	rich.setCheats(cheats);
	rich.pickThrowable(1);
	CHECK(rich.throwable() == Throwable::Grenade);
	rich.throwHeld();
	CHECK(rich.missiles().size() == 1);
	CHECK(rich.countOf(Throwable::Grenade) == 0);
}

TEST_CASE("Quien vuelve al principio encuentra otra vez las granadas en su sitio") {
	Session session(createRange({ItemKind::Grenades}, {}));
	takeAll(session);
	for (int time = 0; time < 2 && session.timesCaught() == 0; ++time) {
		look(session, kPi / 2, -1.5);
		session.throwHeld();
		wait(session, kGrenadeSeconds + 0.2);
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK_FALSE(session.throwable());
	CHECK(session.items()[0].takenBy == 0);
}

TEST_CASE("Las granadas y el humo se escriben en el fichero, y una grabación los repite") {
	Blueprint plan = createRange({}, {});
	plan.items = {{ItemKind::Grenades, 1}, {ItemKind::SmokeBombs, 2}};
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("|S   o   s ") != std::string::npos);
	CHECK(text.find("# o two grenades") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	CAPTURE(error);
	REQUIRE(copy);
	CHECK(copy->items == plan.items);

	Recording recording;
	recording.blueprint = plan;
	Session session(plan);
	const auto give = [&](const Order& order, int times = 1) {
		for (int time = 0; time < times; ++time) {
			recording.add(order);
			giveOrder(session, order);
			recording.check(session);
		}
	};
	Look turn = {kPi / 2 - session.look().yaw, 0};
	give(turnOrder(turn));
	give(stepOrder({1}), 180);
	give({Order::Kind::Throw});
	give(stepOrder({}), 100);
	give({Order::Kind::Pick, 1});
	give({Order::Kind::Throw});
	give(stepOrder({}), 200);
	const std::optional<Recording> read = Recording::fromText(recording.toText());
	REQUIRE(read);
	CHECK(read->orders == recording.orders);
	Session again(read->blueprint);
	for (const Order& order : read->orders) {
		for (int time = 0; time < std::max(1, order.times); ++time) {
			REQUIRE(giveOrder(again, order));
		}
	}
	CHECK(again.smoke() == session.smoke());
	CHECK_FALSE(again.smoke().empty());
	CHECK(again.throwable() == session.throwable());
	CHECK(isSound({Order::Kind::Pick, -1}));
	CHECK_FALSE(isSound({Order::Kind::Pick, 5}));
}

TEST_CASE("El editor avisa de las granadas a las que no se llega, y los laberintos al azar y las arenas llevan de todo") {
	const auto complains = [](const Blueprint& plan, const char* text) {
		const std::vector<Problem> problems = checkBlueprint(plan);
		return std::any_of(problems.begin(), problems.end(), [&](const Problem& problem) { return problem.text.find(text) != std::string::npos; });
	};
	CHECK_FALSE(complains(createRange({ItemKind::SmokeBombs}, {}), "smoke bombs"));
	Blueprint lost = createRange({}, {9});
	lost.items = {{ItemKind::Grenades, 20}};
	CHECK(complains(lost, "grenades or smoke bombs that can't be reached"));

	Level level;
	level.size = 6;
	level.seed = "granadas";
	level.guards = 2;
	level.grenades = 4;
	const Blueprint plan = createBlueprint(level);
	const auto countOf = [&](ItemKind kind) { return std::count_if(plan.items.begin(), plan.items.end(), [&](const ItemPlan& item) { return item.kind == kind; }); };
	CHECK(countOf(ItemKind::Grenades) == 2);
	CHECK(countOf(ItemKind::SmokeBombs) == 2);
	level.grenades = 0;
	Blueprint without = plan;
	std::erase_if(without.items, [](const ItemPlan& item) { return throwableOf(item.kind).has_value(); });
	CHECK(createBlueprint(level) == without); // lo demás se queda donde estaba

	level.weapons = 0;
	const Blueprint arena = arenaOf(createBlueprint(level));
	CHECK(arena.hasItem(ItemKind::Grenades));
	CHECK(arena.hasItem(ItemKind::SmokeBombs));
}

TEST_CASE("El golpe de una granada y el siseo del humo se oyen donde están") {
	Session session(createRange({ItemKind::Grenades, ItemKind::SmokeBombs}, {}));
	takeAll(session);
	std::vector<ThingSound> heard;
	ThingListener listener(session);
	const auto listen = [&](double seconds) {
		for (double left = seconds; left > 0; left -= kFrame) {
			session.step({}, kFrame);
			for (const HeardThing& thing : listener.listen(session, session.takeEvents())) {
				heard.push_back(thing.sound);
			}
		}
	};
	const auto count = [&](ThingSound sound) { return std::count(heard.begin(), heard.end(), sound); };
	session.throwHeld();
	listen(kGrenadeSeconds + 0.5);
	CHECK(count(ThingSound::GrenadeBounce) >= 1);
	CHECK(count(ThingSound::Explosion) == 1);
	CHECK(count(ThingSound::SmokeHiss) == 0);
	session.pickThrowable(1);
	session.throwHeld();
	listen(2);
	CHECK(count(ThingSound::SmokeHiss) == 1);
	CHECK(count(ThingSound::Explosion) == 1);
	CHECK(count(ThingSound::FireballBurst) == 0);
}
