#pragma once

#include "core/blueprint.h"

#include <iterator>
#include <optional>
#include <string>

namespace meshmaze {

// Los poderes que duran un rato. Se cogen por el suelo, como las armas. El plano enseña el mapa entero y no se acaba, así que
// aquí no sale.
enum class Power {
	Invisibility, // nadie lo ve; pero siguen oyendo sus disparos y, si se topan con él, lo atrapan
	NightVision,  // lo ve todo como a plena luz, y sin que lo descubra la linterna. Son unas gafas: se quitan para guardar batería
	Suit,		  // pisa el suelo que quema como si nada
	Strength,	  // cada bala hiere kStrength veces más
};
inline constexpr int kPowerCount = 4;
inline constexpr double kPowerSeconds[] = {20, 40, 30, 20};
static_assert(std::size(kPowerSeconds) == kPowerCount);
inline constexpr int kStrength = 4; // con la fuerza, un vigilante cae de un tiro

// Reparte unos cuantos por los callejones, solo de los que sirven: la invisibilidad, si hay quien vigile; la visión nocturna,
// si hay sitios a oscuras; y el plano. El traje y la fuerza van con las provisiones.
void placePowers(Blueprint& blueprint, int count);
// Y lo que ayuda a aguantar: botiquines, un corazón de más, una armadura, el traje y la fuerza; también, solo lo que sirva. El
// corazón va al rincón que más aparta de la salida.
void placeSupplies(Blueprint& blueprint, int count);
// Y las botellas, si hay vigilantes que las oigan.
void placeBottles(Blueprint& blueprint, int count);
// En unos sitios granadas y en otros bombas de humo: una vez cada cosa.
void placeGrenades(Blueprint& blueprint, int count);

// Lo que sale al romper una caja, un barril de madera o un jarrón: casi siempre, nada. Depende de dónde está y del laberinto, y
// no de la suerte: al repetir una partida, sale lo mismo.
std::optional<ItemKind> surpriseIn(const Blueprint& blueprint, const Prop& prop);

} // namespace meshmaze
