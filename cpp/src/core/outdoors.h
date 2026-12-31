#pragma once

#include "core/blueprint.h"

#include <cstdint>
#include <vector>

namespace meshmaze {

// Las zonas al aire libre. El campo (Material::Field) tiene hierba, setos entre dos celdas sin paso y una valla donde se acaba; sus celdas
// sin ningún paso son arboledas. Al aire libre (Material::OpenAir) hay azoteas, con almenas donde se acaban, y las celdas sin paso son solo aire.
enum class Space {
	Inside, // bajo techo, o de piedra
	Grove,  // una arboleda: ni se entra ni se ve a través
	Open,   // con el cielo encima
};

// Cada celda. No hace falta pintar el aire de encima del campo: lo que hay sobre una celda al aire libre, si no se puede entrar, también es aire.
std::vector<Space> spacesOf(const Maze& layout, const std::vector<Material>& materials);
bool hasOutdoors(const std::vector<Material>& materials);

// Los lados por los que se ve el aire libre, el hueco de una sala alta (hall.h) o lo que hay tras un muro bajo (low_wall.h), para Maze::airs: por ahí
// se ve y se dispara, pero no se pasa. Vacío, si no hay nada de eso.
std::vector<std::uint8_t> listAirs(const Maze& layout, const std::vector<Material>& materials);

bool isAirAt(const Maze& layout, const std::vector<Material>& materials, int cell, int direction); // uno solo: ahí no hay pared

// Las paredes que hay que dibujar: de `panels`, sin las que dan al aire, y además las fachadas y los tejados, que se ven desde fuera.
std::vector<Panel> listOutdoorWalls(const Maze& layout, const std::vector<Panel>& panels, const std::vector<Material>& materials);

// Donde se acaba una celda al aire libre en la que se puede estar: una valla en el campo y almenas en una azotea, también si al lado hay campo. Y
// donde se acaba una galería, en una sala alta: esas son siempre como las de una azotea. Y los muros bajos, cada uno una sola vez.
struct Railing {
	int cell = 0;
	int direction = East;
	bool isBattlement = false; // o barandilla, según de qué sea
	Material material = Material::Castle; // el de las almenas
	bool isLowWall = false; // si es de Field, un seto bajo
};
std::vector<Railing> listRailings(const Maze& layout, const std::vector<Material>& materials);
Panel lowWallAt(const Maze& layout, const Railing& railing); // el murete de unas almenas: una pared cortada a la altura de kRailHeight, desde su suelo

// De qué es, por fuera (facadeOf), el edificio en el que está esa celda: en una azotea, el que hay debajo; en un balcón o una pasarela sobre el campo, el de al lado.
// Un puente entre dos prados es de madera, y en el propio campo todo es como en un castillo.
Material materialUnder(const Maze& layout, const std::vector<Material>& materials, int cell);
// Y de qué es una escalera de peldaños: al aire libre, de lo mismo que el edificio al que sube, o de madera.
Material materialOfStair(const Maze& layout, const std::vector<Material>& materials, int cell);

// A qué altura está el campo; el paisaje sigue desde ahí. Sin campo, por debajo de todo. En la costa, lo que hay alrededor es el mar: llega a
// donde la de las celdas inundadas que haya al aire libre o, si no hay ninguna, un poco por debajo de la playa. En órbita no hay suelo: kNoGround.
inline constexpr double kNoGround = -1000; // también en shaders.h
double groundOutside(const Blueprint& plan);

} // namespace meshmaze
