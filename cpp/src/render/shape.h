#pragma once

#include "core/maze.h"

#include <array>
#include <vector>

namespace meshmaze {

using Color = std::array<double, 3>; // rojo, verde y azul, de 0 a 1

// El mismo color, más claro o más oscuro.
Color shade(const Color& color, double factor);
Vec3 cross(const Vec3& a, const Vec3& b);

// Unos ejes propios: dónde está su origen y hacia dónde apuntan los tres. Con ellos se coloca y se gira una forma.
struct Frame {
	Vec3 origin = {0, 0, 0};
	Vec3 along = {1, 0, 0};
	Vec3 up = {0, 1, 0};
	Vec3 out = {0, 0, 1};

	Vec3 turn(const Vec3& way) const { return along * way[0] + up * way[1] + out * way[2]; } // una dirección
	Vec3 place(const Vec3& point) const { return origin + turn(point); }					  // un punto
};

// Construye formas con triángulos: cajas, bolas y figuras de torno. Las apunta detrás de las que ya haya en la lista. De
// cada vértice da su posición(3), hacia dónde mira la superficie(3), el color(3) y lo que lleve `tail`, igual para
// todos.
class Shape {
public:
	// Con `maze`, lo que se construye en su cuadrícula recta se tuerce como sus paredes (bent_wall.h).
	Shape(std::vector<float>& values, const Frame& frame, std::vector<float> tail, const Maze* maze = nullptr) : m_values(values), m_frame(frame), m_tail(std::move(tail)), m_maze(maze) {}

	void triangle(const std::array<Vec3, 3>& points, const std::array<Vec3, 3>& normals, const std::array<Color, 3>& colors);
	// Una cara plana de cuatro esquinas, dadas en círculo. El color puede ser uno abajo (las dos primeras) y otro arriba.
	void quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Color& low, const Color& high);
	void quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Color& color) { quad(a, b, c, d, color, color); }
	// Una caja, girada `angle` radianes sobre su eje vertical. `half` es la mitad de cada lado.
	void box(const Vec3& center, const Vec3& half, double angle, const Color& color);
	// Una bola, que puede ser más larga por un lado que por otro.
	void ball(const Vec3& center, const Vec3& half, const Color& color);

	// Una figura de torno: gira un perfil alrededor de un eje vertical. Cada tramo une dos puntos {radio, altura} y
	// tiene su color. Por los lados se ve redonda, aunque tenga pocas caras.
	struct Slice {
		std::array<double, 2> low;
		std::array<double, 2> high;
		Color color;
	};
	void lathe(const Vec3& base, const std::vector<Slice>& slices, bool hasStaves = false, int sides = 14);

private:
	void append(const std::array<double, 3>& numbers);

	std::vector<float>& m_values;
	Frame m_frame;
	std::vector<float> m_tail;
	const Maze* m_maze;
};

} // namespace meshmaze
