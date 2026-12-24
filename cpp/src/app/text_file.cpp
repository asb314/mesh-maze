#include "app/text_file.h"

#include <SDL3/SDL.h>

namespace meshmaze {

namespace {

constexpr Uint64 kMaxBytes = 1024 * 1024;

} // namespace

std::optional<std::string> loadText(const std::string& path) {
	SDL_PathInfo info;
	if (!SDL_GetPathInfo(path.c_str(), &info) || info.type != SDL_PATHTYPE_FILE || info.size > kMaxBytes) {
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
		SDL_Log("No se ha podido guardar %s: %s", path.c_str(), SDL_GetError());
		return false;
	}
	return true;
}

} // namespace meshmaze
