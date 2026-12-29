// Las personas inocentes, que se esconden de los vigilantes.
#include "bot.h"
#include "core/arena.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/bystander.h"
#include "core/low_wall.h"
#include "core/talk.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto de doce celdas, con una persona en `person` y un vigilante en `guard`, que va y viene hasta `turn`. El jugador
// espera aparte, en otra fila, sin que lo vean.
Blueprint createCorridor(int person, int guard, int turn, GuardKind kind = GuardKind::Plain) {
	Blueprint plan = createEmptyBlueprint({12, 1, 3});
	for (int x = 0; x < 11; ++x) {
		setLink(plan.layout, x, East, true);
		setLink(plan.layout, 24 + x, East, true);
	}
	plan.layout.start = 24;
	plan.layout.exit = 35;
	plan.gravity = true;
	plan.items.push_back({ItemKind::Bystander, person});
	plan.guards.push_back({.cell = guard, .patrol = turn == guard ? Patrol::Still : Patrol::Route, .kind = kind});
	if (turn != guard) {
		plan.guards.back().route = {turn};
	}
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

int count(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

// Espera hasta que pasa eso, o esos segundos. Devuelve si ha pasado.
template <typename Test>
bool waitUntil(Session& session, double seconds, const Test& test) {
	for (int frame = 0; frame < seconds / kFrame && !test(); ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	return test();
}

bool wasKilled(Session& session, double seconds) {
	return waitUntil(session, seconds, [&] { return session.safeCount() == 0; });
}

} // namespace

TEST_CASE("Espera agachada en un rincón, donde no la toca quien pasa por el medio") {
	Session session(createCorridor(5, 11, 11));
	waitUntil(session, 2, [] { return false; });
	const Bystander& person = session.bystanders()[0];
	CHECK(person.isCrouched());
	CHECK_FALSE(person.isFleeing());
	CHECK(person.cell() == 5);
	CHECK(length(person.position() - session.layout().middleOf(5)) > kGuardReach);
	CHECK(session.safeCount() == 1);
	CHECK_FALSE(session.isExitClosed()); // no hay que sacarla
}

TEST_CASE("Escondida, la ven desde la mitad de lejos; a oscuras, ni al lado, y detrás de un muro bajo, tampoco") {
	struct Trial {
		int guard;
		Light light;
		bool isSeen;
	};
	for (const Trial& trial : {Trial{8, Light::Lit, false}, {7, Light::Lit, true}, {7, Light::Dim, false}, {6, Light::Dim, true}, {6, Light::Dark, false}, {5, Light::Dark, true}}) {
		CAPTURE(trial.guard);
		CAPTURE(static_cast<int>(trial.light));
		Blueprint plan = createCorridor(5, trial.guard, trial.guard);
		std::fill(plan.lights.begin(), plan.lights.end(), trial.light);
		Session session(plan);
		CHECK(waitUntil(session, 1, [&] { return session.bystanders()[0].isFleeing() || session.safeCount() == 0; }) == trial.isSeen);
	}
	Blueprint plan = createCorridor(5, 6, 6);
	setLink(plan.layout, 5, East, false);
	REQUIRE(fitsLowWall(plan, 5, East));
	setLowWall(plan.layout, 5, East, true);
	Session session(plan);
	CHECK_FALSE(waitUntil(session, 2, [&] { return session.bystanders()[0].isFleeing() || session.safeCount() == 0; }));
}

TEST_CASE("Los que ven a oscuras la encuentran también sin luz") {
	Blueprint plan = createCorridor(5, 7, 7, GuardKind::Wraith);
	REQUIRE(eyesOf(GuardKind::Wraith, Eyes::Usual) == Eyes::Night);
	std::fill(plan.lights.begin(), plan.lights.end(), Light::Dark);
	Session session(plan);
	CHECK(waitUntil(session, 1, [&] { return session.bystanders()[0].isFleeing(); }));
}

TEST_CASE("Si la descubren grita y huye; sin salida, la matan, y el vigilante se queda un momento parado") {
	Session session(createCorridor(1, 9, 1)); // está casi en la punta
	session.step({0.001, 0, false, false}, kFrame);
	REQUIRE(waitUntil(session, 20, [&] { return session.bystanders()[0].isFleeing(); }));
	std::vector<GameEvent> events = session.takeEvents();
	CHECK(count(events, GameEvent::BystanderSeen) == 1);
	CHECK(count(events, GameEvent::BystanderKilled) == 0);
	REQUIRE(wasKilled(session, 20));
	events = session.takeEvents();
	CHECK(count(events, GameEvent::BystanderKilled) == 1);
	CHECK(session.guards()[0].isResting());
	const Vec3 body = session.bystanders()[0].position();
	waitUntil(session, 3, [] { return false; });
	CHECK(session.bystanders()[0].position() == body);
	CHECK(session.bystanders()[0].secondsDead() > 2.5);
	Bot bot(session);
	REQUIRE(bot.goTo(session.maze().exit)); // y se puede salir igual
	CHECK(session.isFinished());
}

TEST_CASE("Con otro camino, se escapa por donde no la alcanzan y vuelve a esconderse") {
	Blueprint plan = createCorridor(5, 9, 6);
	setLink(plan.layout, 3, South, true); // un cuarto, a la vuelta de la esquina
	setLink(plan.layout, 15, West, true);
	setLink(plan.layout, 14, West, true);
	setLink(plan.layout, 13, West, true);
	Session session(plan);
	REQUIRE(waitUntil(session, 20, [&] { return session.bystanders()[0].isFleeing(); }));
	REQUIRE(waitUntil(session, 20, [&] { return !session.bystanders()[0].isFleeing(); }));
	CHECK(session.safeCount() == 1);
	CHECK(session.bystanders()[0].cell() != 5);
}

TEST_CASE("Cabe por un pasadizo bajo, pero no abre una puerta de color") {
	Blueprint plan = createCorridor(4, 7, 5);
	setLink(plan.layout, 4, South, true);
	setLink(plan.layout, 16, South, false);
	for (int x = 13; x < 16; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.lows[15] = true;
	SUBCASE("El vigilante no pasa detrás") {
		setLink(plan.layout, 3, East, false); // solo queda el pasadizo
		Session session(plan);
		REQUIRE(waitUntil(session, 20, [&] { return session.bystanders()[0].isFleeing(); }));
		CHECK_FALSE(wasKilled(session, 30));
		CHECK(session.bystanders()[0].cell() >= 13);
	}
	SUBCASE("Con la puerta cerrada, no hay por dónde") {
		setLink(plan.layout, 3, East, false);
		plan.lows[15] = false;
		plan.locks[0].cell = 15;
		plan.locks[0].direction = East;
		plan.locks[0].keyCell = 30;
		Session session(plan);
		CHECK(wasKilled(session, 30));
	}
}

TEST_CASE("El que va a por el jugador la deja en paz, y el de paseo no existe") {
	Blueprint plan = createCorridor(3, 5, 5);
	std::fill(plan.lights.begin(), plan.lights.end(), Light::Dim); // agachada, solo desde el lado; de pie, desde tres celdas
	plan.layout.start = 0;
	Session chase(plan);
	REQUIRE(Bot(chase).goTo(2));
	const auto cellOfGuard = [&] { return chase.layout().indexAt(chase.guards()[0].position()); };
	REQUIRE(waitUntil(chase, 1, [&] { return chase.isChased(); }));
	REQUIRE(Bot(chase).goTo(1));
	REQUIRE(waitUntil(chase, 3, [&] { return cellOfGuard() == 2; })); // le ha pasado por delante
	CHECK(chase.guards()[0].isChasing());
	CHECK(chase.safeCount() == 1);

	Blueprint walk = createCorridor(5, 6, 6);
	walk.skill = Skill::Stroll;
	Session stroll(walk);
	CHECK_FALSE(wasKilled(stroll, 5));
}

TEST_CASE("Una explosión también la mata, y los tiros del jugador le pasan de largo") {
	Blueprint plan = createCorridor(5, 11, 11);
	plan.items.push_back({ItemKind::Pistol, 1});
	plan.layout.start = 0;
	plan.layout.exit = 24;
	Blueprint blast = plan;
	blast.items.push_back({ItemKind::Barrel, 6});
	for (const Blueprint* one : {&plan, &blast}) {
		Session session(*one);
		Bot bot(session);
		REQUIRE(bot.goTo(2));
		const Vec3 aim = one == &plan ? session.bystanders()[0].position() : session.barrels()[0].position;
		const Vec3 way = aim - session.position();
		session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, 0);
		for (int shot = 0; shot < 4; ++shot) {
			session.step({0.001, 0, false, false, true}, kFrame);
			waitUntil(session, 0.8, [] { return false; });
		}
		CHECK(session.safeCount() == (one == &plan ? 1 : 0));
	}
}

TEST_CASE("Se guarda con su letra, y sin vigilantes el editor avisa") {
	const Blueprint plan = createCorridor(5, 9, 9);
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("# i an innocent person") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE(read);
	CHECK(read->bystanderCount() == 1);
	CHECK(writeBlueprint(*read) == text);

	Blueprint alone = plan;
	alone.guards.clear();
	CHECK(writeBlueprint(createEmptyBlueprint({3, 1, 3})).find("innocent") == std::string::npos);
	const auto warns = [](const Blueprint& blueprint) {
		const std::vector<Problem> problems = checkBlueprint(blueprint);
		return std::any_of(problems.begin(), problems.end(), [](const Problem& problem) { return problem.text.find("innocent") != std::string::npos; });
	};
	CHECK(warns(alone));
	CHECK_FALSE(warns(plan));
	CHECK_FALSE(arenaOf(plan).hasItem(ItemKind::Bystander));
}

TEST_CASE("Al azar, se esconden lejos del inicio y de los vigilantes, y no cambian nada más") {
	int found = 0;
	for (int seed = 0; seed < 40; ++seed) {
		CAPTURE(seed);
		Level level;
		level.size = 8;
		level.gravity = seed % 2 == 0;
		level.guards = 2;
		level.lighting = Lighting::Zones;
		level.seed = "inocentes" + std::to_string(seed);
		Blueprint without = createBlueprint(level);
		level.bystanders = kMaxBystanders;
		const Blueprint with = createBlueprint(level);
		const std::vector<int> steps = stepsFrom(with.layout, with.layout.start);
		for (const ItemPlan& item : with.items) {
			if (item.kind != ItemKind::Bystander) {
				continue;
			}
			++found;
			CHECK(steps[item.cell] >= 4);
			CHECK(std::none_of(with.guards.begin(), with.guards.end(), [&](const GuardPlan& guard) { return stepsFrom(with.layout, guard.cell)[item.cell] < 2; }));
			without.items.push_back(item);
		}
		CHECK(writeBlueprint(with) == writeBlueprint(without));
		CHECK(std::none_of(checkBlueprint(with).begin(), checkBlueprint(with).end(), [](const Problem& problem) { return problem.isSerious; }));
	}
	CHECK(found > 100);
}

TEST_CASE("Al acercarse piden silencio y, si las descubren, socorro") {
	Blueprint plan = createCorridor(5, 11, 11);
	plan.layout.start = 0;
	plan.layout.exit = 24;
	Session session(plan);
	Talk talk;
	CHECK_FALSE(talk.listen(session, {}, kFrame));
	REQUIRE(Bot(session).goTo(3));
	const std::optional<Speech> hush = talk.listen(session, {}, kFrame);
	REQUIRE(hush);
	CHECK(hush->phrase == Phrase::BystanderHide);
	CHECK(speakerOf(hush->phrase) == Speaker::Bystander);
	CHECK_FALSE(talk.listen(session, {}, 5)); // y se calla

	Session hunted(createCorridor(1, 9, 1));
	REQUIRE(waitUntil(hunted, 20, [&] { return hunted.bystanders()[0].isFleeing(); }));
	const std::vector<GameEvent> events = hunted.takeEvents();
	CHECK(count(events, GameEvent::BystanderSeen) == 1);
	const std::optional<Speech> scream = Talk().listen(hunted, events, kFrame);
	CHECK_FALSE(scream); // no hay camino hasta ella: no se la oye

	Blueprint near = createCorridor(5, 11, 5);
	near.layout.start = 0;
	near.layout.exit = 24;
	Session beside(near);
	beside.step({0.001, 0, false, false}, kFrame);
	REQUIRE(waitUntil(beside, 20, [&] { return beside.bystanders()[0].isFleeing(); }));
	const std::optional<Speech> help = Talk().listen(beside, beside.takeEvents(), kFrame);
	REQUIRE(help);
	CHECK(help->phrase == Phrase::BystanderHelp);
}
