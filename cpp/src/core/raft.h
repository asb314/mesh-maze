#pragma once

#include "core/blueprint.h"
#include "core/movement.h"

#include <optional>
#include <vector>

namespace meshmaze {

// Una plataforma que va y viene en línea recta, a ras de suelo, sobre celdas que queman o por un estanque. Lleva a quien se sube, sin
// calor y sin mojarse. Nadie la mueve ni la para: dónde está depende solo del tiempo que lleva la partida.
inline constexpr double kRaftRest = 1.5;  // lo que para en cada punta, en segundos
inline constexpr double kRaftSpeed = 1.1; // celdas por segundo

struct Raft {
	std::vector<int> row; // las celdas por las que pasa, de punta a punta
	Vec3 from = {0, 0, 0}; // el medio del suelo de la primera
	Vec3 way = {0, 0, 0};  // hacia dónde queda la última, de largo 1
	Vec3 center = {0, 0, 0}; // dónde está ahora
	bool isMoving = false;

	bool passes(int cell) const;
	double secondsPerTurn() const; // lo que tarda en ir y volver, con sus paradas
	Vec3 centerAt(double age) const; // dónde está cuando la partida lleva esos segundos
};

// Las celdas de una, de punta a punta. Ninguna, si las puntas no están en línea o hay una pared por medio.
std::vector<int> listRow(const Maze& maze, const RaftPlan& plan);
// ¿Cabe? Necesita gravedad y al menos dos celdas, todas con fuego o con un estanque, y sin nada que le estorbe: puertas, techos bajos,
// prensas, teletransportes, subidas o bajadas, ni nadie de pie.
bool fitsRaft(const Blueprint& blueprint, const RaftPlan& plan);
// El recorrido más largo que puede hacer una que pase por esa celda en esa dirección, si puede.
std::optional<RaftPlan> findRun(const Blueprint& blueprint, int cell, int direction);
// La que pasa por esa celda, o nullptr.
const RaftPlan* findRaft(const Blueprint& blueprint, int cell);
bool doMeet(const Maze& maze, const RaftPlan& one, const RaftPlan& other); // ¿pasan las dos por alguna celda?

// Las de un plano, paradas en su primera celda. Sin gravedad, ninguna.
std::vector<Raft> listRafts(const Blueprint& blueprint);
bool isAboard(const Raft& raft, const Walker& walker);
// Cuánto se puede perder esperándolas en ese camino, como mucho.
double waitAlong(const std::vector<Raft>& rafts, const std::vector<int>& path);

// Pone fuego o agua tóxica en algunos pasillos rectos, y una plataforma en cada uno. Una misma semilla elige siempre los mismos.
void placeRafts(Blueprint& blueprint, int count);

} // namespace meshmaze
