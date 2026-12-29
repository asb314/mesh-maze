#pragma once

#include "core/maze.h"

#include <vector>

namespace meshmaze {

// Los vigilantes astutos (Blueprint::isClever) trabajan en equipo: el que descubre al jugador da la voz, y los astutos que la
// oyen van a ver. Y si lo pierden de vista no se rinden: miran por los pasillos de alrededor, cada uno por un lado, antes de
// volver a la ronda. El resto está en Guard y en Session::stepGuards.

// A cuántos pasos del jugador se oye la voz.
inline constexpr int kCallReach = 9;
// En cuántos sitios mira cada uno.
inline constexpr int kMaxSpots = 3;

// Dónde buscar al jugador, en orden, si se le ha perdido en `trail` y se está en `from`: al final de los pasillos que salen
// de ahí. Primero, por donde habrá huido: lo más lejos del que busca. `taken` son los sitios en los que ya miran otros.
std::vector<int> pickSpots(const Maze& maze, int trail, int from, const std::vector<int>& taken);

} // namespace meshmaze
