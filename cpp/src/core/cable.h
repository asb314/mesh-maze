#pragma once

#include "core/blueprint.h"

#include <vector>

namespace meshmaze {

// Los cables rotos: cuelgan del techo y, cada pocos segundos, sueltan una descarga. Avisan antes, chisporroteando cada vez más. A quien
// pillan en su celda le quitan un corazón, menos si lleva el traje: se cruza justo después. Sobre un estanque, la descarga llega a todo
// el agua. Los vigilantes saben dónde están, y solo les dan si van corriendo detrás del jugador. En el plano son una cosa más de las que
// hay en una celda (ItemKind::Cable).
inline constexpr double kCableRest = 2.4;	 // segundos en los que solo se le escapa alguna chispa
inline constexpr double kCableWarning = 0.8; // los que avisa
inline constexpr double kCableStrike = 0.5;	 // y los que dura la descarga
inline constexpr double kCablePeriod = kCableRest + kCableWarning + kCableStrike;

// Uno durante la partida.
struct Cable {
	int cell = 0;
	std::vector<int> reach; // las celdas a las que llega la descarga, empezando por la suya
	double time = 0;		// los segundos que lleva; no vuelve a cero
	unsigned struckPlayers = 0; // a quién ha dado ya esta descarga, un bit cada uno
	unsigned struckGuards = 0;

	bool isLive() const; // está soltando la descarga
	double secondsLeft() const; // los que faltan para la próxima; 0, si está en ella
	void step(double seconds);
};

// Cuánto chisporrotea en ese momento de su tiempo, de 0 a 1. Con 1, da.
double sparkAt(double time);

// ¿Cabe uno en esa celda? Hacen falta el techo entero y que no sea el inicio, ni una salida, ni un sitio en el que se aparece de golpe.
bool fitsCable(const Blueprint& blueprint, int cell);

// Cómo empieza: cada uno a su tiempo, según dónde esté.
Cable setCable(const Blueprint& blueprint, int cell);

// Los reparte por los pasillos, lejos del inicio y de los demás peligros. Una misma semilla los pone siempre en los mismos sitios.
void placeCables(Blueprint& blueprint, int count);

} // namespace meshmaze
