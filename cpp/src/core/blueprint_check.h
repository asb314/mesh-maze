#pragma once

#include "core/blueprint.h"

#include <functional>
#include <string>
#include <vector>

namespace meshmaze {

// Algo que no cuadra en un plano.
struct Problem {
	bool isSerious = false; // el nivel no se puede terminar
	std::string text;
	int cell = -1; // dónde está, o -1 si no es de un sitio concreto
	std::function<void(Blueprint&)> fix = {}; // si basta con quitar algo, lo quita; si no, vacío
};

// Revisa un plano y dice todo lo que está mal, primero lo grave. Vacío si no hay nada.
std::vector<Problem> checkBlueprint(const Blueprint& blueprint);

bool isPlayable(const Blueprint& blueprint);
// Por qué no se puede jugar, o vacío si se puede.
std::string findProblem(const Blueprint& blueprint);

} // namespace meshmaze
