#pragma once

#include "render/canvas.h"
#include "render/renderer.h"

// Los colores del juego, todos juntos para poder cambiarlos en un solo sitio.
namespace meshmaze::palette {

// En el mundo 3D.
inline constexpr Color3 kExit = {1.0f, 0.8f, 0.3f};
inline constexpr Color3 kCrystal = {0.35f, 0.9f, 1.0f};
inline constexpr Color3 kVisited = {0.2f, 0.95f, 0.55f};
inline constexpr Color3 kHint = {1.0f, 0.82f, 0.2f};
inline constexpr Color3 kLadder = {0.9f, 0.62f, 0.28f};
inline constexpr Color3 kPlayer = {0.3f, 1.0f, 0.65f};
inline constexpr Color3 kPassage = {0.33f, 0.42f, 0.62f};
inline constexpr Color3 kNearby = {1.0f, 1.0f, 1.0f};
inline constexpr Color3 kDoor = {0.66f, 0.7f, 0.8f};
inline constexpr Color3 kDoorVisited = {0.14f, 0.68f, 0.4f};
inline constexpr Color3 kGuard = {1.0f, 0.22f, 0.16f};
inline constexpr Color3 kFrame = {0.16f, 0.2f, 0.32f};

// En los menús y el marcador.
inline constexpr Rgba kText = {0.9f, 0.93f, 1.0f};
inline constexpr Rgba kTextDim = {0.58f, 0.64f, 0.78f};
inline constexpr Rgba kTextOff = {0.36f, 0.4f, 0.5f};
inline constexpr Rgba kGold = {1.0f, 0.8f, 0.3f};
inline constexpr Rgba kCyan = {0.45f, 0.9f, 1.0f};
inline constexpr Rgba kGreen = {0.2f, 0.9f, 0.53f};
inline constexpr Rgba kRed = {1.0f, 0.36f, 0.3f};
inline constexpr Rgba kDark = {0.06f, 0.07f, 0.12f};
inline constexpr Rgba kPanel = {0.06f, 0.075f, 0.13f, 0.88f};
inline constexpr Rgba kButton = {0.11f, 0.14f, 0.23f, 0.94f};
inline constexpr Rgba kButtonSelected = {0.17f, 0.36f, 0.34f, 0.97f};

} // namespace meshmaze::palette
