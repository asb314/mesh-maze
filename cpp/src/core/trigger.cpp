#include "core/trigger.h"

#include "core/ambush.h"
#include "core/blueprint.h"
#include "core/language.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

namespace {

bool hasGuardAt(const Blueprint& blueprint, int cell) {
	return std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [&](const GuardPlan& guard) { return guard.cell == cell; });
}

} // namespace

const char* nameCause(Cause cause) {
	const char* names[] = {tr("Someone steps here"), tr("Something is taken"), tr("The guard falls")};
	static_assert(std::size(names) == kCauseCount);
	return names[static_cast<int>(cause)];
}

const char* nameEffect(Effect effect) {
	const char* names[] = {tr("A wall opens"), tr("A guard comes"), tr("A sound"), tr("A message")};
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

bool fitsTrigger(const Blueprint& blueprint, const TriggerPlan& trigger) {
	if (!fitsCause(blueprint, trigger.cause, trigger.cell)) {
		return false;
	}
	switch (trigger.effect) {
	case Effect::Open: {
		const DoorPlan* const door = blueprint.findDoor(trigger.target, trigger.direction);
		return door && door->isAmbush;
	}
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
	const auto walls = std::count_if(triggers.begin(), triggers.end(), [](const TriggerPlan& other) { return other.effect == Effect::Open; });
	const bool isWall = trigger.effect == Effect::Open;
	return static_cast<int>(triggers.size()) < kMaxTriggers && !(isWall && (walls >= kMaxTriggerWalls || findOpener(blueprint, trigger.target, trigger.direction)));
}

const TriggerPlan* findOpener(const Blueprint& blueprint, int cell, int direction) {
	const auto found = std::find_if(blueprint.triggers.begin(), blueprint.triggers.end(), [&](const TriggerPlan& trigger) {
		return trigger.effect == Effect::Open && trigger.target == cell && trigger.direction == direction;
	});
	return found == blueprint.triggers.end() ? nullptr : &*found;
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
