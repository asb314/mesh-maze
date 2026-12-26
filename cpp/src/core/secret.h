#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Una puerta secreta durante la partida. Parece una pared, y lo es para todo el mundo hasta que el jugador la empuja.
// Entonces sube hasta el techo, como en DOOM, y se queda abierta.
struct Secret {
	int cell = 0;
	int direction = East;
	bool isFound = false;
	double openness = 0; // de 0 a 1: cuánto ha subido
	bool isCracked = false; // es una pared agrietada: no sube, cae de golpe con una explosión
	bool isAmbush = false;	// no se puede empujar: sube sola cuando el jugador coge lo que hay en la celda `trigger` (ambush.h)
	int trigger = -1;
	int finder = 0; // qué persona la ha hecho saltar
};

// Reparte puertas secretas por un laberinto que aún no tiene: cada una es un atajo entre dos celdas vecinas que andando
// están lejos. Nunca hacen falta para llegar a la salida ni se saltan una puerta de color. Las que no caben, no salen.
// Una misma semilla las pone siempre en los mismos sitios.
std::vector<DoorPlan> placeSecrets(const Blueprint& blueprint, int count);

} // namespace meshmaze
