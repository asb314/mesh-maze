#pragma once

#include "core/game_event.h"

#include <vector>

namespace meshmaze {

// Una sacudida del mando. Lleva dos motores: el grave da golpes y el agudo, cosquilleos. Los dos van de 0 a 1.
struct Rumble {
	double heavy = 0;
	double light = 0;
	double seconds = 0;

	double strength() const { return heavy + light; }
};

// Lo que se nota de lo que acaba de pasar: los disparos, los golpes y las heridas de quien juega. Si pasan varias cosas a la vez, la más
// fuerte.
Rumble rumbleOf(const std::vector<GameEvent>& events);
// Una explosión, según lo fuerte que se oiga, de 0 a 1.
Rumble rumbleOfBlast(double loudness);

} // namespace meshmaze
