// El puñal, que también se lanza, las dos pistolas, la escopeta doble y el rifle de precisión.
#include "bot.h"
#include "core/arena.h"
#include "core/blueprint_text.h"
#include "core/recording.h"
#include "core/thing_sound.h"
#include "core/weapon.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr double kPi = std::numbers::pi;
constexpr PlayerInput kFire = {.fire = true};
constexpr PlayerInput kScopedFire = {.fire = true, .aim = true};

// Un pasillo recto hacia el este, con lo que se diga al lado del inicio y vigilantes quietos en esas celdas. La salida, al sur del inicio:
// así se puede ir hasta el fondo a recoger lo que se ha lanzado.
Blueprint createRange(const std::vector<ItemKind>& items, const std::vector<int>& guards, int length = 16) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, 0, South, true);
	plan.layout.exit = length;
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

void lookAlong(Session& session, double yaw) { session.turn(yaw - session.look().yaw, -session.look().pitch); }

// Anda por el pasillo hasta esa x, y se queda mirando al este.
void walkTo(Session& session, double x) {
	const bool isAhead = session.position()[0] < x;
	lookAlong(session, isAhead ? kPi / 2 : -kPi / 2);
	for (int frame = 0; frame < 3000 && (session.position()[0] < x) == isAhead; ++frame) {
		session.step({1}, kFrame);
	}
	lookAlong(session, kPi / 2);
}

// El que está en el suelo, o nada.
const Item* findKnife(const Session& session) {
	const auto found = std::find_if(session.items().begin(), session.items().end(), [](const Item& item) { return item.isThrown() && item.takenBy == 0; });
	return found == session.items().end() ? nullptr : &*found;
}

} // namespace

TEST_CASE("El puñal pincha deprisa y sin ruido, y quien no se lo espera cae a la primera") {
	Blueprint plan = createRange({ItemKind::Knife}, {5, 9});
	plan.lights.assign(plan.lights.size(), Light::Dark);
	Session session(plan);
	walkTo(session, 4.5);
	REQUIRE(session.weapon() == Weapon::Knife);
	REQUIRE(session.isOnTarget());
	session.step(kFire, kFrame);
	CHECK_FALSE(session.isFlashing());
	CHECK_FALSE(session.guards()[0].isAlive());
	wait(session, 1);
	CHECK_FALSE(session.guards()[1].isSearching());

	// A quien ya viene, hay que pincharlo cuatro veces. Cada una lo para un momento, así que da tiempo.
	Session awake(createRange({ItemKind::Knife}, {5}));
	walkTo(awake, 1.5);
	for (int frame = 0; frame < 1200 && !awake.isOnTarget(); ++frame) {
		awake.step({}, kFrame);
	}
	REQUIRE_FALSE(awake.guards()[0].isUnready());
	awake.step(kFire, kFrame);
	CHECK(awake.guards()[0].health() == kGuardHealth - 1);
	run(awake, kFire, 1.2);
	CHECK_FALSE(awake.guards()[0].isAlive());
	CHECK(awake.timesCaught() == 0);
}

