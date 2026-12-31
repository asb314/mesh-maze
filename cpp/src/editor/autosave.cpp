#include "editor/autosave.h"

#include "base/text_file.h"

#include <cstdio>

namespace meshmaze {

namespace {

constexpr int kMostCopies = 9; // editores abiertos a la vez, contando las copias que alguien dejó para otro día
constexpr const char* kOriginal = "\n# file: "; // un comentario, en el fichero de un nivel

bool exists(const std::string& path) {
	return SDL_GetPathInfo(path.c_str(), nullptr);
}

} // namespace

Autosave::Autosave(const std::string& folder) : m_folder(folder) {
	if (folder.empty()) {
		return;
	}
	for (int number = 1; number <= kMostCopies && !m_hasLost; ++number) { // primero, si se perdió algo
		m_hasLost = exists(m_folder + "autosave-" + std::to_string(number) + ".txt") && claim(number);
	}
	if (!m_hasLost) {
		leaveLost();
	}
}

Autosave::~Autosave() {
	letGo();
}

bool Autosave::claim(int number) {
	const std::string name = m_folder + "autosave-" + std::to_string(number);
	SDL_IOStream* const lock = SDL_IOFromFile((name + ".lock").c_str(), "wb");
	if (!lock) {
		return false; // la tiene otro
	}
	letGo();
	m_lock = lock;
	m_path = name + ".txt";
	return true;
}

void Autosave::letGo() {
	if (m_lock) {
		SDL_CloseIO(m_lock);
		SDL_RemovePath((m_path.substr(0, m_path.size() - 4) + ".lock").c_str());
	}
	m_lock = nullptr;
	m_path.clear();
}

// Y se coge otra que esté libre.
void Autosave::leaveLost() {
	letGo();
	m_hasLost = false;
	for (int number = 1; number <= kMostCopies && !m_lock; ++number) {
		if (!exists(m_folder + "autosave-" + std::to_string(number) + ".txt")) {
			claim(number);
		}
	}
}

std::string Autosave::originalPath() const {
	const std::string text = loadText(m_path).value_or("");
	const std::size_t start = text.rfind(kOriginal);
	if (start == std::string::npos) {
		return "";
	}
	const std::size_t from = start + std::string(kOriginal).size();
	return text.substr(from, text.find('\n', from) - from);
}

std::string Autosave::time() const {
	SDL_PathInfo info;
	SDL_DateTime date;
	if (!SDL_GetPathInfo(m_path.c_str(), &info) || !SDL_TimeToDateTime(info.modify_time, &date, true)) {
		return "";
	}
	char text[32];
	std::snprintf(text, sizeof(text), "%04d-%02d-%02d %02d:%02d", date.year, date.month, date.day, date.hour, date.minute);
	return text;
}

void Autosave::write(const std::string& level, const std::string& originalPath) {
	if (!m_path.empty() && !m_hasLost) {
		saveText(m_path, level + (originalPath.empty() ? "" : kOriginal + originalPath + "\n"));
	}
}

void Autosave::clear() {
	if (!m_path.empty() && !m_hasLost) {
		SDL_RemovePath(m_path.c_str());
	}
}

} // namespace meshmaze
