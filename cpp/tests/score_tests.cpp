#include "bot.h"
#include "core/language.h"
#include "core/letters.h"
#include "core/progress.h"
#include "core/recording.h"
#include "core/score.h"

#include "doctest/doctest.h"

using namespace meshmaze;

namespace {

Score scoreOf(const std::string& player, int points, double seconds = 60, Skill skill = Skill::Normal) {
	return {player, points, seconds, skill, "2026-12-26"};
}

// Acaba el primer laberinto con esa dificultad, después de esperar parado esos segundos.
int playFirst(Skill skill, double wait) {
	Blueprint blueprint = createBlueprint(campaignLevels()[0]);
	blueprint.skill = skill;
	Session session(blueprint);
	for (double waited = 0; waited < wait; waited += kStepSeconds) {
		session.step({0.001, 0, false, false}, kStepSeconds); // quien no toca nada no pone en marcha el reloj
	}
	Bot(session).goTo(session.maze().exit);
	REQUIRE(session.isFinished());
	return pointsOf(session, session.medals());
}

} // namespace

TEST_CASE("Un texto se parte en líneas por las palabras, contando letras y no bytes") {
	CHECK(wrapText("", 10) == std::vector<std::string>{""});
	CHECK(wrapText("uno dos tres", 7) == std::vector<std::string>{"uno dos", "tres"});
	CHECK(wrapText("ñoño añil", 9) == std::vector<std::string>{"ñoño añil"});
	CHECK(wrapText("ñoño añil", 8) == std::vector<std::string>{"ñoño", "añil"});
	CHECK(wrapText("a larguísima b", 4) == std::vector<std::string>{"a", "larguísima", "b"});
}

TEST_CASE("Cuanto más rápido y más difícil, más puntos") {
	const int fast = playFirst(Skill::Normal, 0);
	CHECK(fast > playFirst(Skill::Normal, 30));
	CHECK(playFirst(Skill::Normal, 3000) >= 1000); // llegar vale siempre lo mismo
	CHECK(playFirst(Skill::Calm, 0) == doctest::Approx(fast / 2).epsilon(0.01));
	CHECK(playFirst(Skill::Stroll, 0) == doctest::Approx(fast / 4).epsilon(0.02));
	CHECK(playFirst(Skill::Nightmare, 0) == doctest::Approx(fast * 3 / 2).epsilon(0.01));
	CHECK(fast % 10 == 0);
}

TEST_CASE("La tabla va de más a menos puntos, y solo caben diez") {
	ScoreTable table;
	CHECK(table.placeOf("n01", scoreOf("Ana", 100)) == 0);
	table.add("n01", scoreOf("Ana", 2000));
	table.add("n01", scoreOf("Luis", 3000));
	table.add("n01", scoreOf("Eva", 2000, 50)); // con los mismos puntos, antes el más rápido
	table.add("n01", scoreOf("Leo", 2000));		// y si no, quien llegó antes
	const std::vector<Score>& scores = table.scoresOf("n01");
	REQUIRE(scores.size() == 4);
	CHECK(scores[0].player == "Luis");
	CHECK(scores[1].player == "Eva");
	CHECK(scores[2].player == "Ana");
	CHECK(scores[3].player == "Leo");

	for (int i = 0; i < 10; ++i) {
		table.add("n01", scoreOf("Eva", 2500));
	}
	CHECK(table.scoresOf("n01").size() == kMostScores);
	CHECK(table.scoresOf("n01")[0].player == "Luis");
	CHECK(table.placeOf("n01", scoreOf("Ana", 2400)) == -1);
	CHECK(table.placeOf("n01", scoreOf("Ana", 2600)) == 1);
	CHECK(table.scoresOf("n02").empty());
	CHECK(table.players() == std::vector<std::string>{"Eva", "Luis"});
}

TEST_CASE("De cada nombre se suma lo mejor de cada laberinto de la campaña") {
	ScoreTable table;
	table.add("n01", scoreOf("Ana", 1000));
	table.add("n01", scoreOf("Ana", 1500));
	table.add("h32", scoreOf("Ana", 2000));
	table.add("n01", scoreOf("Luis", 3000));
	table.add("daily-2026-12-26", scoreOf("Luis", 4000)); // no es de la campaña
	const std::vector<ScoreTable::Total> totals = table.totals();
	REQUIRE(totals.size() == 2);
	CHECK(totals[0].player == "Ana");
	CHECK(totals[0].points == 3500);
	CHECK(totals[0].mazes == 2);
	CHECK(totals[1].points == 3000);
}

TEST_CASE("Del laberinto del día solo se guarda el último") {
	ScoreTable table;
	table.add("n01", scoreOf("Ana", 1000));
	table.add(dailyMaze("2026-12-25"), scoreOf("Ana", 1000));
	table.add(dailyMaze("2026-12-26"), scoreOf("Ana", 1000));
	CHECK(table.scoresOf(dailyMaze("2026-12-25")).empty());
	CHECK(table.scoresOf(dailyMaze("2026-12-26")).size() == 1);
	CHECK(table.scoresOf("n01").size() == 1);
}

TEST_CASE("Las puntuaciones se guardan y se leen igual, y lo que no se entiende se salta") {
	ScoreTable table;
	table.add("n01", scoreOf("Ana María", 3250, 21.4, Skill::Nightmare));
	table.add("n01", scoreOf("Íñigo", 3250, 21.4));
	table.add("h10", scoreOf("AAA", 10, 3600, Skill::Calm));
	const std::string text = table.toText();
	const ScoreTable read = ScoreTable::fromText("esto no es nada\nscore n01 mucho\nscore n01 100 5 normal 2026-12-26\nscore n01 -5 5 normal 2026-12-26 Eva\n" + text);
	CHECK(read.toText() == text);
	CHECK(read.scoresOf("n01") == table.scoresOf("n01"));
	CHECK(read.scoresOf("h10")[0].skill == Skill::Calm);
}

TEST_CASE("Un nombre se limpia antes de guardarlo") {
	CHECK(cleanName("  Ana   María ") == "Ana María");
	CHECK(cleanName("Ana\nscore n01 9999") == "Anascore n01 999"); // un salto de línea colaría otra puntuación
	CHECK(cleanName("   ").empty());
	CHECK(cleanName("ñññññññññññññññññññ") == "ññññññññññññññññ"); // se cuentan letras, no bytes
	std::string name = "Añ";
	removeLastLetter(name);
	CHECK(name == "A");
	removeLastLetter(name);
	removeLastLetter(name);
	CHECK(name.empty());
}

TEST_CASE("El nombre se guarda con el progreso y con cada partida") {
	Progress progress;
	CHECK(Progress::fromText(progress.toText()).player.empty());
	progress.player = "Ana María";
	CHECK(Progress::fromText(progress.toText()).player == "Ana María");

	Recording recording;
	recording.title = "N1L01";
	recording.blueprint = createBlueprint(campaignLevels()[0]);
	CHECK(recording.toText().find("player") == std::string::npos); // las de siempre no cambian
	recording.player = "Ana María";
	CHECK(Recording::readHeader(recording.toText())->player == "Ana María");
	CHECK(Recording::fromText(recording.toText())->player == "Ana María");
}
