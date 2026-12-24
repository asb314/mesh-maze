#pragma once

#include "core/maze.h"

#include <array>
#include <string>
#include <vector>

namespace meshmaze {

// Cuánta luz hay en una celda. A oscuras, sin la linterna solo se ven las paredes de al lado y lo que brilla solo: la
// salida, los cristales, las llaves y los vigilantes. A cambio, ellos tampoco ven al jugador (ver sightAt).
enum class Light { Lit, Dim, Dark };
inline constexpr int kLightCount = 3;
const char* nameLight(Light light); // en el idioma del jugador

// Cómo se reparte la luz al generar un laberinto.
enum class Lighting { Everywhere, Zones, Nowhere };
inline constexpr int kLightingCount = 3;
const char* nameLighting(Lighting lighting);

// La luz de cada celda. Con Lighting::Zones quedan a oscuras algunos trozos seguidos, con penumbra alrededor; nunca
// el inicio ni las celdas de al lado.
std::vector<Light> paintLights(const Maze& layout, Lighting lighting, const std::string& seed);

// A cuántas celdas descubre un vigilante a alguien que está en una celda con esa luz. Con la linterna encendida se le
// ve igual que a plena luz.
int sightAt(Light light, bool hasFlashlightOn);

// De 0 a 1, para dibujar.
double brightnessOf(Light light);

// El brillo en las cuatro esquinas de cada cara de un panel. En medio se mezclan, y así la luz se apaga poco a poco al
// pasar de una celda a otra. Una esquina junta solo las celdas que se comunican: la luz no se cuela por las paredes.
struct PanelLight {
	// Las esquinas, en este orden: (0,0), (1,0), (0,1) y (1,1), con las medidas de Panel.
	std::array<float, 4> low = {1, 1, 1, 1};  // la cara que da a la celda de menor coordenada
	std::array<float, 4> high = {1, 1, 1, 1}; // la otra
};
std::vector<PanelLight> lightPanels(const Maze& layout, const std::vector<Panel>& panels, const std::vector<Light>& cells, bool gravity);

} // namespace meshmaze
