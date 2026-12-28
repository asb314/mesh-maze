#pragma once

#include "core/blueprint.h"

#include <string>
#include <vector>

namespace meshmaze {

// Las arenas: los laberintos para jugar todos contra todos (versus.h) y para aguantar oleadas (horde.h). Cómo son:
// - Todo son vueltas. Un callejón sin salida es una trampa para quien huye, y un aburrimiento para quien persigue.
// - La mejor arma está en medio, donde se llega de todas partes, y lo demás, repartido: hay que moverse para ir bien armado.
// - Se puede aparecer en cualquier sitio tranquilo, así que no hace falta señalarlos.

// Las hechas a mano. Están dibujadas en arena_drawings.cpp, en el formato de los ficheros de nivel.
struct Arena {
	const char* id;	  // con el que se guarda la última elegida: no cambiarlo
	const char* name; // en inglés; al enseñarlos pasan por tr
	const char* tip;
	const char* drawing;
};
const std::vector<Arena>& listArenas();
extern const char* const kPlainArenaTip; // el de las demás
Blueprint createArena(const Arena& arena);

// Y una al azar. La misma semilla da siempre la misma.
inline constexpr const char* kRandomArena = "random"; // con lo que se guarda que se quiere una de estas
enum class ArenaSize { Small, Medium, Large };
inline constexpr int kArenaSizeCount = 3;
Blueprint createRandomArena(ArenaSize size, const std::string& seed);

// Prepara cualquier laberinto para jugar en él todos contra todos, o a aguantar oleadas: quita lo que es de buscar la salida (vigilantes,
// llaves, cristales, ídolo...) y, si no tiene armas, las reparte. Lo demás se queda: agua, fuego, trampas, prensas, teletransportes...
Blueprint arenaOf(Blueprint blueprint);

// Las celdas en las que se puede aparecer: a las que se llega, y sin nada dentro ni nada que haga daño. Siempre hay alguna.
std::vector<int> listSpots(const Blueprint& blueprint);

} // namespace meshmaze
