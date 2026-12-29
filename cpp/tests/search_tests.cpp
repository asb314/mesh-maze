#include "bot.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/progress.h"
#include "core/search.h"
#include "editor/editor.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Una cruz de 9 × 9: dos pasillos rectos que se cortan en el centro. El inicio, en la punta de la izquierda.
Blueprint createCross() {
	Blueprint plan = createEmptyBlueprint({9, 1, 9});
	Maze& maze = plan.layout;
	for (int i = 0; i < 8; ++i) {
		setLink(maze, maze.indexOf({i, 0, 4}), East, true);
		setLink(maze, maze.indexOf({4, 0, i}), South, true);
	}
	maze.start = maze.indexOf({0, 0, 4});
	maze.exit = maze.indexOf({4, 0, 8});
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

void wait(Session& session, double seconds) {
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
}

} // namespace

TEST_CASE("Se busca al final de los pasillos de alrededor: primero lejos, y donde no mire ya otro") {
	const Maze maze = createCross().layout;
	const auto at = [&](int x, int z) { return maze.indexOf({x, 0, z}); };
	const int center = at(4, 4);
	const std::vector<int> spots = pickSpots(maze, center, at(4, 2), {});
	CHECK(spots.size() == kMaxSpots);
	CHECK((spots[0] == at(4, 8) || spots[0] == at(8, 4))); // la punta más cercana al que busca, no
	CHECK(spots[1] == at(1, 4)); // a la izquierda está el inicio, donde no se entra: se llega hasta la puerta
	const std::vector<int> others = pickSpots(maze, center, at(4, 2), {at(4, 8), at(8, 4)});
	CHECK(std::find(others.begin(), others.end(), at(4, 8)) == others.end());
	CHECK(std::find(others.begin(), others.end(), at(8, 4)) == others.end());
	CHECK_FALSE(others.empty());
	CHECK(pickSpots(maze, center, center, others).size() <= kMaxSpots);
}

TEST_CASE("Los vigilantes astutos avisan a los demás; los otros, no") {
	for (const bool areClever : {false, true}) {
		Blueprint plan = createCross();
		const Maze& maze = plan.layout;
		plan.cleverGuards = areClever;
		plan.guards = {{maze.indexOf({5, 0, 4}), Patrol::Still}, {maze.indexOf({4, 0, 0}), Patrol::Still}, {maze.indexOf({4, 0, 7}), Patrol::Still}};
		Session session(plan);
		REQUIRE(Bot(session).goTo(maze.indexOf({1, 0, 4}))); // aquí lo ve el primero
		wait(session, 0.1);
		REQUIRE(session.guards()[0].isChasing());
		CHECK(session.guards()[1].isSearching() == areClever);
		CHECK(session.guards()[2].isSearching() == areClever);
	}
}

TEST_CASE("Un vigilante astuto que pierde al jugador lo busca, y luego vuelve a su sitio; al inicio no va") {
	for (const bool areClever : {false, true}) {
		Blueprint plan = createCross();
		const Maze& maze = plan.layout;
		const int home = maze.indexOf({6, 0, 4});
		const int potion = maze.indexOf({2, 0, 4});
		plan.cleverGuards = areClever;
		plan.guards = {{home, Patrol::Still}};
		plan.items = {{ItemKind::Invisibility, potion}};
		Session session(plan);
		// Lo ve, y desaparece delante de él: es lo mismo que perderlo de vista en una esquina.
		REQUIRE(Bot(session).goTo(potion));
		CHECK(session.isChased());
		bool hasLooked = false;
		while (session.isChased()) {
			session.step({0.001, 0, false, false}, kFrame);
		}
		REQUIRE(session.timesCaught() == 0);
		REQUIRE(Bot(session).goTo(maze.start));
		std::set<int> seen;
		for (int frame = 0; frame < 40 / kFrame; ++frame) {
			session.step({0.001, 0, false, false}, kFrame);
			const Guard& guard = session.guards()[0];
			hasLooked = hasLooked || guard.isLooking();
			if (guard.isLooking()) {
				seen.insert(maze.indexAt(guard.position()));
			}
			CHECK(maze.indexAt(guard.position()) != maze.start);
		}
		CHECK(hasLooked == areClever);
		CHECK((seen.size() > 4) == areClever);
		CHECK_FALSE(session.guards()[0].isLooking());
		CHECK(maze.indexAt(session.guards()[0].position()) == home);
	}
}

TEST_CASE("Si el jugador se refugia en el inicio, no lo buscan") {
	Blueprint plan = createCross();
	const Maze& maze = plan.layout;
	plan.cleverGuards = true;
	plan.guards = {{maze.indexOf({5, 0, 4}), Patrol::Still}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(maze.indexOf({1, 0, 4})));
	wait(session, 0.1);
	REQUIRE(session.isChased());
	REQUIRE(Bot(session).goTo(maze.start));
	for (int frame = 0; frame < 6 / kFrame; ++frame) {
		session.step({}, kFrame);
		CHECK_FALSE(session.guards()[0].isLooking());
	}
}

TEST_CASE("Que sean astutos se guarda en el fichero, y se cambia en el editor") {
	Editor editor(createCross());
	CHECK(writeBlueprint(editor.blueprint()).find("clever") == std::string::npos); // los niveles de antes siguen igual
	editor.setCleverGuards(true);
	const std::string text = writeBlueprint(editor.blueprint());
	CHECK(text.find("\nclever: yes\n") != std::string::npos);
	std::string error;
	const auto copy = readBlueprint(text, error);
	REQUIRE(copy);
	CHECK(*copy == editor.blueprint());
	editor.undo();
	CHECK_FALSE(editor.blueprint().cleverGuards);

	std::string broken = text;
	broken.replace(broken.find("clever: yes"), 11, "clever: 123");
	CHECK_FALSE(readBlueprint(broken, error));
	CHECK_FALSE(error.empty());

	Progress progress;
	progress.freeMaze.cleverGuards = true;
	CHECK(Progress::fromText(progress.toText()).freeMaze.cleverGuards);
}

TEST_CASE("En la campaña son astutos desde el nivel de la alarma hasta el final, menos los espectros y donde no hay nadie") {
	bool isLate = false;
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.id);
		isLate = isLate || level.id == "h26";
		CHECK(createBlueprint(level).cleverGuards == (isLate && level.id != "h35" && level.id != "h46" && level.id != "h65" && !level.isHidden()));
	}
}

TEST_CASE("Al azar, solo son astutos en las dos dificultades más altas, y se puede terminar igual") {
	int count = 0;
	for (int number = 0; number < 24; ++number) {
		CAPTURE(number);
		const auto difficulty = static_cast<Difficulty>(1 + number % 4);
		const Level level = createRandomLevel(difficulty, "astucia" + std::to_string(number));
		if (difficulty == Difficulty::Easy || difficulty == Difficulty::Medium) {
			CHECK_FALSE(level.cleverGuards);
			continue;
		}
		count += level.cleverGuards;
		Session session(level);
		CHECK(session.blueprint().cleverGuards == level.cleverGuards);
		if (level.cleverGuards && !session.guards().empty()) {
			Bot bot(session);
			REQUIRE(bot.openDoors());
			REQUIRE(bot.sneakTo(session.maze().exit));
		}
	}
	CHECK(count > 2);
	CHECK(count < 12);
}
