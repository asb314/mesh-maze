#pragma once

#include "base/canvas.h"
#include "core/blueprint.h"

#include <string>
#include <vector>

namespace meshmaze {

// Lo que hay puesto en un nivel, para buscarlo: cada clase de cosa, con las celdas en las que está.
struct Content {
	std::string name;
	Rgba color;
	std::vector<int> cells;
};

// Solo lo que se pone de una en una: el agua, la luz o las paredes, que van por zonas, se ven en el plano. Lo que se coloca solo, tampoco.
std::vector<Content> listContents(const Blueprint& plan);

} // namespace meshmaze
