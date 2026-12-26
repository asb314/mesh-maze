#pragma once

#include "core/traveler.h"

namespace meshmaze {

// Va a esta distancia de quien sigue. Y si el jugador se le acerca más que esto otro, se aparta a una esquina.
inline constexpr double kFollowDistance = 0.95;
inline constexpr double kElbowRoom = 0.55;

// Quien va detrás de otro por el laberinto: el amigo (friend.h) y las personas rescatadas (survivor.h). Es algo más rápido que
// el jugador, así que si se queda atrás, lo alcanza. Pasa por donde un vigilante y le abren las mismas puertas.
class Follower : public Traveler {
public:
	// Aparece en esa celda.
	void comeTo(const Maze& layout, int cell);

	// Va hacia ese punto, donde está quien lo guía. Si lo ha perdido de vista (un teletransporte, una caída), aparece en `trail`,
	// la celda por la que ha venido el jugador.
	void follow(const Maze& layout, bool gravity, const Vec3& leader, int trail, double seconds);
	// Deja pasar a quien está en ese punto.
	void stepAside(const Maze& layout, bool gravity, const Vec3& other, double seconds);

private:
	// A cuántos pasos está de su guía. Se vuelve a mirar cuando uno de los dos cambia de celda.
	int m_steps = 0;
	int m_ownCell = -1;
	int m_leaderCell = -1;
};

} // namespace meshmaze
