#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// La niebla llena celdas enteras. A través de ella no se ve de lejos: ni el jugador ni los vigilantes, y la linterna no
// ayuda. Sirve para pasar por delante de alguien sin que lo vea.
inline constexpr int kFogSight = 2; // a cuántas celdas ve un vigilante si hay niebla en medio

// ¿Hay niebla en alguna celda de la línea recta que une esas dos, contando las dos? Si no están en línea, solo mira las dos.
bool isFogBetween(const Blueprint& blueprint, int from, int to);

// Lo espesa que es en cada celda, de 0 a 1, para dibujarla. En las celdas de al lado de un banco queda algo.
std::vector<double> thickenFog(const Blueprint& blueprint);

// Reparte bancos de niebla: trozos seguidos de pasillo, lejos del inicio. Una misma semilla los pone siempre en los mismos
// sitios.
void placeFog(Blueprint& blueprint, int count);

} // namespace meshmaze
