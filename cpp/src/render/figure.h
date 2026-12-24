#pragma once

#include "core/look.h"
#include "core/traveler.h"
#include "core/vec3.h"

#include <array>

namespace meshmaze {

enum class FigureKind { Guard, Explorer, Robot, Critter, Spider, Spiderling };
inline constexpr int kFigureVariants = 3; // aspectos distintos de cada uno

// Un personaje o un vigilante en un instante: lo que hace falta para dibujarlo.
struct Figure {
	FigureKind kind = FigureKind::Guard;
	int variant = 0;
	bool isFloating = false; // sin gravedad
	Stance stance = {};
	bool isGesturing = false; // un vigilante que acaba de ver al jugador, un explorador que señala...
	double light = 1;		  // la que hay donde está
	// Va subida a la cara del jugador. Entonces `stance` cuenta por dónde de la pantalla anda: x e y, de -1 (abajo) a 1
	// (arriba), y `yaw`, lo inclinada que va.
	bool isOnFace = false;
};

// Las figuras se dibujan como en DOOM: son láminas planas que siempre dan la cara al jugador, con la criatura pintada
// desde varios lados. Según hacia dónde va ella y desde dónde se la mira, toca un dibujo u otro.
//
// Cada hoja de assets/sprites es una rejilla de esos dibujos: una columna por lado y una fila por paso (ver
// tools/make_sprites.py, que las hace).
enum class Sheet { Serpent, Worm, Brute, Marine, Walker, Orb, Spider };
inline constexpr int kSheetCount = 7;
inline constexpr int kSheetColumns = 5; // de frente, girada 45°, de lado, casi de espaldas y de espaldas
struct SheetPlan {
	const char* file;
	int steps;	   // filas con los pasos al andar; la siguiente, la última, es el gesto
	double height; // lo que mide un dibujo, en celdas del laberinto
};
const SheetPlan& planOf(Sheet sheet);

Sheet sheetOf(const Figure& figure);

// Una lámina ya colocada.
struct Board {
	std::array<Vec3, 4> corners; // abajo a la izquierda, abajo a la derecha, arriba a la derecha y arriba a la izquierda
	int column = 0;
	int row = 0;
	bool isMirrored = false; // los otros tres lados son los mismos dibujos, en espejo
};
// Vista desde `eye`, mirando hacia `look`. `aspect` es lo ancho que es un dibujo de su hoja respecto a lo alto.
Board placeBoard(const Figure& figure, double aspect, const Vec3& eye, const Look& look, double time);

} // namespace meshmaze
