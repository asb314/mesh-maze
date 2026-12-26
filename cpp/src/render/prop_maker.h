#pragma once

#include "core/blueprint.h"

#include <vector>

namespace meshmaze {

inline constexpr int kPropVertexSize = 10; // números por vértice

// Las fuentes, desde el suelo de su celda al pie de la pared: por dónde sale el agua y dónde cae. {a lo largo, alto, hacia fuera}
inline constexpr Vec3 kFountainMouth = {0, 0.53, 0.08};
inline constexpr Vec3 kFountainWater = {0, 0.33, 0.105};

// Construye los objetos de un plano con triángulos, sin ficheros. De cada vértice da su posición(3), hacia dónde mira
// la superficie(3), el color(3) y la luz que hay en su celda, o 2 si brilla solo. Cada tres vértices, un triángulo.
// Lleva también las fuentes y los marcos de las ventanas. De los que están en `broken` solo quedan los trozos.
std::vector<float> buildProps(const Blueprint& plan, const std::vector<Prop>& broken = {});

} // namespace meshmaze
