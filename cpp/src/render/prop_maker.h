#pragma once

#include "core/blueprint.h"

#include <vector>

namespace meshmaze {

inline constexpr int kPropVertexSize = 10; // números por vértice

// Construye los objetos de un plano con triángulos, sin ficheros. De cada vértice da su posición(3), hacia dónde mira
// la superficie(3), el color(3) y la luz que hay en su celda, o 2 si brilla solo. Cada tres vértices, un triángulo.
// Lleva también los marcos de las ventanas. De los que están en `broken` solo quedan los trozos.
std::vector<float> buildProps(const Blueprint& plan, const std::vector<Prop>& broken = {});

} // namespace meshmaze
