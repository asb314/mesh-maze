#include "editor/contents.h"

#include "core/language.h"
#include "core/lock.h"
#include "core/teleport.h"
#include "core/window.h"
#include "editor/tool_options.h"
#include "view/palette.h"

namespace meshmaze {

using palette::rgbaOf;

std::vector<Content> listContents(const Blueprint& plan) {
	std::vector<Content> contents;
	const auto add = [&](const std::string& name, const Rgba& color, const std::vector<int>& cells) {
		if (!cells.empty()) {
			contents.push_back({name, color, cells});
		}
	};
	// Las celdas de los que cumplen eso, de una lista de cosas que tienen `cell`.
	const auto cellsOf = [](const auto& things, const auto& isWanted) {
		std::vector<int> cells;
		for (const auto& thing : things) {
			if (isWanted(thing)) {
				cells.push_back(thing.cell);
			}
		}
		return cells;
	};
	const auto isAny = [](const auto&) { return true; };

	add(textOf(Tool::Start).name, rgbaOf(palette::kPlayer), {plan.layout.start});
	add(textOf(Tool::Exit).name, palette::kGold, {plan.layout.exit});
	if (plan.secretExit >= 0) {
		add(tr("Secret exit"), rgbaOf(palette::kSecret), {plan.secretExit});
	}
	for (int color = 0; color < kMaxDoors; ++color) {
		const LockPlan& lock = plan.locks[color];
		std::vector<int> cells;
		for (const int cell : {lock.cell, lock.keyCell}) {
			if (cell >= 0) {
				cells.push_back(cell);
			}
		}
		add(tr("Door and key {}", nameLock(color)), palette::lockRgba(color), cells);
	}
	add(tr("Doors without a key"), palette::lockRgba(kNoColor), cellsOf(plan.doors, [](const DoorPlan& door) { return !door.isSecret; }));
	add(tr("Secret doors"), palette::lockRgba(kSecretColor), cellsOf(plan.doors, [](const DoorPlan& door) { return door.isSecret && !door.isCracked && !door.isAmbush; }));
	add(tr("Cracked walls"), palette::lockRgba(kCrackColor), cellsOf(plan.doors, [](const DoorPlan& door) { return door.isCracked; }));
	add(tr("Ambush walls"), palette::lockRgba(kAmbushColor), cellsOf(plan.doors, [](const DoorPlan& door) { return door.isAmbush; }));
	add(tr("Windows"), palette::lockRgba(kGlassColor), cellsOf(plan.windows, isAny));
	add(tr("Nail traps"), palette::lockRgba(kTrapColor), cellsOf(plan.traps, isAny));
	for (int color = 0; color < kMaxTeleports; ++color) {
		std::vector<int> cells;
		for (const int cell : {plan.teleports[color].one, plan.teleports[color].other}) {
			if (cell >= 0) {
				cells.push_back(cell);
			}
		}
		add(tr("Teleporter") + std::string(" ") + nameTeleport(color), rgbaOf(palette::kTeleports[color]), cells);
	}
	for (const ToolOption& option : optionsOf(Tool::Crystal)) {
		add(option.name, option.color, option.value == kNoItem ? plan.crystals : cellsOf(plan.items, [&](const ItemPlan& item) { return static_cast<int>(item.kind) == option.value; }));
	}
	if (plan.flashlight >= 0) {
		add(tr("Flashlight"), {0.6f, 0.62f, 0.68f}, {plan.flashlight});
	}
	for (int i = 0; i < kGuardKindCount; ++i) {
		const auto kind = static_cast<GuardKind>(i);
		add(tr("Guard") + std::string(": ") + nameGuard(kind), rgbaOf(palette::kGuard), cellsOf(plan.guards, [&](const GuardPlan& guard) { return guard.kind == kind; }));
	}
	for (int i = 0; i < kCharacterKindCount && plan.characters; ++i) {
		const auto kind = static_cast<CharacterKind>(i);
		add(nameCharacter(kind), palette::kCharacters[i], cellsOf(*plan.characters, [&](const CharacterPlan& character) { return character.kind == kind; }));
	}
	for (int i = 0; i < kPropKindCount && plan.props; ++i) {
		const auto kind = static_cast<PropKind>(i);
		add(nameProp(kind), palette::kProps[i], cellsOf(*plan.props, [&](const Prop& prop) { return prop.kind == kind; }));
	}
	add(textOf(Tool::Sign).name, palette::kSignMarks[0], cellsOf(plan.signs, isAny));
	add(textOf(Tool::Trigger).name, palette::kEffects[0], cellsOf(plan.triggers, isAny));
	add(tr("Sounds"), palette::kNoises[1], cellsOf(plan.sounds, isAny));
	return contents;
}

} // namespace meshmaze
