#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Una puerta sin llave durante la partida. Se abre sola cuando alguien se acerca, sea quien sea, y se cierra al rato
// de quedarse sin nadie. Cerrada tapa la vista: detrás de una se despista a un vigilante. En una trampilla es una tapa,
// y pisarla es caer.
struct Door {
	int cell = 0;
	int direction = East;
	bool isOpen = false;
	double openness = 0; // de 0 a 1: cuánto se han apartado sus dos hojas
	double wait = 0;	 // segundos que faltan para que se cierre
};

// ¿Está junto a la puerta que tapa ese paso, por cualquiera de sus dos lados y a menos de `reach`? Con gravedad, una
// trampilla hay que tenerla justo encima o debajo.
bool isAtDoor(const Maze& maze, int cell, int direction, bool gravity, const Vec3& position, double reach);

// Reparte puertas sin llave por el laberinto, separadas y lejos del inicio y de la salida. Las que no caben, no salen.
// Una misma semilla las pone siempre en los mismos sitios.
std::vector<DoorPlan> placeDoors(const Blueprint& blueprint, int count);

} // namespace meshmaze
