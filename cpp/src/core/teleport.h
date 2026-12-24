#pragma once

#include "core/blueprint.h"

namespace meshmaze {

const char* nameTeleport(int color); // «azul», «lima»... en el idioma del jugador

// Une en un laberinto las dos celdas de cada teletransporte (ver Maze::jumps). A uno a medio hacer no se le hace caso.
void openTeleports(Maze& maze, const Blueprint& blueprint);

// ¿Puede haber uno en esa celda? Con gravedad necesita suelo: sobre una trampilla no se podría llegar al centro.
bool fitsTeleport(const Blueprint& blueprint, int cell);

// Reparte parejas por los callejones sin salida, con un buen rodeo entre una celda y la otra. No se saltan ninguna puerta
// de color. Una misma semilla las pone siempre en los mismos sitios.
void placeTeleports(Blueprint& blueprint, int count);

} // namespace meshmaze
