#pragma once

#include <SDL3/SDL.h>

#include <optional>

namespace meshmaze {

struct WindowSize {
	int width;
	int height;
};

// Cuánto puede medir por dentro una ventana en su pantalla, quitando la barra de tareas y sus bordes.
WindowSize roomFor(SDL_Window* window);

// Le da esa medida, o lo que quepa, y la pone en el centro de su pantalla.
void resizeWindow(SDL_Window* window, const WindowSize& size);

// La que tiene, que ha podido cambiar con el ratón. Nada si está maximizada, minimizada o a pantalla completa.
std::optional<WindowSize> readWindowSize(SDL_Window* window);

bool isFullscreen(SDL_Window* window);

} // namespace meshmaze
