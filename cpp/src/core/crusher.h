#pragma once

#include "core/blueprint.h"

namespace meshmaze {

// Las prensas, como las de DOOM: un techo que cae de golpe cada pocos segundos, se queda un momento abajo y vuelve a subir
// despacio. Avisa temblando un poco antes. Al que pilla debajo lo aplasta: el jugador vuelve al inicio, y un vigilante no se
// levanta. Los vigilantes de ronda esperan a que acabe de subir; los que corren detrás del jugador no miran, y ahí está el truco.
inline constexpr double kCrusherWait = 2.2;	   // segundos que pasa arriba
inline constexpr double kCrusherWarning = 0.6; // y los últimos, temblando
inline constexpr double kCrusherFall = 0.25;
inline constexpr double kCrusherRest = 0.5; // los que se queda abajo
inline constexpr double kCrusherRise = 1.1;
inline constexpr double kCrusherPeriod = kCrusherWait + kCrusherFall + kCrusherRest + kCrusherRise;
inline constexpr double kCrusherGap = 0.75;	   // con menos hueco que este no se cabe debajo
inline constexpr double kCrusherCaution = 1.5; // si le queda menos para caer, no da tiempo a cruzarla despacio
inline constexpr double kCrusherEdge = 0.15;	 // a quien solo asoma fuera esto, también lo pilla (al jugador no: lo aparta)
inline constexpr int kCrusherDamage = 10;	   // lo que le hace a un jefe, que es más duro que ella

// Una durante la partida.
struct Crusher {
	int cell = 0;
	double time = 0; // por dónde va: empieza a contar al llegar arriba

	double height() const; // el hueco que deja: de 0, abajo, a 1
	bool isLow() const { return height() < kCrusherGap; }
	bool isShaking() const { return time < kCrusherWait && time > kCrusherWait - kCrusherWarning; }
	double secondsLeft() const; // los que faltan para que no se quepa debajo; 0, si ya no se cabe
	void step(double seconds);
	void bounce(); // ha dado con algo duro: vuelve a subir
};

// ¿Cabe una en esa celda? Hacen falta todo el suelo y todo el techo, y nada en sus paredes que no se pueda aplastar: ni puertas
// ni ventanas. Tampoco va en el inicio, ni en una salida, ni al lado de otra. Un cristal o una llave, sí: son el cebo.
bool fitsCrusher(const Blueprint& blueprint, int cell);

// Cómo empieza: cada una a su tiempo, según dónde esté. Así, varias seguidas no caen a la vez.
Crusher setCrusher(const Maze& maze, int cell);

// Las reparte por los pasillos, lejos del inicio. Una misma semilla las pone siempre en los mismos sitios.
void placeCrushers(Blueprint& blueprint, int count);

} // namespace meshmaze
