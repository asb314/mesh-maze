#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Las fuentes. Cuelgan de una pared y suenan de lejos, así que ayudan a orientarse. Beber devuelve un corazón, una sola vez
// en cada una; después sigue cayendo el agua. En el plano son una cosa más de las que se cogen (ItemKind::Fountain).

// En qué pared de la celda va: a ser posible, una sin objetos y que se vea de frente al llegar. Si ahí no cabe, -1: hace
// falta una pared entera, y no puede estar bajo el agua.
int wallOfFountain(const Blueprint& blueprint, int cell);

// Reparte fuentes por los cruces, lejos unas de otras. Una misma semilla las pone siempre en los mismos sitios.
void placeFountains(Blueprint& blueprint, int count);

} // namespace meshmaze
