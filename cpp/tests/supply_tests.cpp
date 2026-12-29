#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/power.h"
#include "render/figure.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo de diez celdas, con el inicio en la primera, la salida al fondo y nada de adorno.
Blueprint createCorridor(const std::vector<ItemPlan>& items) {
	Blueprint plan = createEmptyBlueprint({10, 1, 2});
	for (int x = 0; x < 9; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.start = 0;
	plan.layout.exit = 9;
	plan.items = items;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

void wait(Session& session, double seconds) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
}

int count(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

// Se queda en el fuego hasta perder un corazón.
void burn(Session& session) {
	const int before = session.hearts();
	while (session.hearts() == before) {
		wait(session, 0.05);
	}
}

void aimAt(Session& session, const Vec3& target) {
	const Vec3 way = target - session.position();
	session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, -session.look().pitch);
}

} // namespace

TEST_CASE("Provisiones: un botiquín devuelve un corazón, y si no hace falta se queda") {
	Blueprint plan = createCorridor({{ItemKind::Medikit, 2}});
	plan.burning[4] = true;
	Session session(plan);
	REQUIRE(Bot(session).goTo(2));
	wait(session, 1);
	CHECK_FALSE(session.hasTaken(session.items()[0]));
	CHECK(count(session.takeEvents(), GameEvent::ItemLeft) == 1); // se avisa una vez, no en cada instante
	REQUIRE(Bot(session).goTo(4));
	burn(session);
	burn(session);
	CHECK(session.hearts() == 1);
	REQUIRE(Bot(session).goTo(2));
	CHECK(session.hearts() == 2);
	CHECK(session.hasTaken(session.items()[0]));
	const std::vector<GameEvent> events = session.takeEvents();
	CHECK(count(events, GameEvent::MedikitTaken) == 1);
	CHECK(count(events, GameEvent::ItemLeft) == 0);
}

TEST_CASE("Provisiones: el corazón extra los llena todos y pone uno más, que no vuelve a salir") {
	Blueprint plan = createCorridor({{ItemKind::Heart, 2}, {ItemKind::Heart, 1}});
	plan.burning[3] = true;
	Session session(plan);
	session.step({}, kFrame);
	REQUIRE(Bot(session).goTo(1));
	CHECK(session.hearts() == kMostHearts);
	REQUIRE(Bot(session).goTo(2));
	CHECK(session.hearts() == kMostHearts); // el segundo se queda: ya los tiene todos
	CHECK_FALSE(session.hasTaken(session.items()[0]));
	REQUIRE(Bot(session).goTo(0));
	wait(session, 0.1);
	CHECK(session.hearts() == kMostHearts); // el inicio no lo quita
	REQUIRE(Bot(session).goTo(3));
	burn(session);
	burn(session);
	CHECK(session.hearts() == 2);
	REQUIRE(Bot(session).goTo(2));
	CHECK(session.hearts() == kMostHearts); // y ahora sí
	REQUIRE(Bot(session).goTo(3));
	for (int i = 0; i < kMostHearts; ++i) {
		CHECK(session.timesCaught() == 0);
		burn(session);
	}
	CHECK(session.timesCaught() == 1);
	CHECK(session.hearts() == kHearts); // al inicio se vuelve con los de siempre
}

TEST_CASE("Provisiones: la armadura libra una vez de que lo atrapen, aunque lleguen dos a la vez") {
	Blueprint plan = createCorridor({{ItemKind::Armor, 1}});
	plan.guards = {{.cell = 5, .patrol = Patrol::Still}, {.cell = 6, .patrol = Patrol::Still}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(1));
	CHECK(session.hasArmor());
	while (session.hasArmor() && session.seconds() < 20) {
		wait(session, 0.05);
	}
	CHECK_FALSE(session.hasArmor());
	CHECK(session.timesCaught() == 0);
	CHECK(count(session.takeEvents(), GameEvent::ArmorBroken) == 1);
	CHECK(session.guards()[0].isResting());
	wait(session, 1.5);
	CHECK(session.timesCaught() == 0); // da tiempo a escapar
	wait(session, 20);
	CHECK(session.timesCaught() == 1); // y si no escapa, ya no lo libra nada
}

