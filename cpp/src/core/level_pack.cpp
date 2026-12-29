#include "core/level_pack.h"

#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/language.h"
#include "core/letters.h"
#include "core/zip_file.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace meshmaze {

namespace {

constexpr const char* kPackHeader = "mesh-maze pack 1";
constexpr const char* kPackFile = "pack.txt";

std::string lowered(std::string text) {
	std::transform(text.begin(), text.end(), text.begin(), [](unsigned char letter) { return static_cast<char>(std::tolower(letter)); });
	return text;
}

std::string lastPartOf(const std::string& name) { // sin las carpetas
	return name.substr(name.find_last_of('/') + 1);
}

// Ni lo que no es texto, ni los ficheros ocultos que añaden algunos ordenadores.
bool isMazeName(const std::string& name) {
	const std::string file = lowered(lastPartOf(name));
	return file.ends_with(".txt") && !file.starts_with('.') && file != kPackFile;
}

// `title: Mis torres`. Lo que no entiende se lo salta.
void readTitles(const std::string& text, LevelPack& pack) {
	std::istringstream lines(text);
	for (std::string line; std::getline(lines, line);) {
		const std::size_t colon = line.find(':');
		if (colon == std::string::npos) {
			continue;
		}
		const std::string value = line.substr(colon + 1);
		if (line.starts_with("title:")) {
			pack.title = cleanName(value, kLongestPackTitle);
		} else if (line.starts_with("author:")) {
			pack.author = cleanName(value);
		}
	}
}

} // namespace

std::string writePack(const LevelPack& pack) {
	std::vector<ZipEntry> entries = {{kPackFile, std::string(kPackHeader) + "\ntitle: " + pack.title + "\nauthor: " + pack.author + "\n"}};
	const std::size_t digits = pack.mazes.size() >= 100 ? 3 : 2; // que el explorador también los ponga en orden
	for (std::size_t i = 0; i < pack.mazes.size(); ++i) {
		std::string number = std::to_string(i + 1);
		number.insert(0, digits - std::min(digits, number.size()), '0');
		entries.push_back({number + " " + makeFileName(pack.mazes[i].name) + ".txt", writeBlueprint(pack.mazes[i])});
	}
	return writeZip(entries);
}

bool isPack(const std::string& bytes) {
	return bytes.starts_with("PK");
}

std::optional<LevelPack> readPack(const std::string& bytes, std::string& error) {
	const auto entries = bytes.size() > kLargestPack ? std::nullopt : readZip(bytes);
	if (!entries) {
		error = tr("The pack is damaged, too big or has a password");
		return std::nullopt;
	}
	LevelPack pack;
	std::vector<const ZipEntry*> mazes;
	for (const ZipEntry& entry : *entries) {
		if (isMazeName(entry.name)) {
			mazes.push_back(&entry);
		} else if (lowered(lastPartOf(entry.name)) == kPackFile) {
			readTitles(entry.data, pack);
		}
	}
	if (mazes.empty()) {
		error = tr("There are no levels in this pack");
		return std::nullopt;
	}
	if (mazes.size() > kMostPackMazes) {
		error = tr("There are too many levels in this pack: {} at most", kMostPackMazes);
		return std::nullopt;
	}
	std::stable_sort(mazes.begin(), mazes.end(), [](const ZipEntry* a, const ZipEntry* b) { return isNameBefore(a->name, b->name); });
	for (const ZipEntry* entry : mazes) {
		const std::string file = lastPartOf(entry->name);
		std::string problem;
		std::optional<Blueprint> maze = readBlueprint(entry->data, problem);
		if (maze) {
			problem = findProblem(*maze);
		}
		if (!problem.empty()) {
			error = file + ": " + problem;
			return std::nullopt;
		}
		if (maze->name.empty()) {
			maze->name = file.substr(0, file.size() - 4);
		}
		pack.mazes.push_back(*maze);
	}
	return pack;
}

bool isNameBefore(const std::string& a, const std::string& b) {
	const auto isDigit = [](char letter) { return letter >= '0' && letter <= '9'; };
	// El número que empieza ahí, sin los ceros de delante, y dónde acaba.
	const auto numberAt = [&](const std::string& text, std::size_t& at) {
		while (at < text.size() && text[at] == '0') {
			++at;
		}
		const std::size_t from = at;
		while (at < text.size() && isDigit(text[at])) {
			++at;
		}
		return text.substr(from, at - from);
	};
	std::size_t i = 0;
	std::size_t j = 0;
	while (i < a.size() && j < b.size()) {
		if (isDigit(a[i]) && isDigit(b[j])) {
			const std::string first = numberAt(a, i);
			const std::string second = numberAt(b, j);
			if (first != second) {
				return first.size() != second.size() ? first.size() < second.size() : first < second;
			}
			continue;
		}
		const int left = std::tolower(static_cast<unsigned char>(a[i++]));
		const int right = std::tolower(static_cast<unsigned char>(b[j++]));
		if (left != right) {
			return left < right;
		}
	}
	return a.size() - i < b.size() - j;
}

std::vector<std::string> mazeIdsOf(const LevelPack& pack) {
	std::vector<std::string> ids;
	std::transform(pack.mazes.begin(), pack.mazes.end(), std::back_inserter(ids), levelIdOf);
	return ids;
}

} // namespace meshmaze
