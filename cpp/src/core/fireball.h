#pragma once

#include "core/vec3.h"

namespace meshmaze {

// Una bola de fuego, de las que lanzan los tiradores y el jefe (guard.h). Va recta y se la ve venir: basta con apartarse. Si da a
// un monstruo de otra clase, le duele, y se pelean. La mueve Session::stepFireballs.
struct Fireball {
	int thrower = 0; // qué vigilante la ha lanzado
	Vec3 position;
	Vec3 previous; // la de un instante antes, para dibujarla sin tirones
	Vec3 direction;		  // mide 1
	double age = 0;		  // segundos volando
	double burstAge = -1; // los que hace que reventó; si aún vuela, menos de 0

	bool isFlying() const { return burstAge < 0; }
};

// Celdas por segundo. El jugador anda a 1,7 y vuela a 1,9: corriendo delante de ella, lo alcanza.
inline constexpr double kFireballSpeed = 2.6;
// A esta distancia de su línea, da al jugador. En un pasillo queda sitio para apartarse.
inline constexpr double kFireballReach = 0.22;
inline constexpr double kBurstSeconds = 0.3; // lo que se la ve reventar

} // namespace meshmaze
