#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Las salas altas: de varias plantas, sin suelo en medio. Lo que hay encima de la sala se marca celda a celda (ver Maze::halls): donde no
// hay ningún paso solo hay aire, y donde los hay es una galería, con barandilla. De una a otra, y a la sala, se ve y se dispara, como al aire
// libre (listAirs, en outdoors.h); caer no se cae nadie. Los voladores pasan por en medio. Hace falta gravedad: sin ella, para una sala
// basta con abrir los pasos.

// ¿Puede ser esa celda la parte alta de una? No, al aire libre, ni con agua hasta el techo, una prensa o un techo bajo en ella o debajo.
bool fitsHall(const Blueprint& blueprint, int cell);

void setHall(Maze& maze, int cell, bool isHall);

// Abre a los voladores el hueco de en medio, y lo de encima de los muros bajos. `skies` es por donde van.
void openHalls(Maze& skies, const Blueprint& blueprint);

} // namespace meshmaze
