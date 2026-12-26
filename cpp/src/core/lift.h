#pragma once

#include "core/blueprint.h"
#include "core/movement.h"

#include <span>
#include <vector>

namespace meshmaze {

// Un ascensor: una plataforma que ocupa la trampilla, en lugar de la escalera, y va de una planta a la de arriba. Viene solo
// a la planta de quien se acerca. A los pocos instantes de subirse, sale hacia la otra. Solo se mueve si hay gravedad:
// volando, es un paso como los demás.
struct Lift {
	int cell = 0;			 // la de abajo
	double height = 0;		 // por dónde va: 0, abajo; 1, arriba
	bool isUp = false;		 // a dónde va o, si está parado, dónde está
	double aboard = 0;		 // segundos que lleva alguien encima
	bool hasCarried = false; // ya lo ha llevado: hasta que no se baje, no vuelve a salir solo

	bool isMoving() const { return height != (isUp ? 1 : 0); }
};

// A cuántos pasos de una de sus dos puertas tiene que estar alguien para que venga.
inline constexpr int kLiftCallSteps = 4;

// ¿Puede haber uno en la subida de esa celda? Una puerta no le dejaría pasar, y si debajo hay otra trampilla, la taparía al
// estar abajo.
bool fitsLift(const Blueprint& blueprint, int cell);

// Apunta en un laberinto qué subidas no llevan escalera (ver Maze::lifts).
void markLifts(Maze& maze, const Blueprint& blueprint);

// La altura del laberinto a la que está la plataforma.
double platformOf(const Maze& maze, const Lift& lift);
// ¿Está ese punto encima o debajo de ella? Solo cuenta su celda y la de arriba.
bool isInShaft(const Maze& maze, const Lift& lift, const Vec3& position);
bool isAboard(const Maze& maze, const Lift& lift, const Vec3& position);

// Una persona que puede usarlo. `call` dice desde qué planta lo llama: -1, la de abajo; 1, la de arriba; 0, no lo llama. Con `up` o
// `down`, si va encima, lo manda sin esperar.
struct LiftUser {
	Walker& walker;
	int call = 0;
	bool up = false;
	bool down = false;
};

// Avanza un instante, y lleva encima a quienes vayan en él: si alguien no cabe por la trampilla, lo pone en el medio antes de seguir.
void stepLift(Lift& lift, const Maze& maze, std::span<const LiftUser> users, double seconds);

// Cambia por ascensores algunas de las escaleras. Una misma semilla elige siempre las mismas.
void placeLifts(Blueprint& blueprint, int count);

} // namespace meshmaze
