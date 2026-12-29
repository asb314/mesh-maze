#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Los suelos elevados (Maze::raises): un escalón, al que se sube andando, o una tarima, el doble de alta, a la que se sube de un salto o desde un
// escalón. El techo se queda donde estaba, y de pie se cabe. Los vigilantes suben a los dos.
//
// Encima puede haber casi de todo: cosas, objetos, vigilantes, puertas. Lo que hay dentro del suelo, o pasa por él, no.

// ¿Puede elevarse el de esa celda? Con gravedad, donde se pueda estar y no sea hierba, sin subidas ni bajadas, y sin tener al lado una escalera de
// peldaños, un montacargas o un pasadizo bajo, que empiezan en el suelo de la planta.
bool fitsRaise(const Blueprint& blueprint, int cell);

// Lo eleva esos escalones, de 0 a kTallestRaise.
void setRaise(Maze& maze, int cell, int raise);

// Lo que se dibuja: el suelo de cada una y sus cantos, donde lo de al lado está más bajo. `airs` es lo de listAirs (outdoors.h).
std::vector<Panel> listRaisePanels(const Maze& layout, const std::vector<std::uint8_t>& airs);

} // namespace meshmaze
