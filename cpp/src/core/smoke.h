#pragma once

#include "core/maze.h"

#include <vector>

namespace meshmaze {

// El humo de una bomba. Tapa la vista igual que la niebla (fog.h), a los vigilantes y a las personas, pero se va al cabo de un rato.
struct SmokeCloud {
	std::vector<int> cells;
	double age = 0; // en segundos

	double thickness() const; // de 0 a 1: se llena enseguida y se va poco a poco
	bool isGone() const;
};
inline constexpr double kSmokeSeconds = 12; // lo que dura en total
inline constexpr double kOpaqueSmoke = 0.5; // desde aquí tapa

// Las celdas que llena desde esa: ella y las que la rodean, si hay paso. En el agua no hay humo.
std::vector<int> listSmokeCells(const Maze& walls, bool gravity, int cell);

} // namespace meshmaze
