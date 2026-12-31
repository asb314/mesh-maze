#pragma once

#include "core/progress.h"
#include "core/session.h"
#include "render/renderer.h"

namespace meshmaze {

// Lo que se ve desde dentro del laberinto. `blend` es el de Session::positionAt y `time`, los
// segundos que lleva abierto el juego: mueve lo que gira o late. `hint` es el camino de la
// pista; vacío, si no se enseña. `ghost`, dónde estaba el jugador en su mejor partida. Sin `hasReflections`, los espejos son
// solo una chapa, y a los espectros se los ve un poco: si no, no habría cómo. `outside` es una cámara que no está en los ojos de quien juega, la del
// modo foto: entonces se ve también a quien juega, y no lo que tiene en la mano. Con `cut`, además, es una maqueta: el laberinto, cortado a esa
// altura para verlo entero desde arriba.
Scene buildPlayScene(
	const Session& session,
	const std::vector<int>& hint,
	WallView view,
	bool hasReflections,
	double blend,
	double time,
	const std::optional<Stance>& ghost = {},
	const std::optional<Camera>& outside = {},
	const std::optional<double>& cut = {}
);

// ¿Sale maciza en la maqueta? Ahí no se puede estar, ni se ve.
bool isSolidRock(const Session& session, int cell);

// Le quita a esa escena los golpes de luz: los de los disparos, las explosiones y las lámparas que fallan.
void softenFlashes(Scene& scene, const Session& session);

// Qué enseña el mapa: solo lo que ha descubierto el jugador; también lo demás, en gris (con el truco y al acabar), o todo
// por igual (en el editor y detrás de los menús).
enum class MapScope { Discovered, WithRest, Everything };

// El laberinto visto desde fuera. Si se da una planta en `brightFloor`, los pasillos de las demás salen apagados.
Scene buildMapScene(const Session& session, const Look& look, double distance, MapScope scope, double time, int brightFloor = -1);

// Desde dónde se ve bien un laberinto en el mapa: los de pocas plantas, casi desde arriba.
double mapPitchFor(const Maze& maze);

} // namespace meshmaze