TEST_CASE("Provisiones: solo se lleva una armadura; la otra se queda para cuando se rompa") {
	Blueprint plan = createCorridor({{ItemKind::Armor, 1}, {ItemKind::Armor, 2}});
	plan.guards = {{.cell = 6, .patrol = Patrol::Still}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(1));
	REQUIRE(Bot(session).goTo(2));
	CHECK(session.hasArmor());
	CHECK_FALSE(session.hasTaken(session.items()[1]));
	while (!session.hasTaken(session.items()[1]) && session.seconds() < 20) {
		wait(session, 0.05);
	}
	CHECK(session.hasArmor());
	CHECK(session.timesCaught() == 0);
	CHECK(count(session.takeEvents(), GameEvent::ArmorBroken) == 1);
}

TEST_CASE("Provisiones: la armadura también para una picadura, una bola de fuego y una explosión, pero no el suelo") {
	Blueprint bitten = createCorridor({{ItemKind::Armor, 1}});
	bitten.guards = {{.cell = 4, .patrol = Patrol::Still, .kind = GuardKind::Spider}};
	Blueprint scorched = createCorridor({{ItemKind::Armor, 1}});
	scorched.guards = {{.cell = 5, .patrol = Patrol::Still, .kind = GuardKind::Shooter}};
	for (const Blueprint& plan : {bitten, scorched}) {
		Session session(plan);
		REQUIRE(Bot(session).goTo(1));
		while (session.hasArmor() && session.seconds() < 20) {
			wait(session, 0.05);
		}
		CHECK_FALSE(session.hasArmor());
		CHECK(session.hearts() == kHearts);
	}

	Session blasted(createCorridor({{ItemKind::Pistol, 1}, {ItemKind::Armor, 2}, {ItemKind::Barrel, 3}}));
	REQUIRE(Bot(blasted).goTo(2));
	aimAt(blasted, blasted.barrels()[0].position);
	blasted.step({.fire = true}, kFrame);
	for (int frame = 0; frame < 60; ++frame) {
		blasted.step({.forward = frame < 20 ? 1.0 : 0.0}, kFrame); // se acerca mientras arde
	}
	CHECK(blasted.barrels()[0].state == Barrel::State::Gone);
	CHECK_FALSE(blasted.hasArmor());
	CHECK(blasted.hearts() == kHearts);

	Blueprint burned = createCorridor({{ItemKind::Armor, 1}});
	burned.burning[2] = true;
	Session session(burned);
	REQUIRE(Bot(session).goTo(2));
	burn(session);
	CHECK(session.hasArmor());
	CHECK(session.hearts() == kHearts - 1);
}

TEST_CASE("Provisiones: con el traje el suelo no quema, hasta que se acaba") {
	Blueprint plan = createCorridor({{ItemKind::Suit, 1}});
	std::fill(plan.burning.begin() + 2, plan.burning.begin() + 9, true);
	Session session(plan);
	REQUIRE(Bot(session).goTo(5));
	CHECK(session.hasPower(Power::Suit));
	wait(session, kPowerSeconds[static_cast<int>(Power::Suit)] - 4);
	CHECK(session.hearts() == kHearts);
	CHECK(session.heat() == 0);
	wait(session, 3.2);
	CHECK_FALSE(session.hasPower(Power::Suit));
	CHECK(session.hearts() < kHearts);
}

