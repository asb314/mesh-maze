#pragma once

#include "core/vec3.h"

#include <optional>

namespace meshmaze {

// Lo que vuela y se ve venir.
enum class MissileKind {
	Fireball, // la que lanza un tirador o un jefe (guard.h). Si da a un monstruo de otra clase, se pelean
	Plasma,	  // una descarga del rifle del jugador
	Rocket,	  // su cohete, que explota como un barril
	Bottle,	  // una botella que lanza el jugador. No hace daño: el ruido se lleva a los vigilantes a donde se rompe
	Knife,	  // su puñal. Se queda en el suelo donde cae, para volver a cogerlo
	Grenade,  // una granada: va en arco, rebota y explota a los dos segundos o al dar a alguien
	SmokeBomb, // y una bomba de humo, que al caer suelta una nube (smoke.h)
};
inline constexpr int kMissileKindCount = 7;

// Va recto hasta dar en algo, menos las granadas y las bombas de humo (stepLob, en throwable.h). Lo mueve Session::stepMissiles.
struct Missile {
	MissileKind kind = MissileKind::Fireball;
	std::optional<int> thrower; // qué vigilante lo ha lanzado; si ha sido el jugador, nada
	int shooter = 0;			// y entonces, qué persona
	int damage = 1;
	int lastCell = -1; // la última celda por la que ha pasado de las que se puede ir andando
	Vec3 position;
	Vec3 previous; // la de un instante antes, para dibujarlo sin tirones
	Vec3 direction;		  // mide 1
	Vec3 velocity = {0, 0, 0}; // solo de las que van en arco, que cambian de velocidad. En celdas por segundo
	double rolled = 0;		   // y lo que llevan recorrido, para dibujar las vueltas que dan
	double bounceAge = 1e6;	   // segundos desde su último golpe
	double age = 0;		  // segundos volando
	double burstAge = -1; // los que hace que reventó; si aún vuela, menos de 0

	bool isFlying() const { return burstAge < 0; }
	bool isLobbed() const { return kind == MissileKind::Grenade || kind == MissileKind::SmokeBomb; }
};

// Celdas por segundo. El jugador anda a 1,7 y vuela a 1,9: corriendo delante de una bola de fuego, lo alcanza. Las de lo suyo
// están en weapon.cpp.
inline constexpr double kFireballSpeed = 2.6;
inline constexpr double kBottleSpeed = 6;
inline constexpr double kKnifeSpeed = 9;
// A esta distancia de su línea, da al jugador. En un pasillo queda sitio para apartarse.
inline constexpr double kFireballReach = 0.22;
// A cuántos pasos se oye una botella al romperse, y lo que se tarda en poder lanzar otra cosa.
inline constexpr int kBottleNoise = 9;
inline constexpr double kThrowSeconds = 0.5;
inline constexpr int kKnifeDamage = 2; // lanzado hace más daño que pinchando
// Lo que se los ve reventar.
inline constexpr double kBurstSeconds = 0.3;
inline constexpr double kBlastSeconds = 0.45; // una explosión: la de un barril y la de un cohete

} // namespace meshmaze
