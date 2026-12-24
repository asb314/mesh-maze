#include "core/difficulty.h"

#include "core/random.h"

namespace meshmaze {

namespace {

struct Recipe {
	const char* name;
	int smallest; // tamaño
	int largest;
	int hazards; // vigilantes o puertas
};

// Probado con un jugador simulado que no conoce el laberinto. Lo que más pesa es el tamaño.
constexpr Recipe kRecipes[] = {
	{"Fácil", 4, 5, 0},
	{"Media", 5, 6, 1},
	{"Difícil", 7, 7, 2},
	{"Extrema", 8, 9, 3},
};
static_assert(std::size(kRecipes) == kDifficultyCount - 1); // todas menos Custom

} // namespace

Level createRandomLevel(Difficulty difficulty, const std::string& seed) {
	const Recipe& recipe = kRecipes[static_cast<int>(difficulty) - 1];
	Random random("dificultad:" + seed);
	Level level;
	level.id = "libre";
	level.name = recipe.name;
	level.seed = seed;
	level.size = recipe.smallest + random.below(recipe.largest - recipe.smallest + 1);
	level.gravity = random.next() < 0.5;
	level.longCorridors = random.next() < 0.5;
	level.material = Material::Mixed;
	level.crystals = level.size / 2 + 1;
	// O vigilantes o puertas, nunca las dos cosas: entre puertas hay pocos rodeos, y al azar sale a menudo
	// un vigilante en un sitio por el que no se puede pasar.
	(random.next() < 0.5 ? level.guards : level.doors) = recipe.hazards;
	return level;
}

} // namespace meshmaze
