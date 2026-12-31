#include "core/difficulty.h"

#include "core/random.h"
#include "core/weapon.h"

#include <algorithm>

namespace meshmaze {

namespace {

struct Recipe {
	const char* name; // en inglés, como los de level.cpp
	int smallest; // tamaño
	int largest;
	int hazards; // vigilantes (o arañas) o puertas; y otros tantos secretos
	double guardShare = 0.5; // cada cuántos llevan vigilantes, y no puertas
	bool areClever = false;	 // los vigilantes, siempre
};

// Probado con un jugador simulado que no conoce el laberinto. Lo que más pesa es el tamaño.
constexpr Recipe kRecipes[] = {
	{.name = "Easy", .smallest = 4, .largest = 5, .hazards = 0},
	{.name = "Medium", .smallest = 5, .largest = 6, .hazards = 1},
	{.name = "Hard", .smallest = 7, .largest = 7, .hazards = 2},
	{.name = "Extreme", .smallest = 8, .largest = 9, .hazards = 3, .areClever = true},
};
static_assert(std::size(kRecipes) == kDifficultyCount - 1); // todas menos Custom

Level followRecipe(const Recipe& recipe, const std::string& seed) {
	const bool isEasy = recipe.hazards == 0;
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
	(random.next() < recipe.guardShare ? level.guards : level.doors) = recipe.hazards;
	if (!isEasy && random.next() < 0.5) {
		level.lighting = Lighting::Zones;
	}
	level.spiders = random.below(level.guards + 1); // algunos de los vigilantes, o todos, son arañas
	level.guards -= level.spiders;
	if (!isEasy) {
		level.plainDoors = 2 * recipe.hazards + random.below(recipe.hazards + 1);
	}
	level.secrets = recipe.hazards;
	if (level.guards + level.spiders > 0) {
		level.weapons = random.below(kMostWeapons); // o sin armas, a esconderse; con todas, según lo de abajo
	}
	level.levers = random.below(level.doors + 1);
	level.teleports = random.below(recipe.hazards + 1);
	level.fires = random.below(2 * recipe.hazards + 1);
	level.lifts = level.gravity ? random.below(recipe.hazards + 1) : 0;
	level.hasIdol = !isEasy && random.next() < 0.3;
	level.powers = random.below(recipe.hazards + 1);
	level.ambushes = random.below(recipe.hazards + 1);
	level.shooters = random.below(level.guards + 1);
	level.hunters = random.below(level.guards - level.shooters + 1);
	level.fogs = random.below(recipe.hazards + 1);
	level.cleverGuards = (recipe.hazards > 1 && random.next() < 0.5) || recipe.areClever;
	level.hasFriend = level.guards + level.spiders > 0 && random.next() < 0.4;
	level.supplies = random.below(2 * recipe.hazards + 1);
	level.traps = random.below(recipe.hazards + 1);
	if (level.weapons == 2 && random.next() < 0.6) {
		level.weapons = kMostWeapons;
	}
	level.pools = random.below(recipe.hazards + 1);
	if (level.guards + level.spiders + level.ambushes > 0) {
		level.bottles = random.below(recipe.hazards + 2);
	}
	if (level.gravity) {
		level.ponds = random.below(recipe.hazards + 1);
		level.toxicPonds = random.below(recipe.hazards + 1);
	}
	level.fountains = random.below(3);
	level.timedLevers = random.below(level.levers + 1);
	if (level.lighting == Lighting::Zones && random.next() < 0.4) {
		level.lighting = Lighting::Flickering;
	}
	level.crushers = random.below(recipe.hazards + 1);
	level.currents = random.below(level.pools + 1);
	if (level.guards + level.spiders > 0 && random.next() < 0.35) {
		level.survivors = 1 + random.below(kMaxSurvivors);
	}
	if (level.guards + level.spiders > 0 && random.next() < 0.35) {
		level.cameras = 1 + random.below(kMaxCameras);
	}
	level.gases = random.below(recipe.hazards + 1);
	level.cables = random.below(recipe.hazards + 1);
	level.lows = level.gravity ? random.below(recipe.hazards + 1) : 0;
	level.hoists = level.gravity ? random.below(recipe.hazards + 1) : 0;
	level.hardFalls = level.gravity && recipe.hazards > 1 && random.next() < 0.3;
	level.flyers = random.below(level.guards - level.shooters - level.hunters + 1);
	level.targets = random.below(level.doors - level.levers + 1);
	level.weapons = level.targets > 0 ? std::max(level.weapons, 1) : level.weapons; // para dispararles
	level.rafts = level.gravity ? random.below(recipe.hazards + 1) : 0;
	level.grenades = level.guards + level.spiders > 0 ? random.below(recipe.hazards + 2) : 0;
	level.bystanders = level.guards + level.spiders > 0 ? random.below(recipe.hazards + 2) : 0;
	return level;
}

} // namespace

Level createRandomLevel(Difficulty difficulty, const std::string& seed) {
	return followRecipe(kRecipes[static_cast<int>(difficulty) - 1], seed);
}

Level createDescentLevel(const Descent& descent) {
	const int floor = descent.kit.floor;
	const int size = 4 + std::min(4, (floor - 1) / 2);
	const Recipe recipe = {.name = "Descent", .smallest = size, .largest = size, .hazards = std::min(3, 1 + floor / 4), .guardShare = 0.75, .areClever = floor > 9};
	Level level = followRecipe(recipe, descent.seed + "-" + std::to_string(floor));
	const bool hasEnemies = level.guards + level.spiders + level.ambushes > 0;
	level.weapons = hasEnemies ? std::max(level.weapons, 1) : level.weapons; // con ellas viene la munición, que no se repone sola
	level.supplies = std::max(level.supplies, 2);							 // y la vida, tampoco
	level.hasFriend = level.hasFriend && !descent.kit.hasFriend;
	if (floor == 1) {
		level.tip = kDescentTip;
	}
	return level;
}

} // namespace meshmaze
