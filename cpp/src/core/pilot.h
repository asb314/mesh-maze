#pragma once

#include "core/vec3.h"

#include <vector>

namespace meshmaze {

class Session;

// Los dos trucos que enseñan el camino: el vuelo guiado y la flecha.

// Qué tiene que hacer ahora quien vuela solo hacia la salida.
struct Steering {
	Vec3 target;	 // a dónde volar en línea recta
	Vec3 sight;		 // y a dónde mirar: un poco más adelante
	bool pullsLever = false;
	int shotAt = -1; // la puerta de la diana a la que tiene que darle desde ahí, o -1
	bool isLost = false; // no hay forma de llegar
};

// `path` es el camino que hay que seguir, desde su celda. Vacío, si no lo hay.
Steering steer(const Session& session, const std::vector<int>& path);

// Hacia dónde señala la flecha a quien va por ese camino. Mide 1, o 0 si ya está donde tiene que estar.
Vec3 pointAlong(const Session& session, const std::vector<int>& path);

} // namespace meshmaze
