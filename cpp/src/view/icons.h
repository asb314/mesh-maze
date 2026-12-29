#pragma once

#include "base/canvas.h"
#include "core/weapon.h"

namespace meshmaze {

// Los iconos de lo que hay en el laberinto: en el marcador, en los mapas y en el editor.

// La forma de esa puerta (Lock::color), que tiene cada una además de su color: un círculo, un triángulo o un cuadrado. Ocupan lo mismo.
void drawLockShape(Canvas& canvas, float x, float y, float radius, int lock, const Rgba& color);
// Lo que abre esa puerta: una llave tumbada, una palanca, con un reloj al lado si es con tiempo, o una diana. Mide 30 unidades de largo por
// `size`. `x` es su izquierda e `y`, su centro.
void drawLockIcon(Canvas& canvas, float x, float y, int lock, const Rgba& color, bool isLever, bool isTimed, bool isTarget, float size = 1);
// Igual de larga, un arma o una caja de munición.
void drawItemIcon(Canvas& canvas, float x, float y, ItemKind kind, const Rgba& color, float size = 1);

} // namespace meshmaze
