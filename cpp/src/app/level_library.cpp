#include "app/level_library.h"

#include "app/text_file.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <memory>

namespace meshmaze {

LevelLibrary::LevelLibrary(const std::string& folder) : m_folder(folder) {
	if (m_folder.empty()) {
		return;
	}
	if (!SDL_GetPathInfo(m_folder.c_str(), nullptr)) {
		SDL_CreateDirectory(m_folder.c_str());
		saveText(m_folder + "ejemplo.txt", kExampleLevel);
	}
	refresh();
}

void LevelLibrary::refresh() {
	m_files.clear();
	if (m_folder.empty()) {
		return;
	}
	int count = 0;
	const std::unique_ptr<char*, decltype(&SDL_free)> names(
		SDL_GlobDirectory(m_folder.c_str(), "*.txt", SDL_GLOB_CASEINSENSITIVE, &count),
		SDL_free
	);
	for (int i = 0; names && i < count; ++i) {
		const std::string name = names.get()[i];
		if (name.find_first_of("/\\") != std::string::npos) {
			continue; // está en otra carpeta de dentro
		}
		LevelFile file;
		file.path = m_folder + name;
		const std::string text = loadText(file.path).value_or("");
		if (const auto blueprint = readBlueprint(text, file.error)) {
			file.isReadable = true;
			file.blueprint = *blueprint;
			file.id = levelIdOf(*blueprint);
			for (const Problem& problem : checkBlueprint(*blueprint)) {
				if (problem.isSerious && file.error.empty()) {
					file.error = problem.text;
				}
			}
		}
		if (file.blueprint.name.empty()) {
			file.blueprint.name = name.substr(0, name.size() - 4);
		}
		m_files.push_back(file);
	}
	std::stable_sort(m_files.begin(), m_files.end(), [](const LevelFile& a, const LevelFile& b) {
		return SDL_strcasecmp(a.blueprint.name.c_str(), b.blueprint.name.c_str()) < 0;
	});
}

std::string LevelLibrary::save(const Blueprint& blueprint, const std::string& path) {
	if (m_folder.empty()) {
		return "";
	}
	std::string target = path;
	if (target.empty()) {
		const std::string name = makeFileName(blueprint.name);
		target = m_folder + name + ".txt";
		for (int copy = 2; SDL_GetPathInfo(target.c_str(), nullptr); ++copy) {
			target = m_folder + name + "-" + std::to_string(copy) + ".txt";
		}
	}
	SDL_CreateDirectory(m_folder.c_str()); // por si la han borrado con el juego abierto
	if (!saveText(target, writeBlueprint(blueprint))) {
		return "";
	}
	refresh();
	return target;
}

bool LevelLibrary::remove(const std::string& path) {
	const bool isDone = SDL_RemovePath(path.c_str());
	refresh();
	return isDone;
}

const LevelFile* LevelLibrary::find(const std::string& path) const {
	const auto found = std::find_if(m_files.begin(), m_files.end(), [&](const LevelFile& file) { return file.path == path; });
	return found == m_files.end() ? nullptr : &*found;
}

void LevelLibrary::openFolder() const {
	if (m_folder.empty()) {
		return;
	}
	// En una dirección web, los espacios y las letras con acento van en hexadecimal.
	std::string address = "file:///";
	for (const char letter : m_folder) {
		const auto code = static_cast<unsigned char>(letter);
		if (SDL_isalnum(code) || SDL_strchr("/:._-", letter)) {
			address += letter;
		} else if (letter == '\\') {
			address += '/';
		} else {
			char hex[4];
			SDL_snprintf(hex, sizeof(hex), "%%%02X", code);
			address += hex;
		}
	}
	if (!SDL_OpenURL(address.c_str())) {
		SDL_Log("No se ha podido abrir la carpeta: %s", SDL_GetError());
	}
}

} // namespace meshmaze
