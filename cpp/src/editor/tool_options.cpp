#include "editor/tool_options.h"

#include "core/language.h"
#include "core/level.h"
#include "core/lock.h"
#include "view/palette.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

namespace {

using palette::rgbaOf;

// Lo que se pone con Tool::Hatch.
std::vector<ToolOption> listWays() {
	const char* const teleport = tr("Click twice, in two cells: you go into one and come out of the other · Drag: move it · Right button: remove");
	const char* const lowerCeiling = tr("Click, or drag: the ceiling comes down, one, two or three steps. With three, counting those of the floor, you crouch · Right button: remove");
	const auto wayOf = [](Water water) { return kWaterWay + static_cast<int>(water) - 1; };
	const auto colorOf = [](Water water) { return rgbaOf(palette::waterColor(water)); };
	return {
		{kLadderWay, tr("Way up"), palette::kPlanHatch},
		{kLiftWay, tr("Lift"), rgbaOf(palette::kLiftEdge), tr("Click: a lift to the floor above. It needs floor under it, and only moves with gravity · Right button: close the way")},
		{kStairWay, tr("Stairs"), rgbaOf(palette::kStair), tr("Click: stairs that you walk up, and come out one cell further on · Another click turns them · Side by side, wider ones. They need gravity · Right button: remove")},
		{kRampWay, tr("Ramp"), rgbaOf(palette::kStair), tr("Click: a ramp that comes out one cell further on, or stairs into a ramp · Another click turns it · Side by side, a wider one. It needs gravity · Right button: remove")},
		{kHoistWay, tr("Freight lift"), rgbaOf(palette::kHoist), tr("Click: the shaft of a freight lift to the floor above. One on top of another make a longer one. It needs gravity, and a way out at the bottom · Right button: close the way")},
		{kRaftWay, tr("Moving platform"), rgbaOf(palette::kRaft), tr("Click on burning floor or a pond: a platform comes and goes over it, in a straight line. Another click turns it · Right button: remove")},
		{kTeleportWay, tr("Teleporter"), rgbaOf(palette::kTeleports[0]), teleport},
		{kTeleportWay + 1, tr("Teleporter"), rgbaOf(palette::kTeleports[1]), teleport},
		{kTeleportWay + 2, tr("Teleporter"), rgbaOf(palette::kTeleports[2]), teleport},
		{kFireWay, tr("Burning floor"), rgbaOf(palette::kFire), tr("Click, or drag: the floor burns. One cell can be crossed; two in a row cost a heart · Right button: remove")},
		{wayOf(Water::Deep), tr("Water"), colorOf(Water::Deep), tr("Click, or drag: water up to the ceiling. The player swims, for as long as the air lasts, and guards don't go in · Right button: remove")},
		{wayOf(Water::ToxicDeep), tr("Water"), colorOf(Water::ToxicDeep), tr("Click, or drag: toxic water up to the ceiling. Leave a protective suit before it · Right button: remove")},
		{wayOf(Water::Pond), tr("Pond"), colorOf(Water::Pond), tr("Click, or drag: water up to the knees. It slows the player down, and the guards nearby hear the splashing · Right button: remove")},
		{wayOf(Water::ToxicPond), tr("Pond"), colorOf(Water::ToxicPond), tr("Click, or drag: toxic water up to the knees. Two cells can be crossed; three in a row cost a heart · Right button: remove")},
		{kCrusherWay, tr("Crusher"), rgbaOf(palette::kCrusher), tr("Click: the ceiling comes down every few seconds. In a corridor without doors, windows or other crushers beside it · Right button: remove")},
		{kCurrentWay, tr("Current"), rgbaOf(palette::kBubble), tr("Drag: water that flows that way, and carries the player along · Click: turns it, also up and down · Right button: stops it")},
		{kLowWay, tr("Low passage"), rgbaOf(palette::kLow), tr("Click, or drag: the ceiling is so low that you have to crouch. Big guards don't fit; spiders do. It needs gravity · Right button: remove")},
		{kHallWay, tr("Tall room"), rgbaOf(palette::kHall), tr("Drag over the floor above a room: the room goes on up there. A cell with no way in is just air; the others are a balcony. It needs gravity · Right button: remove")},
		{kRaiseWay, tr("Raised floor"), rgbaOf(palette::kRaises[0]), tr("Click, or drag: a step: the floor is a little higher, and you walk up onto it. It needs gravity · Right button: remove")},
		{kRaiseWay + 1, tr("Raised floor"), rgbaOf(palette::kRaises[1]), tr("Click, or drag: a platform, twice as high as a step: you jump onto it, or go up from a step. It needs gravity · Right button: remove")},
		{kRaiseWay + 2, tr("Raised floor"), rgbaOf(palette::kRaises[2]), tr("Click, or drag: a floor three steps up: put a lower one beside it first, to get onto it. Under a ceiling you crouch · Right button: remove")},
		{kDropWay, tr("Lower ceiling"), rgbaOf(palette::kDrops[0]), lowerCeiling},
		{kDropWay + 1, tr("Lower ceiling"), rgbaOf(palette::kDrops[1]), lowerCeiling},
		{kDropWay + 2, tr("Lower ceiling"), rgbaOf(palette::kDrops[2]), lowerCeiling},
	};
	static_assert(kMaxTeleports == 3 && kTallestRaise == 3 && kDeepestDrop == 3);
}

std::vector<ToolOption> listLocks() {
	const char* const window = tr("Click near a side of the cell: a window. In an outer wall it shows the landscape · Right button: remove");
	std::vector<ToolOption> options;
	for (int color = 0; color < kMaxDoors; ++color) {
		options.push_back({color, nameLock(color)});
	}
	options.insert(options.end(), {
		{kNoColor, tr("no key"), {}, tr("Click near a side of the cell, or on ▲ ▼: a door that opens by itself · Right button: remove")},
		{kSecretColor, tr("secret"), {}, tr("Click near a side of the cell: it looks like a wall until someone pushes it · Right button: remove")},
		{kCrackColor, tr("cracked"), {}, tr("Click near a side of the cell: a wall that falls when a barrel, a rocket or a grenade explodes next to it · Right button: remove")},
		{kAmbushColor, tr("ambush"), {}, tr("Click near a side of the cell: a wall that opens when the player takes the nearest thing · Right button: remove")},
		{kGlassColor, tr("window"), {}, window},
		{kOpeningColor, tr("no glass"), {}, window},
		{kLowWallColor, tr("low wall"), {}, tr("Click near a side of the cell: a low wall, to see and shoot over it and to crouch behind it. It needs gravity · Right button: a whole wall")},
		{kTrapColor, tr("nail trap"), {}, tr("Click near a side of the cell: from that wall, nails sweep the whole corridor every so often · Right button: remove")},
	});
	for (ToolOption& option : options) {
		option.color = palette::lockRgba(option.value);
	}
	return options;
}

std::vector<ToolOption> listItems() {
	const std::pair<const char*, const char*> texts[] = { // en el orden de ItemKind
		{nameWeapon(Weapon::Pistol), nullptr},
		{nameWeapon(Weapon::Shotgun), nullptr},
		{tr("Ammunition"), nullptr},
		{tr("Explosive barrel"), tr("Click: a barrel that explodes when shot. It hurts anyone nearby and opens cracked walls · Right button: remove")},
		{tr("Idol: final escape"), tr("Click: the exit stays closed until someone takes it, and then the clock runs down. There is only one · Right button: remove")},
		{tr("Invisibility"), nullptr},
		{tr("Night vision"), nullptr},
		{tr("Floor plan"), nullptr},
		{tr("Friend"), tr("Click: a friend who waits there, and then goes with the player and stuns whoever chases them. There is only one · Right button: remove")},
		{tr("Medikit"), tr("Click: it gives one heart back. While the player has them all, it stays there · Right button: remove")},
		{tr("Extra heart"), tr("Click: it fills the hearts and adds one more, until it is lost. Best well hidden · Right button: remove")},
		{tr("Armor"), tr("Click: it takes one blow for the player, even from a guard, and breaks · Right button: remove")},
		{tr("Protective suit"), tr("Click: for 30 seconds nothing burns or poisons the player, who can breathe under water too · Right button: remove")},
		{tr("Strength"), tr("Click: for 20 seconds each bullet counts for four · Right button: remove")},
		{nameWeapon(Weapon::Axe), tr("Click: an axe. It makes no noise, and fells in one blow whoever isn't ready · Right button: remove")},
		{nameWeapon(Weapon::Plasma), tr("Click: a plasma rifle, which fires in bursts · Right button: remove")},
		{nameWeapon(Weapon::Launcher), tr("Click: a rocket launcher. The blast hurts the player too, and brings down cracked walls · Right button: remove")},
		{tr("Bottles to throw"), tr("Click: two bottles to throw. The guards go to see what broke, wherever it is · Right button: remove")},
		{tr("Fountain"), tr("Click: a fountain on a wall. It is heard from afar, and drinking gives one heart back, once · Right button: remove")},
		{tr("Trapped person"), tr("Click: someone who is trapped. The exit stays closed until everybody follows the player · Right button: remove")},
		{tr("Security camera"), tr("Click: a camera on the ceiling. It looks down one corridor after another, and calls every guard if it sees the player · Right button: remove")},
		{tr("Gas mask"), tr("Click: a gas mask, to breathe in the gas. If there is gas and no mask, the player carries it from the start · Right button: remove")},
		{tr("Broken cable"), tr("Click: a broken cable on the ceiling. Every few seconds it gives a shock; over a pond, to all the water · Right button: remove")},
		{nameWeapon(Weapon::Pistols), tr("Click: two pistols, one in each hand. Twice as fast as one, but less precise · Right button: remove")},
		{nameWeapon(Weapon::Knife), tr("Click: a knife, to stab or to throw. It makes no noise, and stays where it falls · Right button: remove")},
		{nameWeapon(Weapon::DoubleShotgun), tr("Click: a double-barreled shotgun. Two shells in each shot, and it takes long to reload · Right button: remove")},
		{nameWeapon(Weapon::Rifle), tr("Click: a precision rifle with a telescopic sight, for who is far away. Very loud · Right button: remove")},
		{tr("Grenades"), tr("Click: two grenades. They bounce, and go off after two seconds or against someone. They bring down cracked walls · Right button: remove")},
		{tr("Smoke bombs"), tr("Click: two smoke bombs. For ten seconds, nobody sees far through the smoke · Right button: remove")},
		{tr("Innocent person"), tr("Click: someone who hides here from the guards. One who sees them kills them, unless the player draws it away · Right button: remove")},
	};
	static_assert(std::size(texts) == kItemKindCount);
	std::vector<ToolOption> options = {{kNoItem, tr("Crystal"), palette::kCyan}};
	for (int kind = 0; kind < kItemKindCount; ++kind) {
		options.push_back({kind, texts[kind].first, palette::kItems[kind], texts[kind].second});
	}
	return options;
}

// Las paredes y, después, los techos con forma.
std::vector<ToolOption> listMaterials() {
	std::vector<ToolOption> options;
	for (const Material material : kCellMaterials) {
		const char* const help = material == Material::Field	 ? tr("Outdoors: grass, hedges for walls and a fence at the edge. A cell with no way in has trees · Right button: plain")
								 : material == Material::OpenAir ? tr("Outdoors: a roof to walk on, with battlements; a cell with no way in is just air · Right button: plain")
																 : nullptr;
		options.push_back({static_cast<int>(material), nameMaterial(material), rgbaOf(palette::kMaterials[static_cast<int>(material)]), help});
	}
	const char* const helps[] = { // en el orden de CeilingShape, sin el liso
		tr("Click, or drag: beams on the ceiling, from one wall to the other. Only for looks · Right button: a flat ceiling"),
		tr("Click, or drag: an arch between each cell and the next, from one wall to the other. Only for looks · Right button: a flat ceiling"),
		tr("Click, or drag: a vault, which crosses others where two corridors meet. Only for looks · Right button: a flat ceiling"),
	};
	static_assert(std::size(helps) == kCeilingShapeCount - 1);
	for (int shape = 1; shape < kCeilingShapeCount; ++shape) {
		options.push_back({kFirstCeiling + shape, tr("Ceiling"), rgbaOf(palette::kCeiling), helps[shape - 1]});
	}
	return options;
}

std::vector<ToolOption> listLights() {
	const auto valueOf = [](LightOption option) { return static_cast<int>(option); };
	const auto shadeOf = [](Light light) {
		const auto shade = static_cast<float>(0.12 + 0.88 * brightnessOf(light));
		return Rgba{shade, shade, shade};
	};
	const char* const gas = tr("Click, or drag: toxic gas. It hides whoever is in it, and takes hearts from the player without a mask. The colors are all alike · Right button: remove");
	std::vector<ToolOption> options = {
		{valueOf(LightOption::Lit), nameLight(Light::Lit), shadeOf(Light::Lit)},
		{valueOf(LightOption::Dim), nameLight(Light::Dim), shadeOf(Light::Dim)},
		{valueOf(LightOption::Dark), nameLight(Light::Dark), shadeOf(Light::Dark)},
		{valueOf(LightOption::Flickering), nameLight(Light::Flickering), {0.95f, 0.85f, 0.45f}},
		{valueOf(LightOption::Fog), tr("Fog"), rgbaOf(palette::kFog), tr("Click, or drag: fog. Neither the player nor the guards see far through it · Right button: remove")},
		{valueOf(LightOption::GreenGas), tr("Gas"), rgbaOf(palette::kGases[1]), gas},
		{valueOf(LightOption::YellowGas), tr("Gas"), rgbaOf(palette::kGases[2]), gas},
		{valueOf(LightOption::VioletGas), tr("Gas"), rgbaOf(palette::kGases[3]), gas},
		{valueOf(LightOption::Flashlight), tr("Flashlight"), {0.6f, 0.62f, 0.68f}, tr("Click, or drag: the player finds it here · Right button: remove it, and the player carries it from the start")},
	};
	// Encendida, apagada y floja.
	for (const auto& [first, kind] : {std::pair{LightOption::Lamp, PropKind::Lamp}, std::pair{LightOption::Sconce, PropKind::Sconce}}) {
		const Rgba& color = palette::kProps[static_cast<int>(kind)];
		options.push_back({valueOf(first), nameProp(kind), color, tr("Click: one that is on, which lights up a dark cell; on one already there, the next model · Right button: remove")});
		options.push_back({valueOf(first) + 1, nameProp(kind), palette::kLampOff, tr("Click: one that is off; on one already there, the next model · Right button: remove")});
		options.push_back({valueOf(first) + 2, nameProp(kind), color, tr("Click: a loose one, that flickers now and then. For the guards, it is on · Right button: remove")});
	}
	return options;
}

} // namespace

