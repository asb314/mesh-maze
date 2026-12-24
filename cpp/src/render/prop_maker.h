#pragma once

#include "core/prop.h"

#include <vector>

namespace meshmaze {

// Construye los objetos con triángulos, sin ficheros: devuelve sus vértices, con posición(3), hacia dónde mira la
// superficie(3) y color(3). Cada tres vértices, un triángulo.
std::vector<float> buildProps(const std::vector<Prop>& props, const Maze& maze);

} // namespace meshmaze
