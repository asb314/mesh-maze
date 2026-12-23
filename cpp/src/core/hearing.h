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

} // namespace meshmaze
