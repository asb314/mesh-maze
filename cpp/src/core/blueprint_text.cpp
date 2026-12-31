#include "core/blueprint_text.h"

#include "core/bent_wall.h"
#include "core/cable.h"
#include "core/ceiling_shape.h"
#include "core/cell_height.h"
#include "core/cell_layers.h"
#include "core/crusher.h"
#include "core/escape.h"
#include "core/fire.h"
#include "core/flood.h"
#include "core/fountain.h"
#include "core/hall.h"
#include "core/hoist.h"
#include "core/language.h"
#include "core/letters.h"
#include "core/lift.h"
#include "core/low_passage.h"
#include "core/low_wall.h"
#include "core/outdoors.h"
#include "core/raft.h"
#include "core/raised_floor.h"
#include "core/security_camera.h"
#include "core/stair.h"
#include "core/teleport.h"
#include "core/trap.h"
#include "core/water.h"
#include "core/window.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <set>
#include <span>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace meshmaze {

namespace {

constexpr const char* kLegend =
	"# S start, E exit, * crystal, 1 2 3 guards. North is up.\n"
	"# a b c keys and A B C their doors: violet, orange and white.\n"
	"# ^ there is a way to the floor above; A, B or C there is a door in that way.\n"
	"# walls: B brick, S stone, M metal, W wood, T tile, . plain.\n";
// Estas líneas van solo si hacen falta: así el fichero de un nivel que no use esto sigue igual que siempre, y conserva
// su récord (ver levelIdOf).
constexpr const char* kDoorLegend = "# D a door without a key, or a lid in the way up: it opens by itself when anyone gets close.\n";
constexpr const char* kSecretLegend = "# ? a secret door: it looks like a wall until someone pushes it.\n";
constexpr const char* kCrackLegend = "# % a cracked wall: a barrel exploding next to it brings it down.\n";
constexpr const char* kAmbushLegend = "# & an ambush: a wall that opens by itself when the player takes the nearest thing. Put a guard behind it.\n";
constexpr const char* kWindowLegend = "# = a window, : a window without glass. They also go in the outer walls, to look at the landscape.\n";
constexpr const char* kLowWallLegend = "# _ a low wall: you see and shoot over it, and whoever crouches behind it is covered.\n";
constexpr const char* kCastleLegend = "# walls: also C castle, F field (outdoors, with hedges; where there is no way in, trees) and A open air (a roof to walk on, or just air).\n";
constexpr const char* kRoomLegend = "# walls: also H hotel (wallpaper and carpet), L marble, for a lobby, K kitchen, P swimming pool, G garage and Y gym.\n";
constexpr const char* kTrapLegend = "# < > ^ v in a wall: a nail trap, and where it shoots.\n";
constexpr const char* kSecretExitLegend = "# e another exit, a secret one: hide it well.\n";
constexpr const char* kFlashlightLegend = "# F the flashlight; if it is not in the drawing, you carry it from the start.\n";
constexpr const char* kLeverLegend = "# levers: the keys that are levers: pulling one opens its door from afar.\n";
constexpr const char* kTimedLegend = "# timed: the levers whose door closes again after a few seconds.\n";
constexpr const char* kTargetLegend = "# targets: the levers that are targets: a shot from afar works too.\n";
constexpr const char* kTeleportLegend = "# x y z teleporters, in pairs: you go into one and come out of the other.\n";
constexpr const char* kHoistLegend = "# h like ^, but the shaft of a freight lift: it takes the whole cell, and its platform goes through all the floors in a row.\n";
constexpr const char* kRaftLegend = "# platform: a platform that comes and goes between those two cells (column, floor, row), over burning ground or a pond.\n";
constexpr const char* kLiftLegend = "# L like ^, but with a lift instead of a ladder. It needs floor under it.\n";
constexpr const char* kGroundLegend = "# ground: . cool, ~ red hot: standing on it burns.\n";
constexpr const char* kItemLegend = "# P a pistol, G a shotgun, ! a box of ammunition for both.\n";
constexpr const char* kHeavyLegend = "# X an axe, Z a plasma rifle, J a rocket launcher. The ammunition is for these too, and a rocket brings down cracked walls.\n";
constexpr const char* kHandLegend = "# p two pistols, one in each hand, n a knife, to stab or to throw, g a double-barreled shotgun, r a precision rifle with a telescopic sight. The ammunition is for these too.\n";
constexpr const char* kBarrelLegend = "# O a barrel that explodes when someone shoots it.\n";
constexpr const char* kSpiderLegend = "# spider 1: like guard 1, but the one drawn as 1 is a spider, with its little ones.\n";
constexpr const char* kShooterLegend = "# shooter 1: like guard 1, but it throws balls of fire from afar.\n";
constexpr const char* kHunterLegend = "# hunter 1: like guard 1, but when another one is after you, it cuts you off.\n";
constexpr const char* kBossLegend = "# boss 1: like guard 1, but much tougher. The exit is closed until it falls.\n";
constexpr const char* kWraithLegend = "# wraith 1: like guard 1, but it can only be seen in the mirrors and the puddles.\n";
constexpr const char* kFlyerLegend = "# flyer 1: like guard 1, but it also flies up and down the shaft of a freight lift, and shoots through it.\n";
constexpr const char* kZombieLegend = "# zombie 1: like guard 1, but very slow, and it gets up again unless it falls to something heavy: a shotgun, an axe, an explosion.\n";
constexpr const char* kPursuerLegend = "# pursuer 1: like guard 1, but slow, always near you, and nothing brings it down.\n";
constexpr const char* kTraitLegend = "# After 'still', 'random' or the route, what makes a guard different from others of its kind: simple or clever; plain-eyes, flashlight or night-eyes, in the dark; weak or tough; slow or fast.\n";
constexpr const char* kMoreGuardsLegend = "# 4 5 6 more guards.\n";
constexpr const char* kManyGuardsLegend = "# 4 to 9 more guards.\n";
constexpr const char* kPresenceLegend = "# After that, a guard who is not in every difficulty: from-normal, in normal and in nightmare; only-nightmare, just in that one.\n";
constexpr const char* kSkillLegend = "# skill: stroll, calm or nightmare. Without it, normal.\n";
constexpr const char* kFogLegend = "# fog: . clear, ~ foggy: nobody sees far through it.\n";
constexpr const char* kGasLegend = "# gas: . clean air; g green, y yellow and v violet toxic gas: whoever breathes it without a mask loses hearts.\n";
constexpr const char* kWaterLegend = "# water: . dry, ~ flooded up to the ceiling: you swim, and your air runs out.\n";
constexpr const char* kPondLegend = "# water: also - a pond, up to the knees; x toxic, up to the knees; X toxic, up to the ceiling. A suit keeps the poison out.\n";
constexpr const char* kCurrentLegend = "# current: where the water flows: > < ^ v as on the map, u up and d down; . still.\n";
constexpr const char* kCeilingLegend = "# ceiling: v is a crusher, which comes down every few seconds; . is not.\n";
constexpr const char* kLowLegend = "# ceiling: n is so low that you have to crouch to go under it, and big guards can't; . is not.\n";
constexpr const char* kHallLegend = "# ceiling: h is the upper part of a tall room: just air where there is no way in, and a balcony where there is.\n";
constexpr const char* kStairLegend = "# stairs: which way they go up from that cell: > < ^ v as on the map. The cell above has no floor, and they come out beyond it.\n";
constexpr const char* kRaiseLegend = "# raised: 1 is a step, a floor that you walk up onto, and 2 a platform, twice as high: you jump onto it, or go up from a step. 3 is one step more.\n";
constexpr const char* kDropLegend = "# lowered: how many steps the ceiling comes down, from 1 to 3. With three steps between the floor and the ceiling, you have to crouch.\n";
constexpr const char* kRampLegend = "# ramps: the same as the stairs, but smooth: which way they go up from that cell, and the cell above has no floor.\n";
constexpr const char* kVaultLegend = "# vaults: the shape of the ceiling, only for looks. b has beams, a arches, and v is a vault.\n";
constexpr const char* kCornerLegend = "# corners: how far each corner of the grid is from its place, to put the walls at an angle: two letters, to the east and to the south. They go from a to y, and m is in its place, as is '..'. The same on every floor.\n";
constexpr const char* kLightLegend = "# lights: . lit, - dim, x dark.\n";
constexpr const char* kFlickerLegend = "# lights: also ~ flickering: the lamps go out every few seconds, all at once.\n";
constexpr const char* kPropLegend =
	"# objects: barrel, crate, plant, vine, vase, shelf or picture; its cell (column, floor, row), its wall and which one.\n";
constexpr const char* kFixtureLegend =
	"# also drain (its wall is down), outlet, lamp (its wall is up) and sconce. Lamps and sconces: 1 to 3 are lit, 4 to 6 are not and 7 to 9 flicker.\n";
constexpr const char* kCastlePropLegend = "# also tree, bush, banner, armor (a suit of armor), hay and, with down, tombstone.\n";
constexpr const char* kLandPropLegend = "# also bed, statue and snowman; mast (its wall is down, and it needs the sky above); and outside a wall, prow (of a ship) and sails (of a windmill).\n";
constexpr const char* kRoomPropLegend =
	"# also sofa, cabinet, curtain (a window can have one), cooker (a piece of a kitchen) and rack (of a gym); with down, rug and marking (lines on the floor); on a low wall, instead of it, barrier (a net, a counter or seats).\n"
	"# car, furniture and machine (of a gym) fill their cell: it has no way in, and a low wall around it.\n";
constexpr const char* kMirrorLegend = "# also mirror, and puddle (its wall is down).\n";
constexpr const char* kCharacterLegend = "# characters: explorer, robot or critter; and its cell (column, floor, row).\n";
constexpr const char* kIdolLegend = "# R the idol: the exit opens when someone takes it, and then the clock runs down.\n";
constexpr const char* kEscapeLegend = "# escape: the seconds to get out with it; without this line, the game works them out.\n";
constexpr const char* kPowerLegend = "# I invisibility and N night vision, for a while; M the map of the whole level.\n";
constexpr const char* kMedicineLegend = "# K a medikit, H an extra heart, V an armor that takes one hit.\n";
constexpr const char* kSuitLegend = "# U a suit against the burning floor and Q four times the strength, for a while.\n";
constexpr const char* kBottleLegend = "# T two bottles to throw: the guards go to see what broke.\n";
constexpr const char* kGrenadeLegend = "# o two grenades: they bounce, and go off after two seconds or against someone. s two smoke bombs: nobody sees far through the smoke.\n";
constexpr const char* kFountainLegend = "# W a fountain on a wall: drinking from it gives one heart back, only once.\n";
constexpr const char* kFriendLegend = "# @ a friend, who waits for you there and then goes with you.\n";
constexpr const char* kSurvivorLegend = "# Y someone trapped: the exit stays closed until they all follow you.\n";
constexpr const char* kBystanderLegend = "# i an innocent person, in hiding: a guard who finds them kills them.\n";
constexpr const char* kCameraLegend = "# w a security camera on the ceiling: it calls every guard if it sees you.\n";
constexpr const char* kMaskLegend = "# m a gas mask; if there is gas and no mask in the drawing, you carry it from the start.\n";
constexpr const char* kCableLegend = "# k a broken cable on the ceiling: every few seconds it gives a shock, and over a pond, to all the water.\n";
constexpr const char* kMusicLegend = "# music: silence, heavy, thrash, doom or calm, and which song of that style, from 1 to 9. Without it, the player's style.\n";
constexpr const char* kTuneLegend = "# music 1: another one in some cells of floor 1: s silence, h heavy, t thrash, d doom, c calm; . the one of the level.\n";
constexpr const char* kSoundLegend =
	"# sounds: wind, rain, thunder, waves, dripping, machine, clock, bell, birds or crickets; its cell (column, floor, row), from how many steps it is heard and, if it only sounds now and then, 'sometimes'.\n";
constexpr const char* kAmbienceLegend = "# ambience: what is heard all over a cell: w wind, r rain, t thunder, v waves, d dripping, m machine, k clock, b bell, i birds, c crickets; . nothing.\n";
constexpr const char* kSignLegend = "# signs: board, note or plaque; its cell (column, floor, row), its wall (north, south, east or west) and what it says.\n";
constexpr const char* kTriggerLegend =
	"# triggers: step, take or fall, and in which cell (column, floor, row); then, once: 'open' a wall like & (its cell and its side), 'appear' the guard of a cell, 'sound' one of the sounds in a cell, or 'say' a message.\n";
constexpr const char* kShutterLegend = "# 'close': a wall comes down in an open way (its cell and its side). It never leaves anybody without a way out.\n";
constexpr const char* kFloodLegend = "# 'flood': the water rises from the lowest floor it can reach up to the one of that cell, and how many seconds each floor takes.\n";
constexpr const char* kDrainLegend = "# 'drain': the water the level starts with goes down, from the highest floor to the one of that cell, and how many seconds each floor takes.\n";
constexpr const char* kSwitchLegend = "# 'light': the light changes to on, dim, off or failing in the cells around that one, on its floor, that are lit like it and joined to it without a door.\n";
constexpr const char* kLandLegend = "# land: meadow, coast, farm, jungle, snow or space: what the fields and the landscape are like. Without it, meadow.\n";
constexpr const char* kLandNames[] = {"meadow", "coast", "farm", "jungle", "snow", "space"}; // en el orden de Land
static_assert(std::size(kLandNames) == kLandCount);
constexpr const char* kFallsLegend = "# falls: with 'yes', falling three floors or more hurts.\n";
constexpr const char* kCleverLegend = "# clever: with 'yes', the guards call each other and look for you when they lose you.\n";
constexpr char kItemLetters[] = {'P', 'G', '!', 'O', 'R', 'I', 'N', 'M', '@', 'K', 'H', 'V', 'U', 'Q', 'X', 'Z', 'J', 'T', 'W', 'Y', 'w', 'm', 'k', 'p', 'n', 'g', 'r', 'o', 's', 'i'}; // en el orden de ItemKind
static_assert(std::size(kItemLetters) == kItemKindCount);
static_assert(std::none_of(std::begin(kItemLetters), std::end(kItemLetters), [](char letter) { return letter >= 'x' && letter < 'x' + kMaxTeleports; })); // son de los teletransportes
constexpr const char* kGuardNames[] = {"guard", "spider", "shooter", "hunter", "boss", "wraith", "flyer", "pursuer", "zombie"}; // en el de GuardKind
static_assert(std::size(kGuardNames) == kGuardKindCount);
// En qué no es un vigilante como los de su clase, en el orden de cada una de las listas de guard_traits.h; el primero, vacío, es lo suyo.
constexpr const char* kWitNames[] = {"", "simple", "clever"};
constexpr const char* kEyeNames[] = {"", "plain-eyes", "flashlight", "night-eyes"};
constexpr const char* kToughnessNames[] = {"", "weak", "tough"};
constexpr const char* kPaceNames[] = {"", "slow", "fast"};
constexpr const char* kPresenceNames[] = {"", "from-normal", "only-nightmare"}; // en el orden de Presence
static_assert(std::size(kPresenceNames) == kPresenceCount);
static_assert(std::size(kWitNames) == kWitsCount && std::size(kEyeNames) == kEyesCount && std::size(kToughnessNames) == kToughnessCount && std::size(kPaceNames) == kPaceCount);

// Si esa palabra dice cómo es un vigilante, o en qué dificultades está, lo apunta.
bool readTrait(const std::string& word, GuardPlan& guard) {
	GuardTraits& traits = guard.traits;
	const auto read = [&](const auto& names, auto& trait) {
		const auto* const found = std::find(std::begin(names), std::end(names), word);
		if (found == std::end(names)) {
			return false;
		}
		trait = static_cast<std::remove_reference_t<decltype(trait)>>(found - std::begin(names));
		return true;
	};
	return !word.empty() && (read(kWitNames, traits.wits) || read(kEyeNames, traits.eyes) || read(kToughnessNames, traits.toughness) || read(kPaceNames, traits.pace) || read(kPresenceNames, guard.presence));
}

void writeTraits(std::ostream& text, const GuardPlan& guard) {
	const GuardTraits& traits = guard.traits;
	for (const char* name : {kWitNames[static_cast<int>(traits.wits)], kEyeNames[static_cast<int>(traits.eyes)], kToughnessNames[static_cast<int>(traits.toughness)], kPaceNames[static_cast<int>(traits.pace)], kPresenceNames[static_cast<int>(guard.presence)]}) {
		text << (*name ? " " : "") << name;
	}
}
constexpr char kLightLetters[] = {'.', '-', 'x', '~'}; // en el orden de Light
static_assert(std::size(kLightLetters) == kLightCount);
constexpr char kGroundLetters[] = {'.', '~'}; // si quema o no
constexpr char kFogLetters[] = {'.', '~'};	  // si hay niebla o no
constexpr char kGasLetters[] = {'.', 'g', 'y', 'v'}; // en el orden de Gas
static_assert(std::size(kGasLetters) == kGasCount);
constexpr char kWaterLetters[] = {'.', '~', '-', 'x', 'X'}; // en el orden de Water
static_assert(std::size(kWaterLetters) == kWaterCount);
constexpr char kCurrentLetters[] = {'.', '>', '<', 'u', 'd', 'v', '^'}; // quieta y, después, en el orden de Direction
static_assert(std::size(kCurrentLetters) == kDirectionCount + 1);
constexpr char kStairLetters[] = {'.', '>', '<', 'v', '^'};
constexpr int kStairWays[] = {-1, East, West, South, North}; // hacia dónde sube cada una
static_assert(std::size(kStairWays) == std::size(kStairLetters));
constexpr char kVaultLetters[] = {'.', 'b', 'a', 'v'}; // los de CeilingShape
static_assert(std::size(kVaultLetters) == kCeilingShapeCount);
constexpr char kRaiseLetters[] = {'.', '1', '2', '3'}; // cuántos escalones se eleva el suelo, o baja el techo
static_assert(std::size(kRaiseLetters) == kTallestRaise + 1 && kDeepestDrop == kTallestRaise);
constexpr char kCeilingLetters[] = {'.', 'v', 'n', 'h'}; // normal, una prensa, un pasadizo bajo o lo alto de una sala
constexpr const char* kPropNames[] = {"barrel", "crate", "plant", "vine", "vase", "shelf", "picture", "mirror", "puddle", "drain", "outlet", "tree", "bush", "banner", "armor", "tombstone", "hay", "statue", "snowman", "mast", "prow", "sails", "bed",
	"sofa", "cabinet", "curtain", "cooker", "rack", "rug", "marking", "barrier", "car", "furniture", "machine", "lamp", "sconce"}; // en el de PropKind
static_assert(std::size(kPropNames) == kPropKindCount);
constexpr const char* kCharacterNames[] = {"explorer", "robot", "critter"}; // en el de CharacterKind
static_assert(std::size(kCharacterNames) == kCharacterKindCount);
constexpr const char* kWallNames[] = {"east", "west", "up", "down", "south", "north"}; // en el de Direction

constexpr const char* kTuneNames[] = {"", "silence", "heavy", "thrash", "doom", "calm"}; // en el orden de Tune
static_assert(std::size(kTuneNames) == kTuneCount);
constexpr char kTuneLetters[] = {'.', 's', 'h', 't', 'd', 'c'};
static_assert(std::size(kTuneLetters) == kTuneCount);
constexpr const char* kNoiseNames[] = {"", "wind", "rain", "thunder", "waves", "dripping", "machine", "clock", "bell", "birds", "crickets"}; // en el de Noise
static_assert(std::size(kNoiseNames) == kNoiseCount);
constexpr char kNoiseLetters[] = {'.', 'w', 'r', 't', 'v', 'd', 'm', 'k', 'b', 'i', 'c'};
static_assert(std::size(kNoiseLetters) == kNoiseCount);
constexpr const char* kRareMark = "sometimes";
constexpr const char* kSignNames[] = {"board", "note", "plaque"}; // en el orden de SignKind
static_assert(std::size(kSignNames) == kSignKindCount);
constexpr const char* kCauseNames[] = {"step", "take", "fall"}; // en el orden de Cause
static_assert(std::size(kCauseNames) == kCauseCount);
constexpr const char* kEffectNames[] = {"open", "close", "flood", "drain", "light", "appear", "sound", "say"}; // en el de Effect
static_assert(std::size(kEffectNames) == kEffectCount);
constexpr const char* kLightNames[] = {"on", "dim", "off", "failing"}; // y en el de Light
static_assert(std::size(kLightNames) == kLightCount);

constexpr char kPlainDoor = 'D'; // una puerta sin llave; las de color son A, B y C
static_assert(kPlainDoor >= 'A' + kMaxDoors);
constexpr char kSecretDoor = '?';
constexpr char kCrackedWall = '%';
constexpr char kAmbushWall = '&';
constexpr char kLift = 'L'; // en el sitio de la subida
constexpr char kHoist = 'h'; // también
constexpr char kGlassWindow = '=';
constexpr char kOpenWindow = ':';
constexpr char kLowWall = '_';
constexpr char kTrapLetters[] = {'>', '<', '\0', '\0', 'v', '^'}; // hacia dónde dispara, en el orden de Direction

constexpr char kMaterialLetters[] = {'.', 'B', 'S', 'M', 'W', 'T', '\n', 'C', 'F', 'A', 'H', 'L', 'K', 'P', 'G', 'Y'}; // en el orden de Material; Mixed no sale en los dibujos, y ahí va algo que no se puede escribir
static_assert(std::size(kMaterialLetters) == kMaterialCount);

// Los dibujos con una letra por celda, en una tabla: de ella salen el escribir y el leer. Una letra es su sitio entre las de su dibujo, y la primera
// es la de una celda sin nada: un dibujo que no tenga otra no se escribe.
struct LetterGrid {
	const char* name; // el del fichero, delante del número de planta
	std::span<const char> letters;
	int (*letterOf)(const Blueprint& plan, int cell);
	bool (*put)(Blueprint& plan, int cell, int letter); // false si se sale del laberinto
	bool isShape = false; // se lee antes que los demás: de esto depende que quepa una ventana
};

// El de algo que el plano guarda para cada celda (cell_layers.h), con las letras en el mismo orden que sus valores.
template <auto cells>
constexpr LetterGrid gridOf(const char* name, std::span<const char> letters, bool isShape = false) {
	const auto letterOf = [](const Blueprint& plan, int cell) { return static_cast<int>((plan.*cells)[cell]); };
	const auto put = [](Blueprint& plan, int cell, int letter) {
		using Value = typename std::remove_reference_t<decltype(plan.*cells)>::value_type;
		(plan.*cells)[cell] = static_cast<Value>(letter);
		return true;
	};
	return {name, letters, letterOf, put, isShape};
}

// Las escaleras de peldaños y las rampas son lo mismo en el plano, pero van en dos dibujos.
template <bool isRamp>
constexpr LetterGrid stairGridOf(const char* name) {
	const auto letterOf = [](const Blueprint& plan, int cell) {
		const int way = plan.layout.isRamp(cell) == isRamp ? plan.layout.stairAt(cell) : -1;
		return static_cast<int>(std::find(std::begin(kStairWays), std::end(kStairWays), way) - std::begin(kStairWays));
	};
	const auto put = [](Blueprint& plan, int cell, int letter) {
		const int way = kStairWays[letter];
		if (way < 0) {
			return true;
		}
		if (plan.layout.neighborOf(cell, Up) < 0 || plan.layout.neighborOf(cell, way) < 0 || plan.layout.neighborOf(cell, oppositeOf(way)) < 0) {
			return false;
		}
		setStair(plan.layout, cell, way, isRamp);
		return true;
	};
	return {name, kStairLetters, letterOf, put, true};
}

// Lo que se eleva el suelo o baja el techo.
template <auto heightAt, auto setHeight>
constexpr LetterGrid heightGridOf(const char* name) {
	const auto letterOf = [](const Blueprint& plan, int cell) { return static_cast<int>((plan.layout.*heightAt)(cell)); };
	const auto put = [](Blueprint& plan, int cell, int letter) {
		if (letter > 0) {
			setHeight(plan.layout, cell, letter);
		}
		return true;
	};
	return {name, kRaiseLetters, letterOf, put};
}

// Aquí van juntas tres cosas que nunca están en la misma celda.
constexpr LetterGrid kCeilingGrid = {
	"ceiling",
	kCeilingLetters,
	[](const Blueprint& plan, int cell) { return plan.crushers[cell] ? 1 : plan.lows[cell] ? 2 : plan.layout.isHall(cell) ? 3 : 0; },
	[](Blueprint& plan, int cell, int letter) {
		plan.crushers[cell] = letter == 1;
		plan.lows[cell] = letter == 2;
		if (letter == 3) {
			setHall(plan.layout, cell, true);
		}
		return true;
	},
};

constexpr LetterGrid kCurrentGrid = {
	"current",
	kCurrentLetters,
	[](const Blueprint& plan, int cell) { return plan.currents[cell] + 1; },
	[](Blueprint& plan, int cell, int letter) {
		plan.currents[cell] = letter - 1;
		return true;
	},
};

// En el orden en que se escriben. El de las paredes va siempre, y las esquinas (writeCorners), antes de los dos de lo que se oye.
constexpr LetterGrid kLetterGrids[] = {
	gridOf<&Blueprint::materials>("walls", kMaterialLetters, true),
	gridOf<&Blueprint::lights>("lights", kLightLetters),
	gridOf<&Blueprint::burning>("ground", kGroundLetters),
	gridOf<&Blueprint::foggy>("fog", kFogLetters),
	gridOf<&Blueprint::gases>("gas", kGasLetters),
	gridOf<&Blueprint::waters>("water", kWaterLetters),
	kCurrentGrid,
	kCeilingGrid,
	stairGridOf<false>("stairs"),
	stairGridOf<true>("ramps"),
	heightGridOf<&Maze::raiseAt, setRaise>("raised"),
	heightGridOf<&Maze::dropAt, setDrop>("lowered"),
	gridOf<&Blueprint::ceilings>("vaults", kVaultLetters),
	gridOf<&Blueprint::tunes>("music", kTuneLetters),
	gridOf<&Blueprint::ambiences>("ambience", kNoiseLetters),
};
constexpr int kSoundGridCount = 2;

// Los bloques que van una sola vez, sin número de planta.
constexpr const char* kListNames[] = {"corners", "sounds", "signs", "triggers", "objects", "characters"};

// Lo que mide cada celda en el dibujo, contando una de sus paredes.
constexpr int kCellWidth = 4;

// --- Escribir ---

// La puerta que tapa el paso de una celda en una dirección, como letra, o '\0'.
char doorLetter(const Blueprint& blueprint, int cell, int direction) {
	for (int color = 0; color < kMaxDoors; ++color) {
		if (blueprint.locks[color].isAt(blueprint.layout, cell, direction)) {
			return static_cast<char>('A' + color);
		}
	}
	const DoorPlan* door = blueprint.findDoor(cell, direction);
	return !door ? '\0' : door->isCracked ? kCrackedWall : door->isAmbush ? kAmbushWall : door->isSecret ? kSecretDoor : kPlainDoor;
}

// Lo que hay en un lado de una celda: una puerta, una ventana, un lanzaclavos o '\0'.
char sideLetter(const Blueprint& blueprint, int cell, int direction) {
	if (const TrapPlan* trap = blueprint.findTrap(cell, direction)) {
		return kTrapLetters[trap->direction];
	}
	if (blueprint.layout.hasLowWall(cell, direction)) {
		return kLowWall;
	}
	const WindowPlan* window = blueprint.findWindow(cell, direction);
	return window ? window->hasGlass ? kGlassWindow : kOpenWindow : doorLetter(blueprint, cell, direction);
}

char thingLetter(const Blueprint& blueprint, int cell) {
	if (cell == blueprint.layout.start) {
		return 'S';
	}
	if (cell == blueprint.layout.exit) {
		return 'E';
	}
	if (cell == blueprint.secretExit) {
		return 'e';
	}
	if (cell == blueprint.flashlight) {
		return 'F';
	}
	for (int color = 0; color < kMaxDoors; ++color) {
		if (blueprint.locks[color].keyCell == cell) {
			return static_cast<char>('a' + color);
		}
	}
	for (int pair = 0; pair < kMaxTeleports; ++pair) {
		if (blueprint.teleports[pair].one == cell || blueprint.teleports[pair].other == cell) {
			return static_cast<char>('x' + pair);
		}
	}
	for (const ItemPlan& item : blueprint.items) {
		if (item.cell == cell) {
			return kItemLetters[static_cast<int>(item.kind)];
		}
	}
	const std::vector<int>& crystals = blueprint.crystals;
	return std::find(crystals.begin(), crystals.end(), cell) != crystals.end() ? '*' : ' ';
}

char guardLetter(const Blueprint& blueprint, int cell) {
	for (std::size_t i = 0; i < blueprint.guards.size(); ++i) {
		if (blueprint.guards[i].cell == cell) {
			return static_cast<char>('1' + i);
		}
	}
	return ' ';
}

void writeFloor(std::ostream& text, const Blueprint& blueprint, int floor) {
	const Maze& maze = blueprint.layout;
	const int width = maze.size[0];
	const int depth = maze.size[2];
	const auto wallWith = [](char letter) { return std::string("-") + (letter ? letter : '-') + "-"; };
	std::string border = "+";
	for (int x = 0; x < width; ++x) {
		border += wallWith(sideLetter(blueprint, maze.indexOf({x, floor, 0}), North)) + "+";
	}
	text << border << '\n';
	for (int z = 0; z < depth; ++z) {
		const char left = sideLetter(blueprint, maze.indexOf({0, floor, z}), West);
		std::string cells(1, left ? left : '|');
		std::string walls = "+"; // las de debajo de la fila
		for (int x = 0; x < width; ++x) {
			const int cell = maze.indexOf({x, floor, z});
			const char hatch = doorLetter(blueprint, cell, Up);
			cells += thingLetter(blueprint, cell);
			cells += guardLetter(blueprint, cell);
			cells += hatch ? hatch : blueprint.hasLift(cell) ? kLift : blueprint.hasHoist(cell) ? kHoist : maze.hasLink(cell, Up) ? '^' : ' ';
			const char right = sideLetter(blueprint, cell, East);
			cells += right ? right : maze.hasLink(cell, East) ? ' ' : '|';
			const char below = sideLetter(blueprint, cell, South);
			walls += !below && maze.hasLink(cell, South) ? "   " : wallWith(below);
			walls += '+';
		}
		text << cells << '\n' << walls << '\n';
	}
}

// Una celda, como la lee una persona: columna, planta y fila, contando desde 1.
std::string nameCell(const Maze& maze, int index) {
	const Cell cell = maze.cellOf(index);
	return std::to_string(cell[0] + 1) + "," + std::to_string(cell[1] + 1) + "," + std::to_string(cell[2] + 1);
}

// Una letra por celda, fila a fila.
void writeGrid(std::ostream& text, const Blueprint& blueprint, const LetterGrid& grid) {
	const Maze& maze = blueprint.layout;
	bool isUsed = &grid == &kLetterGrids[0]; // las paredes van siempre
	for (int cell = 0; cell < maze.cellCount() && !isUsed; ++cell) {
		isUsed = grid.letterOf(blueprint, cell) > 0;
	}
	for (int floor = 0; floor < maze.size[1] && isUsed; ++floor) {
		text << '\n' << grid.name << ' ' << floor + 1 << '\n';
		for (int z = 0; z < maze.size[2]; ++z) {
			for (int x = 0; x < maze.size[0]; ++x) {
				text << grid.letters[grid.letterOf(blueprint, maze.indexOf({x, floor, z}))];
			}
			text << '\n';
		}
	}
}

void writeCorners(std::ostream& text, const Maze& maze) {
	if (maze.bends.empty()) {
		return;
	}
	text << "\ncorners\n";
	for (int z = 0; z <= maze.size[2]; ++z) {
		for (int x = 0; x <= maze.size[0]; ++x) {
			const Bend bend = maze.bendAt(x, z);
			const auto letterOf = [&](int units) { return bend == Bend{} ? '.' : static_cast<char>('a' + kMostBend + units); };
			text << (x > 0 ? " " : "") << letterOf(bend.x) << letterOf(bend.z);
		}
		text << '\n';
	}
}

// --- Leer ---

// Dentro de este fichero, un texto mal escrito es una excepción; readBlueprint la convierte en mensaje.
[[noreturn]] void fail(int line, const std::string& message) {
	throw std::runtime_error(tr("Line {}: {}", line, message));
}

struct Line {
	int number = 0;
	std::string text;
};

// Las líneas de un dibujo: las que siguen al título, hasta una en blanco.
struct Block {
	int number = 0; // línea del título
	std::vector<Line> lines;
};

std::string trim(const std::string& text) {
	const std::size_t first = text.find_first_not_of(" \t\r");
	return first == std::string::npos ? "" : text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

// La letra de una línea en esa columna. Hay editores que quitan los espacios del final: cuentan igual.
char letterAt(const std::string& text, int column) {
	return column < static_cast<int>(text.size()) ? text[column] : ' ';
}

// Sí o no. Si no es ninguna de las dos cosas, falla con ese aviso.
bool readYesOrNo(const std::string& text, int line, const std::string& complaint) {
	const char answer = text.empty() ? ' ' : text[0];
	if (answer != 'y' && answer != 'Y' && answer != 'n' && answer != 'N') {
		fail(line, complaint);
	}
	return answer == 'y' || answer == 'Y';
}

Skill readSkill(const std::string& text, int line) {
	for (int skill = 0; skill < kSkillCount; ++skill) {
		if (text == fileNameOf(static_cast<Skill>(skill))) {
			return static_cast<Skill>(skill);
		}
	}
	fail(line, tr("skill is 'stroll', 'calm', 'normal' or 'nightmare'"));
}

Land readLand(const std::string& text, int line) {
	const auto found = std::find(std::begin(kLandNames), std::end(kLandNames), text);
	if (found == std::end(kLandNames)) {
		fail(line, tr("land is 'meadow', 'coast', 'farm', 'jungle', 'snow' or 'space'"));
	}
	return static_cast<Land>(found - std::begin(kLandNames));
}

int readNumber(const std::string& text, int line) {
	const bool isNumber = !text.empty() && text.size() < 4 && std::all_of(text.begin(), text.end(), [](char letter) {
		return letter >= '0' && letter <= '9';
	});
	if (!isNumber) {
		fail(line, tr("a number was expected instead of '{}'", text));
	}
	return std::stoi(text);
}

struct Reader {
	Blueprint blueprint;
	std::map<std::string, std::map<int, Block>> drawings; // por su nombre, «floor» o el de un LetterGrid, y el número de planta
	std::map<std::string, Block> lists;					  // los de kListNames
	std::map<int, Line> patrols;	// la ronda de cada vigilante, sin interpretar aún
	std::set<int> crowded;			// las celdas que ya tienen vigilante
	std::map<int, GuardKind> guardKinds; // de qué clase es cada uno
	Line levers;					// las llaves que son palancas, sin interpretar aún
	Line timedLevers;				// y las que abren su puerta solo un rato
	Line targets;					// y las que son dianas
	std::vector<Line> rafts;		// las plataformas que van y vienen, también sin interpretar
	std::map<int, int> guardCells;	// en qué celda está dibujado cada uno
	int starts = 0;
	int exits = 0;

	void readLines(const std::string& text);
	void readValue(const std::string& name, const std::string& value, int line);
	void readSize();
	void readFloor(int floor, const Block& block);
	void readGrids(bool areShape);
	void readGrid(int floor, const Block& block, const LetterGrid& grid);
	void readList(const char* name, void (Reader::*read)(const Block&)); // si está
	Cell readCell(std::string text, int line, const char* problem) const;
	void readCorners(const Block& block);
	void readProps(const Block& block);
	void readCharacters(const Block& block);
	void readMusic(const std::string& text, int line);
	void readSounds(const Block& block);
	void readSigns(const Block& block);
	void readTriggers(const Block& block);
	void readGuards();
	void readLevers(const Line& line, bool LockPlan::*mark);
	void readRafts();
	void checkPlaces() const;
	void putDoor(char letter, int cell, int direction, int line);
	void readSide(char letter, int cell, int direction, int line);
	void checkWalls(const Line& walls) const;
	void putThing(char letter, int cell, int line);
	void putHatch(char letter, int cell, int line);
};

void Reader::readLines(const std::string& text) {
	std::istringstream lines(text);
	std::string raw;
	int number = 0;
	bool hasHeader = false;
	Block* block = nullptr; // el dibujo que se está leyendo
	while (std::getline(lines, raw)) {
		++number;
		if (number == 1 && raw.rfind("\xEF\xBB\xBF", 0) == 0) {
			raw.erase(0, 3); // marca que añaden algunos editores al principio
		}
		const std::string line = trim(raw);
		if (line.empty()) {
			block = nullptr;
			continue;
		}
		if (line[0] == '#') {
			continue;
		}
		if (!hasHeader) {
			if (line != kLevelHeader) {
				fail(number, tr("the file has to begin with '{}'", kLevelHeader));
			}
			hasHeader = true;
			continue;
		}
		if (block) {
			block->lines.push_back({number, line});
			continue;
		}
		if (const std::size_t colon = line.find(':'); colon != std::string::npos) {
			readValue(trim(line.substr(0, colon)), trim(line.substr(colon + 1)), number);
			continue;
		}
		std::istringstream words(line);
		std::string name;
		std::string floor;
		words >> name >> floor;
		if (std::find(std::begin(kListNames), std::end(kListNames), line) != std::end(kListNames) && !lists.contains(line)) {
			block = &lists[line];
			block->number = number;
			continue;
		}
		if (name != "floor" && std::none_of(std::begin(kLetterGrids), std::end(kLetterGrids), [&](const LetterGrid& grid) { return name == grid.name; })) {
			fail(number, tr("'{}' is not understood", line));
		}
		block = &drawings[name][readNumber(floor, number)];
		if (block->number != 0) {
			fail(number, tr("'{}' is repeated", line));
		}
		block->number = number;
	}
	if (!hasHeader) {
		fail(1, tr("the file is empty"));
	}
}

void Reader::readValue(const std::string& name, const std::string& value, int line) {
	if (name == "name") {
		blueprint.name = cleanName(value, kLongestLevelName);
	} else if (name == "author") {
		blueprint.author = cleanName(value);
	} else if (name == "tip") {
		blueprint.tip = cleanName(value, kLongestTip);
	} else if (name == "seed") {
		blueprint.seed = value.substr(0, kLongestSeed);
	} else if (name == "gravity") {
		blueprint.gravity = readYesOrNo(value, line, tr("gravity is 'yes' or 'no'"));
	} else if (name == "falls") {
		blueprint.hardFalls = readYesOrNo(value, line, tr("falls is 'yes' or 'no'"));
	} else if (name == "land") {
		blueprint.land = readLand(value, line);
	} else if (name == "clever") {
		blueprint.cleverGuards = readYesOrNo(value, line, tr("clever is 'yes' or 'no'"));
	} else if (const auto* found = std::find(std::begin(kGuardNames), std::end(kGuardNames), name.substr(0, name.find(' '))); found != std::end(kGuardNames) && name.find(' ') != std::string::npos) {
		const int number = readNumber(trim(name.substr(name.find(' '))), line);
		patrols[number] = {line, value};
		guardKinds[number] = static_cast<GuardKind>(found - kGuardNames);
	} else if (name == "music") {
		readMusic(value, line);
	} else if (name == "skill") {
		blueprint.skill = readSkill(value, line);
	} else if (name == "levers") {
		levers = {line, value};
	} else if (name == "timed") {
		timedLevers = {line, value};
	} else if (name == "targets") {
		targets = {line, value};
	} else if (name == "platform") {
		rafts.push_back({line, value});
	} else if (name == "escape") {
		blueprint.escapeSeconds = readNumber(value, line);
		if (blueprint.escapeSeconds < kMinEscape || blueprint.escapeSeconds > kMaxEscape) {
			fail(line, tr("escape goes from {} to {} seconds", kMinEscape, kMaxEscape));
		}
	} else {
		fail(line, tr("'{}' is not understood", name));
	}
}

// Las medidas no se escriben: son las del dibujo.
void Reader::readSize() {
	const std::map<int, Block>& floors = drawings["floor"];
	if (floors.empty()) {
		fail(1, tr("the drawing is missing ('floor 1')"));
	}
	const Block& first = floors.begin()->second;
	const int height = static_cast<int>(floors.size());
	if (floors.begin()->first != 1 || floors.rbegin()->first != height) {
		fail(first.number, tr("floors are numbered in order, from 1"));
	}
	const int columns = first.lines.empty() ? 0 : static_cast<int>(first.lines[0].text.size());
	const int rows = static_cast<int>(first.lines.size());
	if (columns % kCellWidth != 1 || rows % 2 != 1) {
		fail(first.number, tr("the drawing is not complete: each cell is '+---' wide and two lines high"));
	}
	const Cell size = {columns / kCellWidth, height, rows / 2};
	if (!isValidSize(size)) {
		const std::string limits = tr("size not allowed: from {} to {} wide and deep, up to {} floors and {} cells in all", kMinSide, kMaxSide, kMaxFloors, kMaxCells);
		fail(first.number, limits);
	}
	for (const auto& [number, block] : floors) {
		if (static_cast<int>(block.lines.size()) != rows) {
			fail(block.number, tr("all the floors have to be the same size"));
		}
		for (const Line& line : block.lines) {
			if (static_cast<int>(line.text.size()) > columns) {
				fail(line.number, tr("this line is longer than the first one of the drawing"));
			}
		}
	}
	blueprint.layout = createEmptyBlueprint(size).layout;
	clearLayers(blueprint);
}

void Reader::putDoor(char letter, int cell, int direction, int line) {
	setLink(blueprint.layout, cell, direction, true);
	if (letter == kPlainDoor || letter == kSecretDoor || letter == kCrackedWall || letter == kAmbushWall) {
		blueprint.doors.push_back({cell, direction, letter != kPlainDoor, letter == kCrackedWall, letter == kAmbushWall});
		return;
	}
	LockPlan& lock = blueprint.locks[letter - 'A'];
	if (lock.hasDoor()) {
		fail(line, tr("door {} is there twice", letter));
	}
	lock.cell = cell;
	lock.direction = direction;
}

bool isDoor(char letter) {
	return (letter >= 'A' && letter < 'A' + kMaxDoors) || letter == kPlainDoor || letter == kSecretDoor || letter == kCrackedWall || letter == kAmbushWall;
}

// Hacia dónde dispara el lanzaclavos de esa letra, o -1 si no es uno.
int trapDirection(char letter) {
	const auto* found = std::find(std::begin(kTrapLetters), std::end(kTrapLetters), letter);
	return letter == '\0' || found == std::end(kTrapLetters) ? -1 : static_cast<int>(found - kTrapLetters);
}

// Lo que separa una celda de otra o, en el borde, de fuera: una puerta, un paso, una ventana, un lanzaclavos o, con lo demás,
// una pared.
// Una letra o un cristal ahí es que se ha escrito una columna más allá: mejor decirlo que perderlo.
void Reader::readSide(char letter, int cell, int direction, int line) {
	const bool isBorder = blueprint.layout.neighborOf(cell, direction) < 0;
	if (letter == kGlassWindow || letter == kOpenWindow) {
		if (!fitsWindow(blueprint, cell, direction)) {
			fail(line, tr("a window doesn't fit there: the ladder is against that wall"));
		}
		blueprint.windows.push_back(windowAt(blueprint.layout, cell, direction, letter == kGlassWindow));
	} else if (letter == kLowWall && !isBorder) {
		setLowWall(blueprint.layout, cell, direction, true); // si cabe, se mira al final
	} else if (letter == kLowWall) {
		fail(line, tr("a low wall can't be an outer wall"));
	} else if (const int shot = trapDirection(letter); shot >= 0) {
		// Dispara hacia dentro, o hacia la celda de detrás de esa pared.
		const int owner = shot == oppositeOf(direction) ? cell : shot == direction ? blueprint.layout.neighborOf(cell, direction) : -1;
		if (owner < 0) {
			fail(line, tr("a nail trap can't shoot that way: there is no cell in front of it"));
		}
		if (!fitsTrap(blueprint, owner, shot)) {
			fail(line, tr("a nail trap doesn't fit there: the ladder is against that wall"));
		}
		blueprint.traps.push_back({owner, shot});
	} else if (isBorder && isDoor(letter)) {
		fail(line, tr("a door can't lead outside"));
	} else if (isDoor(letter)) {
		putDoor(letter, cell, direction, line);
	} else if (!isBorder && letter == ' ') {
		setLink(blueprint.layout, cell, direction, true);
	} else if (std::isalnum(static_cast<unsigned char>(letter)) || letter == '*' || letter == '!') {
		fail(line, tr("'{}' is in place of a wall: it goes inside a cell", letter));
	}
}

// En una línea de paredes, las puertas y las ventanas van en medio de cada tramo. En otro sitio no significan nada.
void Reader::checkWalls(const Line& walls) const {
	for (std::size_t i = 0; i < walls.text.size(); ++i) {
		const char letter = walls.text[i];
		const bool isMark = isDoor(letter) || letter == kGlassWindow || letter == kOpenWindow || letter == kLowWall || trapDirection(letter) >= 0 || letter == '*' || letter == '!' || std::isalnum(static_cast<unsigned char>(letter));
		if (isMark && i % kCellWidth != kCellWidth / 2) {
			fail(walls.number, tr("'{}' is out of place: it goes in the middle of the wall", letter));
		}
	}
}

void Reader::putThing(char letter, int cell, int line) {
	const auto item = std::find(std::begin(kItemLetters), std::end(kItemLetters), letter);
	if (item != std::end(kItemLetters)) {
		if (*item == 'R' && blueprint.idolCell() >= 0) {
			fail(line, tr("the idol is there twice"));
		}
		blueprint.items.push_back({static_cast<ItemKind>(item - std::begin(kItemLetters)), cell});
	} else if (letter >= '1' && letter < '1' + kMaxPlacedGuards) {
		if (!guardCells.emplace(letter - '0', cell).second) {
			fail(line, tr("guard {} is there twice", letter));
		}
		if (!crowded.insert(cell).second) {
			fail(line, tr("there are two guards in the same cell"));
		}
	} else if (letter == 'S') {
		blueprint.layout.start = cell;
		++starts;
	} else if (letter == 'E') {
		blueprint.layout.exit = cell;
		++exits;
	} else if (letter == 'e') {
		if (blueprint.secretExit >= 0) {
			fail(line, tr("the secret exit is there twice"));
		}
		blueprint.secretExit = cell;
	} else if (letter == 'F') {
		if (blueprint.flashlight >= 0) {
			fail(line, tr("the flashlight is there twice"));
		}
		blueprint.flashlight = cell;
	} else if (letter == '*') {
		blueprint.crystals.push_back(cell);
	} else if (letter >= 'a' && letter < 'a' + kMaxDoors) {
		LockPlan& lock = blueprint.locks[letter - 'a'];
		if (lock.hasKey()) {
			fail(line, tr("key {} is there twice", letter));
		}
		lock.keyCell = cell;
	} else if (letter >= 'x' && letter < 'x' + kMaxTeleports) {
		TeleportPlan& pair = blueprint.teleports[letter - 'x'];
		if (pair.isWhole()) {
			fail(line, tr("teleporter {} is there three times", letter));
		}
		(pair.one < 0 ? pair.one : pair.other) = cell;
	} else {
		fail(line, tr("'{}' is not understood", letter));
	}
}

void Reader::putHatch(char letter, int cell, int line) {
	if (blueprint.layout.neighborOf(cell, Up) < 0) {
		fail(line, tr("there is no floor above to climb to"));
	}
	if (letter == kSecretDoor || letter == kCrackedWall || letter == kAmbushWall) {
		fail(line, letter == kSecretDoor ? tr("a secret door goes in a wall, not in a floor") : letter == kCrackedWall ? tr("a cracked wall can't be a floor") : tr("an ambush goes in a wall, not in a floor"));
	}
	if (letter == '^' || letter == kLift || letter == kHoist) {
		setLink(blueprint.layout, cell, Up, true);
		if (letter != '^') {
			(letter == kLift ? blueprint.lifts : blueprint.hoists).push_back(cell);
		}
	} else {
		putDoor(letter, cell, Up, line);
	}
}

void Reader::readFloor(int floor, const Block& block) {
	const Maze& maze = blueprint.layout;
	for (std::size_t line = 0; line < block.lines.size(); line += 2) {
		checkWalls(block.lines[line]);
	}
	for (int z = 0; z < maze.size[2]; ++z) {
		const Line& cells = block.lines[2 * z + 1];
		const Line& walls = block.lines[2 * z + 2]; // las de debajo de la fila
		for (int x = 0; x < maze.size[0]; ++x) {
			const int cell = maze.indexOf({x, floor, z});
			const int column = x * kCellWidth + 1;
			int things = 0; // una celda admite una sola cosa, además del vigilante y la subida
			int hatches = 0;
			for (int place = 0; place < kCellWidth - 1; ++place) {
				const char letter = letterAt(cells.text, column + place);
				if (letter == '^' || letter == kLift || letter == kHoist || isDoor(letter)) {
					putHatch(letter, cell, cells.number);
					++hatches;
				} else if (letter != ' ') {
					putThing(letter, cell, cells.number);
					things += letter < '1' || letter > '9';
				}
			}
			if (things > 1) {
				fail(cells.number, tr("there are two things in the same cell"));
			}
			if (hatches > 1) {
				fail(cells.number, tr("there are two ways up in the same cell"));
			}

			if (x == 0) {
				readSide(letterAt(cells.text, 0), cell, West, cells.number);
			}
			if (z == 0) {
				readSide(letterAt(block.lines[0].text, column + 1), cell, North, block.lines[0].number);
			}
			readSide(letterAt(cells.text, column + 3), cell, East, cells.number);
			readSide(letterAt(walls.text, column + 1), cell, South, walls.number);
		}
	}
}

// Un dibujo con una letra por celda. `letters` son las que se admiten, en el orden de Value.
void Reader::readGrid(int floor, const Block& block, const LetterGrid& grid) {
	const Maze& maze = blueprint.layout;
	if (floor < 0 || floor >= maze.size[1]) {
		fail(block.number, tr("there is no floor with that number"));
	}
	if (static_cast<int>(block.lines.size()) != maze.size[2]) {
		fail(block.number, tr("one line of letters is needed for each row of cells"));
	}
	std::vector<std::pair<int, int>> letters; // cada celda y la suya: primero se comprueban todas
	for (int z = 0; z < maze.size[2]; ++z) {
		const auto& [number, row] = block.lines[z];
		if (static_cast<int>(row.size()) != maze.size[0]) {
			fail(number, tr("one letter is needed for each cell"));
		}
		for (int x = 0; x < maze.size[0]; ++x) {
			const auto found = std::find(grid.letters.begin(), grid.letters.end(), row[x]);
			if (found == grid.letters.end()) {
				fail(number, tr("'{}' is not understood", row[x]));
			}
			letters.push_back({maze.indexOf({x, floor, z}), static_cast<int>(found - grid.letters.begin())});
		}
	}
	for (const auto& [cell, letter] : letters) {
		if (!grid.put(blueprint, cell, letter)) {
			fail(block.number, tr("the stairs or the ramp go out of the maze")); // lo demás cabe en cualquier celda
		}
	}
}

void Reader::readGrids(bool areShape) {
	for (const LetterGrid& grid : kLetterGrids) {
		for (const auto& [number, block] : drawings[grid.name]) {
			if (grid.isShape == areShape) {
				readGrid(number - 1, block, grid);
			}
		}
	}
}

void Reader::readList(const char* name, void (Reader::*read)(const Block&)) {
	if (const auto found = lists.find(name); found != lists.end()) {
		(this->*read)(found->second);
	}
}

// Una celda escrita como «3,1,2»: columna, planta y fila, contando desde 1. `problem` es qué decir si queda fuera.
Cell Reader::readCell(std::string text, int line, const char* problem) const {
	std::replace(text.begin(), text.end(), ',', ' ');
	std::istringstream numbers(text);
	Cell cell = {0, 0, 0};
	for (int axis = 0; axis < 3; ++axis) {
		std::string value;
		numbers >> value;
		cell[axis] = readNumber(value, line) - 1;
		if (cell[axis] < 0 || cell[axis] >= blueprint.layout.size[axis]) {
			fail(line, problem);
		}
	}
	return cell;
}

void Reader::readProps(const Block& block) {
	std::vector<Prop> props;
	const Maze& maze = blueprint.layout;
	const std::vector<std::uint8_t> airs = listAirs(maze, blueprint.materials);
	for (const auto& [number, line] : block.lines) {
		std::istringstream words(line);
		std::string kind;
		std::string cell;
		std::string wall;
		std::string variant;
		words >> kind >> cell >> wall >> variant;
		if (std::string rest; words >> rest) {
			fail(number, tr("'{}' is not understood", rest));
		}
		const auto kindFound = std::find(std::begin(kPropNames), std::end(kPropNames), kind);
		if (kindFound == std::end(kPropNames)) {
			fail(number, tr("'{}' is not understood", kind));
		}
		const auto wallFound = std::find(std::begin(kWallNames), std::end(kWallNames), wall);
		if (wallFound == std::end(kWallNames)) {
			fail(number, tr("the wall of an object is 'north', 'south', 'east', 'west', 'up' or 'down'"));
		}
		Prop prop;
		prop.kind = static_cast<PropKind>(kindFound - std::begin(kPropNames));
		prop.cell = maze.indexOf(readCell(cell, number, tr("that object is outside the maze")));
		prop.wall = static_cast<int>(wallFound - std::begin(kWallNames));
		prop.variant = variant.empty() ? 0 : readNumber(variant, number) - 1;
		if (prop.variant < 0 || prop.variant >= countVariants(prop.kind)) {
			fail(number, tr("of those there are only {}", countVariants(prop.kind)));
		}
		if (!fitsProp(maze, prop, airs)) {
			fail(number, tr("that object doesn't fit there: it needs a wall, and a floor or ceiling without a way"));
		}
		if (blueprint.findWindow(prop.cell, prop.wall) && prop.kind != PropKind::Curtain) {
			fail(number, tr("there is a window in that wall"));
		}
		const bool isTaken = std::any_of(props.begin(), props.end(), [&](const Prop& other) {
			return other.cell == prop.cell && other.wall == prop.wall;
		});
		if (isTaken) {
			fail(number, tr("there is already an object against that wall"));
		}
		props.push_back(prop);
	}
	blueprint.props = props;
}

// La música del nivel: su estilo y, si se quiere una canción concreta, su número.
void Reader::readMusic(const std::string& text, int line) {
	std::istringstream words(text);
	std::string style;
	std::string song;
	words >> style >> song;
	const auto found = std::find(std::begin(kTuneNames), std::end(kTuneNames), style);
	if (style.empty() || found == std::end(kTuneNames)) {
		fail(line, tr("music is 'silence', 'heavy', 'thrash', 'doom' or 'calm'"));
	}
	blueprint.music = static_cast<Tune>(found - std::begin(kTuneNames));
	blueprint.song = song.empty() ? 0 : readNumber(song, line);
	if (!song.empty() && (blueprint.song < 1 || blueprint.song > kSongCount)) {
		fail(line, tr("songs go from 1 to {}", kSongCount));
	}
}

void Reader::readSounds(const Block& block) {
	for (const auto& [number, line] : block.lines) {
		std::istringstream words(line);
		std::string kind;
		std::string cell;
		std::string range;
		std::string mark;
		words >> kind >> cell >> range >> mark;
		if (std::string rest; words >> rest || (!mark.empty() && mark != kRareMark)) {
			fail(number, tr("'{}' is not understood", rest.empty() ? mark : rest));
		}
		const auto found = std::find(std::begin(kNoiseNames), std::end(kNoiseNames), kind);
		if (found == std::end(kNoiseNames)) {
			fail(number, tr("'{}' is not understood", kind));
		}
		SoundPlan sound;
		sound.noise = static_cast<Noise>(found - std::begin(kNoiseNames));
		sound.cell = blueprint.layout.indexOf(readCell(cell, number, tr("that sound is outside the maze")));
		sound.range = readNumber(range, number);
		sound.isRare = !mark.empty();
		if (sound.range < 1 || sound.range > kLongestReach) {
			fail(number, tr("a sound is heard from 1 to {} steps away", kLongestReach));
		}
		if (std::any_of(blueprint.sounds.begin(), blueprint.sounds.end(), [&](const SoundPlan& other) { return other.cell == sound.cell; })) {
			fail(number, tr("there is already a sound in that cell"));
		}
		if (static_cast<int>(blueprint.sounds.size()) == kMaxSounds) {
			fail(number, tr("there can be up to {} sounds", kMaxSounds));
		}
		blueprint.sounds.push_back(sound);
	}
}

// Después de todo lo que puede haber en una pared.
void Reader::readSigns(const Block& block) {
	for (const auto& [number, line] : block.lines) {
		std::istringstream words(line);
		std::string kind;
		std::string cell;
		std::string wall;
		std::string text;
		words >> kind >> cell >> wall;
		std::getline(words, text);
		const auto kindFound = std::find(std::begin(kSignNames), std::end(kSignNames), kind);
		if (kindFound == std::end(kSignNames)) {
			fail(number, tr("'{}' is not understood", kind));
		}
		SignPlan sign;
		sign.kind = static_cast<SignKind>(kindFound - std::begin(kSignNames));
		sign.cell = blueprint.layout.indexOf(readCell(cell, number, tr("that sign is outside the maze")));
		const auto wallFound = std::find(std::begin(kWallNames), std::end(kWallNames), wall);
		sign.wall = static_cast<int>(wallFound - std::begin(kWallNames));
		if (wallFound == std::end(kWallNames) || axisOf(sign.wall) == 1) {
			fail(number, tr("the wall of a sign is 'north', 'south', 'east' or 'west'"));
		}
		sign.text = cleanName(text, kLongestSign);
		if (sign.text.empty()) {
			fail(number, tr("a sign has to say something"));
		}
		if (!fitsSign(blueprint, sign.cell, sign.wall)) {
			fail(number, tr("that sign doesn't fit there: it needs a whole wall"));
		}
		if (findSign(blueprint, sign.cell, sign.wall)) {
			fail(number, tr("there is already a sign on that wall"));
		}
		if (static_cast<int>(blueprint.signs.size()) == kMaxSigns) {
			fail(number, tr("there can be up to {} signs", kMaxSigns));
		}
		blueprint.signs.push_back(sign);
	}
}

// Lo último: nombran a los vigilantes, las paredes y las cosas que se cogen.
void Reader::readTriggers(const Block& block) {
	for (const auto& [number, line] : block.lines) {
		std::istringstream words(line);
		const auto readName = [&, &number = number](const auto& names) {
			std::string name;
			words >> name;
			const auto found = std::find(std::begin(names), std::end(names), name);
			if (found == std::end(names) || name.empty()) {
				fail(number, tr("'{}' is not understood", name.empty() ? line : name));
			}
			return static_cast<int>(found - std::begin(names));
		};
		const auto readPlace = [&, &number = number] {
			std::string cell;
			words >> cell;
			return blueprint.layout.indexOf(readCell(cell, number, tr("that trigger is outside the maze")));
		};
		TriggerPlan trigger;
		trigger.cause = static_cast<Cause>(readName(kCauseNames));
		trigger.cell = readPlace();
		trigger.effect = static_cast<Effect>(readName(kEffectNames));
		trigger.target = trigger.effect == Effect::Say ? trigger.cell : readPlace();
		if (!fitsCause(blueprint, trigger.cause, trigger.cell)) {
			fail(number, trigger.cause == Cause::Take ? tr("there is nothing to take in that cell") : tr("no guard starts in that cell"));
		}
		if (trigger.effect == Effect::Open) {
			const int side = readName(kWallNames);
			const DoorPlan* const door = blueprint.findDoor(trigger.target, side);
			if (!door || !door->isAmbush) {
				fail(number, tr("a trigger can only open a wall drawn as &"));
			}
			trigger.target = door->cell;
			trigger.direction = door->direction;
			if (findOpener(blueprint, door->cell, door->direction)) {
				fail(number, tr("another trigger opens that wall already"));
			}
		} else if (trigger.effect == Effect::Close) {
			const int side = readName(kWallNames);
			if (!fitsShutter(blueprint, trigger.target, side)) {
				fail(number, tr("a wall can only come down in an open way, without a door"));
			}
			const DoorPlan wall = doorAt(blueprint.layout, trigger.target, side);
			trigger.target = wall.cell;
			trigger.direction = wall.direction;
			if (findCloser(blueprint, wall.cell, wall.direction)) {
				fail(number, tr("another trigger closes that way already"));
			}
		} else if (trigger.effect == Effect::Flood || trigger.effect == Effect::Drain) {
			const bool rises = trigger.effect == Effect::Flood;
			if (!(words >> trigger.seconds) || trigger.seconds < kShortestFlood || trigger.seconds > kLongestFlood) {
				fail(number, rises ? tr("the water needs from {} to {} seconds to fill a floor", kShortestFlood, kLongestFlood) : tr("the water needs from {} to {} seconds to leave a floor", kShortestFlood, kLongestFlood));
			}
			if (!fitsTrigger(blueprint, trigger)) {
				fail(number, rises ? tr("the water can't reach the open air, a lift or a platform") : tr("there is no water in that cell"));
			}
		} else if (trigger.effect == Effect::Light) {
			trigger.light = static_cast<Light>(readName(kLightNames));
			if (!fitsTrigger(blueprint, trigger)) {
				fail(number, tr("in the open air there is no light to switch"));
			}
		} else if (trigger.effect == Effect::Appear && !fitsTrigger(blueprint, trigger)) {
			fail(number, tr("no guard starts in that cell"));
		} else if (trigger.effect == Effect::Ring) {
			trigger.noise = static_cast<Noise>(readName(kNoiseNames));
		}
		std::string rest;
		std::getline(words, rest);
		rest = cleanName(rest, kLongestMessage);
		if (trigger.effect == Effect::Say) {
			trigger.text = rest;
			if (rest.empty()) {
				fail(number, tr("a message has to say something"));
			}
		} else if (!rest.empty()) {
			fail(number, tr("'{}' is not understood", rest));
		}
		if (!hasRoomFor(blueprint, trigger)) {
			fail(number, tr("there can be up to {} triggers, and only {} of them can move walls or lower the water", kMaxTriggers, kMaxWayTriggers));
		}
		blueprint.triggers.push_back(trigger);
	}
}

void Reader::readCharacters(const Block& block) {
	std::vector<CharacterPlan> characters;
	for (const auto& [number, line] : block.lines) {
		std::istringstream words(line);
		std::string kind;
		std::string cell;
		words >> kind >> cell;
		if (std::string rest; words >> rest) {
			fail(number, tr("'{}' is not understood", rest));
		}
		const auto found = std::find(std::begin(kCharacterNames), std::end(kCharacterNames), kind);
		if (found == std::end(kCharacterNames)) {
			fail(number, tr("'{}' is not understood", kind));
		}
		const auto name = static_cast<CharacterKind>(found - std::begin(kCharacterNames));
		const CharacterPlan character{name, blueprint.layout.indexOf(readCell(cell, number, tr("that character is outside the maze")))};
		if (!fitsCharacter(blueprint, character.cell)) {
			fail(number, tr("a character can't be there: there is already something, or no floor"));
		}
		const bool isTaken = std::any_of(characters.begin(), characters.end(), [&](const CharacterPlan& other) { return other.cell == character.cell; });
		if (isTaken) {
			fail(number, tr("there is already a character in that cell"));
		}
		if (static_cast<int>(characters.size()) == kMaxCharacters) {
			fail(number, tr("there can be up to {} characters", kMaxCharacters));
		}
		characters.push_back(character);
	}
	blueprint.characters = characters;
}

void Reader::readGuards() {
	const Maze& maze = blueprint.layout;
	for (const auto& [number, cell] : guardCells) {
		GuardPlan guard{cell};
		guard.kind = guardKinds.contains(number) ? guardKinds[number] : GuardKind::Plain;
		const auto found = patrols.find(number);
		if (found != patrols.end()) {
			const auto& [line, patrol] = found->second;
			std::istringstream words(patrol);
			std::string kind;
			words >> kind;
			if (kind != "random" && kind != "still" && kind != "route") {
				fail(line, tr("a guard is 'random', 'still' or on a 'route'"));
			}
			guard.patrol = kind == "still" ? Patrol::Still : kind == "route" ? Patrol::Route : Patrol::Random;
			for (std::string word; words >> word;) {
				if (readTrait(word, guard)) {
					continue;
				}
				if (guard.patrol != Patrol::Route) {
					fail(line, tr("'{}' is not understood", word));
				}
				guard.route.push_back(maze.indexOf(readCell(word, line, tr("a stop of the route is outside the maze"))));
			}
			patrols.erase(found);
		}
		blueprint.guards.push_back(guard);
	}
	if (!patrols.empty()) {
		fail(patrols.begin()->second.number, tr("that guard is not in the drawing"));
	}
}

void Reader::readLevers(const Line& line, bool LockPlan::*mark) {
	std::istringstream words(line.text);
	for (std::string word; words >> word;) {
		const int color = word.size() == 1 ? word[0] - 'a' : -1;
		if (color < 0 || color >= kMaxDoors) {
			fail(line.number, tr("'{}' is not understood", word));
		}
		if (!blueprint.locks[color].hasKey()) {
			fail(line.number, tr("'{}' is not in the drawing", word));
		}
		blueprint.locks[color].isLever = true; // una con tiempo también lo es
		blueprint.locks[color].*mark = true;
		if (blueprint.locks[color].isTimed && blueprint.locks[color].isTarget) {
			fail(line.number, tr("'{}' can't be timed and a target", word));
		}
	}
}

// Cuando ya se sabe dónde quema y dónde hay agua.
void Reader::readRafts() {
	for (const auto& [number, text] : rafts) {
		std::istringstream words(text);
		std::string from;
		std::string to;
		std::string rest;
		if (!(words >> from >> to) || words >> rest) {
			fail(number, tr("a platform goes from one cell to another, like '2,1,3 5,1,3'"));
		}
		const char* outside = tr("the platform goes out of the maze");
		const RaftPlan plan = {blueprint.layout.indexOf(readCell(from, number, outside)), blueprint.layout.indexOf(readCell(to, number, outside))};
		if (!fitsRaft(blueprint, plan)) {
			fail(number, tr("a platform goes in a straight line, over burning ground or a pond. It needs gravity, and nothing in its way: doors, crushers, low ceilings, teleporters, ways up or down, barrels or people"));
		}
		const std::vector<int> row = listRow(blueprint.layout, plan);
		if (std::any_of(row.begin(), row.end(), [&](int cell) { return findRaft(blueprint, cell); })) {
			fail(number, tr("two platforms can't go through the same cell"));
		}
		blueprint.rafts.push_back(plan);
	}
}

// Los pasos ya están en el dibujo: aquí solo se dice que ese es una escalera de peldaños, o una rampa, y hacia dónde sube.
// Lo que no cabe donde está. Hasta que no está el dibujo entero no se sabe, por ejemplo, si una celda tiene suelo.
// Una fila por cada fila de esquinas, y dos letras por esquina.
void Reader::readCorners(const Block& block) {
	Maze& maze = blueprint.layout;
	const char* const problem = tr("the corners need a row for each line of the grid, with two letters for each corner");
	if (static_cast<int>(block.lines.size()) != maze.size[2] + 1) {
		fail(block.number, problem);
	}
	for (int z = 0; z <= maze.size[2]; ++z) {
		std::istringstream words(block.lines[z].text);
		std::string word;
		for (int x = 0; x <= maze.size[0]; ++x) {
			const auto isLetter = [](char letter) { return letter >= 'a' && letter <= 'a' + 2 * kMostBend; };
			if (!(words >> word) || word.size() != 2 || (word != ".." && !(isLetter(word[0]) && isLetter(word[1])))) {
				fail(block.lines[z].number, problem);
			}
			if (word != "..") {
				setBend(maze, x, z, {static_cast<std::int8_t>(word[0] - 'a' - kMostBend), static_cast<std::int8_t>(word[1] - 'a' - kMostBend)});
			}
		}
		if (words >> word) {
			fail(block.lines[z].number, problem);
		}
	}
}

void Reader::checkPlaces() const {
	const auto lineOf = [&](const char* drawing, int cell) { return drawings.at(drawing).at(blueprint.layout.cellOf(cell)[1] + 1).number; };
	for (int pair = 0; pair < kMaxTeleports; ++pair) {
		for (const int cell : {blueprint.teleports[pair].one, blueprint.teleports[pair].other}) {
			if (cell >= 0 && !fitsTeleport(blueprint, cell)) {
				fail(lineOf("floor", cell), tr("teleporter {} has no floor: there is a hatch", static_cast<char>('x' + pair)));
			}
		}
	}
	const auto corners = lists.find("corners");
	for (int z = 0; z <= blueprint.layout.size[2] && corners != lists.end(); ++z) {
		for (int x = 0; x <= blueprint.layout.size[0]; ++x) {
			if (!fitsBend(blueprint, x, z, blueprint.layout.bendAt(x, z))) {
				fail(corners->second.lines[z].number, tr("corner {} of this row can't be there: it goes too far, or there is something that needs a straight wall", x + 1));
			}
		}
	}
	for (const int cell : blueprint.lifts) {
		if (!fitsLift(blueprint, cell)) {
			fail(lineOf("floor", cell), tr("a lift has no floor: there is a hatch under it"));
		}
	}
	for (const HoistShaft& shaft : listShafts(blueprint)) {
		if (!fitsShaft(blueprint, shaft)) {
			fail(lineOf("floor", shaft.cell), tr("a freight lift needs gravity, a floor under it and a way out without a door at the bottom, and nothing else can be in its shaft, nor guards or nails cross it"));
		}
	}
	for (int cell = 0; cell < blueprint.layout.cellCount(); ++cell) {
		if (blueprint.layout.hasStair(cell) && !fitsStair(blueprint, cell)) {
			fail(lineOf(blueprint.layout.isRamp(cell) ? "ramps" : "stairs", cell), tr("stairs and ramps need gravity, a way in at the bottom, a way up and a way out at the top, and no other. Nothing else can be in their two cells, nor guards or nails cross them"));
		}
	}
	for (int cell = 0; cell < blueprint.layout.cellCount(); ++cell) {
		for (const int direction : {East, South}) {
			if (blueprint.layout.hasLowWall(cell, direction) && !fitsLowWall(blueprint, cell, direction)) {
				fail(lineOf("floor", cell), tr("a low wall needs gravity, and a cell you can stand in at one side, with no stairs, lift shaft, crusher, low ceiling or deep water"));
			}
		}
	}
	for (const ItemPlan& item : blueprint.items) {
		if (item.kind == ItemKind::Fountain && wallOfFountain(blueprint, item.cell) < 0) {
			fail(lineOf("floor", item.cell), tr("a fountain needs a wall to hang on, and can't be under water"));
		}
		if (item.kind == ItemKind::Camera && !fitsCamera(blueprint, item.cell)) {
			fail(lineOf("floor", item.cell), tr("a security camera needs a whole ceiling and a corridor to look along, and can't be under water or under a crusher"));
		}
		if (item.kind == ItemKind::Cable && !fitsCable(blueprint, item.cell)) {
			fail(lineOf("floor", item.cell), tr("a broken cable needs a whole ceiling, and can't be at the start, at an exit, on a teleporter, under water or under a crusher"));
		}
	}
	for (int cell = 0; cell < blueprint.layout.cellCount(); ++cell) {
		if (blueprint.burning[cell] && !fitsFire(blueprint, cell)) {
			fail(lineOf("ground", cell), tr("the ground can't burn at the start, nor where there isn't any"));
		}
		if (blueprint.crushers[cell] && !fitsCrusher(blueprint, cell)) {
			fail(lineOf("ceiling", cell), tr("a crusher needs a whole floor and ceiling, and can't be beside a door, a window or another crusher, nor where something else is"));
		}
		if (blueprint.lows[cell] && !fitsLow(blueprint, cell)) {
			fail(lineOf("ceiling", cell), tr("a low passage needs gravity, a whole floor and a ceiling, and can't be beside a window, on a guard's route, where nails fly or where something else is"));
		}
		if (blueprint.layout.isHall(cell) && !fitsHall(blueprint, cell)) {
			fail(lineOf("ceiling", cell), tr("the upper part of a tall room needs gravity, can't be outdoors, and can't have a crusher, a low passage or water up to the ceiling in it or under it"));
		}
		if (blueprint.layout.raiseAt(cell) > 0 && !fitsRaise(blueprint, cell)) {
			fail(lineOf("raised", cell), tr("a raised floor needs gravity, and a floor that is not grass, burning or under water, with no way up or down, teleporter, crusher, fountain or broken cable; and no stairs, freight lift or low passage beside it"));
		}
		const int raise = blueprint.layout.raiseAt(cell);
		const int drop = blueprint.layout.dropAt(cell);
		if (drop > 0 && !fitsDrop(blueprint, cell, 1)) {
			fail(lineOf("lowered", cell), tr("a lower ceiling needs gravity and a ceiling: not outdoors, nor below a way up or a tall room, nor with a crusher, a camera, a fountain, a broken cable, a teleporter, a moving platform or water up to it, nor in a low passage, nor beside stairs or a freight lift"));
		}
		if ((raise > 0 && !fitsRaise(blueprint, cell, raise)) || (drop > 0 && !fitsDrop(blueprint, cell, drop))) {
			fail(lineOf(drop > 0 ? "lowered" : "raised", cell), tr("there is no room there: by a window, the floor goes up two steps at most and the ceiling comes down one; and where the two make three, which is the most there can be, there can't be things, levers, signs, nails, a way down, the start, the exit, or a guard that is not a spider"));
		}
		if (!hasOpenWays(blueprint, cell)) {
			fail(lineOf(drop > 0 ? "lowered" : "raised", cell), tr("nobody can get through there: from one cell to the next, the floor goes up two steps at most; and the highest floor and the lowest ceiling of the two make three at most, or two if you have to jump or it is on a guard's route"));
		}
		if (blueprint.ceilings[cell] != CeilingShape::Flat && !fitsCeilingShape(blueprint, cell)) {
			fail(lineOf("vaults", cell), tr("beams, arches and vaults need a ceiling in its place: they can't be outdoors, inside the rock, below a way up or a tall room, nor with a crusher or in a low passage"));
		}
		if (blueprint.currents[cell] >= 0 && !isDeep(blueprint.waters[cell])) {
			fail(lineOf("current", cell), tr("a current needs water up to the ceiling"));
		}
		const Water water = blueprint.waters[cell];
		if (water != Water::None && !fitsWater(blueprint, cell, water)) {
			fail(lineOf("water", cell), isShallow(water) ? tr("a pond needs gravity and a floor, and can't be at the start, on burning ground, or where there is a lift or a teleporter") : tr("there can't be water at the start, on burning ground or where there is a lift"));
		}
	}
}

} // namespace

const char* const kExampleLevel = R"(mesh-maze 1
# This file is a level: change it with the game's editor or right here, by hand.
# S start, E exit, * crystal, 1 2 3 guards. North is up.
# a b c keys and A B C their doors: violet, orange and white.
# ^ there is a way to the floor above; A, B or C there is a door in that way.
# walls: B brick, S stone, M metal, W wood, T tile, . plain.
name: Example
tip: Get the key before you climb
seed: example
gravity: yes
guard 1: route 4,2,1 6,2,4 1,2,3

floor 1
+---+---+---+---+---+---+
|S                   *  |
+---+---+   +   +---+---+
|       |   |           |
+   +---+   +---+---+   +
|   |           |    a  |
+   +   +---+   +---+---+
|        *  |  ^        |
+---+---+---+---+---+---+

floor 2
+---+---+---+---+---+---+
|     1         |    *  |
+   +---+---+   +   +---+
|   |       |           |
+   +   +   +---+---+   +
|       |   |    ^  |   |
+---+---+   +-A-+---+   +
|                       |
+---+---+---+---+---+---+

floor 3
+---+---+---+---+---+---+
| E |                   |
+   +   +---+   +   +---+
|   |   |       |       |
+   +---+   +---+---+   +
|           |           |
+---+---+   +   +---+---+
| *         |           |
+---+---+---+---+---+---+

walls 1
BBBSSS
BBBSSS
BBBSSS
BBBSSS

walls 2
TTTMMM
TTTMMM
TTTMMM
TTTMMM

walls 3
WWWWWW
WWWWWW
WWWWWW
WWWWWW
)";

