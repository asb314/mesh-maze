#pragma once

#include "core/descent.h"
#include "core/level.h"

#include <string>

namespace meshmaze {

// Cómo se decide un laberinto al azar. El orden se guarda en el progreso: los nuevos, al final.
enum class Difficulty {
	Custom, // cada cosa la elige el jugador
	Easy,
	Medium,
	Hard,
	Extreme,
};
inline constexpr int kDifficultyCount = 5;

// Inventa un laberinto de esa dificultad, que no puede ser Custom. La misma semilla da siempre el mismo.
Level createRandomLevel(Difficulty difficulty, const std::string& seed);

// El piso de un descenso al que se ha llegado: cada vez más grande y con más peligros. Nunca se acaban.
Level createDescentLevel(const Descent& descent);

} // namespace meshmaze
