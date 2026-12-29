#pragma once

#include <SDL3/SDL.h>

namespace meshmaze {

// El trozo de la ventana en el que se dibuja, en píxeles. En una más estrecha que 4:3 (media pantalla, por ejemplo) los menús no caben a lo
// ancho: se dibuja en 4:3 y quedan dos bandas, arriba y abajo.
struct WindowFrame {
	int width = 0;
	int height = 0;
	int band = 0; // lo que mide cada banda

	bool isEmpty() const { return width == 0 || height == 0; } // minimizada
	float scale() const; // píxeles por unidad de Canvas
	// De un punto de la ventana, como los del ratón, a las unidades de Canvas.
	SDL_FPoint toCanvas(SDL_Window* window, float x, float y) const;
};

WindowFrame frameOf(SDL_Window* window);

} // namespace meshmaze
