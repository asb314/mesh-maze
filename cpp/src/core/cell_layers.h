#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Lo que un plano guarda para cada celda: las paredes, la luz, el agua, la música... Está todo en una tabla, en cell_layers.cpp, y estas
// funciones la recorren. Para guardar algo más basta con una línea en ella y otra en la de las letras del fichero (blueprint_text.cpp).
// Lo que está en el laberinto (Maze: las salas altas, los peldaños, los suelos elevados...) va aparte, porque está vacío mientras no se usa.

// Lo deja todo sin nada, con las medidas que tenga el laberinto.
void clearLayers(Blueprint& plan);

// Lo mismo, en una sola celda.
void clearLayersAt(Blueprint& plan, int cell);

void copyLayersAt(const Blueprint& from, int cell, Blueprint& to, int there);

// Solo lo que sigue más allá del borde al agrandar un plano: las paredes, la luz... El agua, el fuego o las prensas, no.
void spreadLayersAt(const Blueprint& from, int cell, Blueprint& to, int there);

bool hasSameLayersAt(const Blueprint& one, const Blueprint& other, int cell);

} // namespace meshmaze
