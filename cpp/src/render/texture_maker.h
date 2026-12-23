#pragma once

#include "core/level.h"

#include <cstdint>
#include <vector>

namespace meshmaze {

// Dos imágenes cuadradas de size × size, con 4 bytes por punto.
struct TextureImage {
	int size = 0;
	std::vector<std::uint8_t> color;  // rojo, verde, azul y, en vez de transparencia, brillo
	std::vector<std::uint8_t> normal; // relieve: hacia dónde mira cada punto (0..255 = -1..1)
};

// Pinta un material con código, sin ficheros de imagen. Las imágenes casan por los bordes.
// `material` no puede ser Plain, que no lleva textura.
TextureImage makeTexture(Material material, int size);

} // namespace meshmaze
