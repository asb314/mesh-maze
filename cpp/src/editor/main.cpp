// El editor de niveles. La ventana y el bucle principal están en base/program.h.
//
//     mesh_maze_editor                          empezar un nivel nuevo
//     mesh_maze_editor level.txt                editar ese; también vale soltarlo encima del programa, o de su ventana
//     mesh_maze_editor --data progress.txt      usar los ajustes de ese progreso, y los niveles que están a su lado
//     mesh_maze_editor --script script.txt      probarlo con un guion (ver base/script.h)
#include "base/program.h"
#include "editor/editor_app.h"
#include "view/player_files.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <memory>
#include <string>
#include <utility>

int main(int argc, char* argv[]) {
	using namespace meshmaze;
	std::string dataPath;
	std::string scriptPath;
	std::string levelPath;
	for (int i = 1; i < argc; ++i) {
		const std::string word = argv[i];
		if (word == "--data" && i + 1 < argc) {
			dataPath = argv[++i];
		} else if (word == "--script" && i + 1 < argc) {
			scriptPath = argv[++i];
		} else {
			levelPath = word;
		}
	}
	if (dataPath.empty() && scriptPath.empty()) { // un guion no toca lo de verdad, salvo que se le diga
		dataPath = findProgressFile();
	}
	ImageLoader images; // antes que la ventana: mientras se abre, se van preparando
	return runProgram({EditorApp::kTitle, scriptPath}, [&](SDL_Window* window) { return std::make_unique<EditorApp>(window, std::move(images), dataPath, levelPath); });
}
