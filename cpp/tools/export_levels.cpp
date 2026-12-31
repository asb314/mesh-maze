// Hace la carpeta `levels` que va al lado del juego: `mesh_maze_export <carpeta levels> <carpeta packs>`.
//
//     campaign/	los laberintos de la campaña y los de los paquetes, uno por fichero, para verlos con el editor
//     extra/		un ZIP por cada carpeta de `packs`, que es lo que lee el juego
#include "core/blueprint_text.h"
#include "core/level.h"
#include "core/level_pack.h"
#include "core/zip_file.h"

#include <cctype>
#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>

using namespace meshmaze;
namespace fs = std::filesystem;

namespace {

bool writeFile(const fs::path& path, const std::string& bytes) {
	fs::create_directories(path.parent_path());
	std::ofstream file(path, std::ios::binary);
	file << bytes;
	if (file.flush()) {
		return true;
	}
	std::printf("Cannot write %s\n", path.string().c_str());
	return false;
}

bool exportCampaign(const fs::path& folder) {
	const std::vector<Level>& levels = campaignLevels();
	for (int i = 0; i < static_cast<int>(levels.size()); ++i) {
		// Por orden de juego: L08M01-the-castle.txt.
		const std::string number = levels[i].isHidden() ? "secret" : std::format("L{:02}M{:02}", chapterOf(i) + 1, i % kMazesPerChapter + 1);
		if (!writeFile(folder / (number + "-" + makeFileName(levels[i].name) + ".txt"), writeBlueprint(createBlueprint(levels[i])))) {
			return false;
		}
	}
	return true;
}

// Quita las copias de otras veces: si un laberinto cambia de número o de nombre, la suya se quedaría ahí. Lo demás que haya no lo toca.
void removeCopies(const fs::path& folder, const std::string& pack) {
	std::vector<fs::path> copies;
	for (const auto& file : fs::directory_iterator(folder)) {
		const std::string name = file.path().filename().string();
		const std::size_t at = pack.size(); // detrás van un guion, dos cifras y otro guion
		if (name.starts_with(pack + "-") && name.size() > at + 4 && std::isdigit(name[at + 1]) && std::isdigit(name[at + 2]) && name[at + 3] == '-') {
			copies.push_back(file.path());
		}
	}
	for (const fs::path& copy : copies) {
		fs::remove(copy);
	}
}

// Si alguno de sus laberintos no se puede leer o terminar, no sigue: así no llega a nadie.
bool exportPack(const fs::path& source, const fs::path& levels) {
	const std::string name = source.filename().string();
	std::vector<ZipEntry> entries;
	for (const auto& file : fs::directory_iterator(source)) {
		std::ifstream text(file.path(), std::ios::binary);
		entries.push_back({file.path().filename().string(), {std::istreambuf_iterator<char>(text), {}}});
	}
	std::string error;
	const std::optional<LevelPack> pack = readPack(writeZip(entries), error);
	if (!pack) {
		std::printf("%s: %s\n", name.c_str(), error.c_str());
		return false;
	}
	removeCopies(levels / "campaign", name);
	for (std::size_t i = 0; i < pack->mazes.size(); ++i) { // hotel-of-the-dead-01-late-arrival.txt
		if (!writeFile(levels / "campaign" / std::format("{}-{:02}-{}.txt", name, i + 1, makeFileName(pack->mazes[i].name)), writeBlueprint(pack->mazes[i]))) {
			return false;
		}
	}
	return writeFile(levels / "extra" / (name + ".zip"), writePack(*pack));
}

} // namespace

int main(int count, char** arguments) {
	if (count != 3) {
		std::puts("mesh_maze_export <levels folder> <packs folder>");
		return 1;
	}
	const fs::path levels = arguments[1];
	if (!exportCampaign(levels / "campaign")) {
		return 1;
	}
	for (const auto& folder : fs::directory_iterator(arguments[2])) {
		if (folder.is_directory() && !exportPack(folder.path(), levels)) {
			return 1;
		}
	}
	return 0;
}
