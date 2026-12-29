#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/friend.h"
#include "core/progress.h"
#include "editor/editor.h"

#include "doctest/doctest.h"

#include <algorithm>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto de doce celdas, con el inicio en una punta, la salida en la otra y el amigo al lado del inicio.
Blueprint createCorridor() {
	Blueprint plan = createEmptyBlueprint({12, 1, 3});
	for (int x = 0; x < 11; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = 11;
	plan.items = {{ItemKind::Friend, 1}};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

void wait(Session& session, double seconds) {
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
}

int count(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

double distanceToFriend(const Session& session) {
	return length(session.companion()->position() - session.position());
}

} // namespace

TEST_CASE("El amigo espera donde está y, cuando el jugador llega hasta él, lo sigue de cerca") {
	Session session(createCorridor());
	const Vec3 home = session.companion()->position();
	wait(session, 1);
	CHECK(session.companion()->position() == home);
	CHECK_FALSE(session.hasCompanion());
	REQUIRE(Bot(session).goTo(1));
	CHECK(session.hasCompanion());
	CHECK(count(session.takeEvents(), GameEvent::FriendJoined) == 1);
	for (int cell = 2; cell < 10; ++cell) {
		REQUIRE(Bot(session).goTo(cell));
		CHECK(distanceToFriend(session) < 1.6);
	}
	wait(session, 2);
	CHECK(distanceToFriend(session) > 0.3);
	CHECK(distanceToFriend(session) < 1.1);
	// Al volver sobre sus pasos se cruzan: se aparta y no se queda atrás.
	REQUIRE(Bot(session).goTo(3));
	wait(session, 1);
	CHECK(distanceToFriend(session) < 1.1);
}

TEST_CASE("En un laberinto con plantas va siempre por los pasos, y si se queda lejos aparece detrás") {
	for (const bool gravity : {false, true}) {
		Level level = {"libre", "", "", 5, "acompañado", gravity};
		level.teleports = 2;
		level.hasFriend = true;
		Session session(level);
		REQUIRE(session.companion());
		Bot bot(session);
		REQUIRE(bot.goTo(session.layout().indexAt(session.companion()->position())));
		REQUIRE(session.hasCompanion());
		int jumps = 0;
		int previous = session.layout().indexAt(session.companion()->position());
		for (int number = 1; number <= 20; ++number) {
			const int goal = number * 37 % session.maze().cellCount();
			if (goal == session.maze().exit) {
				continue;
			}
			const std::vector<int> path = findPath(session.maze(), session.currentCell(), goal);
			for (const int cell : path) {
				if (cell == session.maze().exit || session.isFinished()) {
					break;
				}
				bot.goTo(cell);
				const int now = session.layout().indexAt(session.companion()->position());
				jumps += findPath(session.layout(), previous, now).size() > 5;
				previous = now;
			}
			wait(session, 3);
			CHECK((session.isFinished() || stepsFrom(session.layout(), session.currentCell())[session.layout().indexAt(session.companion()->position())] <= 6));
		}
		CHECK(jumps < 20);
	}
}

TEST_CASE("Deja aturdido al que persigue al jugador, y no puede volver a hacerlo hasta que recarga") {
	Blueprint plan = createCorridor();
	plan.guards = {{8, Patrol::Still}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(3));
	session.takeEvents();
	wait(session, 0.2);
	REQUIRE(session.isChased());
	wait(session, 2);
	CHECK(count(session.takeEvents(), GameEvent::FriendFired) == 1);
	const Guard& guard = session.guards()[0];
	CHECK(guard.isResting());
	CHECK_FALSE(guard.isChasing());
	CHECK(guard.isAlive());
	CHECK(session.companion()->readiness() < 0.3);
	// Se puede pasar por donde está.
	REQUIRE(Bot(session).goTo(10));
	CHECK(session.timesCaught() == 0);
	wait(session, 4);
	CHECK(count(session.takeEvents(), GameEvent::FriendFired) == 0);
}

TEST_CASE("Sin el amigo, o antes de recogerlo, nadie para al vigilante; y si no persigue al jugador, lo deja en paz") {
	Blueprint plan = createCorridor();
	plan.guards = {{8, Patrol::Still}};
	plan.items[0].cell = 10; // detrás del vigilante
	Session alone(plan);
	REQUIRE(Bot(alone).goTo(4));
	wait(alone, 3);
	CHECK(alone.timesCaught() == 1);
	CHECK(count(alone.takeEvents(), GameEvent::FriendFired) == 0);

	plan.items[0].cell = 1;
	plan.lights.assign(plan.lights.size(), Light::Dark); // no lo ve
	Session hidden(plan);
	REQUIRE(Bot(hidden).goTo(5));
	wait(hidden, 3);
	CHECK_FALSE(hidden.isChased());
	CHECK(count(hidden.takeEvents(), GameEvent::FriendFired) == 0);
}

TEST_CASE("Si atrapan al jugador, el amigo vuelve con él al inicio y sigue a su lado") {
	Blueprint plan = createCorridor();
	plan.guards = {{8, Patrol::Still}, {9, Patrol::Still}}; // para a uno, y lo atrapa el otro
	Session session(plan);
	REQUIRE(Bot(session).goTo(4));
	for (int frame = 0; frame < 20 / kFrame && session.timesCaught() == 0; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK(session.hasCompanion());
	CHECK(session.layout().indexAt(session.companion()->position()) == session.maze().start);
}

TEST_CASE("El amigo se dibuja con una arroba, y en el editor solo cabe uno") {
	Editor editor(createEmptyBlueprint({4, 1, 3}));
	CHECK(writeBlueprint(editor.blueprint()).find('@') == std::string::npos); // los niveles de antes siguen igual
	editor.tool = Tool::Crystal;
	editor.item = ItemKind::Friend;
	for (const int cell : {5, 6}) {
		editor.press({cell, -1}, false);
		editor.release();
	}
	REQUIRE(editor.blueprint().items.size() == 1);
	CHECK(editor.blueprint().items[0] == ItemPlan{ItemKind::Friend, 6});
	std::string error;
	const auto copy = readBlueprint(writeBlueprint(editor.blueprint()), error);
	REQUIRE(copy);
	CHECK(*copy == editor.blueprint());

	// Encerrado no sirve de nada, y se avisa.
	Blueprint shut = createCorridor();
	shut.items[0].cell = 14;
	const std::vector<Problem> problems = checkBlueprint(shut);
	CHECK(std::any_of(problems.begin(), problems.end(), [](const Problem& problem) { return problem.cell == 14 && !problem.isSerious; }));

	Progress progress;
	progress.freeMaze.hasFriend = true;
	CHECK(Progress::fromText(progress.toText()).freeMaze.hasFriend);
}

TEST_CASE("Al azar, espera cerca del inicio y se llega hasta él; y el laberinto se puede terminar") {
	int finished = 0;
	for (int number = 0; number < 24; ++number) {
		CAPTURE(number);
		Level level = {"libre", "", "", 4 + number % 4, "amigo" + std::to_string(number), number % 2 == 0};
		level.guards = number % 3;
		level.doors = number % 3 == 0 ? 2 : 0;
		level.hasFriend = true;
		const Blueprint plan = createBlueprint(level);
		REQUIRE(plan.hasItem(ItemKind::Friend));
		CHECK(checkBlueprint(plan).empty());
		const ItemPlan& item = plan.items.back();
		const int steps = stepsFrom(plan.layout, plan.layout.start)[item.cell];
		CHECK(steps >= 3);
		CHECK(steps <= 12);
		Blueprint without = plan;
		without.items.pop_back();
		level.hasFriend = false;
		CHECK(without == createBlueprint(level)); // no cambia nada más

		// El jugador simulado es muy prudente y hay algún laberinto con el que no puede: con el amigo se le pide lo mismo que sin él.
		const auto finish = [](const Blueprint& maze) {
			Session session(maze);
			Bot bot(session);
			return bot.openDoors() && bot.sneakTo(session.maze().exit);
		};
		const bool isFinished = finish(plan);
		finished += isFinished;
		CHECK((isFinished || !finish(without)));
	}
	CHECK(finished > 20);
	int count = 0;
	for (int number = 0; number < 40; ++number) {
		const Level level = createRandomLevel(static_cast<Difficulty>(1 + number % 4), std::to_string(number));
		count += level.hasFriend;
		CHECK((!level.hasFriend || level.guards + level.spiders > 0));
	}
	CHECK(count > 2);
}
