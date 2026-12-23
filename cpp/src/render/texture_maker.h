#pragma once

#include "core/level.h"

#include <cstdint>
#include <vector>

namespace meshmaze {

// Hasta qué distancia de una junta la apunta TextureImage::normal, en anchos de panel. También la usa el
// sombreador de paredes (shaders.h).
inline constexpr double kJointReach = 0.1;

// Dos imágenes cuadradas de size × size, con 4 bytes por punto.
struct TextureImage {
	int size = 0;
	std::vector<std::uint8_t> color;  // rojo, verde, azul y, en vez de transparencia, brillo
	// Relieve: hacia dónde mira cada punto (0..255 = -1..1) y, en el cuarto byte, a qué distancia queda la
	// junta más cercana (0..255 = 0..kJointReach). Con eso, la malla dibuja solo las juntas.
	std::vector<std::uint8_t> normal;
};

// Pinta un material con código, sin ficheros de imagen. Las imágenes casan por los bordes.
// `material` no puede ser Plain ni Mixed, que no tienen textura propia.
TextureImage makeTexture(Material material, int size);

} // namespace meshmaze
