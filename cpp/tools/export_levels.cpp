// Escribe los laberintos de la campaña en una carpeta, uno por fichero, para verlos con el editor: `mesh_maze_export <carpeta>`.
#include "core/blueprint_text.h"
#include "core/level.h"

#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>

using namespace meshmaze;

int main(int count, char** arguments) {
	if (count != 2) {
		std::puts("mesh_maze_export <folder>");
		return 1;
	}
	const std::filesystem::path folder = arguments[1];
	std::filesystem::create_directories(folder);
	const std::vector<Level>& levels = campaignLevels();
	for (int i = 0; i < static_cast<int>(levels.size()); ++i) {
		// Por orden de juego: L08M01-the-castle.txt.
		const std::string number = levels[i].isHidden() ? "secret" : std::format("L{:02}M{:02}", chapterOf(i) + 1, i % kMazesPerChapter + 1);
		std::ofstream file(folder / (number + "-" + makeFileName(levels[i].name) + ".txt"), std::ios::binary);
		file << writeBlueprint(createBlueprint(levels[i]));
		if (!file.flush()) {
			std::printf("Cannot write %s\n", levels[i].name.c_str());
			return 1;
		}
	}
	return 0;
}
