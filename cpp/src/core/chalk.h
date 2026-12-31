#pragma once

#include "core/look.h"
#include "core/maze.h"

#include <optional>
#include <vector>

namespace meshmaze {

// Las marcas que hace quien juega con una tiza, para saber por dónde ha pasado ya. En compañía las ven todas las personas, y así
// también sirven para señalar algo.
enum class ChalkShape { Cross, Left, Right, Ring };
inline constexpr int kChalkShapeCount = 4;

struct ChalkMark {
	Vec3 position = {};
	Vec3 side = {}; // hacia la derecha de quien la mira, y hacia arriba. Miden uno
	Vec3 up = {};
	int cell = 0; // desde la que se ve, y en qué lado de ella está
	int wall = 0;
	ChalkShape shape = ChalkShape::Cross;
	int owner = 0;	   // el número de quien la ha hecho
	double madeAt = 0; // cuándo (Session::age)

	bool operator==(const ChalkMark&) const = default;
	Vec3 normal() const; // hacia quien la mira
};
inline constexpr double kChalkSize = 0.13;	  // medio lado
inline constexpr double kChalkReach = 2;	  // hasta dónde se llega, en celdas
inline constexpr std::size_t kMostChalk = 150; // con más, se borra la más antigua

// La marca que se haría mirando así: en una pared, en el suelo o en el techo. Ninguna si no hay nada de eso cerca: los escalones, las
// plataformas y los muros bajos no valen. `walls` es el laberinto tal como está ahora.
std::optional<ChalkMark> aimChalk(const Maze& walls, bool gravity, const Vec3& eye, const Look& look);

// ¿Sigue ahí la pared en la que está? En una puerta se borra al abrirse.
bool hasWallFor(const Maze& walls, bool gravity, const ChalkMark& mark);

enum class ChalkChange { Drawn, Changed, Erased };
// La añade o, si ya había una justo ahí, le cambia la forma a la siguiente. Después de la última, la borra.
ChalkChange putChalk(std::vector<ChalkMark>& marks, const ChalkMark& fresh);

} // namespace meshmaze
