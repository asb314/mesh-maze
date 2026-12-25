#pragma once

#include "core/vec3.h"

#include <vector>

namespace meshmaze {

class Session;

// El truco del vuelo guiado: qué tiene que hacer ahora quien vuela solo hacia la salida.
struct Steering {
	Vec3 target;	 // a dónde volar en línea recta
	Vec3 sight;		 // y a dónde mirar: un poco más adelante
	bool pullsLever = false;
	bool isLost = false; // no hay forma de llegar
};

// `path` es el camino que hay que seguir, desde su celda. Vacío, si no lo hay.
Steering steer(const Session& session, const std::vector<int>& path);

} // namespace meshmaze
