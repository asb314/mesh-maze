#include "core/outdoors.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

namespace {

constexpr int kSides[] = {East, West, South, North};

// Las dos celdas que separa un panel, o -1 si ahí se acaba el laberinto.
struct Pair {
	int low = -1;
	int high = -1;
};

Pair pairOf(const Maze& maze, const Panel& panel) {
	Cell low = panel.corner;
	--low[panel.axis];
	return {
		low[panel.axis] >= 0 ? maze.indexOf(low) : -1,
		panel.corner[panel.axis] < maze.size[panel.axis] ? maze.indexOf(panel.corner) : -1,
	};
}

// ¿Se ve a través de ese lado de una celda al aire libre? Entre dos en las que se puede estar hay un seto o un suelo; pero entre el campo
// y una terraza, o un puente, solo un murete.
bool isAir(const Maze& maze, const std::vector<Space>& spaces, const std::vector<Material>& materials, int cell, int direction) {
	const int beyond = maze.neighborOf(cell, direction);
	if (spaces[cell] != Space::Open || maze.hasLink(cell, direction)) {
		return false;
	}
	if (beyond < 0) {
		return direction != Down;
	}
	if (spaces[beyond] != Space::Open) {
		return false;
	}
	if (axisOf(direction) == 1) {
		return !maze.isInUse(direction == Up ? beyond : cell); // en la de arriba, si se puede estar, hay suelo
	}
	const int stair = maze.hasStair(cell) ? cell : maze.hasStair(beyond) ? beyond : -1;
	if (stair >= 0 && axisOf(maze.stairAt(stair)) == axisOf(direction)) {
		return false; // lo de detrás de los peldaños es una pared
	}
	const bool isTerrace = (materials[cell] == Material::Field) != (materials[beyond] == Material::Field);
	return !maze.isInUse(cell) || !maze.isInUse(beyond) || isTerrace || stair >= 0;
}

} // namespace

std::vector<Space> spacesOf(const Maze& layout, const std::vector<Material>& materials) {
	std::vector<Space> spaces(materials.size(), Space::Inside);
	for (int floor = 0; floor < layout.size[1]; ++floor) { // de abajo arriba
		for (int z = 0; z < layout.size[2]; ++z) {
			for (int x = 0; x < layout.size[0]; ++x) {
				const int cell = layout.indexOf({x, floor, z});
				const bool isClosed = !layout.isInUse(cell);
				const int below = layout.neighborOf(cell, Down);
				const bool isOverOutdoors = below >= 0 && spaces[below] != Space::Inside;
				if (materials[cell] == Material::Field && isClosed && !isOverOutdoors) {
					spaces[cell] = Space::Grove;
				} else if (materials[cell] == Material::Field || materials[cell] == Material::OpenAir || (isClosed && isOverOutdoors)) {
					spaces[cell] = Space::Open;
				}
			}
		}
	}
	return spaces;
}

bool hasOutdoors(const std::vector<Material>& materials) {
	return std::any_of(materials.begin(), materials.end(), [](Material material) { return material == Material::Field || material == Material::OpenAir; });
}

std::vector<std::uint8_t> listAirs(const Maze& layout, const std::vector<Material>& materials) {
	if (!hasOutdoors(materials) && layout.halls.empty() && layout.lowWalls.empty()) {
		return {};
	}
	const std::vector<Space> spaces = spacesOf(layout, materials);
	std::vector<std::uint8_t> airs(layout.links.size(), 0);
	for (int cell = 0; cell < layout.cellCount(); ++cell) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			airs[cell] |= static_cast<std::uint8_t>(isAir(layout, spaces, materials, cell, direction) || layout.opensHall(cell, direction) || layout.hasLowWall(cell, direction) ? 1 << direction : 0);
		}
	}
	return airs;
}

bool isAirAt(const Maze& layout, const std::vector<Material>& materials, int cell, int direction) {
	const std::vector<std::uint8_t> airs = listAirs(layout, materials);
	return !airs.empty() && (airs[cell] >> direction & 1) != 0;
}

std::vector<Panel> listOutdoorWalls(const Maze& layout, const std::vector<Panel>& panels, const std::vector<Material>& materials) {
	if (!hasOutdoors(materials)) {
		return panels;
	}
	const std::vector<Space> spaces = spacesOf(layout, materials);
	std::vector<Panel> walls;
	std::copy_if(panels.begin(), panels.end(), std::back_inserter(walls), [&](const Panel& panel) {
		const auto [low, high] = pairOf(layout, panel);
		return !(low >= 0 && isAir(layout, spaces, materials, low, panel.axis * 2)) && !(high >= 0 && isAir(layout, spaces, materials, high, panel.axis * 2 + 1));
	});
	// Lo que asoma al aire desde una celda en la que no se puede estar: si se puede estar en una de las dos, ya está en la lista.
	for (int cell = 0; cell < layout.cellCount(); ++cell) {
		if (spaces[cell] == Space::Inside || layout.isInUse(cell)) {
			continue;
		}
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			const int beyond = layout.neighborOf(cell, direction);
			const bool isHedge = beyond >= 0 && spaces[cell] == Space::Open && spaces[beyond] == Space::Grove && axisOf(direction) != 1; // una arboleda no tiene tejado
			if (beyond >= 0 && !layout.isInUse(beyond) && !layout.isHollow(beyond) && (spaces[beyond] == Space::Inside || isHedge)) { // las de una sala alta ya están
				walls.push_back(panelAt(layout, cell, direction));
			}
		}
	}
	return walls;
}

