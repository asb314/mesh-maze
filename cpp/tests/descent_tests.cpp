// El descenso.
#include "bot.h"
#include "core/difficulty.h"
#include "core/horde.h"
#include "core/progress.h"
#include "core/recording.h"
#include "core/score.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>
#include <set>
#include <string>

using namespace meshmaze;

namespace {

constexpr int kLength = 10;

// Un pasillo recto, con el inicio en una punta, la salida en la otra y un cristal en la tercera celda.
Blueprint createCorridor() {
	Blueprint plan = createEmptyBlueprint({kLength, 1, 2});
	for (int x = 0; x < kLength - 1; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = kLength - 1;
	plan.crystals = {3};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

Blueprint createGuardedCorridor() {
	Blueprint plan = createCorridor();
	plan.guards.push_back({.cell = 5, .patrol = Patrol::Still, .kind = GuardKind::Plain});
	return plan;
}

Session startWith(const Blueprint& plan, const Kit& kit) {
	return Session(plan, 1, {.kit = kit});
}

Kit fullKit() {
	Kit kit = startingKit(Skill::Normal);
	kit.floor = 7;
	kit.hearts = 2;
	kit.extraHearts = 1;
	kit.swiftness = 2;
	kit.hasArmor = kit.hasMask = kit.hasFriend = kit.knowsMazes = true;
	kit.hasWeapon[static_cast<int>(Weapon::Rifle)] = true;
	kit.ammo[static_cast<int>(Weapon::Rifle)] = 4;
	kit.weapon = Weapon::Rifle;
	kit.throwables = {1, 0, 3};
	kit.points = 1234;
	kit.seconds = 321.5;
	return kit;
}

int count(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

// Va hacia la derecha hasta que acabe o pase ese tiempo.
void walkEast(Session& session, double seconds) {
	session.turn(std::numbers::pi / 2 - session.look().yaw, -session.look().pitch);
	for (double left = seconds; left > 0 && !session.isFinished(); left -= kStepSeconds) {
		session.step({.forward = 1}, kStepSeconds);
	}
}

} // namespace

TEST_CASE("Descenso: lo que se lleva se escribe en una línea, y al leerla es lo mismo") {
	for (const Kit& kit : {startingKit(Skill::Calm), startingKit(Skill::Nightmare), fullKit()}) {
		const std::optional<Kit> read = Kit::fromText(kit.toText());
		REQUIRE(read);
		CHECK(*read == kit);
	}
	for (const char* text : {"", "1", "0 3 0 0 0 0 0 0 0 0 0 0 1 2 3", "hola", "-1 3 0 0 0 0 0 0 0 0 0 0 10 -1 -1 -1 -1 -1 -1 -1 -1 0 0 0"}) {
		CAPTURE(text);
		CHECK_FALSE(Kit::fromText(text));
	}
}

TEST_CASE("Descenso: el que está a medias se guarda con el progreso") {
	Progress progress;
	CHECK_FALSE(Progress::fromText(progress.toText()).descent);
	progress.descent = Descent{.seed = "abcde", .skill = Skill::Nightmare, .kit = fullKit(), .isChoosing = true};
	const Progress read = Progress::fromText(progress.toText());
	REQUIRE(read.descent);
	CHECK(*read.descent == *progress.descent);
	CHECK_FALSE(Progress::fromText("descent abcde 1 0 esto no\n").descent);
}

TEST_CASE("Descenso: al piso se llega con lo que se traía") {
	const Session session = startWith(createCorridor(), fullKit());
	CHECK(session.isDescent());
	CHECK(session.hearts() == 2);
	CHECK(session.fullHearts() == 4);
	CHECK(session.hasHearts());
	CHECK(session.hasArmor());
	CHECK(session.hasMask());
	CHECK(session.hasCompanion());
	CHECK(session.weapon() == Weapon::Rifle);
	CHECK(session.hasWeapon(Weapon::Pistol));
	CHECK(session.player(0).throwables == fullKit().throwables);
	CHECK(session.discovery().knows(kLength - 1)); // el mapa entero
	const Session plain(createCorridor());
	CHECK_FALSE(plain.isDescent());
	CHECK_FALSE(plain.hasWeapon(Weapon::Pistol));
	CHECK_FALSE(plain.discovery().knows(kLength - 1));
}

TEST_CASE("Descenso: con los pies ligeros se llega antes") {
	Kit kit = startingKit(Skill::Normal);
	Session slow = startWith(createCorridor(), kit);
	kit.swiftness = kMostSwiftness;
	Session fast = startWith(createCorridor(), kit);
	walkEast(slow, 20);
	walkEast(fast, 20);
	REQUIRE(slow.isFinished());
	REQUIRE(fast.isFinished());
	CHECK(fast.seconds() == doctest::Approx(slow.seconds() / 1.3).epsilon(0.03));
}

TEST_CASE("Descenso: en el inicio no se recuperan los corazones, y con el último se acaba todo") {
	Kit kit = startingKit(Skill::Normal);
	kit.hearts = 2;
	Session session = startWith(createGuardedCorridor(), kit);
	session.step({.forward = 0.01}, kStepSeconds);
	CHECK(session.hearts() == 2);
	CHECK_FALSE(session.canReturn());
	walkEast(session, 1.5);
	for (double left = 30; left > 0 && !session.isFinished(); left -= kStepSeconds) {
		session.step({}, kStepSeconds); // espera al vigilante: primero uno y después el otro
	}
	REQUIRE(session.isFinished());
	CHECK(session.hasLost());
	CHECK(session.hearts() == 0);
	const std::vector<GameEvent> events = session.takeEvents();
	CHECK(std::count(events.begin(), events.end(), GameEvent::Struck) == 1);
	CHECK(std::count(events.begin(), events.end(), GameEvent::Caught) == 1);
	CHECK(std::count(events.begin(), events.end(), GameEvent::ExitReached) == 0);
	CHECK(pointsOfFloor(session) == 25); // solo el cristal
}

TEST_CASE("Descenso: al salir, todo pasa al piso siguiente") {
	Kit kit = fullKit();
	Session session = startWith(createCorridor(), kit);
	walkEast(session, 20);
	REQUIRE(session.isFinished());
	CHECK_FALSE(session.hasLost());
	CHECK(count(session, GameEvent::ExitReached) == 1);
	CHECK(pointsOfFloor(session) == 700 + 25 + 100); // por el piso, el cristal y la prisa
	CHECK(pointsOf(session, session.medals()) == 1234 + 825);
	const Kit next = kitAfter(session);
	kit.floor = 8;
	kit.points = 1234 + 825;
	kit.seconds += session.seconds();
	CHECK(next.seconds == doctest::Approx(kit.seconds));
	kit.seconds = next.seconds;
	CHECK(next == kit);
}

TEST_CASE("Descenso: los trucos de un piso se notan en los siguientes") {
	Session session = startWith(createCorridor(), startingKit(Skill::Normal));
	Cheats cheats;
	cheats.set(Cheat::God, true);
	session.setCheats(cheats);
	walkEast(session, 20);
	const Kit kit = kitAfter(session);
	CHECK(kit.hasCheated);
	CHECK(startWith(createCorridor(), kit).hasCheated());
}

TEST_CASE("Descenso: las tres mejoras son distintas y sirven de algo") {
	for (int seed = 0; seed < 40; ++seed) {
		const std::string text = std::to_string(seed);
		Kit kit = startingKit(Skill::Normal);
		kit.hearts = 1 + seed % 3;
		for (int floor = 2; floor < 30; ++floor) {
			kit.floor = floor;
			const std::vector<Offer> offers = listOffers(kit, Skill::Normal, text);
			REQUIRE(offers.size() == kOffers);
			CHECK(offers == listOffers(kit, Skill::Normal, text));
			std::set<Boon> boons;
			for (const Offer& offer : offers) {
				boons.insert(offer.boon);
				Kit better = kit;
				accept(offer, better, Skill::Normal);
				CHECK(better != kit);
				CHECK(better.hearts >= kit.hearts);
				CHECK(better.hearts <= better.fullHearts(Skill::Normal) + 1);
				CHECK_FALSE(nameOffer(offer).empty());
			}
			CHECK(boons.size() == kOffers);
			CHECK((kit.hearts > 1 || boons.contains(Boon::Cure)));
			accept(offers[static_cast<std::size_t>(floor) % kOffers], kit, Skill::Normal); // y con esa, al siguiente
		}
	}
}

TEST_CASE("Descenso: cada piso es más grande y trae más peligros, y siempre hay con qué defenderse y curarse") {
	Descent descent = {.seed = "prueba", .kit = startingKit(Skill::Normal)};
	int lastSize = 0;
	int withGuards = 0;
	for (int floor = 1; floor <= 40; ++floor) {
		CAPTURE(floor);
		descent.kit.floor = floor;
		const Level level = createDescentLevel(descent);
		CHECK(level.size >= lastSize);
		CHECK(level.size <= 8);
		lastSize = level.size;
		const int enemies = level.guards + level.spiders + level.ambushes;
		withGuards += level.guards + level.spiders > 0;
		CHECK((enemies == 0 || level.weapons > 0));
		CHECK(level.supplies >= 2);
		CHECK((level.tip.empty() || floor == 1));
		descent.kit.hasFriend = true;
		CHECK_FALSE(createDescentLevel(descent).hasFriend); // ya baja con uno
		descent.kit.hasFriend = false;
	}
	CHECK(lastSize == 8);
	CHECK(withGuards > 20);
}

TEST_CASE("Descenso: todos los pisos se pueden terminar") {
	for (int floor = 1; floor <= 12; ++floor) {
		for (const char* seed : {"uno", "dos"}) {
			CAPTURE(floor);
			CAPTURE(seed);
			Descent descent = {.seed = seed, .kit = startingKit(Skill::Normal)};
			descent.kit.floor = floor;
			Session session(createDescentLevel(descent)); // como un laberinto cualquiera: el jugador simulado no pelea
			Bot bot(session);
			REQUIRE(bot.openDoors());
			REQUIRE(bot.sneakTo(session.maze().exit));
			CHECK(session.isFinished());
		}
	}
}

TEST_CASE("Descenso: la grabación de un piso guarda con qué se llegó") {
	Recording recording;
	recording.rules.kit = fullKit();
	recording.blueprint = createCorridor();
	recording.title = "Descent";
	Session session = startWith(recording.blueprint, *recording.rules.kit);
	const auto command = [&](const Order& order) {
		giveOrder(session, order);
		recording.add(order);
	};
	Look east = {std::numbers::pi / 2 - session.look().yaw, 0};
	command(turnOrder(east));
	while (!session.isFinished() && session.seconds() < 20) {
		command(stepOrder({.forward = 1}));
	}
	recording.seal(session);
	const std::optional<Recording> read = Recording::fromText(recording.toText());
	REQUIRE(read);
	CHECK(read->rules == recording.rules);
	Session again(read->blueprint, 1, read->rules);
	for (Playback playback(*read); const Order* order = playback.next();) {
		CHECK(giveOrder(again, *order));
	}
	CHECK(again.position() == session.position());
	CHECK(again.isFinished() == session.isFinished());
	CHECK(kitAfter(again) == kitAfter(session));
}
