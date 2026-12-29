#include "bot.h"
#include "core/difficulty.h"

#include "doctest/doctest.h"

#include <set>

using namespace meshmaze;

namespace {

constexpr Difficulty kAll[] = {Difficulty::Easy, Difficulty::Medium, Difficulty::Hard, Difficulty::Extreme};

} // namespace

TEST_CASE("La misma semilla da el mismo laberinto al azar, y otra da uno distinto") {
	for (const Difficulty difficulty : kAll) {
		const Session one(createRandomLevel(difficulty, "abcde"));
		const Session same(createRandomLevel(difficulty, "abcde"));
		CHECK(one.maze().links == same.maze().links);
		CHECK(one.guards().size() == same.guards().size());
		CHECK(one.hasGravity() == same.hasGravity());
		CHECK(one.maze().links != Session(createRandomLevel(difficulty, "edcba")).maze().links);
	}
}

TEST_CASE("Cada dificultad es más grande y trae más peligros que la anterior") {
	int lastSize = 0;
	int lastHazards = -1;
	for (const Difficulty difficulty : kAll) {
		int largest = 0;
		int hazards = -1;
		std::set<bool> gravities;
		std::set<bool> withGuards;
		std::set<Lighting> lightings;
		std::set<int> weapons;
		for (int i = 0; i < 60; ++i) {
			const Level level = createRandomLevel(difficulty, "prueba" + std::to_string(i));
			CHECK((level.size >= 3 && level.size <= 12));
			CHECK((level.guards + level.spiders == 0 || level.doors == 0)); // una cosa o la otra
			CHECK(level.guards + level.spiders <= kMaxGuards);
			CHECK(level.doors <= kMaxDoors);
			CHECK((level.cleverGuards || difficulty != Difficulty::Extreme));
			CHECK((hazards < 0 || level.guards + level.spiders + level.doors == hazards));
			hazards = level.guards + level.spiders + level.doors;
			CHECK((level.plainDoors > 0) == (hazards > 0));
			CHECK(level.plainDoors <= kMaxPlainDoors);
			largest = std::max(largest, level.size);
			gravities.insert(level.gravity);
			withGuards.insert(level.guards + level.spiders > 0);
			lightings.insert(level.lighting);
			weapons.insert(level.weapons);
			CHECK((level.weapons == 0 || level.guards + level.spiders + level.targets > 0)); // sin nada a lo que disparar, no hay
		}
		CHECK(lightings.size() == (difficulty == Difficulty::Easy ? 1 : 3)); // en las fáciles siempre se ve; en las demás, a veces fallan
		CHECK(weapons.size() == (hazards > 0 ? kMostWeapons + 1 : 1)); // sin armas, con una, con dos o con todas
		CHECK(largest > lastSize);
		CHECK(hazards > lastHazards);
		CHECK(gravities.size() == 2); // unas veces se vuela y otras se anda
		CHECK((withGuards.size() == 2 || hazards == 0));
		lastSize = largest;
		lastHazards = hazards;
	}
}

TEST_CASE("Los laberintos al azar de cualquier dificultad se pueden terminar") {
	for (const Difficulty difficulty : kAll) {
		for (int i = 0; i < 8; ++i) {
			const Level level = createRandomLevel(difficulty, "prueba" + std::to_string(i));
			CAPTURE(level.name);
			CAPTURE(level.seed);
			Session session(level);
			CHECK(static_cast<int>(session.crystals().size()) == level.crystals);
			Bot bot(session);
			REQUIRE(bot.openDoors());
			REQUIRE(bot.sneakTo(session.maze().exit));
			CHECK(session.isFinished());
		}
	}
}