const char* nameGuard(GuardKind kind) {
	const char* names[] = {tr("Common"), tr("Spider"), tr("Shooter"), tr("Hunter"), tr("Boss"), tr("Wraith"), tr("Flyer"), tr("Pursuer"), tr("Zombie")};
	static_assert(std::size(names) == kGuardKindCount);
	return names[static_cast<int>(kind)];
}

ToolText textOf(Tool tool) {
	const ToolText texts[] = {
		{tr("Passages"), tr("Drag to open a corridor; with the right button, to close it. A click next to a wall removes it or puts it back")},
		{tr("Ways up, floor"), tr("Click: open the way to the floor above · Right button: close it")},
		{tr("Start"), tr("Click, or drag: the player starts here")},
		{tr("Exit"), tr("Click, or drag: the player wins here")},
		{tr("Items, barrels"), tr("Click, or drag: put the one chosen on the left · Right button: remove")},
		{tr("Characters"), tr("Click: add the one chosen on the left · Drag: move it · Right button: remove it")},
		{tr("Doors, windows"), tr("Click near a side, or on ▲ ▼: the door · In the middle: its key; again, a lever, a timed one or a target · Right button: remove")},
		{tr("Walls, outdoors"), tr("Click, or drag: what the walls of the cell are made of · Right button: plain")},
		{tr("Objects"), tr("Click near a wall: put it there; on one already there, the next model · Drag: one per cell · Right button: remove")},
		{tr("Light"), tr("Click, or drag: how much light there is · Right button: lit")},
		{tr("Copy, paste"), tr("Drag: choose a piece of the floor, to copy it, cut it or empty it · Right button: forget it")},
		{tr("Sounds, music"), tr("Click: put the sound chosen on the left; it is heard along the corridors · Drag: move it · Right button: remove")},
		{tr("Signs"), tr("Click next to a wall: write a sign on it, or change the one there is. It is read by standing in front · Right button: remove")},
		{tr("Triggers"), tr("Click the cell where it goes off and then, on what it does. Each one, only once in a game · Right button: remove")},
		{tr("Crooked walls"), tr("Drag a corner: its walls go with it, at any angle, on every floor · Right button: put it back")},
	};
	static_assert(std::size(texts) == kToolCount);
	return texts[static_cast<int>(tool)];
}

