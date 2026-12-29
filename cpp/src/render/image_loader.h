#pragma once

#include "render/picture.h"
#include "render/texture_maker.h"

#include <future>
#include <vector>

namespace meshmaze {

// Las imágenes del laberinto. Se van preparando desde que se crea, cada una en un hilo. No hace falta la tarjeta gráfica: creándolo antes que la
// ventana, están listas cuando se abre, y el programa arranca antes.
struct ImageLoader {
	ImageLoader();

	std::vector<std::future<TextureImage>> textures; // una por Pattern
	std::vector<std::future<Picture>> sheets;		 // las hojas con los dibujos de las figuras: una por Sheet
};

} // namespace meshmaze
