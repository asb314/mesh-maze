#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// El gas tóxico llena celdas enteras y, como la niebla (fog.h), no deja ver de lejos: ni al jugador ni a los vigilantes, a los
// que no les hace nada. Quien lo respira se va ahogando y, al llegar al tope, pierde un corazón. Los colores son solo para
// verlo: todos hacen lo mismo.
//
// Además marea: la vista se balancea y se ve doble, también un rato después de salir. No cambia nada de la partida: se anda y se
// apunta igual.
//
// Con la careta puesta se respira bien, pero se ve peor: solo por sus dos cristales, que además se empañan. Se pone y se quita
// cuando se quiera. Hay que encontrarla; si hay gas y no está en ningún sitio, el jugador la lleva desde el principio, como la
// linterna. El traje también protege.
inline constexpr double kGasSeconds = 1.6;	 // lo que se aguanta sin perder un corazón: dos celdas, sin pararse
inline constexpr double kDizzySeconds = 6;	 // lo que tarda en pasarse del todo el mareo, si se ha respirado durante kGasSeconds
inline constexpr int kMostGassed = 7;		 // celdas seguidas de las que se sale vivo sin ella
inline constexpr double kMaskSeconds = 0.35; // lo que se tarda en ponérsela

// ¿Lleva el jugador la careta desde el principio?
bool startsWithMask(const Blueprint& blueprint);

// Reparte hasta `count` nubes, cada una de un color: la primera, en el camino a la salida. La mitad de las veces deja la careta
// donde se llega sin cruzar ninguna; las demás, la lleva el jugador. Una misma semilla las pone siempre igual.
void placeGas(Blueprint& blueprint, int count);

} // namespace meshmaze
