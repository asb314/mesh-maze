#pragma once

#include "core/blueprint.h"

#include <iterator>

namespace meshmaze {

// Los poderes que duran un rato. Se cogen por el suelo, como las armas; el tercero, el plano, enseña el mapa entero y no se
// acaba, así que aquí no sale.
enum class Power {
	Invisibility, // nadie lo ve; pero siguen oyendo sus disparos y, si se topan con él, lo atrapan
	NightVision,  // lo ve todo como a plena luz, y sin que lo descubra la linterna
};
inline constexpr int kPowerCount = 2;
inline constexpr double kPowerSeconds[] = {20, 40};
static_assert(std::size(kPowerSeconds) == kPowerCount);

// Reparte unos cuantos por los callejones, solo de los que sirven: la invisibilidad, si hay quien vigile, y la visión
// nocturna, si hay sitios a oscuras.
void placePowers(Blueprint& blueprint, int count);

} // namespace meshmaze
