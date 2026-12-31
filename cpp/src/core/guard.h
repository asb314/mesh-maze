#pragma once

#include "core/guard_traits.h"
#include "core/maze.h"
#include "core/random.h"
#include "core/skill.h"
#include "core/traveler.h"

#include <algorithm>
#include <string>
#include <vector>

namespace meshmaze {

// Hasta cuántas celdas ve un vigilante por un pasillo recto.
inline constexpr int kGuardSight = 5;
// A esta distancia de los ojos del jugador, lo atrapa. Con una pared en medio no se llega a tanto.
inline constexpr double kGuardReach = 0.4;
// Los segundos que descansa una araña después de picar.
inline constexpr double kGuardRest = 2.5;
inline constexpr double kZombieRest = 1.2; // y un zombi, que es mucho más lento
// Un zombi que cae se levanta a los tantos segundos, más o menos según la dificultad, y tarda esto en ponerse de pie. Pero si lo que lo derriba
// quita al menos estos puntos de una vez, no se levanta más.
inline constexpr double kZombieDown = 10;
inline constexpr double kZombieStands = 0.6;
inline constexpr int kFinishingBlow = 2;
inline constexpr double kZombieEars = 1.5; // lo que oye, contando 1 como los demás

// Un vigilante: un monstruo con una luz roja que patrulla cerca de su sitio y persigue al jugador si lo ve. Hay nueve
// clases; lo que pasa al tocarlos lo decide Session::stepGuards.
// Va por los mismos pasos que el jugador, trampillas incluidas, pero flota: ni cae ni choca. Las puertas
// no lo paran, aunque cerradas sí le tapan la vista. Si oye un disparo, va a mirar. Si le da otro monstruo, se pelea con él y se
// olvida del jugador, como en DOOM.
class Guard {
public:
	// `home` es su sitio y `zone`, las celdas entre las que patrulla. Con `inOrder` las recorre una detrás de
	// otra; si no, al azar, según `seed`. De `skill` depende lo que corre, lo que ve y lo que tarda en reaccionar, y `traits` dice en qué no es como los de su clase.
	Guard(const Maze& maze, int home, std::vector<int> zone, const std::string& seed, bool inOrder = false, GuardKind kind = GuardKind::Plain, Skill skill = Skill::Normal, const GuardTraits& traits = {});

	// Avanza un instante. Devuelve true si acaba de descubrir al jugador. `layout` es el laberinto con las
	// puertas abiertas, por donde se mueve, y `maze`, tal como está ahora, lo que le deja ver. `sight` es a cuántas
	// celdas descubre al jugador: menos si está a oscuras (ver sightAt, en light.h).
	bool step(const Maze& layout, const Maze& maze, bool gravity, const Vec3& player, double seconds, int sight = kGuardSight);
	// Está a oscuras y no ve: va a tientas, despacio y parándose cada poco, hasta que se le diga que ya no.
	void grope(bool isBlind) { m_isBlind = isBlind; }
	bool isGroping() const { return m_isBlind && isAlive(); }
	// ¿Ve al jugador, si está en ese punto? En el inicio, que es un refugio, no.
	bool canSpot(const Maze& maze, bool gravity, const Vec3& player, int sight) const;
	// Se olvida del jugador y se queda quieto un rato, sin tocar a nadie. Lo hace una araña después de picar, y a cualquiera si le
	// da el amigo del jugador o si se rompe a su lado la armadura.
	void rest(double seconds = kGuardRest);
	// Vuelve a su sitio y se olvida del jugador. Las heridas no se le curan, y los muertos se quedan donde están.
	void reset(const Maze& maze);
	// El que había caído se levanta en su sitio, como nuevo.
	void rise(const Maze& maze);
	// Aguantando oleadas (horde.h), espera fuera hasta que le toca; y entonces sale en esa celda, que pasa a ser su sitio. También el que
	// llama un disparador (trigger.h), que sale en el suyo.
	void hide();
	bool isAway() const; // todavía no ha salido
	void comeAt(const Maze& maze, int cell);
	// Ha oído un disparo en esa celda: si no tiene nada mejor que hacer, va a ver.
	void hear(const Maze& layout, int cell);
	// Sabe que hay alguien en esa celda y va hacia allí, sin pararse a escuchar.
	void seek(const Maze& layout, int cell);
	// Un perseguidor sabe que hay alguien por ahí, pero no dónde: va a una celda de los alrededores. Si no puede llegar cerca, ni se mueve.
	void track(const Maze& layout, int cell);
	// Un cazador va a esa celda, a esperar al jugador. Si ya lo ve, prefiere ir a por él.
	void intercept(const Maze& layout, int cell);
	// ¿Acaba de perder al jugador, o de llegar a donde lo oyó y no lo ha visto? Devuelve en qué celda, o -1. Solo lo dice una vez.
	int takeTrail();
	// Va a mirar en esas celdas, una detrás de otra, antes de volver a su ronda.
	void search(const Maze& layout, const std::vector<int>& spots);
	// ¿Acaba de lanzar una bola de fuego? Solo lo dice una vez.
	bool takeShot();
	// Le dan. Se para un instante, deja de apuntar y sabe de dónde ha venido. A un jefe no lo para nada, y un perseguidor ni lo nota: solo se entera
	// de dónde está quien le ha dado. Con `isHeavy`, es parte de un golpe fuerte, como un perdigón de los que le han dado a la vez.
	void hurt(int damage, bool isHeavy = false);
	// Un zombi derribado que se va a levantar. Se lo puede rematar en el suelo.
	bool isDown() const { return m_kind == GuardKind::Zombie && !isAlive() && !m_isFinished && !isAway(); }
	void finish() { m_isFinished = true; }
	void standUp(); // se levanta donde ha caído, como nuevo
	double secondsLeftToStand() const { return m_standing; } // 0, si ya está de pie
	// Se enfada con otro vigilante, el que tenga ese número. Se le pasa al cabo de un rato, si no le vuelve a dar.
	void fight(int rival);
	void makePeace(); // ha ganado, o se le ha pasado: vuelve a su sitio
	// Lo que hace en vez de step mientras se pelea: va a por el otro, que está en ese punto. Devuelve si acaba de pegarle.
	bool duel(const Maze& layout, const Maze& maze, bool gravity, const Vec3& rival, double seconds);