TEST_CASE("Lanzado llega lejos y sin ruido, se queda en el suelo y se recoge") {
	Blueprint plan = createRange({ItemKind::Knife}, {8, 12});
	plan.lights.assign(plan.lights.size(), Light::Dark);
	Session session(plan);
	walkTo(session, 2.5);
	ThingListener listener(session);
	session.takeEvents();
	CHECK(giveOrder(session, {Order::Kind::Throw}));
	CHECK_FALSE(session.weapon()); // ya no lo tiene
	REQUIRE(session.missiles().size() == 1);
	CHECK(session.missiles()[0].kind == MissileKind::Knife);
	session.throwHeld(); // y no hay más que lanzar
	CHECK(session.missiles().size() == 1);
	int blows = 0;
	for (int frame = 0; frame < 120; ++frame) {
		session.step({}, kFrame);
		const std::vector<HeardThing> sounds = listener.listen(session, session.takeEvents());
		blows += static_cast<int>(std::count_if(sounds.begin(), sounds.end(), [](const HeardThing& thing) { return thing.sound == ThingSound::Blow; }));
	}
	CHECK(blows == 1);
	CHECK(session.missiles().empty());
	CHECK_FALSE(session.guards()[0].isAlive()); // no lo esperaba
	CHECK_FALSE(session.guards()[1].isSearching());
	const Item* const knife = findKnife(session);
	REQUIRE(knife);
	CHECK(knife->cell == 8);

	walkTo(session, 8.4);
	CHECK(session.weapon() == Weapon::Knife);
	CHECK_FALSE(findKnife(session));
	CHECK(countEvents(session, GameEvent::WeaponTaken) == 0); // la explicación ya se dio

	// Al lanzarlo otra vez no se van juntando cosas en la lista.
	const std::size_t count = session.items().size();
	for (int time = 0; time < 5; ++time) {
		lookAlong(session, -kPi / 2);
		wait(session, 0.6);
		session.throwHeld();
		wait(session, 2);
		REQUIRE(findKnife(session));
		walkTo(session, findKnife(session)->position[0]);
		CHECK(session.weapon() == Weapon::Knife);
		walkTo(session, 8.4);
	}
	CHECK(session.items().size() == count);
}

TEST_CASE("Al recogerlo vuelve a la mano, si mientras tanto no se ha usado otra arma") {
	for (const bool isBusy : {false, true}) {
		Session session(createRange({ItemKind::Pistol, ItemKind::Bottles, ItemKind::Knife}, {}));
		walkTo(session, 1.5);
		REQUIRE(session.weapon() == Weapon::Knife);
		session.throwHeld();
		CHECK(session.weapon() == Weapon::Pistol);
		wait(session, 3);
		if (isBusy) {
			session.step(kFire, kFrame);
			session.throwHeld(); // con otra en la mano, lo que se lanza es una botella
			wait(session, 1);
			session.throwHeld();
			CHECK(session.countOf(Throwable::Bottle) == kThrowablesFound - 1);
		}
		walkTo(session, 15.6);
		CHECK(session.hasWeapon(Weapon::Knife));
		CHECK(session.weapon() == (isBusy ? Weapon::Pistol : Weapon::Knife));
	}
}

TEST_CASE("Un segundo puñal se queda donde está") {
	Blueprint plan = createRange({ItemKind::Knife}, {});
	plan.items.push_back({ItemKind::Knife, 4});
	Session session(plan);
	walkTo(session, 6.5);
	CHECK(session.items()[0].takenBy != 0);
	CHECK(session.items()[1].takenBy == 0);
	CHECK(countEvents(session, GameEvent::ItemLeft) == 0);
	wait(session, 0.6);
	session.throwHeld();
	walkTo(session, 4.5);
	CHECK(session.hasWeapon(Weapon::Knife)); // y ahora sí hace falta
	CHECK(session.items()[1].takenBy != 0);
}

// Al sur del pasillo, una celda a la que no se puede ir, detrás de una ventana.
TEST_CASE("Si se va por una ventana, cae a este lado") {
	for (const int direction : {South, North}) { // a otra celda, o al paisaje
		for (const bool hasGlass : {false, true}) {
			Blueprint plan = createRange({ItemKind::Knife}, {});
			plan.windows = {windowAt(plan.layout, 5, direction, hasGlass)};
			Session session(plan);
			walkTo(session, 5.5);
			lookAlong(session, direction == South ? kPi : 0);
			session.throwHeld();
			session.step({}, kFrame);
			for (int frame = 0; frame < 120 && !findKnife(session); ++frame) {
				session.step({}, kFrame);
			}
			// Cae al lado, así que se puede haber recogido ya.
			wait(session, 0.1);
			CHECK((session.hasWeapon(Weapon::Knife) || findKnife(session)));
			CHECK((!findKnife(session) || findKnife(session)->cell == 5));
			CHECK(countEvents(session, GameEvent::GlassBroken) == (hasGlass ? 1 : 0));
		}
	}
}

