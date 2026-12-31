#pragma once

#include "core/level.h"

#include <cstdint>
#include <vector>

namespace meshmaze {

// Hasta qué distancia de una junta la apunta TextureImage::normal, en anchos de panel. También la usa el
// sombreador de paredes (shaders.h).
inline constexpr double kJointReach = 0.1;

// Dos imágenes cuadradas de size × size, con 4 bytes por punto.
struct TextureImage {
	int size = 0;
	std::vector<std::uint8_t> color;  // rojo, verde, azul y, en vez de transparencia, brillo
	// Relieve: hacia dónde mira cada punto (0..255 = -1..1) y, en el cuarto byte, a qué distancia queda la
	// junta más cercana (0..255 = 0..kJointReach). Con eso, la malla dibuja solo las juntas.
	std::vector<std::uint8_t> normal;
};

// Los dibujos que hay, en el orden de la pila de texturas. Casi todos son de un material; el campo tiene varios: la hierba del suelo y los
// setos, que entre cultivos son de maíz, y en la selva y en la costa, de hojas grandes. Y en la nieve, los azulejos son de hielo.
// Los de las habitaciones van por tres: pared, suelo y techo. Los de pared tienen arriba y abajo: llenan justo una celda.
enum class Pattern {
	Brick, Stone, Metal, Wood, Tile, Castle, Grass, Hedge, Corn, Fronds, Ice, Hull, // desde Castle, también en shaders.h
	Wallpaper, Carpet, Plaster, MarbleWall, MarbleFloor, Coffer, KitchenWall, KitchenFloor, OfficeCeiling, PoolWall, PoolFloor, GarageWall, Concrete, GymWall, Parquet,
};
inline constexpr int kPatternCount = 27;
// El de una cara que mira al eje `axis`, o -1 si va lisa. Con el eje 1 es un suelo o, si `isCeiling`, un techo.
int patternOf(Material material, int axis, Land land = Land::Meadow, bool isCeiling = false);

// Lo pinta con código, sin ficheros de imagen. Las imágenes casan por los bordes.
TextureImage makeTexture(Pattern pattern, int size);

} // namespace meshmaze
