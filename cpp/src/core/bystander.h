#pragma once

#include "core/blueprint.h"
#include "core/traveler.h"

#include <vector>

namespace meshmaze {

// Una persona inocente. No sigue al jugador ni cierra la salida: solo quiere que no la vean. Espera agachada en un rincón de su celda,
// donde un vigilante la ve desde la mitad de lejos y a oscuras tiene que tropezar con ella. Si uno la descubre, echa a correr al sitio
// más seguro al que llegue antes que él, y vuelve a esconderse. Si la alcanza, la mata. Quién la persigue lo decide
// Session::stepBystanders.
class Bystander {
public:
	Bystander(const Maze& layout, int home, CornerList takenCorners);

	// Elige a dónde huir. `roads` es por donde puede pasar ahora, y `dangers`, a cuántos pasos está cada celda del vigilante más
	// cercano: con 0, ahí no se puede quedar. Si no gana nada con irse, se queda donde está.
	void flee(const Maze& roads, const std::vector<int>& dangers);
	bool needsPlan() const; // ha cambiado de celda, o hace un rato que no lo piensa
	void die();
	// Avanza un instante. Escondida, mira hacia ese punto.
	void step(bool gravity, const Vec3& gaze, double seconds);

	bool isAlive() const { return m_isAlive; }
	bool isFleeing() const { return m_isFleeing && m_isAlive; }
	bool isCrouched() const { return !m_isFleeing; }
	double secondsDead() const { return m_dead; }
	int cell() const { return m_roads.indexAt(m_traveler.position()); }
	const Vec3& position() const { return m_traveler.position(); }
	Stance stanceAt(double blend) const { return m_traveler.stanceAt(blend); }

private:
	Maze m_roads;
	CornerList m_takenCorners;
	Traveler m_traveler;
	int m_refuge;		  // la celda en la que se esconde, o a la que va
	int m_plannedIn = -1; // en qué celda estaba al elegirla, y cuánto hace
	double m_planAge = 0;
	bool m_isFleeing = false;
	bool m_isAlive = true;
	double m_dead = 0; // segundos que lleva muerta
};

// Esconde hasta `count` por un laberinto al azar: lejos del inicio, de los vigilantes y unas de otras, mejor en callejones y sin luz.
void placeBystanders(Blueprint& blueprint, int count);

} // namespace meshmaze
