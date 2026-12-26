#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Las celdas inundadas, llenas de agua hasta el techo. Dentro se nada en las seis direcciones, también con gravedad, más
// despacio que andando y con el aire contado. Los vigilantes no se meten, y desde fuera nadie ve al que está dentro.
inline constexpr double kAirSeconds = 15;  // lo que se aguanta sin respirar
inline constexpr double kDrownSeconds = 2; // y después, lo que se tarda en perder cada corazón
inline constexpr double kGaspSeconds = 2;  // lo que se tarda en recuperar todo el aire
inline constexpr double kSwimPace = 0.75;  // la parte de la velocidad de volar a la que se nada

// Celdas inundadas seguidas que da tiempo a cruzar sin perder ningún corazón.
inline constexpr int kMostSwum = 18;

// ¿Puede estar inundada esa celda? El inicio no: ahí se cura uno. Tampoco donde quema el suelo ni donde hay un ascensor.
bool fitsWater(const Blueprint& blueprint, int cell);

// Una celda inundada de la que se saldría el agua, por un lado o por el suelo, o -1. Sin gravedad se queda donde está.
int findSpill(const Blueprint& blueprint);

// Quita los pasos que llevan al agua: lo que queda es por donde van los vigilantes.
void closeWater(Maze& maze, const Blueprint& blueprint);

// Inunda hasta `count` rincones a los que solo se entra por arriba. Con la misma semilla, siempre los mismos.
void placeWater(Blueprint& blueprint, int count);

} // namespace meshmaze
