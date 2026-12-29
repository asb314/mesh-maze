#pragma once

#include "core/blueprint.h"

#include <functional>

namespace meshmaze {

// La niebla llena celdas enteras. A través de ella no se ve de lejos: ni el jugador ni los vigilantes, y la linterna no
// ayuda. Sirve para pasar por delante de alguien sin que lo vea.
inline constexpr int kFogSight = 2; // a cuántas celdas ve un vigilante si hay niebla en medio

// ¿Hay niebla o gas en alguna celda de la línea recta que une esas dos, contando las dos? Si no están en línea, solo mira las dos.
bool isFogBetween(const Blueprint& blueprint, int from, int to);

// Lo espesa que es en cada celda, de 0 a 1, para dibujarla; y si es gas (gas.h), de qué color. En las celdas de al lado de un
// banco queda algo. `smoke` es el humo de las bombas que haya (Session::smoke), que se llena y se va poco a poco.
struct Mist {
	double thickness = 0;
	Gas gas = Gas::None;
};
std::vector<Mist> thickenFog(const Blueprint& blueprint, const std::vector<double>& smoke = {});

// Un trozo de pasillo de hasta `most` celdas, que crece desde esa por donde se pueda.
std::vector<int> growBank(const Maze& maze, int first, int most, const std::function<bool(int)>& canJoin);

// Reparte bancos de niebla: trozos seguidos de pasillo, lejos del inicio. Una misma semilla los pone siempre en los mismos
// sitios.
void placeFog(Blueprint& blueprint, int count);

} // namespace meshmaze
