#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Las escaleras de peldaños: suben una planta en una sola celda, andando. Se apunta en la celda de abajo hacia dónde suben (ver
// Maze::stairs). La de encima es su hueco, sin suelo, y del otro lado sale al rellano:
//
//	            hueco │ rellano
//	  entrada → ▁▃▅▇█ │
//
// Una rampa es lo mismo sin peldaños (Maze::ramps): para quien anda, los peldaños ya eran una cuesta.
//
// Dos o más seguidas, hacia el mismo lado y con paso entre ellas, forman una más ancha. En una sala alta quedan a la vista, con barandilla.

// ¿Puede quedarse la de esa celda? Necesita gravedad y esos tres pasos, y ninguno más. En sus dos celdas no puede haber nada.
bool fitsStair(const Blueprint& blueprint, int cell);

// Pone la de esa celda, o la quita, con -1. Los pasos no los cambia.
void setStair(Maze& maze, int cell, int direction, bool isRamp = false);
// Lo mismo, y le abre sus tres pasos y cierra los demás. Los de otra igual que tenga al lado, no: las dos hacen una. False si se sale del laberinto.
bool buildStair(Maze& maze, int cell, int direction, bool isRamp = false);
// Hace de peldaños la que era lisa, o al revés: esa y las que forman una con ella.
void remakeStair(Maze& maze, int cell, bool isRamp);

inline constexpr int kStairSteps = 8; // los peldaños de cada una
// Lo que se dibuja: los peldaños, o la cuesta, y, en una sala alta o al aire libre, sus costados. `airs` es lo de listAirs (outdoors.h).
std::vector<Panel> listStairPanels(const Maze& layout, const std::vector<std::uint8_t>& airs);

} // namespace meshmaze
