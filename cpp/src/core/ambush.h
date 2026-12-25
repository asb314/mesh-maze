#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Emboscadas: una pared que se abre sola, como una puerta secreta, cuando el jugador coge lo que tiene más cerca. Detrás
// suele esperar alguien. Lo de abrirse lo lleva Session::spring.

// La celda de lo que la abre: una llave, una palanca, un cristal, un arma, el ídolo... Lo que solo se alcanza pasando por esa
// pared no cuenta. Si no hay nada que coger, -1.
int triggerOf(const Blueprint& blueprint, const DoorPlan& wall);

// Encierra vigilantes en callejones vacíos que haya junto a una llave o, sin puertas de color, junto a un cristal. Entre
// todos los vigilantes no pasa de kMaxGuards. Una misma semilla los pone siempre en los mismos sitios.
void placeAmbushes(Blueprint& blueprint, int count);

} // namespace meshmaze
