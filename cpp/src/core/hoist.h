#pragma once

#include "core/blueprint.h"
#include "core/movement.h"

#include <span>
#include <vector>

namespace meshmaze {

// Un montacargas: una plataforma sin puertas que ocupa toda la celda y pasa por varias plantas. No viene solo: hay que llamarlo, y
// quien va encima lo manda arriba o abajo. Donde no está, queda el hueco. Nunca aplasta a nadie: si hay alguien debajo, espera.
struct Hoist {
	int cell = 0;	   // la de abajo
	int floors = 1;	   // cuántas plantas sube
	double height = 0; // por dónde va, en plantas desde la de abajo
	int target = 0;	   // a cuál va o, si está parado, en cuál está
	bool isBlocked = false; // espera a que alguien se quite de debajo

	bool isMoving() const { return height != target; }
};

// El hueco de uno en un plano: subidas seguidas, una encima de otra.
struct HoistShaft {
	int cell = 0;
	int floors = 1;
};

std::vector<HoistShaft> listShafts(const Blueprint& blueprint);
// ¿Puede haber uno ahí? Necesita gravedad, un suelo abajo del todo y una salida sin puerta: quien caiga dentro tiene que poder salir. En
// sus celdas no puede haber nada que no flote, ni pasar un vigilante que no vuele.
bool fitsShaft(const Blueprint& blueprint, const HoistShaft& shaft);

// Apunta en un laberinto qué subidas son el hueco de uno (ver Maze::shafts).
void markShafts(Maze& maze, const Blueprint& blueprint);
// Cierra todos los pasos a los huecos, como los ven los vigilantes y los personajes.
void closeShafts(Maze& maze, const Blueprint& blueprint);

// La altura del laberinto a la que está la plataforma.
double platformOf(const Maze& maze, const Hoist& hoist);
bool isAboard(const Maze& maze, const Hoist& hoist, const Walker& walker);

// Una persona que anda. Si va encima, `up` y `down` lo mandan a la planta de al lado.
struct HoistUser {
	Walker& walker;
	bool up = false;
	bool down = false;
};

// Avanza un instante, y lleva encima a quienes vayan en él. `platform` es la suya en Maze::platforms.
void stepHoist(Hoist& hoist, Maze& walls, Maze::Platform& platform, std::span<const HoistUser> users, double seconds);

// Cambia por montacargas algunas de las escaleras. Una misma semilla elige siempre las mismas.
void placeHoists(Blueprint& blueprint, int count);

} // namespace meshmaze
