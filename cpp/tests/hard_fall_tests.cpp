// Las caídas que duelen.
#include "bot.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/progress.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false};

// Un pozo de tantas plantas, con la salida abajo. Se empieza arriba, a un paso.
Blueprint createWell(int drop, bool hasHardFalls = true) {
	Blueprint plan = createEmptyBlueprint({3, drop + 1, 2});
	plan.gravity = true;
	plan.hardFalls = hasHardFalls;
	const Maze& maze = plan.layout;
	setLink(plan.layout, maze.indexOf({0, drop, 0}), East, true);
	for (int floor = 0; floor < drop; ++floor) {
		setLink(plan.layout, maze.indexOf({1, floor, 0}), Up, true);
	}
	setLink(plan.layout, 1, East, true);
	plan.layout.start = maze.indexOf({0, drop, 0});
	plan.layout.exit = maze.indexOf({2, 0, 1});
	setLink(plan.layout, plan.layout.exit, North, true);
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

int count(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

// Se tira por la trampilla.
void jumpIn(Session& session) {
	const double top = session.walker().feet();
	for (int frame = 0; frame < 240 && session.walker().feet() > top - 0.3; ++frame) {
		const double x = 1 + kHatchCenter - session.position()[0];
		const double z = kHatchCenter - session.position()[2];
		session.turn(std::atan2(x, -z) - session.look().yaw, -session.look().pitch);
		session.step({0.7, 0, false, false}, kFrame);
	}
	REQUIRE(session.walker().feet() <= top - 0.3);
}

// Y espera a llegar abajo del todo, o al principio otra vez.
std::vector<GameEvent> fallIn(Session& session) {
	jumpIn(session);
	for (int frame = 0; frame < 480; ++frame) {
		session.step(kStay, kFrame);
	}
	return session.takeEvents();
}

} // namespace

TEST_CASE("Tres plantas quitan un corazón; cuatro, dos; y desde cinco, vuelve al principio") {
	for (int drop = 1; drop <= 6; ++drop) {
		CAPTURE(drop);
		Session session(createWell(drop));
		REQUIRE(session.hearts() == 3);
		const std::vector<GameEvent> events = fallIn(session);
		const bool isOver = drop >= 5;
		CHECK(count(events, GameEvent::FallHurt) == (drop == 3 || drop == 4));
		CHECK(count(events, GameEvent::FallEnded) == isOver);
		CHECK(session.hearts() == (isOver ? 3 : 3 - std::max(0, drop - 2)));
		CHECK(session.currentCell() == (isOver ? session.maze().start : 1));
		CHECK(session.timesCaught() == isOver);
	}
}

TEST_CASE("Donde no se ha pedido, caer no duele, ni con el truco de ser invulnerable") {
	Session soft(createWell(6, false));
	fallIn(soft);
	CHECK(soft.currentCell() == 1);
	CHECK(soft.hearts() == 3);
	CHECK_FALSE(createWell(6, false).takesHearts());
	CHECK(createWell(6).takesHearts());

	Session safe(createWell(6));
	Cheats cheats;
	cheats.set(Cheat::God, true);
	safe.setCheats(cheats);
	fallIn(safe);
	CHECK(safe.currentCell() == 1);
}

TEST_CASE("Salvan la escalera y el agua") {
	Session session(createWell(6));
	jumpIn(session);
	for (int frame = 0; frame < 240 && session.walker().feet() > 1.7; ++frame) {
		session.step(kStay, kFrame);
	}
	for (int frame = 0; frame < 12; ++frame) { // se agarra, y sigue cayendo desde ahí
		session.step({0, 0, true, false}, kFrame);
	}
	REQUIRE(session.walker().climbing);
	for (int frame = 0; frame < 480; ++frame) {
		session.step({0, 0, false, true}, kFrame);
	}
	CHECK(session.currentCell() == 1);
	CHECK(session.hearts() == 3);
	CHECK(session.timesCaught() == 0);

	for (const Water water : {Water::Deep, Water::Pond}) {
		Blueprint plan = createWell(6);
		plan.waters[1] = water;
		Session wet(plan);
		const std::vector<GameEvent> events = fallIn(wet);
		CHECK(wet.currentCell() == 1);
		CHECK(wet.hearts() == 3);
		CHECK(count(events, GameEvent::Splashed) > 0);
	}
}

TEST_CASE("Por el hueco de un montacargas, lo mismo; y encima de él, no se cae") {
	Blueprint plan = createWell(4);
	const Maze& maze = plan.layout;
	for (int floor = 0; floor < 4; ++floor) {
		plan.hoists.push_back(maze.indexOf({1, floor, 0}));
	}
	Session session(plan);
	fallIn(session);
	CHECK(session.isOnHoist());
	CHECK(session.hearts() == 1);

	Session rider(plan);
	rider.push();
	for (int frame = 0; frame < 600; ++frame) {
		rider.step(kStay, kFrame);
	}
	Bot bot(rider);
	REQUIRE(bot.goTo(maze.exit));
	CHECK(rider.hearts() == 3);
}

TEST_CASE("Las caídas se guardan en el fichero, en las preferencias y con el editor") {
	const Blueprint plan = createWell(3);
	std::string error;
	CHECK(writeBlueprint(plan).find("\nfalls: yes") != std::string::npos);
	const std::optional<Blueprint> read = readBlueprint(writeBlueprint(plan), error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->hardFalls);
	CHECK(writeBlueprint(createWell(3, false)).find("falls") == std::string::npos);

	Editor editor(createWell(3, false));
	editor.setHardFalls(true);
	CHECK(editor.blueprint().hardFalls);
	editor.undo();
	CHECK_FALSE(editor.blueprint().hardFalls);

	Progress progress;
	progress.freeMaze.gravity = progress.freeMaze.hardFalls = true;
	CHECK(Progress::fromText(progress.toText()).freeMaze.hardFalls);
}

TEST_CASE("En la campaña, dónde duelen las caídas, y dónde hay montacargas y pasadizos bajos") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.id);
		const Blueprint plan = createBlueprint(level);
		CHECK(plan.hardFalls == (level.id == "h60" || level.id == "h61" || level.id == "h65" || level.id == "h67"));
		CHECK(plan.hoists.empty() != (level.id == "h60" || level.id == "h61" || level.id == "h63" || level.id == "h65" || level.id == "h67" || level.id == "h70" || level.id == "h74"));
		CHECK(plan.hasLows() == (level.id == "h59" || level.id == "h62" || level.id == "h66" || level.id == "h67" || level.id == "h74" || level.id == "h75" || level.id == "h78" || level.id == "h79" || level.id == "h80"));
	}
}

TEST_CASE("Al azar, solo duelen en las dos dificultades más altas") {
	int total = 0;
	for (int number = 0; number < 60; ++number) {
		const auto difficulty = static_cast<Difficulty>(1 + number % 4);
		const Level level = createRandomLevel(difficulty, "caída" + std::to_string(number));
		CHECK((!level.hardFalls || (level.gravity && difficulty >= Difficulty::Hard)));
		total += level.hardFalls;
	}
	CHECK(total > 0);
}
