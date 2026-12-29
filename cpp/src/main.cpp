// Punto de entrada: abre la ventana y repite, sesenta veces por segundo o las que dé la pantalla:
// leer el teclado, el ratón y el mando, avanzar el juego y dibujar.
//
//     mesh_maze                          jugar
//     mesh_maze --edit                   empezar en el editor, con un nivel nuevo
//     mesh_maze --edit level.txt         editar ese fichero, y cerrar al terminar; si no existe, lo crea
//     mesh_maze --data progress.txt      guardar el progreso en ese fichero, y lo demás, también los vídeos, a su lado
//     mesh_maze --script script.txt      probar el juego con un guion (ver app/script.h)
//     mesh_maze --local                  jugar en compañía solo dentro de este ordenador, con dos ventanas: así no pregunta el cortafuegos
#include "app/app.h"
#include "app/script.h"
#include "app/text_file.h"
#include "render/gl.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <algorithm>
#include <cstdio>
#include <exception>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#ifdef _WIN32
// En un portátil con dos tarjetas gráficas, los controladores miran estas variables y le dan al juego la potente. Sin ellas le toca la del
// procesador, que en los laberintos grandes no llega a sesenta fotogramas por segundo.
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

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
		if (char* folder = SDL_GetPrefPath(nullptr, "Mesh Maze")) { // en Windows, dentro de %APPDATA%
			arguments.dataPath = std::string(folder) + "progress.txt";
			// Antes estaba en español: quien ya había jugado conserva sus estrellas.
			if (!SDL_GetPathInfo(arguments.dataPath.c_str(), nullptr)) {
				SDL_RenamePath((std::string(folder) + "progreso.txt").c_str(), arguments.dataPath.c_str());
			}
			SDL_free(folder);
		}
		if (const char* videos = SDL_GetUserFolder(SDL_FOLDER_VIDEOS)) { // donde los busca todo el mundo
			arguments.videoFolder = std::string(videos) + "Mesh Maze/";
		}
	}
	if (arguments.videoFolder.empty()) {
		arguments.videoFolder = folderOf(arguments.dataPath) + "videos/";
	}
	return arguments;
}

[[noreturn]] void fail(const std::string& message) {
	throw std::runtime_error(message + ": " + SDL_GetError());
}

// Guarda lo que hay en la ventana. OpenGL da las filas de abajo arriba, y por eso se le da la vuelta.
void saveShot(SDL_Window* window, const std::string& path) {
	int width = 0;
	int height = 0;
	SDL_GetWindowSizeInPixels(window, &width, &height);
	SDL_Surface* image = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32);
	glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, image->pixels);
	SDL_FlipSurface(image, SDL_FLIP_VERTICAL);
	if (!SDL_SaveBMP(image, path.c_str())) {
		SDL_Log("Cannot save %s: %s", path.c_str(), SDL_GetError());
	}
	SDL_DestroySurface(image);
}

// Espera lo que falte para el próximo fotograma. `next` es cuándo toca, y lo lleva quien llama.
void waitForFrame(Uint64& next, double frameSeconds) {
	const Uint64 now = SDL_GetTicksNS();
	next = std::max(next + static_cast<Uint64>(frameSeconds * 1e9), now);
	SDL_DelayPrecise(next - now);
}

void runGame(SDL_Window* window, const Arguments& arguments) {
	App app(window, arguments.dataPath, arguments.videoFolder, arguments.isLocal);
	if (arguments.editedPath) {
		app.startInEditor(*arguments.editedPath);
	}
	Uint64 next = 0;
	Uint64 previous = SDL_GetTicksNS();
	while (app.isRunning()) {
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			app.handleEvent(event);
		}
		const Uint64 now = SDL_GetTicksNS();
		// Tras un parón (mover la ventana, por ejemplo) no se intenta recuperar todo el tiempo de golpe.
		app.update(std::min(0.1, static_cast<double>(now - previous) / 1e9));
		previous = now;
		app.draw();
		SDL_GL_SwapWindow(window); // enseña lo dibujado y, si se ha elegido, espera al siguiente refresco de la pantalla
		if (app.frameLimit() > 0) {
			waitForFrame(next, 1.0 / app.frameLimit());
		}
		if ((SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) && !app.isMakingVideo()) {
			SDL_Delay(50); // minimizada no hay refresco al que esperar: así no gasta procesador
		}
	}
	app.rememberWindow();
	app.save();
}

