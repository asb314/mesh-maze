#pragma once

#include "core/session.h"

#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

// El recorrido de una partida, para verlo después al lado de la que se juega: el «fantasma» de los juegos de carreras.
// Va con el reloj de la partida: cuando marca 0:20, el fantasma está donde estaba el jugador con el suyo en 0:20.
class GhostTrack {
public:
	// Hay que llamarla en cada instante; apunta diez puntos por segundo.
	void record(const Session& session);
	// Dónde estaba, y en qué postura. Nada, si ya había llegado.
	std::optional<Stance> stanceAt(double seconds) const;

	// Lo que dura.
	double seconds() const;
	// ¿Ha durado más de lo que se guarda?
	bool isTooLong() const;

	// `levelId` dice de qué laberinto es, para no enseñarlo en otro (ver levelIdOf).
	std::string toText(const std::string& levelId) const;
	static std::optional<GhostTrack> fromText(const std::string& text, const std::string& levelId);

private:
	struct Point {
		Vec3 position; // como en Stance: a media altura de la celda
		double yaw = 0;
		double walked = 0; // lo andado hasta ahí
	};
	void add(const Vec3& position, double yaw);

	std::vector<Point> m_points;
};

} // namespace meshmaze
