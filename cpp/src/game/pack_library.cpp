#include "game/pack_library.h"

#include "base/text_file.h"
#include "core/blueprint_text.h"

#include <SDL3/SDL.h>

#include <algorithm>

namespace meshmaze {

namespace {

constexpr const char* kEnding = ".zip";

} // namespace

void PackLibrary::refresh() {
	std::vector<PackFile> files;
	for (const std::string& path : listFiles(m_folder, kEnding)) {
		SDL_PathInfo info = {};
		SDL_GetPathInfo(path.c_str(), &info);
		if (const PackFile* known = find(path); known && known->changedAt == info.modify_time && known->size == info.size) {
			files.push_back(*known);
			continue;
		}
		PackFile file{.path = path, .changedAt = info.modify_time, .size = info.size};
		file.pack = readPack(loadText(path, kLargestPack).value_or(""), file.error);
		if (file.pack) {
			file.mazeIds = mazeIdsOf(*file.pack);
			if (file.pack->title.empty()) {
				file.pack->title = path.substr(m_folder.size(), path.size() - m_folder.size() - 4); // el del fichero, sin «.zip»
			}
		}
		files.push_back(file);
	}
	const auto titleOf = [](const PackFile& file) { return file.pack ? file.pack->title : file.path; };
	std::stable_sort(files.begin(), files.end(), [&](const PackFile& a, const PackFile& b) {
		return SDL_strcasecmp(titleOf(a).c_str(), titleOf(b).c_str()) < 0;
	});
	m_files = files;
}

std::string PackLibrary::save(const LevelPack& pack, const std::string& path) {
	if (m_folder.empty()) {
		return "";
	}
	const std::string target = path.empty() ? findFreePath(m_folder, makeFileName(pack.title), kEnding) : path;
	SDL_CreateDirectory(m_folder.c_str()); // por si la han borrado con el juego abierto
	if (!saveText(target, writePack(pack))) {
		return "";
	}
	std::erase_if(m_files, [&](const PackFile& file) { return file.path == target; }); // que se vuelva a leer seguro
	refresh();
	return target;
}

bool PackLibrary::remove(const std::string& path) {
	const bool isDone = SDL_RemovePath(path.c_str());
	refresh();
	return isDone;
}

const PackFile* PackLibrary::find(const std::string& path) const {
	const auto found = std::find_if(m_files.begin(), m_files.end(), [&](const PackFile& file) { return file.path == path; });
	return found == m_files.end() ? nullptr : &*found;
}

const PackFile* PackLibrary::findSame(const LevelPack& pack) const {
	const std::vector<std::string> ids = mazeIdsOf(pack);
	const auto found = std::find_if(m_files.begin(), m_files.end(), [&](const PackFile& file) { return file.mazeIds == ids; });
	return found == m_files.end() ? nullptr : &*found;
}

const PackFile* PackLibrary::findWith(const std::string& mazeId) const {
	const auto found = std::find_if(m_files.begin(), m_files.end(), [&](const PackFile& file) {
		return std::find(file.mazeIds.begin(), file.mazeIds.end(), mazeId) != file.mazeIds.end();
	});
	return found == m_files.end() ? nullptr : &*found;
}

} // namespace meshmaze
