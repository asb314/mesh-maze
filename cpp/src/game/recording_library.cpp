#include "game/recording_library.h"

#include "base/text_file.h"
#include "core/blueprint_text.h"

#include <SDL3/SDL.h>

#include <algorithm>

namespace meshmaze {

void RecordingLibrary::refresh() {
	m_files.clear();
	for (const std::string& path : listFiles(m_folder)) {
		SDL_PathInfo info = {};
		SDL_GetPathInfo(path.c_str(), &info);
		m_files.push_back({path, Recording::readHeader(loadText(path, kMaxSavedBytes).value_or("")), info.modify_time});
	}
	std::stable_sort(m_files.begin(), m_files.end(), [](const RecordingFile& a, const RecordingFile& b) { return a.savedAt > b.savedAt; });
}

bool RecordingLibrary::isEmpty() const {
	return listFiles(m_folder).empty();
}

std::string RecordingLibrary::save(const Recording& recording, std::string name) {
	if (m_folder.empty()) {
		return "";
	}
	SDL_CreateDirectory(m_folder.c_str());
	if (name.empty()) {
		name = makeFileName(recording.title);
		if (!name.ends_with(recording.date)) { // el laberinto del día ya la lleva
			name += "-" + recording.date;
		}
	}
	const std::string path = findFreePath(m_folder, name);
	return saveText(path, recording.toText()) ? path : "";
}

std::optional<Recording> RecordingLibrary::load(const std::string& path) const {
	return Recording::fromText(loadText(path, kMaxSavedBytes).value_or(""));
}

void RecordingLibrary::remove(const std::string& path) {
	SDL_RemovePath(path.c_str());
	refresh();
}

void RecordingLibrary::markUnreadable(const std::string& path) {
	for (RecordingFile& file : m_files) {
		if (file.path == path) {
			file.header.reset();
		}
	}
}

const RecordingFile* RecordingLibrary::find(const std::string& path) const {
	const auto found = std::find_if(m_files.begin(), m_files.end(), [&](const RecordingFile& file) { return file.path == path; });
	return found == m_files.end() ? nullptr : &*found;
}

} // namespace meshmaze
