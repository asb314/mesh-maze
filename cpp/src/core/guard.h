#pragma once

#include "core/maze.h"
#include "core/random.h"
#include "core/traveler.h"

#include <string>
#include <vector>

namespace meshmaze {

// Hasta cuántas celdas ve un vigilante por un pasillo recto.
inline constexpr int kGuardSight = 5;
// A esta distancia de los ojos del jugador, lo atrapa. Con una pared en medio no se llega a tanto.
inline constexpr double kGuardReach = 0.4;
// Los tiros que aguantan: uno de pistola o un perdigón de escopeta quitan uno.
inline constexpr int kGuardHealth = 4;
inline constexpr int kSpiderHealth = 8;

// Un vigilante: un monstruo con una luz roja que patrulla cerca de su sitio y persigue al jugador si lo ve. Las arañas
// grandes también lo son: solo cambia lo que pasa al tocarlas (ver Session::stepGuards).
// Va por los mismos pasos que el jugador, trampillas incluidas, pero flota: ni cae ni choca. Las puertas
// no lo paran, aunque cerradas sí le tapan la vista. Si oye un disparo, va a mirar.
class Guard {
public:
	// `home` es su sitio y `zone`, las celdas entre las que patrulla. Con `inOrder` las recorre una detrás de
	// otra; si no, al azar, según `seed`.
	Guard(const Maze& maze, int home, std::vector<int> zone, const std::string& seed, bool inOrder = false, int health = kGuardHealth);

	// Avanza un instante. Devuelve true si acaba de descubrir al jugador. `layout` es el laberinto con las
	// puertas abiertas, por donde se mueve, y `maze`, tal como está ahora, lo que le deja ver. `sight` es a cuántas
	// celdas descubre al jugador: menos si está a oscuras (ver sightAt, en light.h).
	bool step(const Maze& layout, const Maze& maze, bool gravity, const Vec3& player, double seconds, int sight = kGuardSight);
	// Se olvida del jugador y se queda quieto un rato. Lo hace una araña después de picar.
	void rest();
	// Vuelve a su sitio y se olvida del jugador. Las heridas no se le curan, y los muertos se quedan donde están.
	void reset(const Maze& maze);
	// Ha oído un disparo en esa celda: si no tiene nada mejor que hacer, va a ver.
	void hear(const Maze& layout, int cell);
	// Le dan. Se para un instante y sabe de dónde ha venido.
	void hurt(int damage);

	bool touches(const Vec3& player) const { return isAlive() && m_rest <= 0 && length(player - position()) < kGuardReach; }
	bool isChasing() const { return m_memory > 0; }
	bool isSearching() const { return m_isSearching; } // va hacia donde ha oído un disparo
	bool isAlive() const { return m_health > 0; }
	bool isInPain() const { return m_pain > 0; }
	double secondsDead() const { return m_dead; }
	const Vec3& position() const { return m_traveler.position(); }
	Stance stanceAt(double blend) const { return m_traveler.stanceAt(blend); }

private:
	bool look(const Maze& maze, bool gravity, const Vec3& player, double seconds, int sight);
	void move(const Maze& layout, bool gravity, const Vec3& player, double seconds);
	void fall(const Maze& layout, bool gravity, double seconds);

	int m_home;
	std::vector<int> m_zone;
	bool m_inOrder;
	std::size_t m_turn = 0; // por qué celda de la zona va, si las recorre en orden
	Random m_random;

	Traveler m_traveler;
	int m_target = 0;	 // celda a la que va de ronda
	double m_pause = 0;	 // segundos que le quedan quieto
	double m_memory = 0; // segundos que seguirá al jugador aunque no lo vea; 0 si está de ronda
	double m_rest = 0;	 // segundos que le quedan de descanso, sin mirar ni moverse
	bool m_isSearching = false;
	int m_health;
	double m_pain = 0; // segundos que le quedan parado por el último tiro
	double m_dead = 0; // los que lleva muerto
};

// ¿Se ve una celda desde la otra? Solo por un pasillo recto, sin paredes en medio. Con gravedad,
// el suelo tapa: no se ve de una planta a otra.
bool canSee(const Maze& maze, bool gravity, int from, int to, int sight = kGuardSight);

} // namespace meshmaze
