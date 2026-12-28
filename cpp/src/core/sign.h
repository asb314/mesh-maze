#pragma once

#include "core/maze.h"
#include "core/vec3.h"

#include <cstdint>
#include <string>

namespace meshmaze {

struct Blueprint;

// Los carteles: algo escrito en una pared, que se lee al ponerse delante. Solo dan pistas o cuentan algo; no cambian la partida.

// Una tabla de madera, un papel pinchado o una placa de metal.
enum class SignKind : std::uint8_t { Board, Note, Plaque }; // en el orden de sus nombres, en blueprint_text.cpp
inline constexpr int kSignKindCount = 3;

const char* nameSign(SignKind kind);

struct SignPlan {
	SignKind kind = SignKind::Board;
	int cell = 0;
	int wall = East; // una de las cuatro de los lados. Si por ahí se ve el campo, va en un poste
	std::string text;

	bool operator==(const SignPlan&) const = default;
};
inline constexpr int kMaxSigns = 40;
inline constexpr int kLongestSign = 160; // en letras
inline constexpr double kSignHeight = 0.52; // a la que está su centro, desde el suelo de su celda

// ¿Cabe uno ahí? Hace falta una pared entera, sin ventana, lanzaclavos, fuente ni escalera, o un suelo donde clavar el poste.
bool fitsSign(const Blueprint& blueprint, int cell, int wall);

// El que hay en esa pared o, sin decir cuál (-1), en cualquiera de esa celda; o nullptr.
const SignPlan* findSign(const Blueprint& blueprint, int cell, int wall = -1);

// El que se está leyendo desde ahí, mirando hacia `forward`: uno de la celda, o de la de al lado si no hay nada en medio. O nullptr.
const SignPlan* findSignAhead(const Blueprint& blueprint, const Maze& maze, const Vec3& eye, const Vec3& forward);

} // namespace meshmaze
