#include "core/secret.h"

#include "core/random.h"

#include <algorithm>

namespace meshmaze {

namespace {

// Pasos que se ahorra quien encuentra una, como poco, y los que hay entre una y la siguiente.
constexpr int kDetourSteps = 8;
constexpr int kSecretSteps = 4;

} // namespace

std::vector<DoorPlan> placeSecrets(const Blueprint& blueprint, int count) {
	Maze maze = blueprint.layout;
	for (const LockPlan& lock : blueprint.locks) {
		if (lock.hasDoor()) {
			setLink(maze, lock.cell, lock.direction, false);
		}
	}
	// Las paredes que sirven: las que separan dos celdas en la misma planta. Ni en el inicio ni en la salida, ni detrás
	// de una escalera, que va en la pared del este.
	std::vector<DoorPlan> options;
	const auto isEnd = [&](int cell) { return cell == maze.start || cell == maze.exit; };
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (const int direction : {East, South}) {
			const int beyond = maze.neighborOf(cell, direction);
			const bool isBehindLadder = blueprint.gravity && direction == East && maze.hasLink(cell, Up);
			if (beyond >= 0 && !blueprint.layout.hasLink(cell, direction) && !isEnd(cell) && !isEnd(beyond) && !isBehindLadder) {
				options.push_back({cell, direction, true});
			}
		}
	}
	Random random("secretos:" + blueprint.seed);
	std::vector<DoorPlan> secrets;
	while (static_cast<int>(secrets.size()) < count && !options.empty()) {
		const int choice = random.below(static_cast<int>(options.size()));
		const DoorPlan secret = options[choice];
		options.erase(options.begin() + choice);
		const std::vector<int> steps = stepsFrom(maze, secret.cell);
		const int detour = steps[maze.neighborOf(secret.cell, secret.direction)];
		if (detour < kDetourSteps || detour == kUnreachable) {
			continue;
		}
		secrets.push_back(secret);
		std::erase_if(options, [&](const DoorPlan& other) {
			return steps[other.cell] < kSecretSteps || steps[maze.neighborOf(other.cell, other.direction)] < kSecretSteps;
		});
	}
	return secrets;
}

} // namespace meshmaze
