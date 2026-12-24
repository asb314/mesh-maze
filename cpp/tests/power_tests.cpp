#include "bot.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/power.h"

#include <doctest/doctest.h>

#include <algorithm>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo de ocho celdas, con el poder en la segunda y la salida al fondo.
Blueprint createCorridor(ItemKind power) {
	Blueprint plan = createEmptyBlueprint({8, 1, 2});
	Maze& maze = plan.layout;
	maze.start = 0;
	maze.exit = 7;
	for (int x = 0; x < 7; ++x) {
		setLink(maze, x, East, true);
	}
	plan.items = {{power, 1}};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

void wait(Session& session, double seconds) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
}

} // namespace

TEST_CASE("Con la invisibilidad no lo ven; al acabarse, sí") {
	Blueprint plan = createCorridor(ItemKind::Invisibility);
	plan.guards = {{.cell = 5, .patrol = Patrol::Still}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(1));
	CHECK(session.hasPower(Power::Invisibility));
	REQUIRE(Bot(session).goTo(2));
	wait(session, 3);
	CHECK(!session.isChased());
	wait(session, kPowerSeconds[0]);
	CHECK(!session.hasPower(Power::Invisibility));
	const std::vector<GameEvent> events = session.takeEvents();
	CHECK(std::count(events.begin(), events.end(), GameEvent::InvisibilityTaken) == 1);
	CHECK(std::count(events.begin(), events.end(), GameEvent::PowerEnded) == 1);
	CHECK(std::count(events.begin(), events.end(), GameEvent::GuardAlerted) == 1);
}

TEST_CASE("Invisible, pero si se topa con un vigilante lo atrapa") {
	Blueprint plan = createCorridor(ItemKind::Invisibility);
	plan.guards = {{.cell = 5, .patrol = Patrol::Still}};
	Session session(plan);
	Bot(session).goTo(5);
	CHECK(session.timesCaught() == 1);
}

TEST_CASE("Con la visión nocturna se descubre lo que está a oscuras, y nadie lo ve") {
	Blueprint plan = createCorridor(ItemKind::NightVision);
	std::fill(plan.lights.begin(), plan.lights.end(), Light::Dark);
	plan.guards = {{.cell = 6, .patrol = Patrol::Still}};
	Session session(plan);
	session.turn(std::numbers::pi / 2, 0); // hacia el fondo
	wait(session, 2);
	CHECK(!session.discovery().hasSeenInside(5));
	REQUIRE(Bot(session).goTo(1));
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	wait(session, 2);
	CHECK(session.discovery().hasSeenInside(5));
	CHECK(!session.isChased());
	CHECK(!session.isFlashlightOn());
}

TEST_CASE("El plano enseña todo el laberinto en el mapa") {
	Session session(createCorridor(ItemKind::Plan));
	CHECK(!session.discovery().knows(7));
	REQUIRE(Bot(session).goTo(1));
	for (int cell = 0; cell < 8; ++cell) {
		CHECK(session.discovery().hasSeenInside(cell));
	}
	CHECK(!session.discovery().knows(8)); // ahí no hay nada: son paredes
}

TEST_CASE("Los poderes se escriben en el fichero") {
	Blueprint plan = createCorridor(ItemKind::Invisibility);
	plan.items.push_back({ItemKind::NightVision, 2});
	plan.items.push_back({ItemKind::Plan, 3});
	std::string error;
	const std::optional<Blueprint> again = readBlueprint(writeBlueprint(plan), error);
	REQUIRE(again);
	CHECK(*again == plan);
}

TEST_CASE("Al azar, cada poder sale solo donde sirve") {
	std::array<int, 3> counts = {};
	for (int number = 0; number < 40; ++number) {
		const Level level = createRandomLevel(Difficulty::Hard, "poderes " + std::to_string(number));
		const Blueprint plan = createBlueprint(level);
		const auto count = [&](ItemKind kind) {
			return static_cast<int>(std::count_if(plan.items.begin(), plan.items.end(), [&](const ItemPlan& item) { return item.kind == kind; }));
		};
		counts[0] += count(ItemKind::Invisibility);
		counts[1] += count(ItemKind::NightVision);
		counts[2] += count(ItemKind::Plan);
		CHECK((count(ItemKind::Invisibility) == 0 || !plan.guards.empty()));
		CHECK((count(ItemKind::NightVision) == 0 || plan.hasDark()));
		CHECK(count(ItemKind::Plan) <= 1);
		CHECK(count(ItemKind::Invisibility) + count(ItemKind::NightVision) + count(ItemKind::Plan) <= level.powers);
	}
	for (const int count : counts) {
		CHECK(count > 0);
	}
}