TEST_CASE("Provisiones: con la fuerza un vigilante cae de un tiro; sin ella, de cuatro") {
	for (const bool isStrong : {true, false}) {
		Blueprint plan = createCorridor({{ItemKind::Pistol, 1}});
		if (isStrong) {
			plan.items.push_back({ItemKind::Strength, 2});
		}
		plan.guards = {{.cell = 8, .patrol = Patrol::Still}};
		Session session(plan);
		REQUIRE(Bot(session).goTo(2));
		const int before = session.ammoOf(Weapon::Pistol);
		while (session.guards()[0].isAlive() && session.seconds() < 20) {
			aimAt(session, session.guards()[0].position());
			session.step({.fire = true}, kFrame);
		}
		CHECK(session.killCount() == 1);
		CHECK(before - session.ammoOf(Weapon::Pistol) == (isStrong ? 1 : 4));
	}
}

TEST_CASE("Provisiones: algunas cajas guardan algo, siempre lo mismo, y se puede coger") {
	int full = 0;
	for (int number = 0; number < 40; ++number) {
		Blueprint plan = createCorridor({{ItemKind::Pistol, 1}});
		plan.seed = std::to_string(number);
		plan.props = {{PropKind::Crate, 5, North, 0}};
		const bool isHurtful = number % 2 == 0;
		plan.burning[8] = isHurtful;
		const std::optional<ItemKind> inside = surpriseIn(plan, plan.props->front());
		CHECK(inside == surpriseIn(plan, plan.props->front()));
		CHECK((!inside || inside == ItemKind::Ammo || (isHurtful && inside == ItemKind::Medikit)));
		full += inside.has_value();

		Session session(plan);
		REQUIRE(Bot(session).goTo(1));
		aimAt(session, session.fragileProps()[0].position);
		session.step({.fire = true}, kFrame);
		REQUIRE(session.fragileProps()[0].isBroken);
		REQUIRE(session.items().size() == (inside ? 2 : 1));
		if (inside) {
			CHECK(session.items()[1].kind == *inside);
			CHECK(session.maze().indexAt(session.items()[1].position) == 5);
			const int ammo = session.ammoOf(Weapon::Pistol);
			REQUIRE(Bot(session).goTo(5));
			CHECK(session.hasTaken(session.items()[1]) == (inside == ItemKind::Ammo)); // con todos los corazones, el botiquín se queda
			CHECK((session.ammoOf(Weapon::Pistol) > ammo) == (inside == ItemKind::Ammo));
		}
	}
	CHECK(full > 3);
	CHECK(full < 16);
}

TEST_CASE("Provisiones: al azar salen solo las que sirven, repartidas, y el corazón lejos") {
	int found = 0;
	std::set<ItemKind> seen;
	for (int number = 0; number < 120; ++number) {
		Level level = createRandomLevel(static_cast<Difficulty>(1 + number % 4), "provisiones" + std::to_string(number));
		level.bottles = level.fountains = level.survivors = level.cameras = level.gases = level.cables = level.grenades = level.bystanders = 0; // van detrás, y tienen sus pruebas
		CHECK((level.supplies >= 0 && level.supplies <= kMaxSupplies));
		const Blueprint plan = createBlueprint(level);
		level.supplies = 0;
		const Blueprint without = createBlueprint(level);
		REQUIRE(plan.items.size() >= without.items.size());
		CHECK(std::equal(without.items.begin(), without.items.end(), plan.items.begin())); // lo demás no cambia de sitio
		const std::vector<int> steps = stepsFrom(layoutWithoutSecrets(plan), plan.layout.start);
		std::set<int> cells;
		std::set<ItemKind> once;
		for (std::size_t i = without.items.size(); i < plan.items.size(); ++i) {
			const ItemPlan& item = plan.items[i];
			++found;
			seen.insert(item.kind);
			CHECK(item.kind >= ItemKind::Medikit);
			CHECK(steps[item.cell] < kUnreachable);
			CHECK_FALSE(without.isTaken(item.cell));
			CHECK_FALSE(plan.burning[item.cell]);
			CHECK(cells.insert(item.cell).second);
			CHECK((item.kind == ItemKind::Medikit || once.insert(item.kind).second));
			CHECK((item.kind != ItemKind::Suit || plan.hasFires()));
			CHECK((item.kind != ItemKind::Strength || plan.hasWeapons()));
			CHECK((item.kind != ItemKind::Armor || !plan.guards.empty()));
			CHECK((item.kind == ItemKind::Suit || item.kind == ItemKind::Strength || item.kind == ItemKind::Armor || plan.takesHearts()));
		}
		CHECK(checkBlueprint(plan).size() == checkBlueprint(without).size());
	}
	CHECK(found > 60);
	CHECK(seen.size() == 5);
}

