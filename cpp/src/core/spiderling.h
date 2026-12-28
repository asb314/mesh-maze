#pragma once

#include "core/maze.h"
#include "core/traveler.h"

namespace meshmaze {

inline constexpr int kBroodSize = 4; // cuántas sigue cada araña grande

// Una araña pequeña, hija de una de las grandes. No hace daño: solo molesta. Va detrás de su madre y, si el jugador se
// acerca, corre a subírsele encima; mientras la lleva, va más despacio. A los pocos segundos se suelta. La luz de la
// linterna la espanta, y hace que se suelte antes.
class Spiderling {
public:
	// Lo que sabe del mundo en un instante.
	struct Surroundings {
		const Maze& layout; // por dónde se mueve: como su madre, cabe por debajo de las puertas
		const Maze& maze;	// el laberinto tal como está ahora: lo que le deja ver
		bool gravity;
		Vec3 mother;
		Vec3 player;
		bool isLit; // le da la linterna; si va encima, basta con que esté encendida
		int sight;	// a cuántas celdas se ve al jugador (ver sightAt, en light.h)
	};

	// `number` es cuál es de sus hermanas: cada una anda por un lado de su madre.
	Spiderling(const Maze& layout, int home, int number);

	// Avanza un instante. Devuelve true si se acaba de subir al jugador.
	bool step(const Surroundings& around, double seconds);
	// Vuelve al nido.
	void reset(const Maze& layout);
	// Aguanta un solo tiro. Muerta, se queda donde estaba.
	void die();
	// Lo mismo que hace su madre (guard.h): esperar fuera, y salir con ella en esa celda.
	void hide();
	void comeAt(const Maze& layout, int cell);
	bool isAlive() const { return m_isAlive; }
	bool isAway() const; // no ha salido todavía
	double secondsDead() const { return m_dead; }

	// ¿Va encima del jugador?
	bool isClinging() const { return m_clingLeft > 0; }
	const Vec3& position() const { return m_traveler.position(); }
	Stance stanceAt(double blend) const { return m_traveler.stanceAt(blend); }

private:
	void run(const Surroundings& around, const Vec3& goal, double distance);
	void flee(const Surroundings& around);
	void followMother(const Surroundings& around, double seconds);
	Vec3 placeBeside(const Maze& layout, const Vec3& center, double radius) const;

	int m_home;
	int m_number;
	Traveler m_traveler;
	double m_age = 0;		// segundos que lleva: mueve su sitio alrededor de la madre
	double m_clingLeft = 0; // los que le quedan encima del jugador
	double m_wary = 0;		// los que aún le dura el susto: no se acerca
	double m_memory = 0;	// los que seguirá al jugador aunque no lo vea
	int m_refuge = -1;		// celda a la que huye, o -1
	bool m_isAlive = true;
	double m_dead = 0; // segundos que lleva muerta
};

} // namespace meshmaze