std::vector<Railing> listRailings(const Maze& layout, const std::vector<Material>& materials) {
	std::vector<Railing> railings;
	if (!hasOutdoors(materials) && layout.halls.empty() && layout.lowWalls.empty()) {
		return railings;
	}
	const std::vector<Space> spaces = spacesOf(layout, materials);
	for (int cell = 0; cell < layout.cellCount(); ++cell) {
		for (const int direction : kSides) {
			// El murete entre una terraza y el campo es de la terraza.
			const int beyond = layout.neighborOf(cell, direction);
			const bool isField = materials[cell] == Material::Field;
			const bool isTheirs = isField && beyond >= 0 && layout.isInUse(beyond);
			if (layout.isInStair(cell) || (beyond >= 0 && layout.hasStair(beyond))) {
				continue; // la de una escalera sube con ella, y la dibuja quien la dibuja
			}
			if (layout.isInUse(cell) && !isTheirs && isAir(layout, spaces, materials, cell, direction)) {
				railings.push_back({cell, direction, !isField, materialUnder(layout, materials, cell)});
			} else if (layout.isInUse(cell) && layout.opensHall(cell, direction)) {
				railings.push_back({cell, direction, true, materials[cell]});
			} else if (signOf(direction) > 0 && layout.hasLowWall(cell, direction)) {
				const bool isHedge = isField && materials[beyond] == Material::Field;
				const int owner = spaces[cell] != Space::Inside && spaces[beyond] == Space::Inside ? beyond : cell; // el de una fachada es del edificio
				railings.push_back({cell, direction, true, isHedge ? Material::Field : spaces[owner] == Space::Inside ? materials[owner] : materialUnder(layout, materials, owner), true});
			}
		}
	}
	return railings;
}

Panel lowWallAt(const Maze& layout, const Railing& railing) {
	Panel wall = panelAt(layout, railing.cell, railing.direction);
	const int upward = wall.axis == 0 ? 0 : 1; // de los otros dos ejes, el vertical
	wall.from[upward] = layout.railBase(railing.cell, railing.direction) - layout.cellOf(railing.cell)[1];
	wall.to[upward] = wall.from[upward] + kRailHeight;
	return wall;
}

Material materialOfStair(const Maze& layout, const std::vector<Material>& materials, int cell) {
	const bool isOutside = materials[cell] == Material::Field || materials[cell] == Material::OpenAir;
	const int above = layout.neighborOf(cell, Up);
	return isOutside && above >= 0 ? materialUnder(layout, materials, above) : materials[cell];
}

Material materialUnder(const Maze& layout, const std::vector<Material>& materials, int cell) {
	const auto isBuilding = [&](int at) { return at >= 0 && materials[at] != Material::Field && materials[at] != Material::OpenAir; };
	const auto firstBelow = [&](int at) {
		while (at >= 0 && materials[at] == Material::OpenAir) {
			at = layout.neighborOf(at, Down);
		}
		return at;
	};
	if (isBuilding(firstBelow(cell))) {
		return facadeOf(materials[firstBelow(cell)]);
	}
	if (materials[cell] != Material::OpenAir) {
		return Material::Castle;
	}
	// Por la misma planta, hasta el primer edificio, o hasta donde lo haya debajo.
	std::vector<int> queue = {cell};
	for (std::size_t i = 0; i < queue.size(); ++i) {
		for (const int direction : kSides) {
			const int beyond = layout.neighborOf(queue[i], direction);
			if (!layout.hasLink(queue[i], direction) || std::find(queue.begin(), queue.end(), beyond) != queue.end()) {
				continue;
			}
			if (isBuilding(firstBelow(beyond))) {
				return facadeOf(materials[firstBelow(beyond)]);
			}
			if (materials[beyond] == Material::OpenAir) {
				queue.push_back(beyond);
			}
		}
	}
	return Material::Wood; // un puente entre dos prados
}

double groundOutside(const Blueprint& plan) {
	constexpr double kFarBelow = -3; // sin campo, se está en lo alto de un edificio
	constexpr double kBeach = 0.1;	 // lo que la playa queda por encima del mar
	double field = kFarBelow;
	double sea = kFarBelow;
	const std::vector<Space> spaces = spacesOf(plan.layout, plan.materials);
	for (int cell = plan.layout.cellCount() - 1; cell >= 0; --cell) {
		const int floor = plan.layout.cellOf(cell)[1];
		if (plan.materials[cell] == Material::Field) {
			field = field == kFarBelow ? floor : std::min<double>(field, floor);
		}
		if (spaces[cell] == Space::Open && isDeep(plan.waters[cell])) {
			sea = std::max<double>(sea, floor + 1);
		}
	}
	if (plan.land == Land::Space && field == kFarBelow) {
		return kNoGround;
	}
	return plan.land != Land::Coast || field == kFarBelow ? field : sea > kFarBelow ? sea : field - kBeach;
}

} // namespace meshmaze
