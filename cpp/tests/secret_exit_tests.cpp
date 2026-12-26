#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/editor.h"
#include "core/progress.h"
#include "core/recording.h"

#include <doctest/doctest.h>

#include <algorithm>

using namespace meshmaze;

namespace {

// Un pasillo de cinco celdas, en la fila de arriba: el inicio en medio, la salida en una punta y la secreta en la otra.
Blueprint createFork() {
	Blueprint plan = createEmptyBlueprint({5, 1, 3});
	for (int x = 0; x + 1 < 5; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.start = 2;
	plan.layout.exit = 4;
	plan.secretExit = 0;
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

int indexOf(const std::string& id) {
	const std::vector<Level>& levels = campaignLevels();
	return static_cast<int>(std::find_if(levels.begin(), levels.end(), [&](const Level& level) { return level.id == id; }) - levels.begin());
}

bool hasProblem(const Blueprint& plan, const std::string& text) {
	const std::vector<Problem> problems = checkBlueprint(plan);
	return std::any_of(problems.begin(), problems.end(), [&](const Problem& problem) { return !problem.isSerious && problem.text.find(text) != std::string::npos; });
}

} // namespace

TEST_CASE("Por la salida secreta también se termina") {
	Session session(createFork());
	CHECK_FALSE(session.hasTakenSecretExit());
	REQUIRE(Bot(session).goTo(0));
	CHECK(session.isFinished());
	CHECK(session.hasTakenSecretExit());
	CHECK((session.stars() & StarExit) != 0);

	Session other(createFork());
	REQUIRE(Bot(other).goTo(4));
	CHECK(other.isFinished());
	CHECK_FALSE(other.hasTakenSecretExit());
}

TEST_CASE("Sin el ídolo, la salida secreta también está cerrada") {
	Blueprint plan = createFork();
	plan.items = {{ItemKind::Idol, 3}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(0));
	CHECK_FALSE(session.isFinished());
	REQUIRE(Bot(session).goTo(3));
	REQUIRE(Bot(session).goTo(0));
	CHECK(session.hasTakenSecretExit());
}

TEST_CASE("La salida secreta va en el fichero, y solo una") {
	const Blueprint plan = createFork();
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("|e       S       E  |") != std::string::npos);
	CHECK(text.find("# e another exit") != std::string::npos);
	std::string error;
	CHECK(readBlueprint(text, error) == plan);

	std::string twice = text;
	twice.replace(twice.find("|e       S"), 10, "|e   e   S");
	CHECK_FALSE(readBlueprint(twice, error));
	CHECK(error.find("secret exit") != std::string::npos);

	Blueprint without = plan;
	without.secretExit = -1;
	CHECK(writeBlueprint(without).find("another exit") == std::string::npos); // los niveles de antes no cambian
}

TEST_CASE("El editor avisa de una salida secreta a la que no se llega o que estorba") {
	Blueprint plan = createFork();
	CHECK(checkBlueprint(plan).empty());
	plan.secretExit = 3;
	CHECK(hasProblem(plan, "the only way to the other one"));
	plan.secretExit = 0;
	setLink(plan.layout, 0, East, false);
	CHECK(hasProblem(plan, "can't be reached"));
	setLink(plan.layout, 0, East, true);
	plan.doors = {{0, East, true}}; // detrás de una puerta secreta es donde tiene que estar
	CHECK(checkBlueprint(plan).empty());
}

TEST_CASE("El editor pone, mueve y quita la salida secreta") {
	Editor editor(createEmptyBlueprint({3, 1, 3}));
	editor.tool = Tool::Exit;
	editor.chooseNextOption();
	REQUIRE(editor.putsSecretExit);
	const auto click = [&](int cell, bool isErasing = false) {
		editor.press({cell, -1}, isErasing);
		editor.release();
	};
	click(4);
	CHECK(editor.blueprint().secretExit == 4);
	click(5);
	CHECK(editor.blueprint().secretExit == 5); // solo hay una
	click(editor.blueprint().layout.exit);
	CHECK(editor.blueprint().secretExit == 5); // encima de la otra no
	editor.press({5, -1}, false);
	editor.drag({4, -1});
	editor.drag({3, -1});
	editor.release();
	CHECK(editor.blueprint().secretExit == 3);
	editor.resize({4, 1, 3});
	CHECK(editor.blueprint().secretExit == editor.blueprint().layout.indexOf({0, 0, 1}));
	editor.undo();

	editor.tool = Tool::Crystal; // en una celda cabe una sola cosa
	click(3);
	CHECK(editor.blueprint().secretExit == -1);
	CHECK(editor.undo() == 3);
	CHECK(editor.blueprint().secretExit == 3);

	editor.tool = Tool::Exit;
	click(3, true);
	CHECK(editor.blueprint().secretExit == -1);
	CHECK(editor.blueprint().layout.exit == 8); // la de verdad no se quita
	click(8, true);
	CHECK(editor.blueprint().layout.exit == 8);
}

TEST_CASE("Cada nivel oculto está detrás de una salida secreta, y al final de la lista") {
	const std::vector<Level>& levels = campaignLevels();
	int hidden = 0;
	for (int i = 0; i < static_cast<int>(levels.size()); ++i) {
		CAPTURE(levels[i].id);
		const bool hasSecretExit = createBlueprint(levels[i]).secretExit >= 0;
		const int beyond = levelAfter(i, true);
		CHECK(hasSecretExit == (beyond >= 0 && levels[beyond].isHidden()));
		if (levels[i].isHidden()) {
			++hidden;
			CHECK(createBlueprint(levels[indexOf(levels[i].hiddenBehind)]).secretExit >= 0);
			CHECK(numberOf(i) == "?");
			CHECK(levelAfter(i, false) == indexOf(levels[i].hiddenBehind) + 1); // se sigue por donde se iba
		} else {
			CHECK(hidden == 0);
			CHECK(numberOf(i) == std::to_string(i + 1));
		}
	}
	CHECK(hidden == 1);
	CHECK(levelAfter(indexOf("h32"), false) == -1); // después del último no hay nada, tampoco el oculto
	CHECK(levelAfter(0, false) == 1);
}

TEST_CASE("Un nivel oculto no sale ni cuenta hasta que se encuentra") {
	const std::vector<Level>& levels = campaignLevels();
	const int hidden = indexOf("h38");
	const int normal = static_cast<int>(levels.size()) - 1;
	Progress progress;
	for (const Level& level : levels) {
		if (!level.isHidden()) {
			progress.addResult(level.id, StarExit | StarCrystals | StarTime, 40);
		}
	}
	CHECK_FALSE(progress.isListed(hidden));
	CHECK_FALSE(progress.isUnlocked(hidden));
	CHECK(progress.starTotal() == normal * 3);
	CHECK(progress.mostStars() == normal * 3);
	CHECK(progress.nextLevel() == normal - 1);

	progress.markFound("h38");
	progress = Progress::fromText(progress.toText()); // se guarda
	progress.skill = Skill::Nightmare;				  // y vale para las tres dificultades
	CHECK(progress.isListed(hidden));
	CHECK(progress.isUnlocked(hidden));
	CHECK(progress.mostStars() == levels.size() * 3);
	CHECK(progress.nextLevel() == 0);

	Progress onlyHidden; // terminarlo no abre los demás
	onlyHidden.markFound("h38");
	onlyHidden.addResult("h38", StarExit, 40);
	onlyHidden.markFound("h38"); // ni volver a encontrarlo borra lo hecho
	CHECK(onlyHidden.recordOf("h38").stars == StarExit);
	CHECK_FALSE(onlyHidden.isUnlocked(5));
}

TEST_CASE("Todos los niveles: la salida secreta del aljibe se alcanza sin quedarse sin aire") {
	for (const Skill skill : {Skill::Calm, Skill::Normal, Skill::Nightmare}) {
		CAPTURE(static_cast<int>(skill));
		Blueprint plan = createBlueprint(campaignLevels()[indexOf("h36")]);
		plan.skill = skill;
		Session session(plan);
		Bot bot(session);
		REQUIRE(bot.openSecrets());
		REQUIRE(bot.goTo(plan.secretExit));
		CHECK(session.hasTakenSecretExit());
		CHECK(session.hearts() == session.fullHearts());
	}
}
