// Los paquetes de laberintos, y los ZIP en los que van.
#include "core/blueprint_text.h"
#include "core/level.h"
#include "core/level_pack.h"
#include "core/progress.h"
#include "core/session.h"
#include "core/zip_file.h"

#include <doctest/doctest.h>

#include <algorithm>

using namespace meshmaze;

namespace {

LevelPack createPack(int count) {
	LevelPack pack{"Mis torres", "Ana", {}};
	for (int i = 0; i < count; ++i) {
		pack.mazes.push_back(createBlueprint(campaignLevels()[i]));
	}
	return pack;
}

std::string levelText(const std::string& name) {
	std::string error;
	Blueprint level = *readBlueprint(kExampleLevel, error);
	level.name = name;
	return writeBlueprint(level);
}

std::string errorOf(const std::string& bytes) {
	std::string error;
	CHECK_FALSE(readPack(bytes, error));
	return error;
}

std::string fromHex(const std::string& hex) {
	std::string bytes;
	for (std::size_t i = 0; i < hex.size(); i += 2) {
		bytes += static_cast<char>(std::stoi(hex.substr(i, 2), nullptr, 16));
	}
	return bytes;
}

} // namespace

TEST_CASE("Lo que se mete en un ZIP sale igual, y siempre da los mismos bytes") {
	std::string all;
	for (int i = 0; i < 256; ++i) {
		all += static_cast<char>(i);
	}
	const std::vector<ZipEntry> entries = {{"vacío.txt", ""}, {"carpeta/uno.txt", "hola"}, {"todo.bin", all}, {"largo.txt", std::string(200'000, 'a')}};
	const std::string bytes = writeZip(entries);
	CHECK(bytes == writeZip(entries));
	CHECK(bytes.size() < 2000);
	const auto read = readZip(bytes);
	REQUIRE(read);
	REQUIRE(read->size() == entries.size());
	for (std::size_t i = 0; i < entries.size(); ++i) {
		CHECK((*read)[i].name == entries[i].name);
		CHECK((*read)[i].data == entries[i].data);
	}
	CHECK(readZip(writeZip({}))->empty());
}

TEST_CASE("Se lee un ZIP hecho con otro programa: con carpetas, sin comprimir y con comentario") {
	const auto read = readZip(fromHex(
		"504b0304140000000000000021000000000000000000000000000a0000006d697320636f7361732f504b030414000000000000509d5db462459d08000000080000000f0005006d697320636f7361732f"
		"612e747874555401000074616c206375616c504b030414000000080000509d5dde87d6a7100000003700000005000000622e7478744bcecf2d28cacccd4cc9574826810900504b010214001400000000"
		"00000021000000000000000000000000000a00000000000000000000008001000000006d697320636f7361732f504b0102140014000000000000509d5db462459d08000000080000000f000500000000"
		"00000000008001280000006d697320636f7361732f612e7478745554010000504b0102140014000000080000509d5dde87d6a71000000037000000050000000000000000000000800162000000622e74"
		"7874504b05060000000003000300ad000000950000000400686f6c61"
	));
	REQUIRE(read);
	REQUIRE(read->size() == 2); // la carpeta no cuenta
	CHECK((*read)[0].name == "mis cosas/a.txt");
	CHECK((*read)[0].data == "tal cual");
	CHECK((*read)[1].data == "comprimido comprimido comprimido comprimido comprimido ");
}

TEST_CASE("Un ZIP cortado, cambiado o demasiado grande no se lee, y no rompe nada") {
	const std::string bytes = writeZip({{"uno.txt", "hola, qué tal, hola, qué tal"}, {"dos.txt", "adiós"}});
	for (std::size_t size = 0; size < bytes.size(); ++size) {
		CHECK_FALSE(readZip(bytes.substr(0, size)));
	}
	// Con cualquier byte cambiado, o no se lee o, si no hacía falta, sale lo mismo. El nombre no lleva suma de comprobación.
	for (std::size_t at = 0; at < bytes.size(); ++at) {
		for (const char change : {'\x01', '\x80', '\xFF'}) {
			std::string broken = bytes;
			broken[at] = static_cast<char>(broken[at] ^ change);
			if (const auto read = readZip(broken)) {
				for (const ZipEntry& entry : *read) {
					CHECK((entry.data == "hola, qué tal, hola, qué tal" || entry.data == "adiós"));
				}
			}
		}
	}
	const std::string big = writeZip({{"uno.txt", std::string(5000, 'a')}, {"dos.txt", std::string(5000, 'b')}});
	CHECK(readZip(big, {2, 5000, 10'000}));
	CHECK_FALSE(readZip(big, {1, 5000, 10'000}));
	CHECK_FALSE(readZip(big, {2, 4999, 10'000}));
	CHECK_FALSE(readZip(big, {2, 5000, 9'999}));
}

TEST_CASE("Un paquete va y vuelve con sus laberintos en el mismo orden") {
	const LevelPack pack = createPack(12);
	std::string error;
	const auto read = readPack(writePack(pack), error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->title == "Mis torres");
	CHECK(read->author == "Ana");
	REQUIRE(read->mazes.size() == 12);
	for (std::size_t i = 0; i < pack.mazes.size(); ++i) {
		CHECK(writeBlueprint(read->mazes[i]) == writeBlueprint(pack.mazes[i]));
	}
	CHECK(mazeIdsOf(*read) == mazeIdsOf(pack));
	CHECK(isPack(writePack(pack)));
	CHECK_FALSE(isPack(levelText("uno")));
}

TEST_CASE("Toda la campaña cabe en un paquete") {
	LevelPack pack = createPack(kMostPackMazes);
	const std::string bytes = writePack(pack);
	CHECK(bytes.size() < kLargestPack / 4);
	std::string error;
	const auto read = readPack(bytes, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->mazes.size() == kMostPackMazes);
	CHECK(read->mazes.back().name == pack.mazes.back().name);
	pack.mazes.push_back(pack.mazes.front());
	CHECK(errorOf(writePack(pack)).find("too many") != std::string::npos);
}

TEST_CASE("También vale un ZIP hecho a mano: por orden de nombre, y sin contar lo que no es un laberinto") {
	std::string noName = levelText("");
	std::string error;
	const auto read = readPack(
		writeZip({
			{"mis cosas/10 torre.txt", levelText("Torre")},
			{"mis cosas/2 patio.TXT", levelText("Patio")},
			{"mis cosas/1 sin nombre.txt", noName},
			{"mis cosas/leeme.md", "hola"},
			{"__MACOSX/mis cosas/._2 patio.TXT", "basura"},
			{"mis cosas/foto.png", "basura"},
		}),
		error
	);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->title.empty());
	REQUIRE(read->mazes.size() == 3);
	CHECK(read->mazes[0].name == "1 sin nombre");
	CHECK(read->mazes[1].name == "Patio");
	CHECK(read->mazes[2].name == "Torre");
}

TEST_CASE("El título y el nombre de quien lo ha hecho se limpian") {
	std::string error;
	const auto read = readPack(writeZip({{"pack.txt", "title:   Mis \t torres" + std::string(100, 'x') + "\r\nauthor: Ana  \r\nraro\n"}, {"1.txt", levelText("Uno")}}), error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->title.starts_with("Mis torresxxx"));
	CHECK(read->title.size() == kLongestPackTitle);
	CHECK(read->author == "Ana");
}

TEST_CASE("Un paquete con algo mal dice qué laberinto es") {
	CHECK(errorOf("PK").find("damaged") != std::string::npos);
	CHECK(errorOf(writeZip({{"leeme.md", "hola"}})).find("no levels") != std::string::npos);
	CHECK(errorOf(writeZip({{"1.txt", levelText("Uno")}, {"2 roto.txt", "esto no es un nivel"}})).starts_with("2 roto.txt: "));
	std::string error;
	Blueprint closed = createEmptyBlueprint({3, 1, 3});
	closed.layout.exit = -1;
	CHECK(errorOf(writeZip({{"1.txt", levelText("Uno")}, {"3 sin salida.txt", writeBlueprint(closed)}})).starts_with("3 sin salida.txt: "));
}

TEST_CASE("Los números de los nombres cuentan por su valor") {
	CHECK(isNameBefore("2 b", "10 a"));
	CHECK_FALSE(isNameBefore("10 a", "2 b"));
	CHECK(isNameBefore("Nivel 9", "nivel 10"));
	CHECK(isNameBefore("a", "B"));
	CHECK(isNameBefore("a", "ab"));
	CHECK_FALSE(isNameBefore("007", "7"));
	CHECK_FALSE(isNameBefore("7", "007"));
	CHECK(isNameBefore("99999999999999999999", "100000000000000000000")); // no caben en un número
}

TEST_CASE("Los laberintos de un paquete se abren al terminar el anterior o uno posterior") {
	const std::vector<std::string> ids = {"a", "b", "c", "d"};
	Progress progress;
	CHECK(progress.lastOpenOf({}) == 0);
	CHECK(progress.lastOpenOf(ids) == 0);
	progress.markFinished("a");
	CHECK(progress.lastOpenOf(ids) == 1);
	progress.addResult("c", StarExit, 30);
	CHECK(progress.lastOpenOf(ids) == 3);
	progress.markFinished("d");
	CHECK(progress.lastOpenOf(ids) == 3);
	Progress other; // vale en cualquier dificultad
	other.addResult(recordIdOf("b", Skill::Nightmare), StarExit, 30);
	CHECK(other.lastOpenOf(ids) == 2);
}
