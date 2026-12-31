#pragma once

#include "core/session.h"
#include "view/plan_view.h"

#include <vector>

namespace meshmaze {

// El mapa de la partida, como el de DOOM: una planta vista desde arriba, que se va dibujando con lo que el jugador ve.
// Se puede seguir andando con él abierto.
class FloorMap {
public:
	// Enseña la planta del jugador, y desde ahí lo sigue.
	void open(const Session& session);
	// Mira otra planta. Al cambiar el jugador de planta, vuelve a la suya.
	void changeFloor(const Session& session, int steps);
	// `hint` es el camino de la pista; con `showAll`, sale también lo que no se ha visto, en gris.
	void draw(Canvas& canvas, const Session& session, const std::vector<int>& hint, bool showAll);
	// Lo que deja a los lados del plano, con los botones de las plantas.
	static float marginOf(const Maze& maze);

private:
	void drawFloors(Canvas& canvas, const Session& session, bool showAll) const;

	PlanView m_plan;
	int m_floor = 0;	   // la que se ve
	int m_playerFloor = 0; // en la que estaba el jugador
};

} // namespace meshmaze
