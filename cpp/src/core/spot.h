#pragma once

#include "core/level.h"
#include "core/vec3.h"

namespace meshmaze {

// Lo que se puede señalar en un plano. Lo usan los mapas (view/plan_view.h) y el editor.

// Lo que se señala con el ratón: una celda o, cerca de su borde, uno de sus seis lados.
struct Spot {
	int cell = -1;
	int direction = -1; // -1 si es la celda misma
	Vec3 point = {0, 0, 0}; // el punto exacto, en celdas; solo si hace falta (PlanView::pointAt)

	bool operator==(const Spot&) const = default;
};

// Un rectángulo de celdas de una planta.
struct BlockArea {
	Cell corner = {0, 0, 0}; // la celda de más al noroeste
	int width = 1;
	int depth = 1;

	bool contains(const Cell& cell) const;
	bool operator==(const BlockArea&) const = default;
};

// El que tiene esas dos celdas en dos esquinas opuestas. La planta es la de la primera.
BlockArea areaBetween(const Cell& one, const Cell& other);

// Lo que puede haber en un lado de una celda, además de una puerta de color, que es su número: una puerta sin llave,
// una secreta, una pared agrietada, una emboscada, una ventana, con vidrio o sin él, un muro bajo o un lanzaclavos.
inline constexpr int kNoColor = kMaxDoors;
inline constexpr int kSecretColor = kMaxDoors + 1;
inline constexpr int kCrackColor = kMaxDoors + 2;
inline constexpr int kAmbushColor = kMaxDoors + 3;
inline constexpr int kGlassColor = kMaxDoors + 4;
inline constexpr int kOpeningColor = kMaxDoors + 5;
inline constexpr int kLowWallColor = kMaxDoors + 6;
inline constexpr int kTrapColor = kMaxDoors + 7;
inline constexpr int kLockOptionCount = kMaxDoors + 8;

} // namespace meshmaze
