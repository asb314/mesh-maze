#pragma once

#include "core/maze.h"

#include <array>
#include <string>
#include <vector>

namespace meshmaze {

// Cuánta luz hay en una celda. A oscuras, sin la linterna solo se ven las paredes de al lado y lo que brilla solo: la
// salida, los cristales, las llaves y los vigilantes. A cambio, ellos tampoco ven al jugador (ver sightAt).
// Flickering es la de un sitio donde fallan las lámparas. Al jugar pasa por las otras tres (ver flickerAt).
enum class Light { Lit, Dim, Dark, Flickering };
inline constexpr int kLightCount = 4;
const char* nameLight(Light light); // en el idioma del jugador

// Las que fallan, como en DOOM, van todas a la vez: un rato encendidas, se apagan de golpe y, antes de volver, se quedan un
// momento a medias, que avisa. Siempre al mismo ritmo, para aprendérselo y cruzar cuando se apagan.
inline constexpr double kFlickerLit = 1.9; // segundos
inline constexpr double kFlickerDark = 2.4;
inline constexpr double kFlickerDim = 0.6;
Light flickerAt(double seconds);
// Con qué fuerza alumbran entonces, de 0 a 1: nada en Light::Dark y todo en Light::Lit.
double powerAt(Light flicker);
// Lo mismo, pero sin golpes de luz: se apagan en medio segundo y, mientras avisan, suben poco a poco.
double softPowerAt(double seconds);

// Con qué fuerza alumbra una lámpara floja, de 0 a 1: a ratos bien, a ratos parpadea y, de vez en cuando, se queda un momento apagada. Cada
// una va a su aire, según su celda. Es solo adorno: los vigilantes ven igual. Como mucho da tres golpes de luz en un segundo, que con
// más a algunas personas les puede dar un ataque.
double loosePowerAt(double seconds, int cell);
double softLoosePowerAt(double seconds, int cell); // sin golpes: sube y baja despacio

// Cómo se reparte la luz al generar un laberinto. El orden se guarda en el progreso: los nuevos, al final.
enum class Lighting { Everywhere, Zones, Nowhere, Flickering };
inline constexpr int kLightingCount = 4;
const char* nameLighting(Lighting lighting);

// La luz de cada celda. Con Lighting::Zones quedan a oscuras algunos trozos seguidos, con penumbra alrededor; nunca
// el inicio ni las celdas de al lado. Con Lighting::Flickering, es ahí donde fallan las lámparas.
std::vector<Light> paintLights(const Maze& layout, Lighting lighting, const std::string& seed);

// A cuántas celdas descubre un vigilante a alguien que está en una celda con esa luz. Con la linterna encendida se le
// ve igual que a plena luz. Los hay que ven a oscuras (Eyes, en guard_traits.h): eso lo mira Session::sightOf.
int sightAt(Light light, bool hasFlashlightOn);

// De 0 a 1, para dibujar. La que parpadea, encendida.
double brightnessOf(Light light);

// La luz de algo que no cambia de sitio, en un solo número para la tarjeta gráfica: la que hay siempre y, aparte, la que se
// enciende y se apaga. Lo deshace unpackLight, en shaders.h.
float packLight(double steady, double flickering);
float packLight(Light light); // la de una celda
inline constexpr double kDaylight = 3; // en vez de la luz de la celda, para lo que está al aire libre: le da el sol (ver getDaylight, en shaders.h)

// El brillo en las cuatro esquinas de cada cara de un panel. En medio se mezclan, y así la luz se apaga poco a poco al
// pasar de una celda a otra. Una esquina junta solo las celdas que se comunican: la luz no se cuela por las paredes.
struct PanelLight {
	// Las esquinas, en este orden: (0,0), (1,0), (0,1) y (1,1), con las medidas de Panel.
	std::array<float, 4> low = {1, 1, 1, 1};  // la cara que da a la celda de menor coordenada
	std::array<float, 4> high = {1, 1, 1, 1}; // la otra
};
std::vector<PanelLight> lightPanels(const Maze& layout, const std::vector<Panel>& panels, const std::vector<Light>& cells, bool gravity);

} // namespace meshmaze
