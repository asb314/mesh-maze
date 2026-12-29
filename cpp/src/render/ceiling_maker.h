#pragma once

#include "core/blueprint.h"

#include <vector>

namespace meshmaze {

// Los techos con forma (core/ceiling_shape.h). Las vigas, los arcos y los nervios de las bóvedas se añaden a los objetos (prop_maker.h).
void addCeilings(std::vector<float>& values, const Blueprint& plan);

// La bóveda misma, igual que ellos pero aparte: en la malla, donde se ve a través de las paredes, no se dibuja, y quedan sus nervios.
std::vector<float> buildVaults(const Blueprint& plan);

} // namespace meshmaze
