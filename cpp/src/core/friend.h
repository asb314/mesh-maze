#pragma once

#include "core/blueprint.h"
#include "core/traveler.h"

#include <optional>

namespace meshmaze {

// Los segundos que deja aturdido a un vigilante, y los que tarda después en recargar.
inline constexpr double kStunSeconds = 5;
inline constexpr double kFriendReload = 10;
// Hasta cuántas celdas ve a los que persiguen al jugador, y a cuántos pasos del jugador le avisa de que hay alguno.
inline constexpr int kFriendSight = 4;
inline constexpr int kFriendWarning = 5;

// Un amigo del jugador, que lo espera en algún sitio del laberinto. Cuando llega hasta él, lo acompaña: va detrás, le avisa
// de los vigilantes que hay cerca y, de vez en cuando, para de un tiro al que lo persigue. No los mata: los deja aturdidos, y
// entonces se puede pasar por su lado. A él nadie le hace nada. Por dónde pasa y qué puertas abre, como los vigilantes.
class Friend {
public:
	Friend(const Maze& layout, int cell);

	void join() { m_isFollowing = true; }
	bool isFollowing() const { return m_isFollowing; }
	// Aparece en esa celda.
	void comeTo(const Maze& layout, int cell);

	// Lo que tiene alrededor.
	struct Around {
		const Maze& layout;
		bool gravity;
		const Vec3& player;
		int trail;					// la celda por la que ha venido el jugador
		std::optional<Vec3> threat; // el vigilante que lo persigue, si el amigo lo ve
	};
	// Avanza un instante. Devuelve true si acaba de disparar a ese vigilante.
	bool step(const Around& around, double seconds);

	const Vec3& position() const { return m_traveler.position(); }
	Stance stanceAt(double blend) const { return m_traveler.stanceAt(blend); }
	bool isAiming() const { return m_aim > 0; }
	double secondsSinceShot() const { return m_shotAge; }
	// De 0, acaba de disparar, a 1, preparado.
	double readiness() const { return 1 - m_reload / kFriendReload; }

private:
	bool aim(const Around& around, double seconds);
	void follow(const Around& around, double seconds);
	void stepAside(const Around& around, double seconds);

	Traveler m_traveler;
	bool m_isFollowing = false;
	double m_aim = 0;	 // segundos que lleva apuntando
	double m_reload = 0; // los que le faltan para poder disparar otra vez
	double m_shotAge = 60;
	// A cuántos pasos está del jugador. Se vuelve a mirar cuando uno de los dos cambia de celda.
	int m_steps = 0;
	int m_ownCell = -1;
	int m_playerCell = -1;
};

// Pone al amigo en un laberinto al azar: no muy lejos del inicio, mejor en un callejón.
void placeFriend(Blueprint& blueprint);

} // namespace meshmaze
