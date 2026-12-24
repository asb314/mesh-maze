#pragma once

#include "core/vec3.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace meshmaze {

// Las seis direcciones van por parejas opuestas: +x, -x, +y, -y, +z, -z.
// Gracias a ese orden, la contraria de d es d ^ 1 y su eje es d / 2.
enum Direction { East, West, Up, Down, South, North };
inline constexpr int kDirectionCount = 6;

inline int axisOf(int direction) {
	return direction / 2;
}
inline int signOf(int direction) {
	return direction % 2 == 0 ? 1 : -1;
}
inline int oppositeOf(int direction) {
	return direction ^ 1;
}

// Un laberinto. No tiene por qué ser un cubo: con una sola planta es uno en 2D.
struct Maze {
	Cell size = {0, 0, 0}; // celdas a lo ancho (x), plantas (y) y celdas al fondo (z)
	// Un número por celda. Si su bit d está encendido, hay paso en la dirección d.
	std::vector<std::uint8_t> links;
	int start = 0;
	int exit = 0;

	int cellCount() const { return static_cast<int>(links.size()); }
	int indexOf(const Cell& cell) const { return cell[0] + size[0] * (cell[1] + size[1] * cell[2]); }
	int indexAt(const Vec3& position) const;
	Cell cellOf(int index) const { return {index % size[0], index / size[0] % size[1], index / (size[0] * size[1])}; }
	int longestSide() const { return std::max({size[0], size[1], size[2]}); }

	bool hasLink(int index, int direction) const { return (links[index] >> direction & 1) != 0; }
	// Celda vecina en esa dirección, o -1 si se sale del laberinto.
	int neighborOf(int index, int direction) const;
	// ¿Une esas dos celdas el paso que sale de `index` en esa dirección? Da igual en qué orden se den.
	bool joins(int index, int direction, int one, int other) const;
	// Cuántos pasos salen de la celda. Con uno solo es un callejón sin salida.
	int linkCount(int index) const;

	bool operator==(const Maze&) const = default;
};

// Con gravedad, un paso vertical no abre todo el suelo, sino una trampilla en una esquina.
// Va de kHatchFrom a kHatchTo de la celda, en x y en z; alrededor queda sitio para rodearla.
inline constexpr double kHatchFrom = 0.38;
inline constexpr double kHatchTo = 0.98;
inline constexpr double kHatchCenter = (kHatchFrom + kHatchTo) / 2;
// ¿Está ese punto, a la altura del suelo, en el hueco?
inline bool isInHatch(const Vec3& point) {
	const auto isInside = [](double value) { return value - std::floor(value) > kHatchFrom && value - std::floor(value) < kHatchTo; };
	return isInside(point[0]) && isInside(point[2]);
}

// Trozo de pared, suelo o techo. `axis` es el eje al que mira y `corner`, su esquina de menor
// coordenada. `from` y `to` (de 0 a 1) lo recortan; los usa el suelo que rodea una trampilla.
struct Panel {
	int axis = 0;
	Cell corner = {0, 0, 0};
	std::array<double, 2> from = {0, 0};
	std::array<double, 2> to = {1, 1};
};

// El panel de ese lado de la celda.
Panel panelAt(const Maze& maze, int cell, int direction);

// Caja que ocupa el jugador, medida desde sus ojos.
struct Body {
	double side;  // hacia cada lado, en x y en z
	double below; // hasta los pies
	double above; // hasta la coronilla
	bool hatches; // con gravedad: solo cabe por las trampillas
};

// Crea un laberinto «perfecto»: entre dos celdas hay siempre un único camino. La salida es la celda
// más lejana del inicio. `longCorridors` alarga los tramos rectos.
Maze generateMaze(const Cell& size, const std::string& seed, bool longCorridors = false);

// Abre hasta `count` pasos más, para que haya caminos alternativos: sin ellos, un vigilante en medio
// del único camino no se podría rodear. Deja como están los callejones sin salida, y no
// abre rodeos a las puertas cerradas. Sin puertas, la salida puede cambiar de sitio: sigue siendo la
// celda más lejana.
void openLoops(Maze& maze, int count, const std::string& seed);

// Abre o cierra un paso, por sus dos lados.
void setLink(Maze& maze, int cell, int direction, bool isOpen);

// A cuántos pasos está cada celda de `from`. Las que quedan tras una puerta cerrada, a kUnreachable.
inline constexpr int kUnreachable = 1'000'000;
std::vector<int> stepsFrom(const Maze& maze, int from);

// Camino más corto de una celda a otra, con las dos incluidas. Vacío si no se puede llegar.
std::vector<int> findPath(const Maze& maze, int from, int to);

// Todas las paredes, menos las que hay entre celdas sin ningún paso: ahí no se entra, y en la malla solo
// estorbarían. Las del inicio están siempre.
std::vector<Panel> listWalls(const Maze& maze);
std::vector<Panel> listHatchPanels(const Maze& maze);

// ¿Choca la caja con alguna pared si los ojos están en `position`?
bool hitsWall(const Maze& maze, const Vec3& position, const Body& body);

// Mueve la caja sin atravesar paredes y devuelve dónde queda.
Vec3 moveBody(const Maze& maze, const Vec3& position, const Vec3& delta, const Body& body);

} // namespace meshmaze
