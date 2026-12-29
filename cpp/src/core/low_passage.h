#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Los pasadizos bajos: celdas con el techo a kLowHeight del suelo (maze.h), por las que hay que ir agachado. Se va más despacio, pero
// ahí dentro solo ve al jugador quien está justo delante de la boca, y los vigilantes no caben: solo lo siguen las arañas, que son
// pequeñas. Hacen falta gravedad y todo el suelo: ni trampillas ni agua.

// ¿Puede serlo esa celda? Dentro no cabe nada más alto: solo un cristal o una llave, en el suelo. Tampoco va por la ronda de un
// vigilante, ni por donde pasan los clavos.
bool fitsLow(const Blueprint& blueprint, int cell);

// Los apunta en un laberinto (ver Maze::lows).
void markLows(Maze& maze, const Blueprint& blueprint);

// El medio de una celda, donde flota lo que se coge: en un pasadizo bajo, cerca del suelo, y en un suelo elevado, más arriba.
inline constexpr double kLowDrop = 0.28;
Vec3 middleOf(const Maze& maze, int cell);

// Cierra los pasos a ellos: queda por donde andan los que no caben.
void closeLows(Maze& maze, const Blueprint& blueprint);

// Lo que hay que dibujar: el techo de cada uno y, sobre cada boca, la pared que falta hasta arriba. `layout` ya los tiene apuntados.
std::vector<Panel> listLowPanels(const Maze& layout);

// Convierte en eso algunos trozos de pasillo, lejos del inicio. Una misma semilla elige siempre los mismos.
void placeLows(Blueprint& blueprint, int count);

} // namespace meshmaze
