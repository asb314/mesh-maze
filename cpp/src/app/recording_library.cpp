#include "app/recording_library.h"

#include "app/text_file.h"
#include "core/blueprint_text.h"

#include <SDL3/SDL.h>

#include <algorithm>

namespace meshmaze {

namespace {

constexpr std::uint64_t kMaxBytes = 24 * 1024 * 1024; // la más larga que se guarda no llega

} // namespace

void RecordingLibrary::refresh() {
	m_files.clear();
	for (const std::string& path : listTexts(m_folder)) {
		SDL_PathInfo info = {};
		SDL_GetPathInfo(path.c_str(), &info);
		m_files.push_back({path, Recording::readHeader(loadText(path, kMaxBytes).value_or("")), info.modify_time});
	}
	std::stable_sort(m_files.begin(), m_files.end(), [](const RecordingFile& a, const RecordingFile& b) { return a.savedAt > b.savedAt; });
}

std::string RecordingLibrary::save(const Recording& recording) {
	if (m_folder.empty()) {
		return "";
	}
	SDL_CreateDirectory(m_folder.c_str());
	std::string name = makeFileName(recording.title);
	if (!name.ends_with(recording.date)) { // el laberinto del día ya la lleva
		name += "-" + recording.date;
	}
	const std::string path = findFreePath(m_folder, name);
	return saveText(path, recording.toText()) ? path : "";
}

std::optional<Recording> RecordingLibrary::load(const std::string& path) const {
	return Recording::fromText(loadText(path, kMaxBytes).value_or(""));
}

void RecordingLibrary::remove(const std::string& path) {
	SDL_RemovePath(path.c_str());
	refresh();
}

const RecordingFile* RecordingLibrary::find(const std::string& path) const {
	const auto found = std::find_if(m_files.begin(), m_files.end(), [&](const RecordingFile& file) { return file.path == path; });
	return found == m_files.end() ? nullptr : &*found;
}

} // namespace meshmaze
