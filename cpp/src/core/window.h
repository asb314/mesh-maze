#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Una ventana durante la partida. Se ve y se dispara a través de ella, y los vigilantes también ven; pasar, no pasa nadie.
struct Window {
	enum class Glass { None, Whole, Broken }; // lo rompe el primer tiro que la cruza

	int cell = 0;
	int direction = East;
	Glass glass = Glass::Whole;
	bool isOutside = false; // da al paisaje, y no a otra celda
};

// El paisaje que se ve por las que dan afuera. Donde hay sitios a oscuras es de noche; si no, de día o al atardecer, según
// la semilla. Si hay zonas al aire libre (outdoors.h), solo cuentan ellas: un sótano a oscuras no hace de noche.
enum class Sky { Day, Sunset, Night }; // los números son los de shaders.h
Sky skyOf(const Blueprint& blueprint);

// ¿Cabe una ventana en ese lado de esa celda? Hace falta una pared, y que no sea la de una escalera.
bool fitsWindow(const Blueprint& blueprint, int cell, int direction);

// Pone en un laberinto las ventanas del plano (ver Maze::windows). Las que dan a una celda sin ningún paso dan afuera.
void openWindows(Maze& maze, const Blueprint& blueprint);

// Reparte ventanas por las paredes en las que no hay nada: unas dan afuera, y otras, a un sitio del laberinto al que se
// tarda en llegar. Una misma semilla las pone siempre en los mismos sitios.
std::vector<WindowPlan> placeWindows(const Blueprint& blueprint);

} // namespace meshmaze
