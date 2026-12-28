#pragma once

#include "core/level.h"
#include "core/maze.h"

#include <string>
#include <vector>

namespace meshmaze {

// El aspecto del laberinto: de qué es cada pared y qué lleva encima. No cambia las reglas; está para
// orientarse, porque sin nada que las distinga todas las paredes parecen la misma.

// De qué material es cada celda. Con Material::Mixed, el laberinto se parte en zonas, cada una de un
// material distinto. Una zona es un trozo seguido: se puede recorrer entera sin salir de ella.
std::vector<Material> paintCells(const Maze& layout, Material material, const std::string& seed);

// Cosas sueltas que rompen la monotonía y sirven de referencia.
enum class Detail { None, Crack, Pipe };

// Un panel separa dos celdas, y cada cara es del material de la suya. Pero al aire libre (outdoors.h) se ve la pared de fuera del
// edificio, y el techo de un castillo es de madera.
struct PanelLook {
	Material low = Material::Plain;	 // la cara que da a la celda de menor coordenada
	Material high = Material::Plain; // la otra
	Detail detail = Detail::None;
	// Si esa cara está al aire libre: le da el sol.
	bool isLowOutside = false;
	bool isHighOutside = false;
	// Por qué lados sigue igual cada cara en el panel de al lado: un bit por lado, los de menor coordenada primero. Sin la cuadrícula, ahí
	// no se dibuja el borde.
	int lowJoins = 0;
	int highJoins = 0;
};

// El aspecto de cada panel, en el mismo orden. Una misma semilla pone los detalles en los mismos sitios.
std::vector<PanelLook> dressPanels(
	const Maze& layout,
	const std::vector<Panel>& panels,
	const std::vector<Material>& cells,
	const std::string& seed
);

} // namespace meshmaze
