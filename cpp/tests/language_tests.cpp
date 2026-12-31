#include "core/arena.h"
#include "core/blueprint_check.h"
#include "core/horde.h"
#include "core/language.h"
#include "core/level.h"
#include "core/progress.h"

#include "doctest/doctest.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <regex>
#include <set>

using namespace meshmaze;

namespace {

// Pone el juego en español mientras dura una prueba.
struct InSpanish {
	InSpanish() { setLanguage(Language::Spanish); }
	~InSpanish() { setLanguage(Language::English); }
};

// Las palabras entre llaves de un texto, que tienen que ser las mismas en los dos idiomas.
std::multiset<std::string> marksOf(const std::string& text) {
	static const std::regex kMark("\\{[a-z]*\\}");
	std::multiset<std::string> marks;
	for (std::sregex_iterator found(text.begin(), text.end(), kMark), end; found != end; ++found) {
		marks.insert(found->str());
	}
	return marks;
}

// Los textos que el código pasa a tr y a trCount.
std::set<std::string> textsInSources() {
	static const std::regex kSingle(R"re(\btr\(\s*"((?:[^"\\]|\\.)*)")re");
	static const std::regex kCount(R"re(\btrCount\([^"]*"([^"]*)",\s*"([^"]*)"\))re");
	std::set<std::string> texts;
	for (const auto& entry : std::filesystem::recursive_directory_iterator(MESH_MAZE_SOURCES)) {
		if (!entry.is_regular_file() || entry.path().filename() == "language.h") {
			continue; // sus comentarios llevan ejemplos
		}
		std::ifstream file(entry.path(), std::ios::binary);
		const std::string code((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		for (std::sregex_iterator found(code.begin(), code.end(), kSingle), end; found != end; ++found) {
			texts.insert((*found)[1]);
		}
		for (std::sregex_iterator found(code.begin(), code.end(), kCount), end; found != end; ++found) {
			texts.insert((*found)[1]);
			texts.insert((*found)[2]);
		}
	}
	return texts;
}

} // namespace

TEST_CASE("Todos los textos del juego están traducidos y con los mismos huecos") {
	std::set<std::string> texts = textsInSources();
	CHECK(texts.size() > 150); // que de verdad los encuentra
	for (const Level& level : campaignLevels()) {
		texts.insert(level.name);
		texts.insert(level.tip);
		for (const SignPlan& sign : createBlueprint(level).signs) {
			texts.insert(sign.text);
		}
		for (const TriggerPlan& trigger : createBlueprint(level).triggers) {
			texts.insert(trigger.text.empty() ? level.name : trigger.text);
		}
	}
	for (const Arena& arena : listArenas()) {
		texts.insert(arena.name);
		texts.insert(arena.tip);
	}
	texts.insert(kPlainArenaTip);
	texts.insert(kHordeTip);
	texts.insert(createRandomArena(ArenaSize::Small, "a").name);
	// Los que se escriben igual en los dos idiomas.
	const std::set<std::string> same = {"No", "Normal", "DOOM", "Metal", "Robot", "Heavy metal", "Thrash metal", "Doom metal", "{} s", "Gas", "Arena", "Hotel"};
	const InSpanish spanish;
	for (const std::string& text : texts) {
		CAPTURE(text);
		CHECK((tr(text) != text || same.contains(text)));
		CHECK(marksOf(tr(text)) == marksOf(text));
		const std::multiset<std::string> marks = marksOf(text);
		CHECK((!marks.contains("{}") || marks.count("{}") == marks.size())); // los huecos los rellena tr, que no sabe nada de los controles
	}
}

TEST_CASE("El juego empieza en inglés, y cambiar de idioma cambia los textos") {
	CHECK(Progress().settings.language == Language::English);
	CHECK(Progress::fromText("volume 7\n").settings.language == Language::English); // un progreso de antes
	CHECK(tr("Play") == std::string("Play"));
	CHECK(tr("Level {}", 3) == "Level 3");
	CHECK(numberOf(0) == "L1M01");
	CHECK(numberOf(25) == "L3M06"); // los dos números empiezan en 1
	CHECK(trCount(1, "1 guard", "{} guards") == "1 guard");

	const InSpanish spanish;
	CHECK(tr("Play") == std::string("Jugar"));
	CHECK(tr("Level {}", 3) == "Nivel 3");
	CHECK(numberOf(0) == "N1L01");
	CHECK(numberOf(9) == "N1L10");
	CHECK(numberOf(10) == "N2L01");
	CHECK(numberOf(25) == "N3L06");
	CHECK(trCount(2, "1 guard", "{} guards") == "2 vigilantes");
	CHECK(tr("nothing like this") == std::string("nothing like this")); // sin traducir, se queda como está
	CHECK(checkBlueprint(createEmptyBlueprint({4, 1, 4}))[0].text == "No hay camino del inicio a la salida");
}

TEST_CASE("El idioma elegido se guarda") {
	Progress progress;
	progress.settings.language = Language::Spanish;
	CHECK(Progress::fromText(progress.toText()).settings.language == Language::Spanish);
	CHECK(Progress::fromText("language 9\n").settings.language == Language::Spanish);
}
