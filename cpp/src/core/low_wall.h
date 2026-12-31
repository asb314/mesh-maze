#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Un muro bajo (Maze::lowWalls): una pared cortada a la altura de kRailHeight, entre dos celdas. En una de las dos se puede estar; la
// otra puede ser un hueco cerrado, como el de un mueble, o dos seguidos. Por encima se ve y se dispara, y quien se agacha detrás queda a cubierto. Nadie lo salta, y para los caminos es una pared más; solo los voladores pasan por encima.
//
// Se ve igual que la barandilla de una galería: es un lado con aire (listAirs), y su murete, uno más de listRailings.

// ¿Cabe en ese lado de esa celda? Con gravedad, y donde ahora hay pared: ni un paso, ni una ventana, ni la pared de una escalera.
bool fitsLowWall(const Blueprint& blueprint, int cell, int direction);

// ¿Tapa alguno a quien está agachado en `to`, visto desde `from`, en línea recta por la misma planta? No, si está subido más alto que el pie del muro.
bool isBehindLowWall(const Maze& maze, int from, int to);

} // namespace meshmaze
