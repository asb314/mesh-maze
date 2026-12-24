#pragma once

#include "core/traveler.h"
#include "core/vec3.h"

#include <array>
#include <optional>
#include <vector>

namespace meshmaze {

enum class FigureKind { Guard, Explorer, Robot, Cat };
inline constexpr int kFigureVariants = 3; // colores distintos de cada uno

// Las piezas de una figura: cada una se mueve entera, como en un muñeco articulado. El orden es el mismo en su forma
// (buildFigure) y en su postura (poseFigure).
enum FigurePart { Trunk, Head, ArmLeft, ArmRight, LegLeft, LegRight, HindLeft, HindRight, Tail, Spinner };
inline constexpr int kFigurePartCount = 10;

// Un personaje o un vigilante en un instante: lo que hace falta para dibujarlo.
struct Figure {
	FigureKind kind = FigureKind::Guard;
	int variant = 0;
	bool isFloating = false; // sin gravedad
	Stance stance = {};
	bool isAlert = false;				// un vigilante que persigue, o un personaje pendiente del jugador
	std::optional<Vec3> pointing = {}; // hacia dónde señala
	double light = 1;					// la que hay donde está
};

inline constexpr int kFigureVertexSize = 11; // números por vértice

// Construye una figura con triángulos, sin ficheros. Cada pieza va en sus propios ejes, con el origen en su
// articulación. De cada vértice da su posición(3), hacia dónde mira la superficie(3), el color(3), de qué pieza es y
// si brilla solo (1) o no (0).
std::vector<float> buildFigure(FigureKind kind, int variant, bool isFloating);

// Dónde va cada pieza en ese instante: una matriz de 4 × 4 por pieza, seguidas. `time` mueve lo que gira o respira.
std::array<float, 16 * kFigurePartCount> poseFigure(const Figure& figure, double time);

} // namespace meshmaze
