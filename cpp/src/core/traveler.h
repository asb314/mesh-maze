#pragma once

#include "core/maze.h"

#include <optional>

namespace meshmaze {

// Dónde está alguien y en qué postura: lo que hace falta para dibujarlo.
struct Stance {
	Vec3 position = {0, 0, 0}; // siempre a media altura de la celda, también con gravedad
	double yaw = 0;			   // hacia dónde mira, como Look::yaw
	double walked = 0;		   // lo que lleva recorrido: marca el paso de las piernas
	double stride = 0;		   // de 0, parado, a 1, andando
};

// Quien se mueve solo por el laberinto, de celda en celda. Lo usan los vigilantes y los personajes: cada uno decide a
// dónde va, y esto lo lleva.
class Traveler {
public:
	// A qué parte de su velocidad va por las trampillas y los huecos.
	void setClimb(double share) { m_climb = share; }
	// En medio de esa celda, mirando a su pasillo más largo.
	void placeIn(const Maze& maze, int cell);

	// Cada instante: begin, moveTo si se mueve, y finish. Se vuelve poco a poco hacia donde anda o, si se da
	// `gaze`, hacia ese punto.
	void begin() { m_previous = m_now; }
	// Da un paso hacia un punto de esa celda. Mientras no esté en ella, va hacia la siguiente puerta: por el medio o, con
	// `lane`, eso más a un lado, para que varios juntos no vayan en fila. Delante de una prensa espera a que suba y a que le dé
	// tiempo a cruzarla; con `isRash` no mira más que si cabe.
	bool moveTo(const Maze& layout, bool gravity, int cell, const Vec3& point, double distance, double lane = 0, bool isRash = false);
	void finish(double seconds, const std::optional<Vec3>& gaze = std::nullopt);

	const Vec3& position() const { return m_now.position; }
	int facing() const; // hacia dónde mira: North, East, South o West
	// Entre el instante anterior (0) y el actual (1), para dibujar sin tirones.
	Stance stanceAt(double blend) const;

private:
	Stance m_now;
	Stance m_previous;
	double m_climb = 0.5; // lo normal, la mitad: el jugador trepa a 1,3 y tiene que poder escapar también por las escaleras

	// La próxima celda del camino. Se guarda para no buscar el camino en cada instante, mientras se pueda pasar a ella.
	int m_routeFrom = -1;
	int m_routeTo = -1;
	int m_routeNext = -1;
};

} // namespace meshmaze