void runScript(SDL_Window* window, const Arguments& arguments) {
	constexpr double kFrameSeconds = 1.0 / 60; // tiempo fijo: el guion da siempre el mismo resultado
	const std::optional<std::string> commands = loadText(arguments.scriptPath);
	if (!commands) {
		fail("Cannot read " + arguments.scriptPath);
	}
	App app(window, arguments.dataPath, arguments.videoFolder, arguments.isLocal);
	if (arguments.editedPath) {
		app.startInEditor(*arguments.editedPath);
	}
	Script script(*commands);
	const Script::Actions actions = {
		[&](const std::string& path) { saveShot(window, path); },
		[&] { std::puts(app.describe().c_str()); },
		[&](int width, int height) {
			SDL_SetWindowSize(window, width, height);
			SDL_SyncWindow(window);
		},
	};
	app.draw();
	Uint64 next = 0; // cuándo toca el próximo fotograma, si hay alguien al otro lado
	while (app.isRunning() && script.advance(actions, kFrameSeconds)) {
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			app.handleEvent(event);
		}
		app.update(kFrameSeconds);
		app.draw();
		glFinish(); // los fotogramas no se enseñan: sin esperar a la gráfica, se irían amontonando, y al hacer una captura el juego se quedaría parado
		if (app.needsRealTime()) {
			waitForFrame(next, kFrameSeconds);
		}
	}
	if (glGetError() != GL_NO_ERROR) {
		std::puts("ERROR de OpenGL");
	}
}

void run(const Arguments& arguments) {
	const bool isScript = !arguments.scriptPath.empty();
	if (!SDL_Init(SDL_INIT_VIDEO) || !TTF_Init()) {
		fail("SDL cannot start");
	}
	if (isScript) {
		SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy"); // un guion no hace ruido
	}
	SDL_InitSubSystem(SDL_INIT_AUDIO); // sin sonido ni mando también se puede jugar
	if (isScript) {
		// Sin esto, SDL no hace caso al mando mientras la ventana está oculta.
		SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	}
	SDL_InitSubSystem(SDL_INIT_GAMEPAD);

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0); // el laberinto se dibuja aparte (Renderer::draw): a la ventana solo llega la imagen
	const SDL_WindowFlags flags =
		SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (isScript ? SDL_WINDOW_HIDDEN : 0);
	const std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
		SDL_CreateWindow("Mesh Maze", 1280, 720, flags),
		SDL_DestroyWindow
	);
	if (!window) {
		fail("The window cannot be opened");
	}
	SDL_SetWindowMinimumSize(window.get(), 960, 540);
	const SDL_GLContext context = SDL_GL_CreateContext(window.get());
	if (!context || !loadGl()) {
		fail("A graphics card with OpenGL 3.3 is needed");
	}
	if (isScript) {
		runScript(window.get(), arguments);
	} else {
		runGame(window.get(), arguments);
	}
	SDL_GL_DestroyContext(context);
}

} // namespace

int main(int argc, char* argv[]) {
	int result = 0;
	const Arguments arguments = readArguments(argc, argv);
	try {
		run(arguments);
	} catch (const std::exception& error) {
		SDL_Log("%s", error.what());
		if (arguments.scriptPath.empty()) { // un guion no espera a que alguien cierre el aviso
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Mesh Maze", error.what(), nullptr);
		}
		result = 1;
	}
	TTF_Quit();
	SDL_Quit();
	return result;
}
