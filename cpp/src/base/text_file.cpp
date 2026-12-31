#include "base/text_file.h"

#include <SDL3/SDL.h>

#include <memory>

namespace meshmaze {

std::optional<std::string> loadText(const std::string& path, std::uint64_t maxBytes) {
	SDL_PathInfo info;
	if (!SDL_GetPathInfo(path.c_str(), &info) || info.type != SDL_PATHTYPE_FILE || info.size > maxBytes) {
		return std::nullopt;
	}
	std::size_t size = 0;
	void* data = SDL_LoadFile(path.c_str(), &size);
	if (!data) {
		return std::nullopt;
	}
	const std::string text(static_cast<const char*>(data), size);
	SDL_free(data);
	return text;
}

bool saveText(const std::string& path, const std::string& text) {
	const std::string temporary = path + ".tmp";
	if (!SDL_SaveFile(temporary.c_str(), text.data(), text.size()) || !SDL_RenamePath(temporary.c_str(), path.c_str())) {
		SDL_Log("Cannot save %s: %s", path.c_str(), SDL_GetError());
		return false;
	}
	return true;
}

bool saveBytes(const std::string& path, const std::vector<std::uint8_t>& bytes) {
	if (bytes.empty() || !SDL_SaveFile(path.c_str(), bytes.data(), bytes.size())) {
		SDL_Log("Cannot save %s: %s", path.c_str(), SDL_GetError());
		return false;
	}
	return true;
}

std::string folderOf(const std::string& path) {
	const std::size_t slash = path.find_last_of("/\\");
	return slash == std::string::npos ? "" : path.substr(0, slash + 1);
}

std::vector<std::string> listFiles(const std::string& folder, const std::string& ending) {
	std::vector<std::string> paths;
	int count = 0;
	const std::unique_ptr<char*, decltype(&SDL_free)> names(
		folder.empty() ? nullptr : SDL_GlobDirectory(folder.c_str(), ("*" + ending).c_str(), SDL_GLOB_CASEINSENSITIVE, &count),
		SDL_free
	);
	for (int i = 0; names && i < count; ++i) {
		const std::string name = names.get()[i];
		if (name.find_first_of("/\\") == std::string::npos) {
			paths.push_back(folder + name);
		}
	}
	return paths;
}

std::string findFreePath(const std::string& folder, const std::string& name, const std::string& ending) {
	std::string path = folder + name + ending;
	for (int copy = 2; SDL_GetPathInfo(path.c_str(), nullptr); ++copy) {
		path = folder + name + "-" + std::to_string(copy) + ending;
	}
	return path;
}

void openFolder(const std::string& folder) {
	if (folder.empty()) {
		return;
	}
	SDL_CreateDirectory(folder.c_str()); // puede que aún no se haya guardado nada
	// En una dirección web, los espacios y las letras con acento van en hexadecimal.
	std::string address = "file:///";
	for (const char letter : folder) {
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
		SDL_Log("Cannot open the folder: %s", SDL_GetError());
	}
}

} // namespace meshmaze
