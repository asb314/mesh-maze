#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/recording.h"
#include "core/thing_sound.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr double kPi = std::numbers::pi;
constexpr int kLength = 16;

// Dos pasillos hacia el este. En el de arriba están el inicio, dos botellas a su lado y la salida. Al de abajo, que empieza en la
// cuarta celda, solo se llega por una ventana sin vidrio: ahí están los vigilantes, quietos.
Blueprint createCellar(const std::vector<int>& guards) {
	Blueprint plan = createEmptyBlueprint({kLength, 1, 2});
	for (int x = 0; x + 1 < kLength; ++x) {
		setLink(plan.layout, x, East, true);
		setLink(plan.layout, kLength + x, East, x >= 3);
	}
	plan.layout.exit = kLength - 1;
	plan.windows = {windowAt(plan.layout, 3, South, false)};
	plan.characters = std::vector<CharacterPlan>{};
	plan.props = std::vector<Prop>{};
	plan.items = {{ItemKind::Bottles, 1}};
	for (const int x : guards) {
		plan.guards.push_back({kLength + x, Patrol::Still});
	}
	return plan;
}

void wait(Session& session, double seconds) {
	for (double left = seconds; left > 0; left -= kFrame) {
		session.step({}, kFrame);
	}
}

int countEvents(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

bool isAt(const Session& session, const Guard& guard, int cell) {
	return session.maze().indexAt(guard.position()) == cell;
}

} // namespace

TEST_CASE("Las botellas van de dos en dos, y no se lanza la que no se tiene") {
	Session session(createCellar({}));
	session.throwThing();
	CHECK(session.missiles().empty());

	Bot bot(session);
	REQUIRE(bot.goTo(1));
	CHECK(session.countOf(Throwable::Bottle) == kThrowablesFound);
	CHECK(countEvents(session.takeEvents(), GameEvent::BottlesTaken) == 1);

	session.throwThing();
	session.throwThing(); // hay que esperar un poco entre una y otra
	CHECK(session.missiles().size() == 1);
	CHECK(session.countOf(Throwable::Bottle) == 1);
	wait(session, kThrowSeconds + kFrame);
	session.throwThing();
	CHECK(session.countOf(Throwable::Bottle) == 0);
	wait(session, 5);
	CHECK(session.missiles().empty());
	const std::vector<GameEvent> events = session.takeEvents();
	CHECK(countEvents(events, GameEvent::BottleThrown) == 2);
	CHECK(countEvents(events, GameEvent::BottleBroken) == 2);

	// Con el truco de la munición no se gastan.
	Cheats cheats;
	cheats.set(Cheat::Ammo, true);
	session.setCheats(cheats);
	CHECK(session.hasThrowable(Throwable::Bottle));
	session.throwThing();
	CHECK(session.missiles().size() == 1);
	CHECK(session.countOf(Throwable::Bottle) == 0);
}

TEST_CASE("En Pesadilla, los vigilantes oyen una botella desde más lejos") {
	for (const Skill skill : {Skill::Calm, Skill::Normal, Skill::Nightmare}) {
		Blueprint plan = createCellar({3 + kBottleNoise + 2});
		plan.skill = skill;
		Session session(plan);
		REQUIRE(Bot(session).play("1,0,0 3,0,0"));
		session.turn(kPi - session.look().yaw, 0); // por la ventana
		session.throwThing();
		wait(session, 1);
		CHECK(session.guards()[0].isSearching() == (skill == Skill::Nightmare));
	}
}

TEST_CASE("Al romperse una botella, van a mirar los que la oyen, y luego vuelven") {
	const int noise = kLength + 3;
	Session session(createCellar({3 + kBottleNoise - 1, 3 + kBottleNoise + 1}));
	const Guard& hearer = session.guards()[0];
	const Guard& other = session.guards()[1];
	Bot bot(session);
	ThingListener listener(session);
	REQUIRE(bot.play("1,0,0 3,0,0"));
	session.takeEvents();
	session.turn(kPi - session.look().yaw, 0); // por la ventana
	session.throwThing();
	bool isHeard = false;
	for (int frame = 0; frame < 120; ++frame) {
		session.step({}, kFrame);
		const std::vector<HeardThing> sounds = listener.listen(session, session.takeEvents());
		isHeard = isHeard || std::any_of(sounds.begin(), sounds.end(), [](const HeardThing& thing) { return thing.sound == ThingSound::GlassBreak; });
	}
	CHECK(isHeard);
	CHECK(hearer.isSearching());
	CHECK_FALSE(other.isSearching());
	REQUIRE(bot.goTo(1)); // de la ventana, que ahí lo vería
	for (int frame = 0; frame < 2400 && !isAt(session, hearer, noise); ++frame) {
		session.step({}, kFrame);
	}
	CHECK(isAt(session, hearer, noise));
	CHECK_FALSE(hearer.isChasing());
	wait(session, 20);
	CHECK(isAt(session, hearer, hearer.home()));
	CHECK(isAt(session, other, other.home()));
}

