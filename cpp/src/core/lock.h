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
	bool isLever = false; // lo que hay en keyCell es una palanca
	bool isTarget = false; // y, en concreto, una diana
	std::vector<int> aims = {}; // desde dónde se le acierta (ver listAims), si es una diana
	bool hasKey = false;  // o ha tirado ya de la palanca
	bool isOpen = false;
	double openness = 0; // de 0 a 1: cuánto se han apartado ya las dos hojas

	// Si tiene tiempo: los segundos que está abierta después de tirar de la palanca. Con 0, se queda abierta.
	double openSeconds = 0;
	double closeLeft = 0; // los que le quedan
	int farCell = -1;	  // la de detrás, donde no está la palanca: desde ahí se abre sola, para que nadie se quede encerrado
	bool hasClosed = false; // ya se ha cerrado alguna vez

	// Al buscar el camino, una pared que va a bajar cuenta como una puerta al revés: está abierta hasta que se pasa por `keyCell`.
	bool closes = false;
	// Y el agua que baja al pasar por `keyCell` cuenta como muchas a la vez: no se entra en ninguna de estas celdas hasta entonces.
	std::vector<int> pool = {};

	bool isTimed() const { return openSeconds > 0; }
	bool isCounting() const { return isTimed() && isOpen && hasKey; } // alguien ha tirado de la palanca
};

const char* nameLock(int color); // «violeta ●», «naranja ▲»... en el idioma del jugador: su color y su forma

// Convierte la puerta de una palanca en una puerta con tiempo: da para ir de la palanca a la puerta sin entretenerse.
void setTimer(Lock& lock, const Maze& layout, const Blueprint& blueprint);

// Pone puertas en el camino a la salida y esconde cada llave antes de su puerta. Una puerta cerrada es
// un paso que falta en `maze`: así, chocar y ver funcionan sin saber nada de puertas.
// Hay que llamarla antes que a openLoops, cuando el camino a la salida todavía es único.
std::vector<LockPlan> placeLocks(Maze& maze, int count, const std::string& seed);

// Lo grande que es una diana, para acertarle.
inline constexpr double kTargetRadius = 0.2;

// Desde qué celdas se tiene enfrente la diana de esa celda, sin nada en medio: las de su fila y su columna, y la suya. `walls` es el
// laberinto con las puertas cerradas; por las ventanas se dispara.
std::vector<int> listAims(const Maze& walls, bool gravity, int cell);

// Con qué darle a una diana: si ya se lleva algo, y en qué celdas hay más por el suelo.
struct Arms {
	bool isArmed = false;
	std::vector<int> cells = {};
};
bool canHitFromAfar(ItemKind kind); // un arma de fuego, el puñal o unas botellas
Arms armsOf(const Blueprint& blueprint); // antes de empezar

// El camino de `from` a lo próximo que hace falta para llegar a `goal`, que es la salida o el ídolo que la abre: una llave,
// un sitio desde el que darle a una diana, algo con que dispararle, el otro lado de una puerta que ya se puede abrir o el propio
// `goal`. `maze` es el laberinto como está ahora. Vacío si no hay forma de llegar.
std::vector<int> findNextPath(const Maze& maze, const std::vector<Lock>& locks, int from, int goal, const Arms& arms = {});

// De esas personas, cuál le queda más cerca a quien está en `from`, contando con abrir las puertas. -1 si no hay ninguna.
int findNearest(Maze maze, const std::vector<Lock>& locks, int from, const std::vector<int>& people);

// Todo el camino de quien ya se sabe el laberinto: del inicio a por cada persona atrapada, y cada llave que haga falta, a por el
// ídolo, si lo hay (`idol`, o -1), y a la salida. Vacío si no hay forma de salir.
std::vector<int> findWayOut(Maze maze, std::vector<Lock> locks, int idol, std::vector<int> people = {}, Arms arms = {});

} // namespace meshmaze
