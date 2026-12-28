#include "core/trigger.h"

#include "core/ambush.h"
#include "core/blueprint.h"
#include "core/flood.h"
#include "core/language.h"
#include "core/outdoors.h"
#include "core/raft.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

namespace {

bool hasGuardAt(const Blueprint& blueprint, int cell) {
	return std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& guard) { return guard.cell == cell; });
}

const TriggerPlan* findMover(const Blueprint& blueprint, Effect effect, int cell, int direction) {
	const auto found = std::find_if(blueprint.triggers.begin(), blueprint.triggers.end(), [&](const TriggerPlan& trigger) {
		return trigger.effect == effect && trigger.target == cell && trigger.direction == direction;
	});
	return found == blueprint.triggers.end() ? nullptr : &*found;
}

} // namespace

const char* nameCause(Cause cause) {
	const char* names[] = {tr("Someone steps here"), tr("Something is taken"), tr("The guard falls")};
	static_assert(std::size(names) == kCauseCount);
	return names[static_cast<int>(cause)];
}

const char* nameEffect(Effect effect) {
	const char* names[] = {tr("A wall opens"), tr("A wall closes"), tr("The water rises"), tr("The water goes down"), tr("The light changes"), tr("A guard comes"), tr("A sound"), tr("A message")};
	static_assert(std::size(names) == kEffectCount);
	return names[static_cast<int>(effect)];
}

bool fitsCause(const Blueprint& blueprint, Cause cause, int cell) {
	if (cause == Cause::Fall) {
		return hasGuardAt(blueprint, cell);
	}
	// La llave cuenta aunque todavía no tenga puerta: en el editor se puede poner antes.
	const std::vector<int> prizes = listPrizes(blueprint);
	return cause == Cause::Step || std::find(prizes.begin(), prizes.end(), cell) != prizes.end() ||
		   std::any_of(blueprint.locks.begin(), blueprint.locks.end(), [&](const LockPlan& lock) { return lock.keyCell == cell; });
}

bool fitsShutter(const Blueprint& blueprint, int cell, int direction) {
	const int beyond = direction < 0 || axisOf(direction) == 1 ? -1 : blueprint.layout.neighborOf(cell, direction);
	return beyond >= 0 && blueprint.layout.hasLink(cell, direction) && !blueprint.hasDoor(cell, direction) && !(findRaft(blueprint, cell) && findRaft(blueprint, beyond));
}

std::vector<int> listRelit(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const std::vector<Space> spaces = spacesOf(maze, blueprint.materials);
	const int axes = blueprint.gravity ? 2 : 3; // por una trampilla no pasa bastante luz
	std::vector<int> cells;
	const auto reach = [&](int next) {
		const bool isNew = spaces[next] != Space::Open && blueprint.lights[next] == blueprint.lights[cell] && std::find(cells.begin(), cells.end(), next) == cells.end();
		if (isNew) {
			cells.push_back(next);
		}
	};
	reach(cell);
	for (std::size_t i = 0; i < cells.size(); ++i) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			const bool isWide = axes == 3 || axisOf(direction) != 1 || maze.isStairWay(cells[i], direction);
			if (const int from = cells[i]; isWide && maze.hasLink(from, direction) && !blueprint.hasDoor(from, direction)) {
				reach(maze.neighborOf(from, direction));
			}
		}
	}
	return cells;
}

bool fitsTrigger(const Blueprint& blueprint, const TriggerPlan& trigger) {
	if (!fitsCause(blueprint, trigger.cause, trigger.cell)) {
		return false;
	}
	switch (trigger.effect) {
	case Effect::Open: {
		const DoorPlan* const door = blueprint.findDoor(trigger.target, trigger.direction);
		return door && door->isAmbush;
	}
	case Effect::Close:
		return fitsShutter(blueprint, trigger.target, trigger.direction);
	case Effect::Flood:
		return fitsFlood(blueprint, trigger.target);
	case Effect::Drain:
		return blueprint.waters[trigger.target] != Water::None;
	case Effect::Light:
		return !listRelit(blueprint, trigger.target).empty();
	case Effect::Appear:
		return hasGuardAt(blueprint, trigger.target);
	case Effect::Ring:
		return trigger.noise != Noise::None;
	default:
		return !trigger.text.empty();
	}
}

bool hasRoomFor(const Blueprint& blueprint, const TriggerPlan& trigger) {
	const std::vector<TriggerPlan>& triggers = blueprint.triggers;
	const auto ways = std::count_if(triggers.begin(), triggers.end(), [](const TriggerPlan& other) { return changesWay(other.effect); });
	const bool isMoved = movesWall(trigger.effect) && findMover(blueprint, trigger.effect, trigger.target, trigger.direction);
	return static_cast<int>(triggers.size()) < kMaxTriggers && (ways < kMaxWayTriggers || !changesWay(trigger.effect)) && !isMoved;
}

const TriggerPlan* findOpener(const Blueprint& blueprint, int cell, int direction) {
	return findMover(blueprint, Effect::Open, cell, direction);
}

const TriggerPlan* findCloser(const Blueprint& blueprint, int cell, int direction) {
	return findMover(blueprint, Effect::Close, cell, direction);
}

bool isAwaited(const Blueprint& blueprint, int guardCell) {
	return std::any_of(blueprint.triggers.begin(), blueprint.triggers.end(), [&](const TriggerPlan& trigger) {
		return trigger.effect == Effect::Appear && trigger.target == guardCell;
	});
}

double messageSeconds(const std::string& text) {
	return 3 + 0.06 * static_cast<double>(text.size());
}

} // namespace meshmaze
