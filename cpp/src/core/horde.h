#pragma once

#include "core/blueprint.h"
#include "core/skill.h"

#include <string>
#include <vector>

namespace meshmaze {

// Aguantar oleadas, como en el «Horde Mode» de Quake: en una arena (arena.h), una persona sola o varias juntas contra los vigilantes que van
// llegando. Cada tres oleadas viene un coloso, y al caer deja libre una de las mejores armas. Quien cae vuelve en la oleada siguiente, si alguien
// sigue en pie; si no, se ha acabado.

// Lo que se puede elegir: cuántas hay que aguantar para ganar; 0, sin fin.
inline constexpr int kWaveChoices[] = {3, 6, 9, 0};

inline constexpr int kBossWaves = 3;			 // cada cuántas viene un coloso
inline constexpr double kFirstBreak = 6;		 // segundos hasta la primera oleada
inline constexpr double kWaveBreak = 10;		 // y de una a otra, para recoger lo que haga falta
inline constexpr double kComeSeconds = 1.2;		 // entre un vigilante y el siguiente
inline constexpr double kHordeCorpseSeconds = 6; // los caídos desaparecen, y dejan su sitio a otro
inline constexpr double kMercySeconds = 1;		 // tras un golpe, el tiempo en que nadie más le hace nada: varios a la vez lo tumbarían en un momento
inline constexpr double kStreakSeconds = 3;		 // derribando a otro antes de este tiempo, vale más: el segundo, el doble; el tercero, el triple...
inline constexpr int kMostStreak = 5;
inline constexpr int kWaveBonus = 20; // puntos por oleada aguantada, multiplicados por cuál es

// Las armas que guardan los colosos, en el orden en que las dejan libres.
inline constexpr ItemKind kGuardedWeapons[] = {ItemKind::Plasma, ItemKind::Launcher};

// Quiénes vienen en esa oleada, por orden. Cada vez son más, y de más clases. Los espectros no vienen: casi ninguna arena tiene espejos.
std::vector<GuardKind> listWave(int wave, int players, Skill skill, const std::string& seed);
// Cuántos hay a la vez en la arena, como mucho.
int mostAtOnce(int wave, int players);

extern const char* const kHordeTip; // el consejo con el que se empieza, en inglés

int pointsFor(GuardKind kind);
int biteOf(GuardKind kind); // los corazones que quita al tocar a alguien: aquí no atrapan a la primera

// Prepara una arena: pone todos los vigilantes que pueden llegar a estar a la vez. Esperan fuera, y la partida los va sacando
// (Session::sendEnemies): así son siempre los mismos, y quien los oye o los dibuja no tiene que saber nada de esto.
Blueprint planOfHorde(Blueprint arena);

} // namespace meshmaze
