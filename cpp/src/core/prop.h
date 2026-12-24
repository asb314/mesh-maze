#pragma once

#include "core/level.h"
#include "core/maze.h"

#include <string>
#include <vector>

namespace meshmaze {

// Los objetos que adornan el laberinto. Como el resto de la decoración (decor.h), no cambian las reglas: sirven
// de referencia. «He pasado por el cuadro del barco» se recuerda mejor que un pasillo de ladrillo.
enum class PropKind { Barrel, Crate, Plant, Vine, Vase, Shelf, Picture };
inline constexpr int kPropKindCount = 7;

// Lo que sobresalen de la pared, como mucho. Es menos de lo que se acercan a ella los ojos del jugador: así no hace
// falta que choque con ellos, porque nunca se mete dentro de uno.
inline constexpr double kPropDepth = 0.17;

// Los cuadros: tantos dibujos, cada uno con tantos marcos (render/prop_maker.cpp). En Prop::variant van juntos:
// dibujo + kPictureCount × marco.
inline constexpr int kPictureCount = 8;
inline constexpr int kFrameCount = 3;

struct Prop {
	PropKind kind = PropKind::Barrel;
	int cell = 0;
	int wall = East;  // la pared de la celda en la que se apoya
	double along = 0; // en qué punto de ella: 0 es el centro y ±0,5, las esquinas (+ hacia +x o +z)
	int variant = 0;  // cuál de los de su clase
	bool isMetal = false; // bidones en vez de barriles, y cajas de chapa
};

// Reparte los objetos: cada material tiene los suyos, y hay más donde hacen más falta para orientarse, en los cruces
// y en los callejones sin salida. Una misma semilla los pone siempre en los mismos sitios.
std::vector<Prop> placeProps(const Maze& layout, const std::vector<Material>& cells, const std::string& seed);

} // namespace meshmaze
