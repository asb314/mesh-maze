#include "base/program.h"

#include "base/gl.h"
#include "base/script.h"
#include "base/text_file.h"

#include <SDL3_ttf/SDL_ttf.h>

#include <algorithm>
#include <cstdio>
#include <exception>
#include <optional>
#include <stdexcept>

#ifdef _WIN32
// En un portátil con dos tarjetas gráficas, los controladores miran estas variables y le dan al programa la potente. Sin ellas le toca la del
// procesador, que en los laberintos grandes no llega a sesenta fotogramas por segundo.
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

namespace meshmaze {

namespace {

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

void runLoop(SDL_Window* window, Program& program) {
	Uint64 next = 0;
	Uint64 previous = SDL_GetTicksNS();
	while (program.isRunning()) {
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			program.handleEvent(event);
		}
		const Uint64 now = SDL_GetTicksNS();
		// Tras un parón (mover la ventana, por ejemplo) no se intenta recuperar todo el tiempo de golpe.
		program.update(std::min(0.1, static_cast<double>(now - previous) / 1e9));
		previous = now;
		program.draw();
		SDL_GL_SwapWindow(window); // enseña lo dibujado y, si se ha elegido, espera al siguiente refresco de la pantalla
		if (program.frameLimit() > 0) {
			waitForFrame(next, 1.0 / program.frameLimit());
		}
		if ((SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) && !program.isBusy()) {
			SDL_Delay(50); // minimizada no hay refresco al que esperar: así no gasta procesador
		}
	}
	program.finish();
}

void runScript(SDL_Window* window, Program& program, const std::string& commands) {
	constexpr double kFrameSeconds = 1.0 / 60; // tiempo fijo: el guion da siempre el mismo resultado
	Script script(commands);
	const Script::Actions actions = {
		[&](const std::string& path) { saveShot(window, path); },
		[&] { std::puts(program.describe().c_str()); },
		[&](int width, int height) {
			SDL_SetWindowSize(window, width, height);
			SDL_SyncWindow(window);
		},
	};
	program.draw();
	Uint64 next = 0; // cuándo toca el próximo fotograma, si hay alguien al otro lado
	while (program.isRunning() && script.advance(actions, kFrameSeconds)) {
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			program.handleEvent(event);
		}
		program.update(kFrameSeconds);
		program.draw();
		glFinish(); // los fotogramas no se enseñan: sin esperar a la gráfica, se irían amontonando, y al hacer una captura el programa se quedaría parado
		if (program.needsRealTime()) {
			waitForFrame(next, kFrameSeconds);
		}
	}
	if (glGetError() != GL_NO_ERROR) {
		std::puts("ERROR de OpenGL");
	}
}

void run(const ProgramOptions& options, const std::function<std::unique_ptr<Program>(SDL_Window*)>& create) {
	const bool isScript = !options.scriptPath.empty();
	if (!SDL_Init(SDL_INIT_VIDEO) || !TTF_Init()) {
		fail("SDL cannot start");
	}
	const std::optional<std::string> commands = isScript ? loadText(options.scriptPath) : "";
	if (!commands) {
		fail("Cannot read " + options.scriptPath);
	}
	if (isScript) {
		SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy"); // un guion no hace ruido
	}
	SDL_InitSubSystem(SDL_INIT_AUDIO); // sin sonido ni mando también funciona
	if (isScript) {
		// Sin esto, SDL no hace caso al mando mientras la ventana está oculta.
		SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	}
	SDL_InitSubSystem(SDL_INIT_GAMEPAD);

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0); // lo que va en 3D se dibuja aparte (Renderer::draw): a la ventana solo llega la imagen
	const SDL_WindowFlags flags =
		SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (isScript ? SDL_WINDOW_HIDDEN : 0);
	const std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
		SDL_CreateWindow(options.title.c_str(), 1280, 720, flags),
		SDL_DestroyWindow
	);
	if (!window) {
		fail("The window cannot be opened");
	}
	SDL_SetWindowMinimumSize(window.get(), 960, 540);
	const std::unique_ptr<SDL_GLContextState, decltype(&SDL_GL_DestroyContext)> context(SDL_GL_CreateContext(window.get()), SDL_GL_DestroyContext);
	if (!context || !loadGl()) {
		fail("A graphics card with OpenGL 3.3 is needed");
	}
	const std::unique_ptr<Program> program = create(window.get());
	if (isScript) {
		runScript(window.get(), *program, *commands);
	} else {
		runLoop(window.get(), *program);
	}
}

} // namespace

int runProgram(const ProgramOptions& options, const std::function<std::unique_ptr<Program>(SDL_Window*)>& create) {
	int result = 0;
	try {
		run(options, create);
	} catch (const std::exception& error) {
		SDL_Log("%s", error.what());
		if (options.scriptPath.empty()) { // un guion no espera a que alguien cierre el aviso
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, options.title.c_str(), error.what(), nullptr);
		}
		result = 1;
	}
	TTF_Quit();
	SDL_Quit();
	return result;
}

} // namespace meshmaze
