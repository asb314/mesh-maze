#include "app/level_library.h"

#include "app/text_file.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"

#include <SDL3/SDL.h>

#include <algorithm>

namespace meshmaze {

LevelLibrary::LevelLibrary(const std::string& folder) : m_folder(folder), m_packs(folder) {
	if (m_folder.empty()) {
		return;
	}
	if (!SDL_GetPathInfo(m_folder.c_str(), nullptr)) {
		SDL_CreateDirectory(m_folder.c_str());
		saveText(m_folder + "example.txt", kExampleLevel);
	}
	refresh();
}

void LevelLibrary::refresh() {
	m_packs.refresh();
	m_files.clear();
	for (const std::string& path : listFiles(m_folder)) {
		LevelFile file;
		file.path = path;
		const std::string text = loadText(file.path).value_or("");
		if (const auto blueprint = readBlueprint(text, file.error)) {
			file.isReadable = true;
			file.blueprint = *blueprint;
			file.id = levelIdOf(*blueprint);
			file.error = findProblem(*blueprint);
		}
		if (file.blueprint.name.empty()) {
			file.blueprint.name = path.substr(m_folder.size(), path.size() - m_folder.size() - 4); // el del fichero, sin «.txt»
		}
		m_files.push_back(file);
	}
	std::stable_sort(m_files.begin(), m_files.end(), [](const LevelFile& a, const LevelFile& b) {
		return SDL_strcasecmp(a.blueprint.name.c_str(), b.blueprint.name.c_str()) < 0;
	});
}

std::string LevelLibrary::save(const Blueprint& blueprint, const std::string& path) {
	if (m_folder.empty() && path.empty()) {
		return "";
	}
	const std::string target = path.empty() ? findFreePath(m_folder, makeFileName(blueprint.name)) : path;
	if (path.empty()) {
		SDL_CreateDirectory(m_folder.c_str()); // por si la han borrado con el juego abierto
	}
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

const LevelFile* LevelLibrary::findSame(const Blueprint& blueprint) const {
	const std::string id = levelIdOf(blueprint);
	const auto found = std::find_if(m_files.begin(), m_files.end(), [&](const LevelFile& file) { return file.id == id; });
	return found == m_files.end() ? nullptr : &*found;
}

} // namespace meshmaze
