#pragma once

#include "core/movement.h"
#include "core/look.h"

namespace meshmaze {

// La cámara del modo foto: sale de los ojos de quien juega y vuela, con la partida parada. No atraviesa las paredes ni se aleja más de `reach`
// celdas, que no es para mirar lo que hay detrás de las esquinas.
class PhotoCamera {
public:
	PhotoCamera(const Vec3& eye, const Look& look, double reach) : m_home(eye), m_eye(eye), m_look(look), m_reach(reach) {}

	void turn(double yaw, double pitch);
	// Hacia donde mira, a los lados, arriba y abajo.
	void fly(const Maze& walls, const PlayerInput& input, double seconds);
	// Cada paso positivo acerca un poco lo que se ve; con los negativos cabe más.
	void zoomBy(double steps);

	const Vec3& eye() const { return m_eye; }
	const Look& look() const { return m_look; }
	double zoom() const { return m_zoom; } // 1, como en la partida

private:
	Vec3 m_home;
	Vec3 m_eye;
	Look m_look;
	double m_reach;
	double m_zoom = 1;
};

} // namespace meshmaze
