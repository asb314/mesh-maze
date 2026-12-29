// El juego. La ventana y el bucle principal están en base/program.h.
//
//     mesh_maze                          jugar
//     mesh_maze --test level.txt         probar ese nivel, y cerrar al terminar: así lo abre el editor
//     mesh_maze --test level.txt --fly   lo mismo, con el vuelo guiado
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
#include <string>
#include <utility>

namespace {

using namespace meshmaze;

struct Arguments {
	std::string dataPath;
	std::string videoFolder;
	std::string scriptPath;
	std::string testPath;
	bool isFlying = false;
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
		} else if (name == "--test" && hasValue) {
			arguments.testPath = argv[++i];
		} else if (name == "--fly") {
			arguments.isFlying = true;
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
	ImageLoader images; // antes que la ventana: mientras se abre, se van preparando
	return runProgram({"Mesh Maze", arguments.scriptPath}, [&](SDL_Window* window) {
		auto app = std::make_unique<App>(window, std::move(images), arguments.dataPath, arguments.videoFolder, arguments.isLocal);
		if (!arguments.testPath.empty()) {
			app->startTest(arguments.testPath, arguments.isFlying);
		}
		return app;
	});
}
