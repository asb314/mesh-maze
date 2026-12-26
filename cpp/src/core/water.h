#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Las celdas inundadas, llenas de agua hasta el techo. Dentro se nada en las seis direcciones, también con gravedad, más
// despacio que andando y con el aire contado. Los vigilantes no se meten, y desde fuera nadie ve al que está dentro.
//
// En un estanque el agua llega a la rodilla: se anda más despacio, y el chapoteo atrae a los vigilantes que haya cerca, que sí
// se meten. Se dibuja a ras de suelo, y al que está dentro, hundido.
//
// En una celda inundada puede haber corriente: lleva a quien nade por ella, también si no hace nada. A favor se va muy deprisa, y
// en contra se avanza muy poco, así que lo que falta es el aire.
//
// El agua tóxica es como el suelo que quema (fire.h): quien la toca se va envenenando y, al llegar al tope, pierde un corazón.
// Dos celdas seguidas se cruzan sin perder nada; tres, no. Con el traje no hace nada.
inline constexpr double kAirSeconds = 15;  // lo que se aguanta sin respirar
inline constexpr double kDrownSeconds = 2; // y después, lo que se tarda en perder cada corazón
inline constexpr double kGaspSeconds = 2;  // lo que se tarda en recuperar todo el aire
inline constexpr double kSwimPace = 0.75;  // la parte de la velocidad de volar a la que se nada

inline constexpr double kCurrentPace = 0.45; // y la parte a la que lleva la corriente: en contra queda menos de la mitad

// Celdas inundadas seguidas que da tiempo a cruzar sin perder ningún corazón. En contra de la corriente cuentan más (Maze::effortOf).
inline constexpr int kMostSwum = 18;

inline constexpr double kWadePace = 0.65;  // la parte de la velocidad de andar que queda en un estanque
inline constexpr double kWadeDepth = 0.12; // lo que se hunde uno, en celdas
inline constexpr double kWadeSeconds = 0.25; // y lo que tarda
inline constexpr int kWadeNoise = 5;	   // a cuántos pasos se oye andar por él
inline constexpr int kPlungeNoise = 8;	   // y caer dentro

inline constexpr double kToxicSeconds = 2.5; // lo que se aguanta en el agua tóxica
inline constexpr int kMostToxic = 7;		 // celdas seguidas de las que se sale vivo

// ¿Puede haber agua de esa clase en esa celda? En el inicio no: ahí se cura uno. Tampoco donde quema el suelo ni donde hay un
// ascensor. Un estanque necesita además gravedad y suelo, sin teletransporte.
bool fitsWater(const Blueprint& blueprint, int cell, Water water);

// Hacia dónde empuja la corriente a quien está en ese punto, con longitud 1; donde no la hay, 0. Lo lleva por el medio del pasillo o
// de la trampilla: así dobla las esquinas sin engancharse.
Vec3 pushAt(const Blueprint& blueprint, const Vec3& position);

// Una celda inundada de la que se saldría el agua, por un lado o por el suelo, o -1. Sin gravedad se queda donde está.
int findSpill(const Blueprint& blueprint);

// Quita los pasos que llevan al agua: lo que queda es por donde van los vigilantes.
void closeWater(Maze& maze, const Blueprint& blueprint);

// Inunda hasta `count` rincones a los que solo se entra por arriba. Con la misma semilla, siempre los mismos.
void placeWater(Blueprint& blueprint, int count);

// Pone corriente en hasta `count` de esos rincones. Unas llevan al fondo, y lo difícil es salir; otras, hacia la salida, y lo
// difícil es entrar. Siempre da tiempo a ir y volver.
void placeCurrents(Blueprint& blueprint, int count);

// Reparte hasta `count` estanques de esa clase por el suelo. Los tóxicos, tan pequeños que se cruzan sin perder nada, y donde
// no haya nada que coger.
void placePonds(Blueprint& blueprint, int count, Water kind);

} // namespace meshmaze
