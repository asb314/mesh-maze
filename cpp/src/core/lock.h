#pragma once

#include "core/maze.h"

#include <string>
#include <vector>

namespace meshmaze {

// Una puerta cerrada y su llave. El color no se guarda: es el que le toca por su puesto en la lista.
struct Lock {
	// La puerta tapa el paso de esta celda, la del lado del inicio, a su vecina en esa dirección.
	int cell = 0;
	int direction = East;
	int keyCell = 0;
	bool hasKey = false;
	bool isOpen = false;
	double openness = 0; // de 0 a 1: cuánto se han apartado ya las dos hojas
};

// Pone puertas en el camino a la salida y esconde cada llave antes de su puerta. Una puerta cerrada es
// un paso que falta en `maze`: así, chocar y ver funcionan sin saber nada de puertas.
// Hay que llamarla antes que a openLoops, cuando el camino a la salida todavía es único.
std::vector<Lock> placeLocks(Maze& maze, int count, const std::string& seed);

// ¿Está junto a la puerta, por cualquiera de sus dos lados? Con gravedad, una trampilla hay que
// tenerla justo encima o debajo.
bool isAtDoor(const Maze& maze, const Lock& lock, bool gravity, const Vec3& position);

} // namespace meshmaze