TEST_CASE("Una botella no hace daño, pero el que la recibe sabe quién ha sido") {
	Blueprint plan = createCellar({});
	plan.guards = {{8, Patrol::Still}};
	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.throwTo({8, 0, 0}) == false); // aún no tiene ninguna
	REQUIRE(bot.goTo(1));
	CHECK_FALSE(session.guards()[0].isChasing());
	REQUIRE(bot.throwTo({8, 0, 0}));
	CHECK(session.guards()[0].isChasing());
	CHECK(session.guards()[0].health() == kGuardHealth);
	CHECK(session.killCount() == 0);
}

TEST_CASE("Una botella no enciende los barriles que explotan") {
	Blueprint plan = createCellar({});
	plan.items.push_back({ItemKind::Barrel, 6});
	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.goTo(1));
	const Vec3 way = session.barrels()[0].position - session.position(); // no está en medio de su celda
	session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, -session.look().pitch);
	session.throwThing();
	for (int frame = 0; frame < 240 && session.missiles()[0].isFlying(); ++frame) {
		session.step({}, kFrame);
	}
	CHECK(session.maze().indexAt(session.missiles()[0].position) <= 6); // ha dado en él
	wait(session, 3);
	CHECK(session.barrels()[0].state == Barrel::State::Whole);
}

TEST_CASE("Si atrapan al jugador, las botellas vuelven a su sitio") {
	Blueprint plan = createCellar({});
	plan.guards = {{6, Patrol::Still}};
	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.goTo(1));
	REQUIRE(bot.throwTo({6, 0, 0}));
	CHECK(session.hasTaken(session.items()[0]));
	for (int frame = 0; frame < 2400 && session.timesCaught() == 0; ++frame) {
		session.step({1}, kFrame);
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK(session.countOf(Throwable::Bottle) == 0);
	CHECK_FALSE(session.hasTaken(session.items()[0]));
	REQUIRE(bot.goTo(1));
	CHECK(session.countOf(Throwable::Bottle) == kThrowablesFound);
}

TEST_CASE("Los lanzamientos se graban y se repiten") {
	Recording recording;
	recording.blueprint = createCellar({11});
	Session session(recording.blueprint);
	const auto give = [&](const Order& order, int times = 1) {
		for (int i = 0; i < times; ++i) {
			recording.add(order);
			giveOrder(session, order);
			if (order.kind == Order::Kind::Step) {
				recording.check(session);
			}
		}
	};
	Look turn = {kPi / 2 - session.look().yaw, 0};
	give(turnOrder(turn));
	give(stepOrder({1}), 200);
	turn = {0.4, -0.2};
	give(turnOrder(turn));
	give({Order::Kind::Throw});
	give(stepOrder({}), 700);
	CHECK(session.countOf(Throwable::Bottle) == 1);

	const std::optional<Recording> read = Recording::fromText(recording.toText());
	REQUIRE(read);
	CHECK(read->orders == recording.orders);
	Session again(read->blueprint);
	Playback playback(*read);
	while (const Order* order = playback.next()) {
		CHECK(giveOrder(again, *order));
	}
	CHECK(again.countOf(Throwable::Bottle) == 1);
	CHECK(length(again.position() - session.position()) < 1e-9);
}

TEST_CASE("Las botellas se guardan en el fichero, y se avisa si no sirven") {
	Blueprint plan = createCellar({8});
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("# T two bottles") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE(read);
	CHECK(read->items == plan.items);

	const auto complains = [](const Blueprint& blueprint, const std::string& words) {
		const std::vector<Problem> problems = checkBlueprint(blueprint);
		return std::any_of(problems.begin(), problems.end(), [&](const Problem& problem) { return problem.text.find(words) != std::string::npos; });
	};
	CHECK_FALSE(complains(plan, "bottles"));
	plan.items[0].cell = kLength + 5;
	CHECK(complains(plan, "There are bottles that can't be reached"));
	CHECK(complains(createCellar({}), "no guard to hear them"));

	// Con ellas se puede apartar al que está quieto en el único camino.
	plan = createCellar({});
	plan.guards = {{8, Patrol::Still}};
	CHECK_FALSE(complains(plan, "only way to the exit"));
	plan.items.clear();
	CHECK(complains(plan, "only way to the exit"));
}

TEST_CASE("En los laberintos aleatorios hay botellas si hay quien las oiga") {
	int withBottles = 0;
	for (int number = 0; number < 40; ++number) {
		const Level level = createRandomLevel(Difficulty::Hard, "botellas-" + std::to_string(number));
		const Blueprint plan = createBlueprint(level);
		const auto count = std::count_if(plan.items.begin(), plan.items.end(), [](const ItemPlan& item) { return item.kind == ItemKind::Bottles; });
		CHECK(count <= level.bottles);
		CHECK((level.bottles == 0 || level.guards + level.spiders + level.ambushes > 0));
		CHECK(checkBlueprint(plan).empty());
		withBottles += count > 0;
		for (const ItemPlan& item : plan.items) {
			CHECK((item.kind != ItemKind::Bottles || !isDeep(plan.waters[item.cell])));
		}
	}
	CHECK(withBottles >= 8);
}
