#pragma once

#include "core/blueprint.h"

#include <vector>

namespace meshmaze {

// Un barril que explota, durante la partida. Con una sola bala empieza a arder y, al momento, revienta.
struct Barrel {
	enum class State { Whole, Burning, Gone };

	int cell = 0;
	Vec3 position; // en una esquina de su celda, para no estorbar; a media altura
	State state = State::Whole;
	double seconds = 0; // los que lleva así
	int culprit = -1;	// qué persona lo ha encendido, o -1

	void ignite(int who = -1);
};

inline constexpr double kFuseSeconds = 0.22; // lo que arde: en una cadena, se ve cómo revienta uno tras otro
// Hasta dónde hace daño la explosión, en celdas. Llega al centro de cualquiera de las vecinas.
inline constexpr double kBlastReach = 1.4;

// Las celdas a las que llega una explosión, la de un barril o la de un cohete: la suya y las vecinas a las que hay paso, o solo aire.
std::vector<int> listBlastCells(const Maze& maze, int cell);
// ¿Caería esa pared agrietada? Basta con que dé a una de esas celdas.
bool isInBlast(const Maze& maze, const std::vector<int>& cells, int wallCell, int direction);

// En qué punto de su celda se pone un barril, o una palanca: en la esquina con más paredes de las que no tienen nada (ver
// listTakenCorners).
Vec3 standInCorner(const Maze& layout, int cell, int takenCorners);

// Reparte barriles por un laberinto con armas, y agrieta una de sus puertas secretas, si tiene, con un barril al lado.
// Una misma semilla los pone siempre en los mismos sitios.
void placeBarrels(Blueprint& blueprint);

} // namespace meshmaze
