// Los niveles que se mandan en un mensaje, y quién los ha hecho.
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/level.h"
#include "core/level_code.h"

#include <doctest/doctest.h>
#include <zlib.h>

#include <algorithm>

using namespace meshmaze;

namespace {

Blueprint createExample() {
	std::string error;
	Blueprint example = *readBlueprint(kExampleLevel, error);
	example.author = "Ana";
	return example;
}

std::string errorOf(const std::string& text) {
	std::string error;
	CHECK_FALSE(readLevelCode(text, error));
	return error;
}

} // namespace

TEST_CASE("Los niveles de la campaña van y vuelven en un mensaje sin cambiar nada") {
	std::size_t longest = 0;
	for (const Level& level : campaignLevels()) {
		const Blueprint blueprint = createBlueprint(level);
		const std::string code = writeLevelCode(blueprint);
		std::string error;
		const auto read = readLevelCode(code, error);
		REQUIRE_MESSAGE(read, level.id << ": " << error);
		CHECK(writeBlueprint(*read) == writeBlueprint(blueprint));
		longest = std::max(longest, code.size());
	}
	MESSAGE("El más largo ocupa ", longest, " letras");
	CHECK(longest < 8000);
}

TEST_CASE("Da igual lo que le haga al texto un programa de mensajes, si no falta nada") {
	const Blueprint example = createExample();
	const std::string code = writeLevelCode(example);
	CHECK(code.find_first_of(" \n") == std::string::npos);
	std::string wrapped = "Ana dijo:\r\n> Mira este nivel, a ver qué tal: ";
	for (std::size_t i = 0; i < code.size(); ++i) {
		wrapped += code[i];
		wrapped += i % 60 == 59 ? "\r\n> " : "";
	}
	wrapped += " ¡Suerte!\r\n";
	std::string error;
	const auto read = readLevelCode(wrapped, error);
	REQUIRE(read);
	CHECK(*read == example);
	CHECK(read->author == "Ana");
}

TEST_CASE("También se entiende el texto de un fichero") {
	const Blueprint example = createExample();
	std::string error;
	const auto read = readLevelCode("\xEF\xBB\xBF" + writeBlueprint(example), error);
	REQUIRE(read);
	CHECK(*read == example);
}

TEST_CASE("Un texto que no es un nivel, o que ha llegado mal, no se abre, y se dice por qué") {
	const std::string code = writeLevelCode(createExample());
	const std::string isBroken = "The text of the level is incomplete or has changed on the way: copy it whole";
	CHECK(errorOf("") == "There is no level here");
	CHECK(errorOf("Hola, ¿qué tal?") == "There is no level here");
	CHECK(errorOf(code.substr(0, code.size() / 2)) == isBroken);
	CHECK(errorOf(code.substr(0, code.size() / 2) + "]") == isBroken);
	CHECK(errorOf("[MESH-MAZE:]") == isBroken);
	std::string changed = code;
	changed[changed.size() / 2] = changed[changed.size() / 2] == 'A' ? 'B' : 'A';
	CHECK(errorOf(changed) == isBroken);
	CHECK_FALSE(errorOf(std::string(kLevelHeader) + "\nname: Nada\n").empty()); // sin dibujo
	CHECK(errorOf(std::string(kLongestLevelText + 1, 'A')) == "It is too big to be a level");
}

TEST_CASE("Unos pocos bytes no pueden llenar la memoria") {
	const std::string zeros(kLongestLevelText * 40, '\0');
	uLongf size = compressBound(static_cast<uLong>(zeros.size()));
	std::string packed(size, '\0');
	REQUIRE(compress2(reinterpret_cast<Bytef*>(packed.data()), &size, reinterpret_cast<const Bytef*>(zeros.data()), static_cast<uLong>(zeros.size()), 9) == Z_OK);
	packed.resize(size);
	constexpr char kDigits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	std::string code = "[MESH-MAZE:";
	packed.resize((packed.size() + 2) / 3 * 3); // en grupos enteros: lo que sobra detrás no cuenta
	for (std::size_t i = 0; i < packed.size(); i += 3) {
		const auto byte = [&](std::size_t n) { return static_cast<unsigned>(static_cast<unsigned char>(packed[i + n])); };
		const unsigned bits = byte(0) << 16 | byte(1) << 8 | byte(2);
		for (int shift = 18; shift >= 0; shift -= 6) {
			code += kDigits[bits >> shift & 63];
		}
	}
	CHECK(code.size() < 100'000);
	CHECK(errorOf(code + "]") == "The text of the level is incomplete or has changed on the way: copy it whole");
}

TEST_CASE("El nombre de quien lo ha hecho va en el fichero, y no cambia el nivel") {
	Blueprint example = createExample();
	const std::string id = levelIdOf(example);
	CHECK(writeBlueprint(example).find("author: Ana\n") != std::string::npos);
	example.author.clear();
	CHECK(writeBlueprint(example).find("author:") == std::string::npos);
	CHECK(levelIdOf(example) == id);
}

TEST_CASE("Los textos de un nivel de otra persona no pueden ser enormes") {
	const std::string text = std::string(kLevelHeader) + "\nname: " + std::string(5000, 'n') + "\nauthor: " + std::string(5000, 'a') + "\ntip: " + std::string(5000, 't') + "\nfloor 1\n+---+---+\n|S     E|\n+   +---+\n|       |\n+---+---+\n";
	std::string error;
	const auto read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->name.size() == kLongestLevelName);
	CHECK(read->author.size() == 16);
	CHECK(read->tip.size() == kLongestTip);
}