std::string makeFileName(const std::string& levelName) {
	// Las letras con acento ocupan dos números en UTF-8. Todas las del español empiezan por el mismo.
	static const std::map<std::string, char> kPlain = {
		{"á", 'a'}, {"é", 'e'}, {"í", 'i'}, {"ó", 'o'}, {"ú", 'u'}, {"ü", 'u'}, {"ñ", 'n'},
		{"Á", 'a'}, {"É", 'e'}, {"Í", 'i'}, {"Ó", 'o'}, {"Ú", 'u'}, {"Ü", 'u'}, {"Ñ", 'n'},
	};
	std::string name;
	for (std::size_t i = 0; i < levelName.size(); ++i) {
		char letter = levelName[i];
		if (const auto plain = kPlain.find(levelName.substr(i, 2)); plain != kPlain.end()) {
			letter = plain->second;
			++i;
		} else if (letter >= 'A' && letter <= 'Z') {
			letter = static_cast<char>(letter - 'A' + 'a');
		}
		if ((letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9')) {
			name += letter;
		} else if (!name.empty() && name.back() != '-') {
			name += '-';
		}
	}
	name.resize(std::min<std::size_t>(name.size(), 40));
	while (!name.empty() && name.back() == '-') {
		name.pop_back();
	}
	// Windows no deja llamar «con», «aux» o «com1» a un fichero: los nombres cortos van con algo delante.
	return name.size() > 4 ? name : name.empty() ? "level" : "level-" + name;
}

std::string levelIdOf(const Blueprint& blueprint) {
	Blueprint content = blueprint;
	content.music = Tune::Usual; // lo que se oye no cambia la partida
	content.song = 0;
	content.tunes.assign(content.tunes.size(), Tune::Usual);
	content.ambiences.assign(content.ambiences.size(), Noise::None);
	content.sounds.clear();
	content.signs.clear();
	std::erase_if(content.triggers, [](const TriggerPlan& trigger) { return trigger.effect == Effect::Ring || trigger.effect == Effect::Say; });
	content.skill = Skill::Normal; // de eso se encarga recordIdOf
	content.name.clear();
	content.author.clear();
	content.tip.clear();
	std::uint64_t hash = 14695981039346656037u; // FNV-1a
	for (const char letter : writeBlueprint(content)) {
		hash = (hash ^ static_cast<unsigned char>(letter)) * 1099511628211u;
	}
	std::ostringstream id;
	id << "own-" << std::hex << hash;
	return id.str();
}

std::string writeBlueprint(const Blueprint& blueprint) {
	const Maze& maze = blueprint.layout;
	std::ostringstream text;
	text << kLevelHeader << '\n' << kLegend;
	const bool isAllLit = std::all_of(blueprint.lights.begin(), blueprint.lights.end(), [](Light light) { return light == Light::Lit; });
	const bool hasFixtures = blueprint.props && std::any_of(blueprint.props->begin(), blueprint.props->end(), [](const Prop& prop) { return prop.kind == PropKind::Drain || prop.kind == PropKind::Outlet || isLamp(prop.kind); });
	const bool hasNewProps = blueprint.props && std::any_of(blueprint.props->begin(), blueprint.props->end(), [](const Prop& prop) { return prop.kind >= PropKind::Tree && prop.kind <= PropKind::Hay; });
	const bool hasLandProps = blueprint.props && std::any_of(blueprint.props->begin(), blueprint.props->end(), [](const Prop& prop) { return prop.kind > PropKind::Hay && prop.kind <= PropKind::Bed; });
	const bool hasRoomProps = blueprint.props && std::any_of(blueprint.props->begin(), blueprint.props->end(), [](const Prop& prop) { return prop.kind > PropKind::Bed && !isLamp(prop.kind); });
	const bool hasMirrors = blueprint.props && std::any_of(blueprint.props->begin(), blueprint.props->end(), [](const Prop& prop) { return isReflective(prop.kind); });
	const bool hasPlainDoors = std::any_of(blueprint.doors.begin(), blueprint.doors.end(), [](const DoorPlan& door) { return !door.isSecret; });
	const auto hasWall = [&](bool isCracked, bool isAmbush) {
		return std::any_of(blueprint.doors.begin(), blueprint.doors.end(), [&](const DoorPlan& door) { return door.isSecret && door.isCracked == isCracked && door.isAmbush == isAmbush; });
	};
	text << (hasPlainDoors ? kDoorLegend : "") << (hasWall(false, false) ? kSecretLegend : "") << (hasWall(true, false) ? kCrackLegend : "") << (hasWall(false, true) ? kAmbushLegend : "");
	text << (blueprint.windows.empty() ? "" : kWindowLegend) << (blueprint.layout.lowWalls.empty() ? "" : kLowWallLegend) << (blueprint.traps.empty() ? "" : kTrapLegend) << (blueprint.guards.size() > 6 ? kManyGuardsLegend : blueprint.guards.size() > 3 ? kMoreGuardsLegend : "") << (blueprint.hasGuard(GuardKind::Spider) ? kSpiderLegend : "") << (blueprint.hasGuard(GuardKind::Shooter) ? kShooterLegend : "") << (blueprint.hasGuard(GuardKind::Hunter) ? kHunterLegend : "") << (blueprint.hasGuard(GuardKind::Boss) ? kBossLegend : "") << (blueprint.hasGuard(GuardKind::Wraith) ? kWraithLegend : "") << (blueprint.hasGuard(GuardKind::Flyer) ? kFlyerLegend : "") << (blueprint.hasGuard(GuardKind::Pursuer) ? kPursuerLegend : "") << (blueprint.hasGuard(GuardKind::Zombie) ? kZombieLegend : "") << (blueprint.flashlight >= 0 ? kFlashlightLegend : "") << (blueprint.secretExit >= 0 ? kSecretExitLegend : "");
	const auto listLevers = [&](bool LockPlan::*mark) {
		std::string levers;
		for (int color = 0; color < kMaxDoors; ++color) {
			levers += blueprint.locks[color].*mark ? std::string(" ") + static_cast<char>('a' + color) : "";
		}
		return levers;
	};
	const std::string levers = listLevers(&LockPlan::isLever);
	const bool hasTraits = std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [](const GuardPlan& guard) { return guard.traits != GuardTraits{}; });
	const bool hasPresences = std::any_of(blueprint.guards.begin(), blueprint.guards.end(), [](const GuardPlan& guard) { return guard.presence != Presence::Always; });
	const std::string timedLevers = listLevers(&LockPlan::isTimed);
	const std::string targets = listLevers(&LockPlan::isTarget);
	const bool hasTeleports = std::any_of(blueprint.teleports.begin(), blueprint.teleports.end(), [](const TeleportPlan& pair) { return pair != TeleportPlan{}; });
	text << (levers.empty() ? "" : kLeverLegend) << (timedLevers.empty() ? "" : kTimedLegend) << (targets.empty() ? "" : kTargetLegend) << (hasTeleports ? kTeleportLegend : "") << (blueprint.lifts.empty() ? "" : kLiftLegend) << (blueprint.hoists.empty() ? "" : kHoistLegend) << (blueprint.rafts.empty() ? "" : kRaftLegend) << (blueprint.hasFires() ? kGroundLegend : "") << (blueprint.hasFog() ? kFogLegend : "") << (blueprint.hasGas() ? kGasLegend : "") << (blueprint.hasWater() ? kWaterLegend : "") << (blueprint.hasToxicWater() || std::any_of(blueprint.waters.begin(), blueprint.waters.end(), isShallow) ? kPondLegend : "");
	const auto hasAny = [&](std::initializer_list<ItemKind> kinds) { return std::any_of(kinds.begin(), kinds.end(), [&](ItemKind kind) { return blueprint.hasItem(kind); }); };
	text << (hasAny({ItemKind::Pistol, ItemKind::Shotgun, ItemKind::Ammo}) ? kItemLegend : "") << (hasAny({ItemKind::Axe, ItemKind::Plasma, ItemKind::Launcher}) ? kHeavyLegend : "") << (hasAny({ItemKind::Pistols, ItemKind::Knife, ItemKind::DoubleShotgun, ItemKind::Rifle}) ? kHandLegend : "") << (blueprint.hasItem(ItemKind::Barrel) ? kBarrelLegend : "");
	text << (blueprint.hasItem(ItemKind::Friend) ? kFriendLegend : "") << (blueprint.hardFalls ? kFallsLegend : "") << (blueprint.cleverGuards ? kCleverLegend : "") << (hasTraits ? kTraitLegend : "") << (hasPresences ? kPresenceLegend : "") << (blueprint.skill != Skill::Normal ? kSkillLegend : "") << (blueprint.idolCell() >= 0 ? kIdolLegend : "") << (blueprint.escapeSeconds > 0 ? kEscapeLegend : "") << (hasAny({ItemKind::Invisibility, ItemKind::NightVision, ItemKind::Plan}) ? kPowerLegend : "");
	text << (hasAny({ItemKind::Medikit, ItemKind::Heart, ItemKind::Armor}) ? kMedicineLegend : "") << (hasAny({ItemKind::Suit, ItemKind::Strength}) ? kSuitLegend : "") << (blueprint.hasItem(ItemKind::Bottles) ? kBottleLegend : "") << (hasAny({ItemKind::Grenades, ItemKind::SmokeBombs}) ? kGrenadeLegend : "") << (blueprint.hasItem(ItemKind::Fountain) ? kFountainLegend : "") << (blueprint.hasItem(ItemKind::Survivor) ? kSurvivorLegend : "") << (blueprint.hasItem(ItemKind::Bystander) ? kBystanderLegend : "") << (blueprint.hasItem(ItemKind::Camera) ? kCameraLegend : "") << (blueprint.hasItem(ItemKind::Mask) ? kMaskLegend : "") << (blueprint.hasItem(ItemKind::Cable) ? kCableLegend : "");
	const bool hasSteps = std::count_if(maze.stairs.begin(), maze.stairs.end(), [](int way) { return way >= 0; }) > std::count(maze.ramps.begin(), maze.ramps.end(), true);
	const bool hasFlicker = std::find(blueprint.lights.begin(), blueprint.lights.end(), Light::Flickering) != blueprint.lights.end();
	text << (blueprint.hasCurrents() ? kCurrentLegend : "") << (blueprint.hasCrushers() ? kCeilingLegend : "") << (blueprint.hasLows() ? kLowLegend : "") << (maze.halls.empty() ? "" : kHallLegend) << (hasSteps ? kStairLegend : "") << (maze.ramps.empty() ? "" : kRampLegend) << (maze.raises.empty() ? "" : kRaiseLegend) << (maze.drops.empty() ? "" : kDropLegend) << (hasCeilingShapes(blueprint) ? kVaultLegend : "") << (maze.bends.empty() ? "" : kCornerLegend) << (isAllLit ? "" : kLightLegend) << (hasFlicker ? kFlickerLegend : "") << (blueprint.props ? kPropLegend : "") << (hasFixtures ? kFixtureLegend : "") << (hasMirrors ? kMirrorLegend : "") << (hasNewProps ? kCastlePropLegend : "") << (hasLandProps ? kLandPropLegend : "") << (hasRoomProps ? kRoomPropLegend : "") << (blueprint.characters ? kCharacterLegend : "");
	const bool hasNewWalls = std::any_of(blueprint.materials.begin(), blueprint.materials.end(), [](Material material) { return material > Material::Mixed && !isRoom(material); });
	const bool hasRooms = std::any_of(blueprint.materials.begin(), blueprint.materials.end(), isRoom);
	text << (hasNewWalls ? kCastleLegend : "") << (hasRooms ? kRoomLegend : "") << (blueprint.land != Land::Meadow ? kLandLegend : "");
	text << (blueprint.music != Tune::Usual ? kMusicLegend : "") << (blueprint.hasTunes() ? kTuneLegend : "") << (blueprint.sounds.empty() ? "" : kSoundLegend) << (blueprint.hasAmbiences() ? kAmbienceLegend : "") << (blueprint.signs.empty() ? "" : kSignLegend) << (blueprint.triggers.empty() ? "" : kTriggerLegend);
	const auto hasEffect = [&](Effect effect) { return std::any_of(blueprint.triggers.begin(), blueprint.triggers.end(), [effect](const TriggerPlan& trigger) { return trigger.effect == effect; }); };
	text << (hasEffect(Effect::Close) ? kShutterLegend : "") << (hasEffect(Effect::Flood) ? kFloodLegend : "") << (hasEffect(Effect::Drain) ? kDrainLegend : "") << (hasEffect(Effect::Light) ? kSwitchLegend : "");
	text << "name: " << blueprint.name << '\n';
	if (!blueprint.author.empty()) {
		text << "author: " << blueprint.author << '\n';
	}
	if (!blueprint.tip.empty()) {
		text << "tip: " << blueprint.tip << '\n';
	}
	if (!blueprint.seed.empty()) {
		text << "seed: " << blueprint.seed << '\n';
	}
	text << "gravity: " << (blueprint.gravity ? "yes" : "no") << '\n';
	if (blueprint.hardFalls) {
		text << "falls: yes\n";
	}
	if (blueprint.land != Land::Meadow) {
		text << "land: " << kLandNames[static_cast<int>(blueprint.land)] << '\n';
	}
	if (blueprint.music != Tune::Usual) {
		text << "music: " << kTuneNames[static_cast<int>(blueprint.music)] << (blueprint.song > 0 ? " " + std::to_string(blueprint.song) : "") << '\n';
	}
	if (blueprint.cleverGuards) {
		text << "clever: yes\n";
	}
	if (blueprint.skill != Skill::Normal) {
		text << "skill: " << fileNameOf(blueprint.skill) << '\n';
	}
	if (!levers.empty()) {
		text << "levers:" << levers << '\n';
	}
	if (!timedLevers.empty()) {
		text << "timed:" << timedLevers << '\n';
	}
	if (!targets.empty()) {
		text << "targets:" << targets << '\n';
	}
	if (blueprint.escapeSeconds > 0) {
		text << "escape: " << blueprint.escapeSeconds << '\n';
	}
	for (std::size_t i = 0; i < blueprint.guards.size(); ++i) {
		const GuardPlan& guard = blueprint.guards[i];
		text << kGuardNames[static_cast<int>(guard.kind)] << ' ' << i + 1 << ": ";
		text << (guard.patrol == Patrol::Random ? "random" : guard.patrol == Patrol::Still ? "still" : "route");
		if (guard.patrol == Patrol::Route) {
			for (const int cell : guard.route) {
				text << ' ' << nameCell(maze, cell);
			}
		}
		writeTraits(text, guard);
		text << '\n';
	}
	for (const RaftPlan& raft : blueprint.rafts) {
		text << "platform: " << nameCell(maze, raft.cell) << ' ' << nameCell(maze, raft.end) << '\n';
	}
	for (int floor = 0; floor < maze.size[1]; ++floor) {
		text << "\nfloor " << floor + 1 << '\n';
		writeFloor(text, blueprint, floor);
	}
	const std::span grids(kLetterGrids);
	for (const LetterGrid& grid : grids.first(grids.size() - kSoundGridCount)) {
		writeGrid(text, blueprint, grid);
	}
	writeCorners(text, maze);
	for (const LetterGrid& grid : grids.last(kSoundGridCount)) {
		writeGrid(text, blueprint, grid);
	}
	if (!blueprint.sounds.empty()) {
		text << "\nsounds\n";
		for (const SoundPlan& sound : blueprint.sounds) {
			text << kNoiseNames[static_cast<int>(sound.noise)] << ' ' << nameCell(maze, sound.cell) << ' ' << sound.range << (sound.isRare ? std::string(" ") + kRareMark : "") << '\n';
		}
	}
	if (!blueprint.signs.empty()) {
		text << "\nsigns\n";
		for (const SignPlan& sign : blueprint.signs) {
			text << kSignNames[static_cast<int>(sign.kind)] << ' ' << nameCell(maze, sign.cell) << ' ' << kWallNames[sign.wall] << ' ' << sign.text << '\n';
		}
	}
	if (!blueprint.triggers.empty()) {
		text << "\ntriggers\n";
		for (const TriggerPlan& trigger : blueprint.triggers) {
			text << kCauseNames[static_cast<int>(trigger.cause)] << ' ' << nameCell(maze, trigger.cell) << ' ' << kEffectNames[static_cast<int>(trigger.effect)] << ' ';
			text << (trigger.effect == Effect::Say ? trigger.text : nameCell(maze, trigger.target));
			if (movesWall(trigger.effect)) {
				text << ' ' << kWallNames[trigger.direction];
			} else if (trigger.effect == Effect::Flood || trigger.effect == Effect::Drain) {
				text << ' ' << trigger.seconds;
			} else if (trigger.effect == Effect::Light) {
				text << ' ' << kLightNames[static_cast<int>(trigger.light)];
			} else if (trigger.effect == Effect::Ring) {
				text << ' ' << kNoiseNames[static_cast<int>(trigger.noise)];
			}
			text << '\n';
		}
	}
	if (blueprint.props) {
		text << "\nobjects\n";
		for (const Prop& prop : *blueprint.props) {
			text << kPropNames[static_cast<int>(prop.kind)] << ' ' << nameCell(maze, prop.cell) << ' ' << kWallNames[prop.wall] << ' ' << prop.variant + 1 << '\n';
		}
	}
	if (blueprint.characters) {
		text << "\ncharacters\n";
		for (const CharacterPlan& character : *blueprint.characters) {
			text << kCharacterNames[static_cast<int>(character.kind)] << ' ' << nameCell(maze, character.cell) << '\n';
		}
	}
	return text.str();
}

