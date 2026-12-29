#pragma once

#include "core/blueprint.h"

#include <cstdint>
#include <string>
#include <vector>

namespace meshmaze {

// Cada celda puede tener su altura: el suelo sube hasta tres escalones (Maze::raises, raised_floor.h) y el techo baja hasta otros tres
// (Maze::drops). Entre los dos, como mucho tres: con dos se cabe de pie, y con tres hay que agacharse.
//
// Por todos los pasos se puede ir en los dos sentidos: un escalón se sube andando y dos, de un salto. Así los caminos y las comprobaciones
// son los de siempre. Los vigilantes, salvo las arañas, no se agachan: no pasan por donde hay que hacerlo.

// ¿Puede bajar tanto el techo de esa celda? Con gravedad, donde se pueda estar y haya techo, y sin tener al lado una escalera de peldaños o un
// montacargas.
bool fitsDrop(const Blueprint& blueprint, int cell, int drop);

// Lo baja esos escalones, de 0 a kDeepestDrop.
void setDrop(Maze& maze, int cell, int drop);

// ¿Cabe en esa celda lo que hay en ella, con esas alturas? Con tres escalones estorban las cosas que están a media altura. Lo usan fitsRaise y fitsDrop.
bool fitsHeights(const Blueprint& blueprint, int cell, int raise, int drop);

// ¿Se puede pasar por todos los pasos de esa celda?
bool hasOpenWays(const Blueprint& blueprint, int cell);

// Baja los suelos y sube los techos que no pueden estar como están, solo lo que haga falta.
void settleHeights(Blueprint& blueprint);

// Sube suelos y baja techos al azar, de unas pocas celdas seguidas: `amount` va de 0 a kMaxHeights (level.h).
void placeHeights(Blueprint& blueprint, int amount, const std::string& seed);

// Lo que se dibuja: los techos que han bajado y sus cantos, donde el de al lado está más alto. `airs` es lo de listAirs (outdoors.h).
std::vector<Panel> listDropPanels(const Maze& layout, const std::vector<std::uint8_t>& airs);

} // namespace meshmaze
