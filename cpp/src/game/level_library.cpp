#include "game/level_library.h"

#include "base/text_file.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "view/player_files.h"

#include <SDL3/SDL.h>

#include <algorithm>

namespace meshmaze {

LevelLibrary::LevelLibrary(const std::string& folder, const std::string& extraFolder) : m_folder(folder), m_extraFolder(extraFolder), m_packs(folder, extraFolder) {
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
	addFiles(m_folder);
	addFiles(m_extraFolder);
}

void LevelLibrary::addFiles(const std::string& folder) {
	const auto first = static_cast<std::ptrdiff_t>(m_files.size());
	for (const std::string& path : listFiles(folder)) {
		LevelFile file;
		file.path = path;
		file.isExtra = folder == m_extraFolder;
		if (const auto blueprint = loadLevel(path, file.error)) {
			file.isReadable = true;
			file.blueprint = *blueprint;
			file.id = levelIdOf(*blueprint);
			file.error = findProblem(*blueprint);
		}
		if (file.blueprint.name.empty()) {
			file.blueprint.name = path.substr(folder.size(), path.size() - folder.size() - 4); // el del fichero, sin «.txt»
		}
		m_files.push_back(file);
	}
	std::stable_sort(m_files.begin() + first, m_files.end(), [](const LevelFile& a, const LevelFile& b) {
		return SDL_strcasecmp(a.blueprint.name.c_str(), b.blueprint.name.c_str()) < 0;
	});
}

std::string LevelLibrary::save(const Blueprint& blueprint, const std::string& path) {
	const std::string saved = path.empty() ? saveNewLevel(blueprint, m_folder) : saveLevel(blueprint, path) ? path : "";
	refresh();
	return saved;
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
