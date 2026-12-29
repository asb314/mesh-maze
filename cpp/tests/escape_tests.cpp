#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/escape.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo de seis celdas. El inicio y la salida, juntos a la izquierda; el ídolo, al fondo.
Blueprint createCorridor() {
	Blueprint plan = createEmptyBlueprint({6, 1, 2});
	Maze& maze = plan.layout;
	maze.start = 1;
	maze.exit = 0;
	for (int x = 0; x < 5; ++x) {
		setLink(maze, x, East, true);
	}
	plan.items = {{ItemKind::Idol, 5}};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

void wait(Session& session, double seconds) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
}

} // namespace

TEST_CASE("La salida está cerrada hasta que alguien coge el ídolo") {
	Session session(createCorridor());
	Bot bot(session);
	CHECK(session.needsIdol());
	CHECK(session.goal() == 5);
	REQUIRE(bot.stepTo(0));
	CHECK(!session.isFinished());
	wait(session, 1);
	CHECK(countEvents(session, GameEvent::ExitBlocked) == 1); // una vez, aunque se quede dentro

	REQUIRE(bot.goTo(5));
	CHECK(countEvents(session, GameEvent::IdolTaken) == 1);
	CHECK(session.isEscaping());
	CHECK(session.goal() == 0);
	CHECK(session.escapeLeft() > 5 * 1.6);
	REQUIRE(bot.goTo(0));
	CHECK(session.isFinished());
	CHECK(!session.isEscaping());
}

TEST_CASE("Si se acaba el tiempo, el ídolo vuelve a su sitio y el jugador, al principio") {
	Blueprint plan = createCorridor();
	plan.escapeSeconds = 12;
	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.goTo(5));
	CHECK(session.escapeLeft() > 11);
	wait(session, 13);
	const std::vector<GameEvent> events = session.takeEvents();
	CHECK(std::count(events.begin(), events.end(), GameEvent::TimeOut) == 1);
	CHECK(std::count(events.begin(), events.end(), GameEvent::EscapeTick) >= 9);
	CHECK(session.currentCell() == 1);
	CHECK(session.timesCaught() == 1);
	CHECK(session.needsIdol());
	CHECK(!session.hasTaken(session.items()[0]));

	REQUIRE(bot.goTo(0)); // y a la segunda, sin pararse
	CHECK(session.isFinished());
}

TEST_CASE("Con el truco de ser invencible no corre la cuenta atrás") {
	Session session(createCorridor());
	Cheats cheats;
	cheats.set(Cheat::God, true);
	session.setCheats(cheats);
	REQUIRE(Bot(session).goTo(5));
	const double left = session.escapeLeft();
	wait(session, 3);
	CHECK(session.escapeLeft() == left);
}

TEST_CASE("La pista lleva al ídolo y después a la salida") {
	const Session session(createCorridor());
	CHECK(session.hintPath().back() == 5);
	const std::vector<int> way = findWayOut(session.maze(), session.locks(), 5);
	CHECK(way == std::vector<int>{1, 2, 3, 4, 5, 4, 3, 2, 1, 0});
}

TEST_CASE("El ídolo y su tiempo se escriben en el fichero, y solo cabe uno") {
	Blueprint plan = createCorridor();
	CHECK(writeBlueprint(plan).find("\nescape:") == std::string::npos);
	plan.escapeSeconds = 45;
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("\nescape: 45\n") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> again = readBlueprint(text, error);
	REQUIRE(again);
	CHECK(*again == plan);

	plan.items.push_back({ItemKind::Idol, 3});
	CHECK(!readBlueprint(writeBlueprint(plan), error));
	CHECK(error.find("idol") != std::string::npos);
	std::string endless = text;
	endless.replace(endless.find("escape: 45"), 10, "escape: 2");
	CHECK(!readBlueprint(endless, error));
}

TEST_CASE("Se avisa si no se llega al ídolo o no da tiempo a salir") {
	Blueprint plan = createCorridor();
	CHECK(checkBlueprint(plan).empty());
	plan.escapeSeconds = 5;
	CHECK(checkBlueprint(plan).empty()); // corriendo, cinco celdas
	setLink(plan.layout, 4, East, false);
	const std::vector<Problem> problems = checkBlueprint(plan);
	REQUIRE(!problems.empty());
	CHECK(problems[0].isSerious);
	CHECK(problems[0].cell == 5);
}

TEST_CASE("En el editor solo hay un ídolo, y su tiempo se va con él") {
	Editor editor(createCorridor());
	editor.tool = Tool::Crystal;
	editor.item = ItemKind::Idol;
	editor.changeEscape();
	CHECK(editor.blueprint().escapeSeconds == 20);
	editor.press({3}, false);
	editor.release();
	CHECK(editor.blueprint().idolCell() == 3);
	CHECK(editor.blueprint().items.size() == 1);
	editor.press({3}, true);
	editor.release();
	CHECK(editor.blueprint().idolCell() == -1);
	CHECK(editor.blueprint().escapeSeconds == 0);
	for (int turn = 0; turn < 7; ++turn) {
		editor.changeEscape();
	}
	CHECK(editor.blueprint().escapeSeconds == 0); // da la vuelta
}

TEST_CASE("Al azar, el ídolo queda lejos de la salida y se puede volver sin más llaves") {
	int count = 0;
	for (int number = 0; number < 60; ++number) {
		const Level level = createRandomLevel(Difficulty::Hard, "idolo " + std::to_string(number));
		const Blueprint plan = createBlueprint(level);
		CHECK((plan.idolCell() >= 0) == level.hasIdol);
		if (!level.hasIdol) {
			continue;
		}
		++count;
		CHECK(checkBlueprint(plan).empty());
		Session session(plan);
		CAPTURE(number);
		CHECK((session.needsRescue() || session.goal() == plan.idolCell()));
		const std::vector<int> way = findWayOut(session.maze(), session.locks(), plan.idolCell(), plan.survivorCells());
		CHECK(way.size() > 20);
		CHECK(way.back() == plan.layout.exit);
	}
	CHECK(count > 8);
	CHECK(count < 30);
}
