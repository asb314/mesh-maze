#pragma once

#include "core/blueprint.h"

#include <optional>

namespace meshmaze {

// Un rectángulo de celdas de una planta.
struct BlockArea {
	Cell corner = {0, 0, 0}; // la celda de más al noroeste
	int width = 1;
	int depth = 1;

	bool contains(const Cell& cell) const;
	bool operator==(const BlockArea&) const = default;
};

// El que tiene esas dos celdas en dos esquinas opuestas. La planta es la de la primera.
BlockArea areaBetween(const Cell& one, const Cell& other);

// Un trozo de una planta, para repetirlo en otro sitio: el editor lo copia, le da la vuelta y lo pega. Va en un plano pequeño, de
// una sola planta.
// Lleva lo que puede haber muchas veces: los pasos, las puertas sin llave, las ventanas, las paredes, la luz, el agua, las cosas
// del suelo... Lo que es único o va contado no se copia y, al pegarle algo encima, se queda donde está: el inicio, las salidas, las
// puertas de color con sus llaves, los teletransportes, los vigilantes, la linterna, el ídolo y el amigo. Las subidas tampoco: van de
// una planta a otra.
Blueprint copyBlock(const Blueprint& plan, const BlockArea& area);

// Lo pone con su esquina noroeste en esa celda. Lo que se sale del nivel se pierde, y los pasos de alrededor no cambian.
// Después hay que quitar lo que ya no quepa: lo hace Editor::commit.
void pasteBlock(Blueprint& plan, const Blueprint& block, const Cell& corner);

// Deja esas celdas cerradas y vacías, menos lo que no se copia. Las paredes siguen siendo de lo mismo.
void wipeBlock(Blueprint& plan, const BlockArea& area);

Blueprint turnBlock(const Blueprint& block);   // un cuarto de vuelta a la derecha
Blueprint mirrorBlock(const Blueprint& block); // como en un espejo: el este pasa al oeste

} // namespace meshmaze
