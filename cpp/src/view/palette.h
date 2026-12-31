#pragma once

#include "base/theme.h"
#include "core/player.h"
#include "core/spot.h"
#include "render/renderer.h"

#include <iterator>

// Los colores del laberinto y de lo que hay en él, todos juntos para poder cambiarlos en un solo sitio. Los de los menús, en base/theme.h.
namespace meshmaze::palette {

// Un color del mundo, para dibujar en 2D.
inline constexpr Rgba rgbaOf(const Color3& color) {
	return {color[0], color[1], color[2]};
}

// En el mundo 3D.
inline constexpr Color3 kExit = {1.0f, 0.8f, 0.3f};
inline constexpr Color3 kCrystal = {0.35f, 0.9f, 1.0f};
inline constexpr Color3 kVisited = {0.2f, 0.95f, 0.55f};
inline constexpr Color3 kHint = {1.0f, 0.82f, 0.2f};
inline constexpr Color3 kCross = {0.25f, 0.85f, 0.4f}; // la de los botiquines
inline constexpr Color3 kFlashlight = {0.95f, 0.97f, 1.0f};
inline constexpr Color3 kNightEyes = {0.75f, 1.0f, 0.3f}; // los ojos de quien ve a oscuras
inline constexpr Color3 kLadder = {0.9f, 0.62f, 0.28f};
inline constexpr Color3 kPlayer = {0.3f, 1.0f, 0.65f};
inline constexpr Color3 kPassage = {0.33f, 0.42f, 0.62f};
inline constexpr Color3 kNearby = {1.0f, 1.0f, 1.0f};
inline constexpr Color3 kUnseen = {0.22f, 0.24f, 0.29f}; // en el mapa, con el truco, lo que aún no ha visto
inline constexpr Color3 kOpening = {0.66f, 0.7f, 0.8f}; // marco de un paso
inline constexpr Color3 kOpeningVisited = {0.14f, 0.68f, 0.4f};
inline constexpr Color3 kGuard = {1.0f, 0.22f, 0.16f};
inline constexpr Color3 kWeb = {0.7f, 0.74f, 0.8f};
inline constexpr Color3 kFrame = {0.16f, 0.2f, 0.32f};

// Cada persona, si juegan varias: en su nombre, en los mapas y en la ropa (kPlayerDyes en renderer.cpp). Es el mismo en todos los ordenadores.
inline constexpr Color3 kPlayers[] = {
	{0.3f, 1.0f, 0.5f},
	{0.35f, 0.72f, 1.0f},
	{1.0f, 0.6f, 0.2f},
	{1.0f, 0.5f, 0.85f},
};
static_assert(std::size(kPlayers) == kMostPlayers);

// Las marcas de tiza: blancas y, si son varias personas, cada una con su color.
inline constexpr Color3 kChalk = {0.93f, 0.95f, 1.0f};
inline const Color3& chalkOf(int owner, int players) {
	return players > 1 ? kPlayers[owner] : kChalk;
}

// Cada puerta y su llave, por su Lock::color. Son bien distintos entre sí y de los demás.
inline constexpr Color3 kLocks[] = {
	{0.68f, 0.38f, 1.0f},
	{1.0f, 0.5f, 0.1f},
	{0.95f, 0.97f, 1.0f},
};
static_assert(std::size(kLocks) == kMaxDoors);

// Cada pareja de teletransportes. Como las puertas: distintos entre sí y de lo demás que brilla.
inline constexpr Color3 kTeleports[] = {
	{0.25f, 0.55f, 1.0f},
	{0.68f, 1.0f, 0.2f},
	{1.0f, 0.35f, 0.78f},
};
static_assert(std::size(kTeleports) == kMaxTeleports);

inline constexpr Color3 kFire = {1.0f, 0.42f, 0.08f}; // el suelo que quema
inline constexpr Color3 kFog = {0.74f, 0.8f, 0.88f};
inline constexpr Color3 kWater = {0.12f, 0.6f, 0.85f};
inline constexpr Color3 kToxic = {0.35f, 0.95f, 0.1f};
inline const Color3& waterColor(Water water) { return isToxic(water) ? kToxic : kWater; }
inline constexpr Color3 kGases[] = {kFog, {0.42f, 0.86f, 0.16f}, {0.95f, 0.8f, 0.12f}, {0.72f, 0.36f, 1.0f}}; // en el orden de Gas
static_assert(std::size(kGases) == kGasCount);
inline constexpr Color3 kBubble = {0.6f, 0.85f, 0.95f};
inline constexpr Color3 kLift = {0.5f, 0.56f, 0.64f}; // la plataforma de un ascensor, y su borde
inline constexpr Color3 kHoist = {1.0f, 0.55f, 0.18f}; // un montacargas, en los planos y en el mapa
inline constexpr Color3 kRaft = {0.96f, 0.88f, 0.7f}; // y una plataforma que va y viene. Sobre el agua es de madera
inline constexpr Color3 kRaftWood = {0.5f, 0.36f, 0.22f};
inline constexpr Color3 kLiftEdge = {1.0f, 0.78f, 0.2f};
inline constexpr Color3 kTargetWhite = {0.92f, 0.92f, 0.88f}; // los aros claros de una diana
inline constexpr Color3 kLeverBox = {0.62f, 0.68f, 0.76f}; // la caja y el brazo de una palanca

// Las puertas sin llave: de cerca, de lo que son, y en los mapas, todas igual.
inline constexpr Color3 kWoodDoor = {0.55f, 0.35f, 0.19f};
inline constexpr Color3 kMetalDoor = {0.4f, 0.46f, 0.52f};
inline constexpr Color3 kLid = {0.36f, 0.38f, 0.4f};
inline constexpr Color3 kPlainDoor = {0.72f, 0.55f, 0.36f};
inline constexpr Color3 kSecret = {1.0f, 0.42f, 0.72f}; // y las secretas
inline constexpr Color3 kCrack = {0.86f, 0.3f, 0.12f}; // las paredes agrietadas
inline constexpr Color3 kAmbush = {0.75f, 0.08f, 0.2f}; // y las de las emboscadas

inline constexpr Color3 kGlass = {0.5f, 0.85f, 1.0f}; // las ventanas, con vidrio
inline constexpr Color3 kOpenWindow = {0.42f, 0.55f, 0.95f}; // y sin él

inline constexpr Color3 kTrap = {1.0f, 0.95f, 0.62f}; // un lanzaclavos, en el mapa
inline constexpr Color3 kCrusher = {1.0f, 0.76f, 0.08f}; // las franjas de una prensa, con las negras, y su hierro
inline constexpr Color3 kLowWall = {0.7f, 0.66f, 0.52f}; // y un muro bajo
inline constexpr Color3 kLow = {0.55f, 0.75f, 0.45f}; // un pasadizo bajo, en los planos y en el mapa
inline constexpr Color3 kHall = {0.55f, 0.6f, 1.0f}; // y lo alto de una sala
inline constexpr Color3 kStair = {0.95f, 0.72f, 0.45f}; // y una escalera de peldaños
inline constexpr Color3 kRaises[] = {{0.95f, 0.62f, 0.5f}, {0.8f, 0.36f, 0.24f}, {0.55f, 0.2f, 0.16f}}; // y un suelo elevado: uno, dos o tres escalones
inline constexpr Color3 kDrops[] = {{0.86f, 0.86f, 0.92f}, {0.62f, 0.64f, 0.74f}, {0.42f, 0.45f, 0.58f}}; // y un techo que baja lo mismo
inline constexpr Color3 kCeiling = {0.82f, 0.8f, 0.7f}; // las vigas, los arcos y las bóvedas, en el editor
inline constexpr Color3 kCrusherStripe = {0.05f, 0.05f, 0.06f};
inline constexpr Color3 kCrusherIron = {0.36f, 0.35f, 0.38f};
inline constexpr Color3 kCameraBody = {0.78f, 0.8f, 0.84f}; // una cámara de seguridad, y su luz: tranquila, cuando ve al jugador y en la alarma
inline constexpr Color3 kCameraCalm = {0.25f, 1.0f, 0.5f};
inline constexpr Color3 kCameraWary = {1.0f, 0.7f, 0.1f};
inline constexpr Color3 kCameraAlarm = {1.0f, 0.12f, 0.08f};
inline constexpr Color3 kCableRubber = {0.09f, 0.09f, 0.1f}; // un cable roto: su goma, el agujero del que cuelga, el cobre, las chispas y los rayos
inline constexpr Color3 kCableHole = {0.05f, 0.045f, 0.04f};
inline constexpr Color3 kCopper = {0.85f, 0.5f, 0.24f};
inline constexpr Color3 kSpark = {1.0f, 0.93f, 0.68f};
inline constexpr Color3 kSparkCold = {1.0f, 0.55f, 0.16f};
inline constexpr Color3 kArc = {0.72f, 0.88f, 1.0f};
inline constexpr Color3 kTrapPlate = {0.42f, 0.44f, 0.5f}; // y su placa, sus agujeros al rojo y los clavos
inline constexpr Color3 kTrapGlow = {1.0f, 0.42f, 0.1f};
inline constexpr Color3 kNail = {0.86f, 0.88f, 0.92f};

inline constexpr Rgba lockRgba(int lock) { // también vale con kNoColor y los que siguen (spot.h)
	const Color3 others[] = {kPlainDoor, kSecret, kCrack, kAmbush, kGlass, kOpenWindow, kLowWall, kTrap};
	const Color3& color = lock < kMaxDoors ? kLocks[lock] : others[lock - kMaxDoors];
	return rgbaOf(color);
}

// Las zonas, en el mapa: el color de cada Material. Mixed no sale nunca.
inline constexpr Color3 kMaterials[] = {
	{0.86f, 0.58f, 0.74f},
	{0.95f, 0.42f, 0.34f},
	{0.72f, 0.72f, 0.7f},
	{0.4f, 0.58f, 1.0f},
	{0.62f, 0.38f, 0.14f},
	{0.08f, 0.5f, 0.46f},
	kVisited,
	{0.78f, 0.68f, 0.46f},
	{0.3f, 0.66f, 0.18f},
	{0.6f, 0.84f, 0.98f},
	{0.72f, 0.2f, 0.26f},
	{0.94f, 0.88f, 0.7f},
	{0.92f, 0.94f, 0.9f},
	{0.2f, 0.74f, 0.9f},
	{0.5f, 0.52f, 0.5f},
	{0.96f, 0.66f, 0.2f},
};
static_assert(std::size(kMaterials) == kMaterialCount);

// En el editor.
inline constexpr Color3 kFloorFrame = {0.45f, 0.6f, 0.95f};
// En la maqueta del editor, el canto de las paredes cortadas y la roca que hay entre ellas.
inline constexpr Color3 kCutWall = {0.72f, 0.78f, 0.95f};
inline constexpr Color3 kCutRock = {0.09f, 0.1f, 0.15f};
inline constexpr Rgba kPlanWall = {0.8f, 0.85f, 0.97f};
inline constexpr Rgba kPlanOpen = {1.0f, 1.0f, 1.0f, 0.07f};
inline constexpr Rgba kPlanHatch = {1.0f, 0.75f, 0.42f};

// Cada clase de objeto, por su PropKind.
inline constexpr Rgba kProps[] = {
	{0.72f, 0.45f, 0.22f},
	{0.87f, 0.7f, 0.45f},
	{0.35f, 0.85f, 0.35f},
	{0.6f, 0.8f, 0.2f},
	{0.3f, 0.72f, 0.8f},
	{0.95f, 0.4f, 0.35f},
	{1.0f, 0.85f, 0.35f},
	{0.78f, 0.92f, 1.0f},
	{0.35f, 0.6f, 0.95f},
	{0.55f, 0.6f, 0.64f},
	{0.62f, 0.74f, 0.3f},
	{0.2f, 0.62f, 0.24f},
	{0.55f, 0.85f, 0.3f},
	{0.85f, 0.2f, 0.3f},
	{0.7f, 0.74f, 0.82f},
	{0.6f, 0.62f, 0.66f},
	{0.9f, 0.78f, 0.35f},
	{0.62f, 0.66f, 0.52f},
	{0.94f, 0.97f, 1.0f},
	{0.9f, 0.82f, 0.62f},
	{0.66f, 0.42f, 0.22f},
	{0.96f, 0.92f, 0.8f},
	{0.6f, 0.78f, 0.86f},
	{0.78f, 0.28f, 0.34f},
	{0.64f, 0.44f, 0.26f},
	{0.9f, 0.36f, 0.5f},
	{0.8f, 0.84f, 0.88f},
	{0.36f, 0.56f, 0.95f},
	{0.84f, 0.5f, 0.3f},
	{0.95f, 0.95f, 0.92f},
	{0.7f, 0.6f, 0.44f},
	{0.95f, 0.3f, 0.22f},
	{0.86f, 0.66f, 0.46f},
	{0.5f, 0.66f, 0.8f},
	{1.0f, 0.88f, 0.5f},
	{1.0f, 0.72f, 0.3f},
};
static_assert(std::size(kProps) == kPropKindCount);
inline constexpr Rgba kLampOff = {0.42f, 0.45f, 0.52f}; // las lámparas apagadas

// Lo que hay por el suelo, por su ItemKind.
inline constexpr Rgba kItems[] = {
	{0.68f, 0.78f, 0.95f},
	{0.95f, 0.66f, 0.42f},
	{0.74f, 0.82f, 0.36f},
	{1.0f, 0.36f, 0.16f},
	{1.0f, 0.82f, 0.25f},
	{0.72f, 0.6f, 1.0f},
	{0.4f, 1.0f, 0.5f},
	{0.92f, 0.88f, 0.72f},
	{0.36f, 0.6f, 1.0f},
	{0.82f, 0.96f, 0.86f},
	{1.0f, 0.3f, 0.32f},
	{0.35f, 0.8f, 0.42f},
	{1.0f, 0.62f, 0.3f},
	{0.95f, 0.45f, 1.0f},
	{0.86f, 0.89f, 0.95f},
	{0.42f, 0.62f, 1.0f},
	{0.62f, 0.74f, 0.56f},
	{0.35f, 0.78f, 0.5f},
	{0.45f, 0.82f, 1.0f},
	{1.0f, 0.55f, 0.15f},
	{0.55f, 0.95f, 0.75f},
	{0.7f, 0.74f, 0.42f},
	{0.98f, 0.92f, 0.4f},
	{0.56f, 0.7f, 1.0f},
	{0.8f, 0.95f, 1.0f},
	{1.0f, 0.5f, 0.34f},
	{0.7f, 0.86f, 0.36f},
	{0.56f, 0.76f, 0.4f},
	{0.72f, 0.82f, 0.94f},
	{0.96f, 0.94f, 0.88f},
};
static_assert(std::size(kItems) == kItemKindCount);
inline constexpr Color3 kFountain = {0.5f, 0.9f, 1.0f}; // lo que brilla mientras quede por beber
inline constexpr Color3 kPlasma = {0.3f, 0.5f, 1.0f};
inline constexpr Color3 kIdol = {1.0f, 0.74f, 0.2f};
inline constexpr Color3 kIdolEyes = {0.45f, 0.03f, 0.03f};
inline constexpr Color3 kPedestal = {0.42f, 0.4f, 0.46f};

// Y cada clase de personaje, por su CharacterKind.
inline constexpr Rgba kCharacters[] = {
	{0.35f, 0.62f, 1.0f},
	{0.85f, 0.88f, 0.92f},
	{1.0f, 0.62f, 0.25f},
};
static_assert(std::size(kCharacters) == kCharacterKindCount);

// Los carteles, en el orden de SignKind: el fondo y las letras.
inline constexpr Rgba kSigns[] = {
	{0.42f, 0.27f, 0.14f},
	{0.93f, 0.89f, 0.76f},
	{0.17f, 0.19f, 0.23f},
};
inline constexpr Rgba kSignInks[] = {
	{1.0f, 0.93f, 0.78f},
	{0.16f, 0.16f, 0.24f},
	{1.0f, 0.82f, 0.4f},
};
inline constexpr Rgba kSignMarks[] = { // y para distinguirlos en el editor
	{0.75f, 0.48f, 0.25f},
	{0.93f, 0.89f, 0.76f},
	{1.0f, 0.75f, 0.25f},
};
static_assert(std::size(kSigns) == kSignKindCount && std::size(kSignInks) == kSignKindCount && std::size(kSignMarks) == kSignKindCount);

// Lo que hacen los disparadores, en el orden de Effect. En el editor.
inline constexpr Rgba kEffects[] = {
	{1.0f, 0.42f, 0.55f},
	{0.72f, 0.5f, 1.0f},
	{0.25f, 0.55f, 1.0f},
	{0.2f, 0.85f, 0.7f},
	{1.0f, 0.88f, 0.25f},
	{1.0f, 0.5f, 0.2f},
	{0.3f, 0.85f, 0.95f},
	{0.95f, 0.9f, 0.7f},
};
static_assert(std::size(kEffects) == kEffectCount);

// Los sonidos de un nivel, en el orden de Noise, y sus músicas, en el de Tune. En el editor.
inline constexpr Rgba kNoises[] = {
	{0.3f, 0.33f, 0.4f},
	{0.72f, 0.86f, 0.9f},
	{0.3f, 0.55f, 1.0f},
	{0.75f, 0.6f, 1.0f},
	{0.15f, 0.75f, 0.8f},
	{0.35f, 0.85f, 1.0f},
	{0.95f, 0.55f, 0.2f},
	{0.8f, 0.68f, 0.5f},
	{1.0f, 0.82f, 0.3f},
	{0.5f, 0.95f, 0.4f},
	{0.62f, 0.7f, 0.2f},
};
static_assert(std::size(kNoises) == kNoiseCount);
inline constexpr Rgba kTunes[] = {
	{0.3f, 0.33f, 0.4f},
	{0.62f, 0.66f, 0.76f},
	{1.0f, 0.35f, 0.25f},
	{1.0f, 0.7f, 0.2f},
	{0.68f, 0.38f, 1.0f},
	{0.35f, 0.85f, 0.75f},
};
static_assert(std::size(kTunes) == kTuneCount);

} // namespace meshmaze::palette
