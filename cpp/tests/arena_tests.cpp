// Los laberintos para jugar todos contra todos.
#include "core/arena.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/level.h"
#include "core/session.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <set>

using namespace meshmaze;

namespace {

// Lo que tiene que cumplir cualquiera de las nuestras.
void checkArena(const Blueprint& arena) {
	CAPTURE(arena.name);
	CAPTURE(arena.seed);
	for (const Problem& problem : checkBlueprint(arena)) {
		FAIL_CHECK(problem.text);
	}
	Maze maze = arena.layout;
	openTeleports(maze, arena);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	int used = 0;
	int deadEnds = 0;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		used += maze.linkCount(cell) > 0;
		deadEnds += maze.linkCount(cell) == 1;
		CHECK((maze.linkCount(cell) == 0 || steps[cell] < kUnreachable));
	}
	CHECK(deadEnds == 0);
	CHECK(static_cast<int>(listSpots(arena).size()) >= used / 4);
	CHECK(listSpots(arena).size() >= 6);
	for (const ItemKind kind : {ItemKind::Launcher, ItemKind::Shotgun, ItemKind::Plasma, ItemKind::Axe, ItemKind::Ammo, ItemKind::Medikit, ItemKind::Armor}) {
		CHECK(arena.hasItem(kind));
	}
	// Por la red va como texto: lo que llega tiene que ser lo mismo.
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(writeBlueprint(arena), error);
	REQUIRE(copy);
	CHECK(writeBlueprint(*copy) == writeBlueprint(arena));
}

} // namespace

TEST_CASE("Las arenas hechas a mano no tienen callejones, y en todas hay de todo") {
	std::set<std::string> ids;
	for (const Arena& arena : listArenas()) {
		checkArena(createArena(arena));
		ids.insert(arena.id);
	}
	CHECK(ids.size() == listArenas().size());
}

TEST_CASE("Las arenas al azar, tampoco, y una misma semilla da siempre la misma") {
	for (int size = 0; size < kArenaSizeCount; ++size) {
		std::set<bool> gravities;
		for (int number = 0; number < 40; ++number) {
			const Blueprint arena = createRandomArena(static_cast<ArenaSize>(size), "prueba " + std::to_string(number));
			checkArena(arena);
			gravities.insert(arena.gravity);
		}
		CHECK(gravities.size() == 2);
		CHECK(writeBlueprint(createRandomArena(static_cast<ArenaSize>(size), "a")) == writeBlueprint(createRandomArena(static_cast<ArenaSize>(size), "a")));
		CHECK(writeBlueprint(createRandomArena(static_cast<ArenaSize>(size), "a")) != writeBlueprint(createRandomArena(static_cast<ArenaSize>(size), "b")));
	}
}

TEST_CASE("Cualquier laberinto se puede preparar para jugar todos contra todos") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.id);
		const Blueprint arena = arenaOf(createBlueprint(level));
		CHECK(isPlayable(arena));
		CHECK(arena.guards.empty());
		CHECK(arena.crystals.empty());
		CHECK(arena.hasWeapons());
		CHECK_FALSE(arena.hasItem(ItemKind::Idol));
		CHECK_FALSE(arena.hasItem(ItemKind::Survivor));
		CHECK(std::none_of(arena.locks.begin(), arena.locks.end(), [](const LockPlan& lock) { return lock.hasDoor() || lock.hasKey(); }));
		CHECK_FALSE(listSpots(arena).empty());
		CHECK(writeBlueprint(arenaOf(arena)) == writeBlueprint(arena));
		const Session session(arena, 4, {.mode = PartyMode::Versus});
		CHECK(session.player(0).cell != session.player(3).cell);
	}
}
