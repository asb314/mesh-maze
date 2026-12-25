#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Los lanzaclavos, como los de Quake: cada poco sale de la pared una salva de clavos, que barre el pasillo de lado a lado hasta
// donde se acabe. No se esquiva apartándose: se cruza cuando acaba de pasar, o se espera a la vuelta de una esquina. Avisa: se
// pone al rojo un momento antes. Los vigilantes saben dónde están, y solo les dan si van corriendo detrás del jugador.
inline constexpr double kTrapPeriod = 2.8;	// segundos entre una salva y la siguiente
inline constexpr double kTrapWarning = 0.6; // los que está al rojo
inline constexpr double kNailSpeed = 5;		// celdas por segundo: corriendo delante no se escapa
inline constexpr double kNailReach = 0.15;	// a cuánto del jugador le dan
inline constexpr double kStuckSeconds = 0.5; // lo que se los ve clavados

// Uno durante la partida.
struct Trap {
	int cell = 0;
	int direction = East;
	double wait = 0; // segundos hasta su próxima salva

	bool isGlowing() const { return wait < kTrapWarning; }
};

// Una salva en el aire. Va recta, así que basta con lo que se ha alejado de su pared.
struct Volley {
	Vec3 from; // el centro de la cara de la pared de la que ha salido
	int direction = East;
	int cell = 0;		 // por qué celda va
	double reach = 0;	 // lo que ha recorrido
	double previous = 0; // y lo que llevaba un instante antes
	double stuckAge = -1; // segundos desde que se clavó; si aún vuela, menos de 0
	unsigned struck = 0; // a quién ha dado ya, un bit cada uno: el jugador y, detrás, los vigilantes

	bool isFlying() const { return stuckAge < 0; }
};

// ¿Cabe uno en esa celda, disparando hacia ahí? Hace falta una pared detrás, y que no sea la de una escalera.
bool fitsTrap(const Blueprint& blueprint, int cell, int direction);

// Cómo empieza: los de alrededor, cada uno a su tiempo. Depende solo de dónde está.
Trap setTrap(const Maze& maze, const TrapPlan& plan);

// Por dónde pasan los clavos que salen de ahí: esa celda y las que la siguen, hasta la primera pared.
std::vector<int> listTrapLine(const Maze& maze, int cell, int direction);

// Los reparte por los pasillos, lejos del inicio y con pocas celdas por delante, para que siempre dé tiempo a pasar. Una misma
// semilla los pone siempre en los mismos sitios.
void placeTraps(Blueprint& blueprint, int count);

} // namespace meshmaze