std::optional<Blueprint> readBlueprint(const std::string& text, std::string& error) {
	try {
		Reader reader;
		reader.readLines(text);
		reader.readSize();
		for (const auto& [number, block] : reader.drawings["floor"]) {
			reader.readFloor(number - 1, block);
		}
		reader.readGrids(true);
		// Al leer las paredes aún no se sabía cuáles dan al aire libre: ahí no siempre hay dónde poner una ventana o un lanzaclavos.
		std::erase_if(reader.blueprint.windows, [&](const WindowPlan& window) { return !fitsWindow(reader.blueprint, window.cell, window.direction); });
		std::erase_if(reader.blueprint.traps, [&](const TrapPlan& trap) { return !fitsTrap(reader.blueprint, trap.cell, trap.direction); });
		reader.readList("corners", &Reader::readCorners);
		reader.readGrids(false);
		reader.readList("sounds", &Reader::readSounds);
		reader.readList("signs", &Reader::readSigns);
		reader.readList("objects", &Reader::readProps);
		reader.readList("characters", &Reader::readCharacters); // después del dibujo: hay que saber qué hay en cada celda
		reader.readGuards();
		reader.readLevers(reader.levers, &LockPlan::isLever);
		reader.readLevers(reader.timedLevers, &LockPlan::isTimed);
		reader.readLevers(reader.targets, &LockPlan::isTarget);
		reader.checkPlaces();
		reader.readRafts();
		reader.readList("triggers", &Reader::readTriggers);
		const int drawing = reader.drawings["floor"].begin()->second.number;
		if (reader.starts != 1) {
			fail(drawing, tr("there has to be one start (S), and only one"));
		}
		if (reader.exits != 1) {
			fail(drawing, tr("there has to be one exit (E), and only one"));
		}
		return reader.blueprint;
	} catch (const std::runtime_error& problem) {
		error = problem.what();
		return std::nullopt;
	}
}

} // namespace meshmaze