std::vector<ToolOption> optionsOf(Tool tool) {
	switch (tool) {
	case Tool::Passage:
		return {
			{0, tr("Corridor")},
			{1, tr("Whole room"), {0, 0, 0, 0}, tr("Drag from one corner to the other: a whole room, with no walls inside · Right button: fill it in. A click next to a wall removes it or puts it back")},
		};
	case Tool::Hatch:
		return listWays();
	case Tool::Exit:
		return {
			{0, tr("The exit"), palette::kGold},
			{1, tr("Secret exit"), rgbaOf(palette::kSecret), tr("Click, or drag: another way to finish, with no sign that leads to it. Hide it behind a secret door · Right button: remove")},
		};
	case Tool::Crystal:
		return listItems();
	case Tool::Lock:
		return listLocks();
	case Tool::Material:
		return listMaterials();
	case Tool::Light:
		return listLights();
	case Tool::Sign:
		return {
			{static_cast<int>(SignKind::Board), nameSign(SignKind::Board), palette::kSignMarks[0]},
			{static_cast<int>(SignKind::Note), nameSign(SignKind::Note), palette::kSignMarks[1]},
			{static_cast<int>(SignKind::Plaque), nameSign(SignKind::Plaque), palette::kSignMarks[2]},
		};
	case Tool::Corner:
		return {
			{static_cast<int>(CornerOption::Move), tr("Move a corner")},
			{static_cast<int>(CornerOption::Round), tr("Round a room"), {0, 0, 0, 0}, tr("Drag from one end of a room to the other: it becomes round · Right button, on a corner: put it back")},
			{static_cast<int>(CornerOption::Align), tr("Straight line"), {0, 0, 0, 0}, tr("Drag through the middle of a zigzag of walls: it becomes one slanted wall · Right button, on a corner: put it back")},
		};
	default:
		return {};
	}
}

