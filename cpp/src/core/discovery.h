#pragma once

#include "core/blueprint.h"
#include "core/light.h"
#include "core/look.h"
#include "core/maze.h"

#include <cstdint>
#include <vector>

namespace meshmaze {

// ¿Se ve ese punto desde los ojos, sin nada en medio? `walls` es el laberinto tal como está ahora: una puerta cerrada tapa.
bool isInSight(const Maze& walls, bool gravity, const Vec3& eye, const Vec3& point);
// ¿Y algo de una persona que está ahí? Los pies, la cabeza, un hombro o el otro.
bool isPersonInSight(const Maze& walls, bool gravity, const Vec3& eye, const Vec3& person);

// Lo que el jugador ha descubierto del laberinto. Como en DOOM, el mapa no enseña solo lo que ha pisado, sino también
// lo que ha tenido a la vista.
class Discovery {
public:
	explicit Discovery(int cellCount) : m_sides(cellCount, 0), m_insides(cellCount, false) {}

	// Apunta lo que tiene delante. En cada instante sigue unas pocas miradas repartidas por la pantalla: en un segundo la
	// han recorrido entera. `walls` es el laberinto tal como está ahora: una puerta cerrada tapa lo que hay detrás.
	void look(const Maze& walls, bool gravity, const Vec3& eye, const Look& look, const std::vector<Light>& lights, const Blueprint& plan, bool hasFlashlightOn);
	// Al pisar una celda se conocen todos sus lados, aunque esté a oscuras.
	void enter(int cell);

	// Al encontrar el plano se conoce todo lo que se puede recorrer.
	void learn(const Maze& layout);

	// ¿Ha visto ese lado de la celda, desde dentro de ella? Puede ser una pared, un paso o una puerta.
	bool hasSeen(int cell, int direction) const { return (m_sides[cell] >> direction & 1) != 0; }
	// Lo mismo, pero desde cualquiera de las dos celdas.
	bool knowsSide(const Maze& maze, int cell, int direction) const;
	// ¿Ha visto algún lado de la celda?
	bool knows(int cell) const { return m_sides[cell] != 0; }
	// ¿Ha visto lo que hay dentro? Los cristales y las llaves brillan: se ven aunque no se vean las paredes de su celda.
	bool hasSeenInside(int cell) const { return m_insides[cell]; }

private:
	std::vector<std::uint8_t> m_sides; // un bit por dirección, como Maze::links
	std::vector<bool> m_insides;
	unsigned m_glances = 0; // las miradas que lleva: con ellas se elige a dónde va la siguiente
};

} // namespace meshmaze