	bool touches(const Vec3& player) const { return isAlive() && m_rest <= 0 && m_standing <= 0 && !isFighting() && length(player - position()) < kGuardReach; }
	bool isFighting() const { return m_rival >= 0; }
	int rival() const { return m_rival; }
	bool isStriking() const; // le acaba de pegar
	int health() const { return std::max(0, m_health); }
	int fullHealth() const { return healthOf(m_kind, m_own.toughness); }
	Eyes eyes() const { return eyesOf(m_kind, m_own.eyes); }
	Wits wits() const { return m_own.wits; }
	int facing() const { return m_traveler.facing(); } // en qué dirección mira
	bool isChasing() const { return m_memory > 0; }
	bool isUnready() const { return !isChasing() || m_pause > 0; } // no lo ha visto, o aún no ha reaccionado
	bool isSearching() const { return m_isSearching && !m_isCutting; } // va hacia donde ha oído un disparo
	bool isCutting() const { return m_isCutting; }					   // va a cortarle el paso
	bool isLooking() const { return isSearching() && m_isLooking; }	   // lo busca por los alrededores
	std::vector<int> spots() const;									   // y ahí es donde le queda por mirar
	bool isAiming() const { return m_aim > 0; }						   // está a punto de lanzar una bola
	GuardKind kind() const { return m_kind; }
	int home() const { return m_home; }
	bool isAlive() const { return m_health > 0; }
	bool isInPain() const { return m_pain > 0; }
	// Un espectro, menos cuando le dan y al caer: hay que buscarlo en los espejos.
	bool isUnseen() const { return m_kind == GuardKind::Wraith && isAlive() && !isInPain(); }
	bool isResting() const { return m_rest > 0; }
	double secondsDead() const { return m_dead; }
	const Vec3& position() const { return m_traveler.position(); }
	Stance stanceAt(double blend) const { return m_traveler.stanceAt(blend); }

private:
	bool look(const Maze& maze, bool gravity, const Vec3& player, double seconds, int sight);
	bool aim(const Vec3& prey, bool isInView, double seconds);
	void move(const Maze& layout, bool gravity, const Vec3& player, double seconds);
	bool goTo(const Maze& layout, int cell);
	void calmDown();
	double paceOf(double speed) const;
	double chaseSpeed() const;
	double patrolSpeed() const;
	double memorySeconds() const;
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
	bool m_isSearching = false; // va a m_target a ver qué pasa: por un ruido o, con m_isCutting, a cortar el paso
	bool m_isCutting = false;
	bool m_isLooking = false;
	std::vector<int> m_spots; // las celdas en las que mirará después de m_target
	int m_trail = -1;
	bool m_seesPlayer = false;
	double m_aim = 0;	 // segundos que lleva apuntando
	double m_reload = 0; // los que le faltan para poder apuntar otra vez
	int m_thrown = 0;	 // las bolas que ha lanzado de esta vez
	bool m_hasShot = false;
	int m_rival = -1;	// con qué vigilante se pelea, o -1
	double m_anger = 0; // segundos que le quedan de enfado
	double m_blow = 0;	// y los que faltan para su próximo golpe
	GuardKind m_kind;
	GuardTraits m_own;
	SkillTraits m_skill; // lo que cambia con la dificultad
	bool m_isBlind = false;
	int m_health;
	double m_pain = 0; // segundos que le quedan parado por el último tiro
	double m_dead = 0; // los que lleva muerto
	bool m_isFinished = false; // un zombi rematado
	double m_standing = 0;	   // los que le quedan para acabar de levantarse
};

// ¿Se ve una celda desde la otra? Solo por un pasillo recto, sin paredes en medio. Con gravedad,
// el suelo tapa: no se ve de una planta a otra. Un volador sí, por el hueco de un montacargas, si no está en medio la plataforma.
bool canSee(const Maze& maze, bool gravity, int from, int to, int sight = kGuardSight, bool isFlying = false);

// Las celdas que hay por delante de esa en esa dirección, hasta una pared o hasta `count`. Por una ventana se sigue viendo.
std::vector<int> listAhead(const Maze& maze, int cell, int direction, int count);

} // namespace meshmaze
