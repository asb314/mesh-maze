#include "core/power.h"

#include "core/random.h"

#include <algorithm>

namespace meshmaze {

namespace {

// Las celdas libres, separadas en callejones y las demás. No cuentan las que se esconden detrás de una puerta secreta.
struct Places {
	std::vector<int> deadEnds;
	std::vector<int> others;

	// Los callejones, mientras queden.
	std::vector<int>& best() { return deadEnds.empty() ? others : deadEnds; }
};

Places listPlaces(const Blueprint& blueprint, const Maze& maze) {
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	Places places;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (steps[cell] < kUnreachable && !blueprint.isTaken(cell) && !blueprint.burning[cell] && blueprint.waters[cell] == Water::None) {
			(maze.linkCount(cell) == 1 ? places.deadEnds : places.others).push_back(cell);
		}
	}
	return places;
}

} // namespace

void placePowers(Blueprint& blueprint, int count) {
	std::vector<ItemKind> kinds = {ItemKind::Plan};
	if (!blueprint.guards.empty()) {
		kinds.push_back(ItemKind::Invisibility);
	}
	if (blueprint.hasDark()) {
		kinds.push_back(ItemKind::NightVision);
	}
	Places free = listPlaces(blueprint, layoutWithoutSecrets(blueprint));
	Random random("poderes:" + blueprint.seed);
	for (int number = 0; number < count && !kinds.empty(); ++number) {
		std::vector<int>& places = free.best();
		if (places.empty()) {
			return;
		}
		const auto kind = kinds.begin() + random.below(static_cast<int>(kinds.size()));
		const auto place = places.begin() + random.below(static_cast<int>(places.size()));
		blueprint.items.push_back({*kind, *place});
		if (*kind == ItemKind::Plan) {
			kinds.erase(kind); // con uno basta
		}
		places.erase(place);
	}
}

void placeSupplies(Blueprint& blueprint, int count) {
	std::vector<ItemKind> kinds;
	if (blueprint.takesHearts()) {
		kinds = {ItemKind::Medikit, ItemKind::Heart};
	}
	if (!blueprint.guards.empty()) {
		kinds.push_back(ItemKind::Armor);
	}
	if (blueprint.hasFires()) {
		kinds.push_back(ItemKind::Suit);
	}
	if (!blueprint.guards.empty() && blueprint.hasWeapons()) {
		kinds.push_back(ItemKind::Strength);
	}
	const Maze maze = layoutWithoutSecrets(blueprint);
	const std::vector<int> fromStart = stepsFrom(maze, maze.start);
	const std::vector<int> fromExit = stepsFrom(maze, maze.exit);
	Places free = listPlaces(blueprint, maze);
	Random random("provisiones:" + blueprint.seed);
	for (int number = 0; number < count && !kinds.empty(); ++number) {
		std::vector<int>& places = free.best();
		if (places.empty()) {
			return;
		}
		const auto kind = kinds.begin() + random.below(static_cast<int>(kinds.size()));
		auto place = places.begin() + random.below(static_cast<int>(places.size()));
		if (*kind == ItemKind::Heart) {
			place = std::max_element(places.begin(), places.end(), [&](int one, int other) { return fromStart[one] + fromExit[one] < fromStart[other] + fromExit[other]; });
		}
		blueprint.items.push_back({*kind, *place});
		if (*kind != ItemKind::Medikit) {
			kinds.erase(kind); // de lo demás, uno de cada
		}
		places.erase(place);
	}
}

void placeBottles(Blueprint& blueprint, int count) {
	Places free = listPlaces(blueprint, layoutWithoutSecrets(blueprint));
	Random random("botellas:" + blueprint.seed);
	for (int number = 0; number < count && !blueprint.guards.empty() && !free.best().empty(); ++number) {
		std::vector<int>& places = free.best();
		const auto place = places.begin() + random.below(static_cast<int>(places.size()));
		blueprint.items.push_back({ItemKind::Bottles, *place});
		places.erase(place);
	}
}

void placeGrenades(Blueprint& blueprint, int count) {
	Places free = listPlaces(blueprint, layoutWithoutSecrets(blueprint));
	Random random("granadas:" + blueprint.seed);
	for (int number = 0; number < count && !blueprint.guards.empty() && !free.best().empty(); ++number) {
		std::vector<int>& places = free.best();
		const auto place = places.begin() + random.below(static_cast<int>(places.size()));
		blueprint.items.push_back({number % 2 == 0 ? ItemKind::Grenades : ItemKind::SmokeBombs, *place});
		places.erase(place);
	}
}

std::optional<ItemKind> surpriseIn(const Blueprint& blueprint, const Prop& prop) {
	if (prop.kind == PropKind::Mirror) {
		return std::nullopt; // detrás no hay nada
	}
	Random random("sorpresa:" + std::to_string(prop.cell) + ":" + std::to_string(prop.wall) + ":" + blueprint.seed);
	if (random.next() > 0.2) {
		return std::nullopt;
	}
	return blueprint.takesHearts() && random.next() < 0.5 ? ItemKind::Medikit : ItemKind::Ammo;
}

} // namespace meshmaze