TEST_CASE("Provisiones: el editor avisa de las que no sirven y de las que no se alcanzan") {
	for (const ItemKind kind : {ItemKind::Medikit, ItemKind::Heart, ItemKind::Armor, ItemKind::Suit, ItemKind::Strength}) {
		CHECK(checkBlueprint(createCorridor({{kind, 3}})).size() == 1);
		Blueprint plan = createCorridor({{ItemKind::Pistol, 2}, {kind, 3}});
		plan.guards = {{.cell = 7, .patrol = Patrol::Random}};
		plan.burning[5] = true;
		CHECK(checkBlueprint(plan).empty());
		plan.items[1].cell = 13; // en la fila de al lado, cerrada
		CHECK(checkBlueprint(plan).size() == 1);
	}
}

TEST_CASE("Provisiones: en el fichero de un nivel van y vuelven") {
	const Blueprint plan = createCorridor({{ItemKind::Medikit, 1}, {ItemKind::Heart, 2}, {ItemKind::Armor, 3}, {ItemKind::Suit, 4}, {ItemKind::Strength, 5}});
	const std::string text = writeBlueprint(plan);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE(read);
	CHECK(read->items == plan.items);
	CHECK(text.find("K a medikit") != std::string::npos);
	CHECK(text.find("U a suit") != std::string::npos);
	CHECK(writeBlueprint(createCorridor({})).find("medikit") == std::string::npos);
}

TEST_CASE("Provisiones: cada cosa del suelo tiene su dibujo en la lámina") {
	std::set<int> columns;
	for (int i = 0; i < kItemKindCount; ++i) {
		const auto kind = static_cast<ItemKind>(i);
		if (kind == ItemKind::Barrel || kind == ItemKind::Idol || isPerson(kind) || kind == ItemKind::Fountain || kind == ItemKind::Camera || kind == ItemKind::Cable) {
			continue; // estos se dibujan de otra forma
		}
		const Board board = placeBoard({.kind = FigureKind::Item, .variant = i}, 0.75, {3, 0.5, 3}, {}, 0);
		CHECK(columns.insert(board.column).second);
	}
	CHECK(static_cast<int>(columns.size()) == planOf(Sheet::Items).columns);
	CHECK(*columns.rbegin() == planOf(Sheet::Items).columns - 1);
}

TEST_CASE("En los niveles del juego en los que se pierden corazones hay algo que ayuda, y donde hay un arma de fuego, munición") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		const Blueprint plan = createBlueprint(level);
		const std::vector<int> steps = stepsFrom(layoutWithoutSecrets(plan), plan.layout.start);
		const auto hasAny = [&](std::initializer_list<ItemKind> kinds) {
			return std::any_of(plan.items.begin(), plan.items.end(), [&](const ItemPlan& item) { return steps[item.cell] < kUnreachable && std::find(kinds.begin(), kinds.end(), item.kind) != kinds.end(); });
		};
		if (plan.takesHearts() && level.id != "h31") { // ahí el inicio, que los devuelve, está al lado
			CHECK(hasAny({ItemKind::Medikit, ItemKind::Armor, ItemKind::Fountain}));
		}
		const bool hasGun = std::any_of(plan.items.begin(), plan.items.end(), [](const ItemPlan& item) { return isWeapon(item.kind) && item.kind != ItemKind::Axe; });
		if (hasGun && level.id != "h29") { // y ahí, las balas contadas son el reto
			CHECK(plan.hasItem(ItemKind::Ammo));
		}
	}
}