int chosenOption(const Editor& editor) {
	switch (editor.tool) {
	case Tool::Passage:
		return editor.digsRoom ? 1 : 0;
	case Tool::Hatch:
		return editor.way;
	case Tool::Exit:
		return editor.putsSecretExit ? 1 : 0;
	case Tool::Crystal:
		return editor.item ? static_cast<int>(*editor.item) : kNoItem;
	case Tool::Lock:
		return editor.lock;
	case Tool::Material:
		return editor.ceiling == CeilingShape::Flat ? static_cast<int>(editor.material) : kFirstCeiling + static_cast<int>(editor.ceiling);
	case Tool::Light:
		return static_cast<int>(editor.light);
	case Tool::Sign:
		return static_cast<int>(editor.signKind);
	case Tool::Corner:
		return static_cast<int>(editor.corner);
	default:
		return 0;
	}
}

void chooseOption(Editor& editor, int value) {
	switch (editor.tool) {
	case Tool::Passage:
		editor.digsRoom = value == 1;
		break;
	case Tool::Hatch:
		editor.way = value;
		break;
	case Tool::Exit:
		editor.putsSecretExit = value == 1;
		break;
	case Tool::Crystal:
		editor.item = value == kNoItem ? std::nullopt : std::optional(static_cast<ItemKind>(value));
		break;
	case Tool::Lock:
		editor.lock = value;
		break;
	case Tool::Material:
		editor.ceiling = value < kFirstCeiling ? CeilingShape::Flat : static_cast<CeilingShape>(value - kFirstCeiling);
		editor.material = value < kFirstCeiling ? static_cast<Material>(value) : editor.material;
		break;
	case Tool::Light:
		editor.light = static_cast<LightOption>(value);
		break;
	case Tool::Sign:
		editor.signKind = static_cast<SignKind>(value);
		break;
	case Tool::Corner:
		editor.corner = static_cast<CornerOption>(value);
		break;
	default:
		break;
	}
}

const char* helpOf(const Editor& editor) {
	if (editor.tool == Tool::Prop && fillsCell(editor.prop)) {
		return tr("Click a cell: it fills it, and nobody can walk through · Another click: the next model; near another side, turned that way. It needs gravity · Right button: remove");
	}
	if (editor.tool == Tool::Prop && editor.prop == PropKind::Barrier) {
		return tr("Click near a low wall: a net, a counter or a row of seats takes its place · Another click: the next one · Right button: remove");
	}
	const std::vector<ToolOption> options = optionsOf(editor.tool);
	const int chosen = chosenOption(editor);
	const auto found = std::find_if(options.begin(), options.end(), [&](const ToolOption& option) { return option.value == chosen; });
	return found != options.end() && found->help ? found->help : textOf(editor.tool).help;
}

} // namespace meshmaze
