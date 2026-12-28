#pragma once

namespace meshmaze {

// La dificultad con la que se juega la campaña, como en DOOM: el laberinto es el mismo, y cambian los vigilantes y la vida del
// jugador. De paseo no hay ninguno. La de los laberintos al azar es otra cosa (difficulty.h): dice qué se pone en ellos.
// El orden se guarda en el progreso. En el menú dan la vuelta, y así Stroll queda justo antes de Calm.
enum class Skill { Calm, Normal, Nightmare, Stroll };
inline constexpr int kSkillCount = 4;

struct SkillTraits {
	double speed;		// lo que corren los vigilantes, contando 1 como lo normal
	double sight;		// y lo lejos que ven
	int hearts;			// con cuántos corazones se empieza
	bool areClever;		// trabajan todos en equipo, los del plano y los que no (search.h)
	double riseSeconds; // a los cuántos segundos se levanta uno que ha caído; 0, nunca. Un jefe no se levanta
	bool hasGuards = true; // si no, se quitan todos al empezar (ver planToPlay, en blueprint.h)
};
const SkillTraits& traitsOf(Skill skill);

// Como se llama en los ficheros: `stroll`, `calm`, `normal` o `nightmare`.
const char* fileNameOf(Skill skill);

} // namespace meshmaze
