#pragma once

#include "core/hearing.h"
#include "core/random.h"
#include "core/session.h"

#include <string>
#include <vector>

namespace meshmaze {

// Los monstruos, por su aspecto: cada uno tiene su voz. Los tres primeros son vigilantes corrientes, y el coloso, un jefe.
enum class Beast { Serpent, Worm, Brute, Trilobite, Soldier, Spider, Spiderling, Colossus, Wraith, Flyer, Pursuer, Guest, Bellhop, Cook };
inline constexpr int kBeastCount = 14;
inline constexpr int kPlainBeasts = 3;
inline constexpr int kZombieBeasts = 3; // los tres últimos son zombis
// El de un vigilante de la partida. El dibujo que le toca es el mismo (render/figure.h).
Beast beastOf(const Session& session, std::size_t guard);
const char* nameBeast(Beast beast); // como en los ficheros de assets/sounds y, detrás de `monster_`, en los de assets/sprites

// Lo que grita: al descubrir al jugador, de vez en cuando, cuando le dan y al morir.
enum class Cry { Sight, Idle, Pain, Death };
inline constexpr int kCryCount = 4;

struct HeardCry {
	Beast beast = Beast::Serpent;
	Cry cry = Cry::Sight;
	Hearing hearing;
};
std::string cryFile(Beast beast, Cry cry); // su grabación: "serpent_sight"
bool hasCry(Beast beast, Cry cry);		   // una araña pequeña solo se oye al morir, y a un perseguidor nada le duele

// Escucha a los monstruos: compara cómo están ahora con cómo estaban, y no cambia nada de la partida.
class CryListener {
public:
	explicit CryListener(const Session& session);

	// Hay que llamarla en cada fotograma. Devuelve los gritos que empiezan ahora y llegan hasta el jugador.
	std::vector<HeardCry> listen(const Session& session, double seconds);

private:
	struct Known {
		bool isAlive = true;
		bool isChasing = false;
		bool isHurting = false;
		double wait = 0; // segundos hasta su próximo gruñido
	};
	std::vector<Known> m_guards;
	std::vector<bool> m_spiderlings; // las que estaban vivas
	Random m_random;
};

} // namespace meshmaze
