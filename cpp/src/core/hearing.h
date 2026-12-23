#pragma once

#include "core/session.h"

namespace meshmaze {

// Con qué fuerza llega un sonido a cada oído, de 0 a 1.
struct Hearing {
	double left = 0;
	double right = 0;
};

// Cómo se oye a los vigilantes desde donde está el jugador. El sonido no atraviesa paredes: viene por
// los pasillos. Así, suena fuerte el que puede llegar pronto, y por el lado por el que llegaría.
Hearing hearGuards(const Session& session);

// Lo mismo con la salida, que suena cuando ya queda poco camino. Una puerta cerrada la calla.
Hearing hearExit(const Session& session);

// Cuánto resuena el sitio en el que está el jugador: 0 en un recodo y 1 en un pasillo recto muy largo.
double measureEcho(const Session& session);

} // namespace meshmaze
