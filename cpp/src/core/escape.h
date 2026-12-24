#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// La huida final. Si en el nivel hay un ídolo, la salida está cerrada hasta que alguien lo coge; y desde ese momento corre
// una cuenta atrás. Si se acaba, o si algo lo manda al principio, el ídolo vuelve a su sitio.

// Los segundos que se dan para tantos pasos, cuando el nivel no los dice: con margen para dudar en algún cruce.
double secondsToEscape(int steps);

// Los que se pueden pedir en el nivel.
inline constexpr int kMinEscape = 5;
inline constexpr int kMaxEscape = 600;

// Pone uno lejos de la salida, en un sitio desde el que se llegue a ella sin abrir más puertas de color.
void placeIdol(Blueprint& blueprint);

} // namespace meshmaze
