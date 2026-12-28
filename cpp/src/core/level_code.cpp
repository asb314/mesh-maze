#include "core/level_code.h"

#include "core/blueprint_text.h"
#include "core/language.h"

#include <zlib.h>

#include <cstdint>
#include <sstream>
#include <string_view>

namespace meshmaze {

namespace {

constexpr std::string_view kStart = "[MESH-MAZE:";
constexpr char kEnd = ']';
constexpr std::string_view kDigits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; // base64, la de siempre

// La leyenda de cada fichero son comentarios: al guardar el nivel se vuelve a escribir.
std::string withoutComments(const std::string& text) {
	std::istringstream lines(text);
	std::string kept;
	for (std::string line; std::getline(lines, line);) {
		if (!line.starts_with('#')) {
			kept += line + '\n';
		}
	}
	return kept;
}

std::string pack(const std::string& text) {
	uLongf size = compressBound(static_cast<uLong>(text.size()));
	std::string packed(size, '\0');
	compress2(reinterpret_cast<Bytef*>(packed.data()), &size, reinterpret_cast<const Bytef*>(text.data()), static_cast<uLong>(text.size()), Z_BEST_COMPRESSION);
	packed.resize(size);
	return packed;
}

// Nada, si falta un trozo o ha cambiado alguna letra (lleva una suma de comprobación), o si ocupa más de la cuenta: unos pocos bytes
// podrían dar gigas.
std::optional<std::string> unpack(const std::string& packed) {
	std::string text(kLongestLevelText, '\0');
	auto size = static_cast<uLongf>(text.size());
	if (uncompress(reinterpret_cast<Bytef*>(text.data()), &size, reinterpret_cast<const Bytef*>(packed.data()), static_cast<uLong>(packed.size())) != Z_OK) {
		return std::nullopt;
	}
	text.resize(size);
	return text;
}

// De tres bytes salen cuatro letras.
std::string toLetters(const std::string& bytes) {
	std::string letters;
	std::uint32_t bits = 0;
	int count = 0;
	const auto takeSix = [&] {
		count -= 6;
		letters += kDigits[(bits >> count) & 63];
	};
	for (const char byte : bytes) {
		bits = bits << 8 | static_cast<unsigned char>(byte);
		count += 8;
		while (count >= 6) {
			takeSix();
		}
	}
	if (count > 0) { // los que sobran, rellenando con ceros
		bits <<= 6 - count;
		count = 6;
		takeSix();
	}
	return letters;
}

// Se salta lo que no sea una de esas letras: los saltos de línea, o los «>» de un correo contestado.
std::string fromLetters(std::string_view letters) {
	std::string bytes;
	std::uint32_t bits = 0;
	int count = 0;
	for (const char letter : letters) {
		const std::size_t digit = kDigits.find(letter);
		if (digit == std::string_view::npos) {
			continue;
		}
		bits = bits << 6 | static_cast<std::uint32_t>(digit);
		count += 6;
		if (count >= 8) {
			count -= 8;
			bytes += static_cast<char>(bits >> count & 255);
		}
	}
	return bytes;
}

} // namespace

std::string writeLevelCode(const Blueprint& blueprint) {
	return std::string(kStart) + toLetters(pack(withoutComments(writeBlueprint(blueprint)))) + kEnd;
}

std::optional<Blueprint> readLevelCode(const std::string& text, std::string& error) {
	if (text.size() > kLongestLevelText) {
		error = tr("It is too big to be a level");
		return std::nullopt;
	}
	if (const std::size_t start = text.find(kStart); start != std::string::npos) {
		const std::size_t from = start + kStart.size();
		const std::size_t end = text.find(kEnd, from);
		const std::optional<std::string> level = end == std::string::npos ? std::nullopt : unpack(fromLetters(std::string_view(text).substr(from, end - from)));
		if (!level) {
			error = tr("The text of the level is incomplete or has changed on the way: copy it whole");
			return std::nullopt;
		}
		return readBlueprint(*level, error);
	}
	const std::size_t header = text.find(kLevelHeader);
	if (header == std::string::npos) {
		error = tr("There is no level here");
		return std::nullopt;
	}
	return readBlueprint(text.substr(header), error);
}

} // namespace meshmaze
