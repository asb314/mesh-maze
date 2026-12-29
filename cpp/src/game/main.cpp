// El juego. La ventana y el bucle principal están en base/program.h.
//
//     mesh_maze                          jugar
//     mesh_maze --edit                   empezar en el editor, con un nivel nuevo
//     mesh_maze --edit level.txt         editar ese fichero, y cerrar al terminar; si no existe, lo crea
//     mesh_maze --data progress.txt      guardar el progreso en ese fichero, y lo demás, también los vídeos, a su lado
//     mesh_maze --script script.txt      probar el juego con un guion (ver base/script.h)
//     mesh_maze --local                  jugar en compañía solo dentro de este ordenador, con dos ventanas: así no pregunta el cortafuegos
#include "base/program.h"
#include "base/text_file.h"
#include "game/app.h"
#include "view/player_files.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <memory>
#include <optional>
#include <string>

namespace {

using namespace meshmaze;

struct Arguments {
	std::string dataPath;
	std::string videoFolder;
	std::string scriptPath;
	std::optional<std::string> editedPath; // vacío, un nivel nuevo
	bool isLocal = false;
};

Arguments readArguments(int argc, char* argv[]) {
	Arguments arguments;
	for (int i = 1; i < argc; ++i) {
		const std::string name = argv[i];
		const bool hasValue = i + 1 < argc;
		if (name == "--data" && hasValue) {
			arguments.dataPath = argv[++i];
		} else if (name == "--script" && hasValue) {
			arguments.scriptPath = argv[++i];
		} else if (name == "--edit") {
			const bool hasFile = hasValue && std::string(argv[i + 1]).rfind("--", 0) != 0;
			arguments.editedPath = hasFile ? argv[++i] : "";
		} else if (name == "--local") {
			arguments.isLocal = true;
		}
	}
	// Un guion no toca el progreso de verdad: solo guarda si se le dice dónde.
	if (arguments.dataPath.empty() && arguments.scriptPath.empty()) {
		arguments.dataPath = findProgressFile();
		if (const char* videos = SDL_GetUserFolder(SDL_FOLDER_VIDEOS)) { // donde los busca todo el mundo
			arguments.videoFolder = std::string(videos) + "Mesh Maze/";
		}
	}
	if (arguments.videoFolder.empty()) {
		arguments.videoFolder = folderOf(arguments.dataPath) + "videos/";
	}
	return arguments;
}

} // namespace

int main(int argc, char* argv[]) {
	const Arguments arguments = readArguments(argc, argv);
	return runProgram({"Mesh Maze", arguments.scriptPath}, [&](SDL_Window* window) {
		auto app = std::make_unique<App>(window, arguments.dataPath, arguments.videoFolder, arguments.isLocal);
		if (arguments.editedPath) {
			app->startInEditor(*arguments.editedPath);
		}
		return app;
	});
}