TEST_CASE("Si atrapan a quien lo ha lanzado mientras va por el aire, cae al suelo") {
	Session session(createRange({ItemKind::Knife}, {9}));
	walkTo(session, 7);
	for (int frame = 0; frame < 1200 && length(session.guards()[0].position() - session.position()) > 0.62; ++frame) {
		session.step({}, kFrame);
	}
	lookAlong(session, -kPi / 2);
	session.throwHeld();
	const auto isFlying = [&] { return !session.missiles().empty() && session.missiles()[0].isFlying(); };
	while (session.timesCaught() == 0 && isFlying()) {
		session.step({}, kFrame);
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK(session.missiles().empty());
	REQUIRE(findKnife(session));
	CHECK(findKnife(session)->cell > 0);
}

TEST_CASE("En todos los laberintos, lanzado desde cualquier sitio, cae donde se puede recoger") {
	Random random("puñales");
	int thrown = 0;
	for (std::size_t number = 0; number < campaignLevels().size(); number += 3) {
		Blueprint plan = createBlueprint(campaignLevels()[number]);
		CAPTURE(plan.name);
		plan.guards.clear();
		plan.items = {{ItemKind::Knife, plan.layout.start}};
		plan.triggers.clear();
		Session session(plan);
		session.setCheats({}); // sin guardas basta con no quemarse, y cada vez dura poco
		wait(session, 0.1);
		REQUIRE(session.weapon() == Weapon::Knife);
		const std::vector<int> steps = stepsFrom(session.maze(), session.maze().start);
		std::vector<int> cells;
		for (int cell = 0; cell < session.maze().cellCount(); ++cell) {
			if (steps[cell] < kUnreachable) {
				cells.push_back(cell);
			}
		}
		for (int time = 0; time < 12; ++time) {
			if (!session.hasWeapon(Weapon::Knife)) {
				break; // no se ha recogido el anterior
			}
			const int from = cells[random.below(static_cast<int>(cells.size()))];
			session.placeAt(session.maze().middleOf(from), {random.next() * 2 * kPi, (random.next() - 0.5) * 2}, true);
			wait(session, 0.6);
			session.takeOut(Weapon::Knife);
			const int timesCaught = session.timesCaught();
			session.throwHeld();
			for (int frame = 0; frame < 600 && !findKnife(session) && !session.hasWeapon(Weapon::Knife); ++frame) {
				session.step({}, kFrame);
			}
			++thrown;
			CAPTURE(from);
			CAPTURE(timesCaught);
			const Item* const knife = findKnife(session);
			if (!knife) {
				CHECK(session.hasWeapon(Weapon::Knife)); // ha caído a sus pies
				continue;
			}
			CAPTURE(knife->cell);
			CHECK(stepsFrom(session.maze(), session.maze().start)[knife->cell] < kUnreachable);
			CHECK(session.maze().indexAt(knife->position) == knife->cell);
			CHECK(std::hypot(knife->position[0] - session.maze().middleOf(knife->cell)[0], knife->position[2] - session.maze().middleOf(knife->cell)[2]) < 0.4);
			session.placeAt(knife->position, {}, true);
			session.step({}, kFrame);
			CHECK(session.hasWeapon(Weapon::Knife));
		}
	}
	CHECK(thrown > 200);
}

TEST_CASE("Con el puñal también se da a otra persona, y lo recoge quien pase") {
	Session session(createRange({ItemKind::Knife}, {}), 2, {.hasFriendlyFire = true});
	const auto put = [&](int number, double x) {
		session.watch(number);
		session.placeAt({x, 0.5, 0.5}, {kPi / 2, 0}, true);
	};
	put(0, 1.5);
	session.step({}, kFrame);
	REQUIRE(session.weapon() == Weapon::Knife);
	put(1, 6.5);
	session.watch(0);
	put(0, 3.5);
	wait(session, 0.6);
	session.throwHeld();
	wait(session, 0.6);
	CHECK(session.player(1).hearts == kHearts - 1);
	CHECK(session.player(1).hasWeapon[static_cast<int>(Weapon::Knife)]); // le ha caído a los pies
	CHECK_FALSE(session.player(0).hasWeapon[static_cast<int>(Weapon::Knife)]);
	CHECK_FALSE(findKnife(session));
}

TEST_CASE("En una arena no se llenan los suelos de puñales") {
	const Blueprint plan = createArena(listArenas()[0]);
	CHECK(plan.hasItem(ItemKind::Knife));
	CHECK(plan.hasItem(ItemKind::Pistols));
	CHECK(plan.hasItem(ItemKind::DoubleShotgun));
	CHECK(plan.hasItem(ItemKind::Rifle));
	const auto pedestal = std::find_if(plan.items.begin(), plan.items.end(), [](const ItemPlan& item) { return item.kind == ItemKind::Knife; });
	Session session(plan, 2, {.mode = PartyMode::Versus});
	for (int time = 0; time < 6; ++time) {
		session.placeAt(session.maze().middleOf(pedestal->cell), {}, true);
		wait(session, 0.1);
		REQUIRE(session.hasWeapon(Weapon::Knife));
		session.takeOut(Weapon::Knife);
		// Desde otra celda, para no pisarlo.
		const std::vector<int> steps = stepsFrom(session.maze(), pedestal->cell);
		const int away = static_cast<int>(std::find(steps.begin(), steps.end(), 4) - steps.begin());
		session.placeAt(session.maze().middleOf(away), {0.7 * time, 0}, true);
		wait(session, 0.6);
		session.throwHeld();
		session.placeAt(session.maze().middleOf(session.maze().start), {}, true);
		wait(session, 16);
		CHECK(std::count_if(session.items().begin(), session.items().end(), [](const Item& item) { return item.isThrown(); }) <= 2);
	}
}

TEST_CASE("Las dos pistolas disparan el doble de rápido, una a cada lado, y de lejos fallan") {
	const auto shotsIn = [](ItemKind kind, double seconds) {
		Session session(createRange({kind}, {}));
		walkTo(session, 1.5);
		wait(session, 0.5);
		const int before = session.ammoOf(*session.weapon());
		run(session, kFire, seconds);
		return before - session.ammoOf(*session.weapon());
	};
	CHECK(shotsIn(ItemKind::Pistols, 1.9) == 2 * shotsIn(ItemKind::Pistol, 1.9));

	Session session(createRange({ItemKind::Pistols}, {}));
	walkTo(session, 1.5);
	wait(session, 0.5);
	session.takeEvents();
	run(session, kFire, 0.25);
	CHECK(countEvents(session, GameEvent::PistolFired) == 2);
	REQUIRE(session.impacts().size() == 2);
	CHECK(session.impacts()[0].position[2] > 0.5); // mirando al este, la derecha es el sur
	CHECK(session.impacts()[1].position[2] < 0.5);

	for (const int cell : {5, 13}) {
		Blueprint plan = createRange({ItemKind::Pistols}, {cell});
		plan.lights.assign(plan.lights.size(), Light::Dark);
		Session duel(plan);
		walkTo(duel, 1.5);
		wait(duel, 0.5);
		const int health = duel.guards()[0].health();
		duel.step(kFire, kFrame);
		CHECK((duel.guards()[0].health() < health) == (cell == 5));
	}
}

TEST_CASE("La escopeta doble gasta dos cartuchos, tumba a una araña de un tiro y tarda en recargarse") {
	Blueprint plan = createRange({ItemKind::DoubleShotgun}, {3});
	plan.guards[0].kind = GuardKind::Spider;
	Session session(plan);
	walkTo(session, 1.5);
	lookAlong(session, kPi / 2);
	const int loaded = traitsOf(Weapon::DoubleShotgun).loaded;
	REQUIRE(session.ammoOf(Weapon::DoubleShotgun) == loaded);
	run(session, {}, 0.5);
	session.takeEvents();
	session.step(kFire, kFrame);
	CHECK(countEvents(session, GameEvent::DoubleShotgunFired) == 1);
	CHECK(session.ammoOf(Weapon::DoubleShotgun) == loaded - 2);
	CHECK_FALSE(session.guards()[0].isAlive());
	run(session, kFire, 1.5);
	CHECK(countEvents(session, GameEvent::DoubleShotgunFired) == 0);
	run(session, kFire, 1.7 * loaded / 2);
	CHECK(session.ammoOf(Weapon::DoubleShotgun) == 0);
	CHECK(countEvents(session, GameEvent::GunEmpty) > 0);
}

TEST_CASE("Mirando por la mira, el rifle no falla ni de lejos, y con un tiro basta. Sin ella, se desvía") {
	for (const bool isAiming : {false, true}) {
		CAPTURE(isAiming);
		Blueprint plan = createRange({ItemKind::Rifle}, {14});
		plan.lights.assign(plan.lights.size(), Light::Dark);
		Session session(plan);
		walkTo(session, 1.5);
		REQUIRE(session.weapon() == Weapon::Rifle);
		run(session, {.aim = isAiming}, 0.5);
		CHECK(session.isAiming() == isAiming);
		CHECK((session.swayOf(Weapon::Rifle) == 0) == isAiming);
		CHECK(session.isOnTarget() == isAiming); // y la cruz lo dice
		session.takeEvents();
		session.step(isAiming ? kScopedFire : kFire, kFrame);
		CHECK(countEvents(session, GameEvent::RifleFired) == 1);
		CHECK(session.guards()[0].isAlive() == !isAiming);
	}

	// También a quien ya viene.
	Session awake(createRange({ItemKind::Rifle}, {6}));
	walkTo(awake, 1.5);
	for (int frame = 0; frame < 240 && awake.guards()[0].isUnready(); ++frame) {
		awake.step({.aim = true}, kFrame);
	}
	REQUIRE_FALSE(awake.guards()[0].isUnready());
	awake.step(kScopedFire, kFrame);
	CHECK_FALSE(awake.guards()[0].isAlive());
	CHECK(traitsOf(Weapon::Pistols).sway > 0); // y a las demás armas, mirar de cerca no les quita lo que se desvían
	CHECK(awake.swayOf(Weapon::Pistols) == traitsOf(Weapon::Pistols).sway);
}

TEST_CASE("El rifle tarda en cargarse, lleva cinco balas y se oye desde muy lejos") {
	Blueprint plan = createRange({ItemKind::Rifle}, {}, 24);
	Session session(plan);
	walkTo(session, 1.5);
	wait(session, 0.5);
	session.takeEvents();
	run(session, kScopedFire, 1.4);
	CHECK(countEvents(session, GameEvent::RifleFired) == 1);
	run(session, kScopedFire, 1.5 * 5);
	CHECK(session.ammoOf(Weapon::Rifle) == 0);
	CHECK(countEvents(session, GameEvent::GunEmpty) > 0);

	for (const int cell : {18, 23}) {
		Blueprint far = createRange({ItemKind::Rifle}, {cell}, 24);
		far.lights.assign(far.lights.size(), Light::Dark);
		Session heard(far);
		walkTo(heard, 1.5);
		lookAlong(heard, -kPi / 2);
		wait(heard, 0.5);
		heard.step(kFire, kFrame);
		wait(heard, 0.2);
		CHECK(heard.guards()[0].isSearching() == (cell == 18));
	}
}

TEST_CASE("Si juegan juntas, un tiro de rifle le quita a otra persona dos corazones de tres") {
	Session session(createRange({ItemKind::Rifle}, {}), 2, {.hasFriendlyFire = true});
	session.watch(1);
	session.placeAt({12.5, 0.5, 0.5}, {-kPi / 2, 0}, true);
	session.watch(0);
	walkTo(session, 1.5);
	wait(session, 4); // que se acabe la tregua del principio
	REQUIRE(session.player(1).hearts == kHearts);
	session.step(kScopedFire, kFrame);
	CHECK(session.player(1).hearts == kHearts - 2);
}

TEST_CASE("La mira se guarda en la grabación, y las teclas del rifle son las del plasma") {
	Blueprint plan = createRange({}, {13});
	plan.items = {{ItemKind::Plasma, 1}, {ItemKind::Rifle, 2}};
	plan.lights.assign(plan.lights.size(), Light::Dark);
	Recording recording;
	recording.blueprint = plan;
	Session session(plan);
	const auto give = [&](const Order& order, int times = 1) {
		for (int time = 0; time < times; ++time) {
			recording.add(order);
			giveOrder(session, order);
		}
	};
	Look turn = {kPi / 2 - session.look().yaw, 0};
	give(turnOrder(turn));
	give(stepOrder({1}), 160);
	CHECK(session.weaponOfKey(static_cast<int>(Weapon::Plasma)) == (session.weapon() == Weapon::Rifle ? Weapon::Plasma : Weapon::Rifle));
	give({Order::Kind::Weapon, static_cast<int>(Weapon::Rifle) + 1});
	give(stepOrder({.aim = true}), 90);
	give(stepOrder(kScopedFire));
	REQUIRE_FALSE(session.guards()[0].isAlive());
	const std::optional<Recording> read = Recording::fromText(recording.toText());
	REQUIRE(read);
	CHECK(read->orders == recording.orders);
	Session again(read->blueprint);
	for (const Order& order : read->orders) {
		for (int time = 0; time < std::max(1, order.times); ++time) {
			REQUIRE(giveOrder(again, order));
		}
	}
	CHECK(again.isAiming());
	CHECK_FALSE(again.guards()[0].isAlive());
}

TEST_CASE("Las cuatro se escriben en el fichero, y una grabación repite cómo se lanzó el puñal") {
	Blueprint plan = createRange({}, {});
	plan.items = {{ItemKind::Pistols, 1}, {ItemKind::Knife, 2}, {ItemKind::DoubleShotgun, 3}, {ItemKind::Rifle, 4}};
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("|S   p   n   g   r ") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	CAPTURE(error);
	REQUIRE(copy);
	CHECK(copy->items == plan.items);

	Recording recording;
	recording.blueprint = plan;
	Session session(plan);
	const auto give = [&](const Order& order) {
		recording.add(order);
		giveOrder(session, order);
	};
	Look turn = {kPi / 2 - session.look().yaw, 0};
	give(turnOrder(turn));
	for (int step = 0; step < 220; ++step) {
		give(stepOrder({1}));
	}
	give({Order::Kind::Weapon, static_cast<int>(Weapon::Knife) + 1});
	for (int step = 0; step < 100; ++step) {
		give(stepOrder({}));
	}
	give({Order::Kind::Throw});
	for (int step = 0; step < 300; ++step) {
		give(stepOrder({}));
	}
	REQUIRE(findKnife(session));
	const std::optional<Recording> read = Recording::fromText(recording.toText());
	REQUIRE(read);
	Session again(read->blueprint);
	for (const Order& order : read->orders) {
		for (int time = 0; time < std::max(1, order.times); ++time) {
			REQUIRE(giveOrder(again, order));
		}
	}
	REQUIRE(findKnife(again));
	CHECK(findKnife(again)->position == findKnife(session)->position);
}
