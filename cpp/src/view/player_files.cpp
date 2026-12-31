#include "view/player_files.h"

#include "base/text_file.h"
#include "core/blueprint_text.h"
#include "core/language.h"
#include "core/level_code.h"

#include <SDL3/SDL.h>

#include <algorithm>

namespace meshmaze {

std::string findProgressFile() {
	char* const folder = SDL_GetPrefPath(nullptr, "Mesh Maze");
	if (!folder) {
		return "";
	}
	const std::string path = std::string(folder) + "progress.txt";
	// Antes estaba en español: quien ya había jugado conserva sus estrellas.
	if (!SDL_GetPathInfo(path.c_str(), nullptr)) {
		SDL_RenamePath((std::string(folder) + "progreso.txt").c_str(), path.c_str());
	}
	SDL_free(folder);
	return path;
}

std::string levelFolderOf(const std::string& progressPath) {
	return progressPath.empty() ? "" : folderOf(progressPath) + "levels/";
}

namespace {

std::string bundledFolder() {
	const char* const folder = SDL_GetBasePath(); // la de este programa; acaba en barra
	return (folder ? folder : std::string()) + "levels/";
}

} // namespace

std::string extraLevelFolder() {
	return bundledFolder() + "extra/";
}

bool isBundledLevel(const std::string& path) {
	const auto withPlainBars = [](std::string text) {
		std::replace(text.begin(), text.end(), '\\', '/');
		return text;
	};
	const std::string folder = withPlainBars(bundledFolder());
	return SDL_strncasecmp(withPlainBars(path).c_str(), folder.c_str(), folder.size()) == 0; // Windows no distingue las mayúsculas
}

std::optional<Blueprint> loadLevel(const std::string& path, std::string& error) {
	const std::optional<std::string> text = loadText(path, kLongestLevelText);
	if (!text) {
		error = tr("This file can't be read, or is too big");
		return std::nullopt;
	}
	return readBlueprint(*text, error);
}

bool saveLevel(const Blueprint& blueprint, const std::string& path) {
	return saveText(path, writeBlueprint(blueprint));
}

std::string saveNewLevel(const Blueprint& blueprint, const std::string& folder) {
	if (folder.empty()) {
		return "";
	}
	SDL_CreateDirectory(folder.c_str()); // por si aún no existe, o la han borrado
	const std::string path = findFreePath(folder, makeFileName(blueprint.name));
	return saveLevel(blueprint, path) ? path : "";
}

} // namespace meshmaze
