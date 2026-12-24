#pragma once

#include "core/progress.h"
#include "core/session.h"
#include "render/renderer.h"

namespace meshmaze {

// Lo que se ve desde dentro del laberinto. `blend` es el de Session::positionAt y `time`, los
// segundos que lleva abierto el juego: mueve lo que gira o late. `hint` es el camino de la pista; vacío, si no se enseña.
Scene buildPlayScene(const Session& session, const std::vector<int>& hint, WallView view, double blend, double time);

// El laberinto visto desde fuera. Normalmente solo enseña lo explorado; con `showAll`, todo. Si se da una
// planta en `brightFloor`, los pasillos de las demás salen apagados.
Scene buildMapScene(const Session& session, const Look& look, double distance, bool showAll, double time, int brightFloor = -1);

// Desde dónde se ve bien un laberinto en el mapa: los de pocas plantas, casi desde arriba.
double mapPitchFor(const Maze& maze);

} // namespace meshmaze
