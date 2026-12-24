#pragma once

#include "core/blueprint.h"
#include "core/maze.h"

#include <string>
#include <vector>

namespace meshmaze {

// Una puerta y su llave durante la partida.
struct Lock {
	int color = 0; // de 0 a kMaxDoors - 1 (palette.h)
	// La puerta tapa el paso de esta celda a su vecina en esa dirección.
	int cell = 0;
	int direction = East;
	int keyCell = 0;
	bool hasKey = false;
	bool isOpen = false;
	double openness = 0; // de 0 a 1: cuánto se han apartado ya las dos hojas
};

const char* nameLock(int color); // «violeta», «naranja»... en el idioma del jugador

// Pone puertas en el camino a la salida y esconde cada llave antes de su puerta. Una puerta cerrada es
// un paso que falta en `maze`: así, chocar y ver funcionan sin saber nada de puertas.
// Hay que llamarla antes que a openLoops, cuando el camino a la salida todavía es único.
std::vector<LockPlan> placeLocks(Maze& maze, int count, const std::string& seed);

// ¿Está junto a la puerta, por cualquiera de sus dos lados? Con gravedad, una trampilla hay que
// tenerla justo encima o debajo.
bool isAtDoor(const Maze& maze, const Lock& lock, bool gravity, const Vec3& position);

// El camino de `from` a lo próximo que hace falta para salir: una llave, el otro lado de una puerta que ya
// se puede abrir o la salida. `maze` es el laberinto como está ahora. Vacío si no hay forma de salir.
std::vector<int> findNextPath(const Maze& maze, const std::vector<Lock>& locks, int from);

// Todo el camino de quien ya se sabe el laberinto: del inicio a por cada llave que haga falta, y a la salida.
// Vacío si no hay forma de salir.
std::vector<int> findWayOut(Maze maze, std::vector<Lock> locks);

} // namespace meshmaze
