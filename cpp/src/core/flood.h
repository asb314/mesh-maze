#pragma once

#include "core/blueprint.h"

#include <vector>

namespace meshmaze {

// Una inundación: el agua que sube cuando salta un disparador (trigger.h), planta a planta, desde la más baja a la que puede caer hasta la que
// se haya elegido. En cada planta empieza a ras de suelo, y se anda por ella como por un estanque; cuando llega a la altura de los ojos hay que
// nadar, con el aire contado (water.h). A quien pilla dentro, si no es una persona, se lo lleva; y apaga el fuego y se lleva el gas y la niebla.
// Al volver alguien al inicio se vacía, y el disparador vuelve a esperar: así nadie se queda atascado.
//
// Y al revés: otro disparador saca el agua que hay desde el principio, también planta a planta, desde la más alta hasta la que se haya elegido.
// Esa no vuelve, salvo que después suba con una inundación.
inline constexpr int kFloodSeconds = 20; // lo que tarda en llenarse, o en vaciarse, una planta, si no se dice otra cosa
inline constexpr int kShortestFlood = 5;
inline constexpr int kLongestFlood = 60;

// ¿Puede llegar el agua a esa celda? No al aire libre, ni donde haya un ascensor, un montacargas o una plataforma.
bool fitsFlood(const Blueprint& blueprint, int cell);
// Las celdas a las que llega la que sube hasta la planta de `cell`: por plantas, de la más baja a esa. Pasa por debajo de las puertas, y también
// por las paredes que se abren.
std::vector<std::vector<int>> listFlood(const Blueprint& blueprint, int cell);
// Las celdas que se vacían cuando el agua de `cell` baja hasta su planta: por plantas, de la más alta a esa. Son las que se comunican por el agua,
// también por debajo.
std::vector<std::vector<int>> listDrain(const Blueprint& blueprint, int cell);
// Cuánto ha subido, o ha bajado, en la planta número `floor` de la lista, de 0 a 1, a los segundos de empezar.
double riseAt(double age, int secondsPerFloor, int floor);
// El agua que hay en esa celda cuando ha subido eso y de la del principio queda `left`, también de 0 a 1.
Water waterAfter(const Blueprint& blueprint, int cell, double rise, double left = 1);

} // namespace meshmaze
