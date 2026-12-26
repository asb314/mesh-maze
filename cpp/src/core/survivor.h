#pragma once

#include "core/blueprint.h"
#include "core/follower.h"

namespace meshmaze {

// Una persona atrapada en el laberinto. Espera hasta que el jugador llega a su celda, y entonces va detrás de él, en fila con las
// demás. La salida no se abre hasta que lo siguen todas. Si un vigilante toca a una, no le hace nada, pero del susto se queda
// donde está: hay que volver a por ella.
class Survivor {
public:
	Survivor(const Maze& layout, int home);

	int home() const { return m_home; } // donde esperaba al empezar
	void join();
	void scare();
	bool isFollowing() const { return m_state == State::Following; }
	bool isScared() const { return m_state == State::Scared; }
	bool canBeScared() const { return isFollowing() && m_courage <= 0; }
	// Aparece en esa celda.
	void comeTo(const Maze& layout, int cell) { m_follower.comeTo(layout, cell); }

	// Lo que tiene alrededor.
	struct Around {
		const Maze& layout;
		bool gravity;
		const Vec3& player;
		const Vec3& leader; // quien va delante en la fila
		int trail;			// la celda por la que ha venido el jugador
	};
	void step(const Around& around, double seconds);

	const Vec3& position() const { return m_follower.position(); }
	Stance stanceAt(double blend) const { return m_follower.stanceAt(blend); }

private:
	enum class State { Waiting, Following, Scared };

	Follower m_follower;
	int m_home = 0;
	State m_state = State::Waiting;
	double m_courage = 0; // los segundos que aún no se asusta: acaban de volver a por ella
};

// Reparte hasta `count` personas por un laberinto al azar: lejos del inicio y unas de otras, mejor en callejones.
void placeSurvivors(Blueprint& blueprint, int count);

} // namespace meshmaze
