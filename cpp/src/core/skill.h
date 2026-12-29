#pragma once

namespace meshmaze {

// La dificultad con la que se juega, como en DOOM: el laberinto es el mismo, y cambian los vigilantes y la vida del
// jugador. De paseo no hay ninguno. La de los laberintos al azar es otra cosa (difficulty.h): dice qué se pone en ellos.
// El orden se guarda en el progreso. En el menú dan la vuelta, y así Stroll queda justo antes de Calm.
enum class Skill { Calm, Normal, Nightmare, Stroll };
inline constexpr int kSkillCount = 4;

struct SkillTraits {
	double speed;		// lo que corren los vigilantes, contando 1 como lo normal
	double sight;		// lo lejos que ven
	double pause;		// lo que tardan en reaccionar al ver a alguien
	double memory;		// cuánto siguen a quien dejan de ver
	double hearing;		// y desde cómo de lejos oyen un ruido
	bool doLead;		// disparan adonde estará quien se mueve, no adonde está
	int hearts;			// con cuántos corazones se empieza
	bool areClever;		// trabajan todos en equipo, los del plano y los que no (search.h)
	double riseSeconds; // a los cuántos segundos se levanta uno que ha caído; 0, nunca. Un jefe no se levanta
	bool hasGuards = true; // si no, se quitan todos al empezar (ver planToPlay, en blueprint.h)
};
const SkillTraits& traitsOf(Skill skill);

// En qué dificultades está un vigilante. Así un nivel tiene más cuanto más difícil, y puestos donde hacen falta.
enum class Presence { Always, FromNormal, OnlyNightmare };
inline constexpr int kPresenceCount = 3;
bool isPresent(Presence presence, Skill skill); // de paseo, ninguno

// Como se llama en los ficheros: `stroll`, `calm`, `normal` o `nightmare`.
const char* fileNameOf(Skill skill);

} // namespace meshmaze
