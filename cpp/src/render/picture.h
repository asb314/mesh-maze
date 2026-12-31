#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace meshmaze {

// Una imagen: rojo, verde, azul y opacidad de cada píxel, fila a fila desde arriba. El color va ya multiplicado por la
// opacidad: así, al mezclar un píxel del borde con el vacío, no sale un reborde negro.
struct Picture {
	int width = 0;
	int height = 0;
	std::vector<std::uint8_t> pixels;

	const std::uint8_t* at(int x, int y) const { return &pixels[4 * (static_cast<std::size_t>(y) * width + x)]; }
	std::uint8_t* at(int x, int y) { return &pixels[4 * (static_cast<std::size_t>(y) * width + x)]; }
};

// Lee un PNG. Lanza std::runtime_error si no puede.
Picture readPng(std::span<const unsigned char> bytes);

// Los bytes de un PNG con lo que se ve, sin transparencias. Vacío, si no se ha podido.
std::vector<std::uint8_t> writePng(const Picture& picture);

// La imagen al doble de tamaño, con los escalones de los bordes convertidos en diagonales. Es para dibujos pequeños
// que se van a ver de cerca: que no se les noten los píxeles.
Picture enlarge(const Picture& picture);

// Mezcla cada píxel con los de alrededor.
Picture soften(const Picture& picture);

} // namespace meshmaze
