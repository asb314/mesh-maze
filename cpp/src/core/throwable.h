#pragma once

#include "core/maze.h"
#include "core/missile.h"
#include "core/weapon.h"

#include <optional>
#include <vector>

namespace meshmaze {

// Lo que se recoge para lanzarlo, además del puñal: botellas, que se rompen y hacen ruido, granadas y bombas de humo.
enum class Throwable { Bottle, Grenade, SmokeBomb };
inline constexpr int kThrowableCount = 3;
inline constexpr int kThrowablesFound = 2; // los que hay en cada sitio
inline constexpr int kMostThrowables = 6;  // y los que se pueden llevar en una arena, donde vuelven a salir
ItemKind itemOf(Throwable kind);
std::optional<Throwable> throwableOf(ItemKind kind); // vacío si no es para lanzarlo
MissileKind missileOf(Throwable kind);

// Lo que tarda en explotar una granada si no da antes a nadie, y en abrirse una bomba de humo que no llega a caer.
inline constexpr double kGrenadeSeconds = 2;
inline constexpr double kSmokeFuse = 1.2;

// La velocidad con la que sale de la mano algo que va en arco. `forward` es hacia donde se mira, y mide 1.
Vec3 lobTowards(const Vec3& forward, bool gravity);

// Lo que le ha pasado en un instante a algo que va en arco.
struct Bounce {
	bool isOutside = false; // ha salido por una ventana: se ha perdido
	bool isOnFloor = false;
	bool isLoud = false; // ha dado un golpe que se oye
	std::vector<Hit::Crossing> windows = {}; // las ventanas que ha cruzado
};
// Avanza un instante: cae, rebota en paredes, suelos y techos y, por el suelo, rueda cada vez más despacio. `isWet`: está dentro del agua, que
// la frena. A quién le da lo mira la partida.
Bounce stepLob(const Maze& walls, bool gravity, bool isWet, Missile& missile, double seconds);

} // namespace meshmaze
