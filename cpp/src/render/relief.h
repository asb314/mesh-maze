#pragma once

#include "render/picture.h"

namespace meshmaze {

// El volumen de una hoja de dibujos. Las figuras son láminas planas, pero cada una se hincha como un globo: lo más gordo de un dibujo
// es el centro de cada brazo o del cuerpo, y en los bordes no hay grosor. Con eso, el sombreador les da luz y sombra según hacia dónde
// mira cada punto, y de lado se les ve el costado.
//
// Tiene el tamaño de la hoja y, en cada píxel: hacia dónde mira ahí el dibujo (0..255 = -1..1: a la derecha, arriba y hacia quien mira) y,
// en el cuarto byte, medio grosor (0..255 = 0..kReliefDepth).
Picture makeRelief(const Picture& sheet, int columns, int rows);

inline constexpr double kReliefDepth = 0.35; // en altos de dibujo; también la usa el sombreador de figuras (shaders.h)

} // namespace meshmaze
