#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// El suelo que quema. Quien lo pisa se va calentando y, al llegar al tope, pierde un corazón y vuelve a empezar. Una celda
// cruzada sin pararse no llega a quemar; dos seguidas, sí. Al andar solo calienta con los pies en el suelo: saltando se
// libra uno. Volando, el calor llena la celda entera.
inline constexpr double kHeatSeconds = 1;	// lo que se aguanta encima
inline constexpr double kCoolSeconds = 2;	// y lo que se tarda en enfriarse del todo

// ¿Puede quemar el suelo de esa celda? Tiene que haberlo, y en el inicio no: ahí se cura uno.
bool fitsFire(const Blueprint& blueprint, int cell);

// Reparte celdas que queman por los pasillos, siempre sueltas: se pueden cruzar sin perder nada. Una misma semilla las
// pone siempre en los mismos sitios.
void placeFires(Blueprint& blueprint, int count);

} // namespace meshmaze
