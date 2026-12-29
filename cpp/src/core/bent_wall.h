#pragma once

#include "core/blueprint.h"

#include <string>

namespace meshmaze {

// Las paredes torcidas (Maze::bends). Cada esquina de la cuadrícula se puede apartar un poco de su sitio, la misma en todas las plantas, y las
// paredes que salen de ella van detrás: así van en cualquier ángulo, y una sala puede ser redonda, y un pasillo, ir en diagonal.
//
// Sigue siendo el mismo laberinto: las mismas celdas y los mismos pasos. Una esquina nunca llega a la cruz por la que se anda, del medio de
// cada celda al de cada paso, y por eso los vigilantes, los caminos y las comprobaciones no se enteran.

// ¿Puede quedar ahí esa esquina? Donde hay algo hecho a la medida de la celda, no: una escalera de peldaños, un montacargas, agua, una puerta...
// Las celdas de alrededor tienen que seguir siendo convexas, y las esquinas de los bordes no salen del laberinto.
bool fitsBend(const Blueprint& blueprint, int x, int z, const Bend& bend);

// Lo más cerca que puede quedar de ese punto, que va en celdas.
Bend bendTowards(const Blueprint& blueprint, int x, int z, const Vec3& point);

// La aparta de su sitio, o la devuelve.
void setBend(Maze& maze, int x, int z, const Bend& bend);

// Devuelve a su sitio las que ya no pueden estar donde están.
void dropBends(Blueprint& blueprint);

// Hace redonda esa sala: aparta sus esquinas, las de las paredes, hasta el óvalo que cabe entre esas dos celdas.
void roundRoom(Blueprint& blueprint, int one, int other);

// Pone en fila las esquinas que quedan cerca de la línea que une esos dos puntos: una escalera de paredes se convierte en una pared recta.
void alignCorners(Blueprint& blueprint, const Vec3& from, const Vec3& to);

// Aparta al azar todas las que puede, más o menos: `amount` va de 0 a kMaxBends (level.h).
void bendWalls(Blueprint& blueprint, int amount, const std::string& seed);

} // namespace meshmaze
