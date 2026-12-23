#pragma once

#include <array>
#include <cmath>

namespace meshmaze {

// Punto o dirección en el espacio: {x, y, z}. La y es la altura.
// Es un array, y no un struct con x, y, z, porque casi todo el código recorre los tres ejes en bucle.
using Vec3 = std::array<double, 3>;

// Celda del laberinto: {columna, planta, fila}. Cada celda es un cubo de lado 1.
using Cell = std::array<int, 3>;

inline Vec3 operator+(const Vec3& a, const Vec3& b) {
	return {a[0] + b[0], a[1] + b[1], a[2] + b[2]};
}

inline Vec3 operator-(const Vec3& a, const Vec3& b) {
	return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}

inline Vec3 operator*(const Vec3& a, double factor) {
	return {a[0] * factor, a[1] * factor, a[2] * factor};
}

inline double dot(const Vec3& a, const Vec3& b) {
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

inline double length(const Vec3& a) {
	return std::sqrt(dot(a, a));
}

inline Vec3 centerOf(const Cell& cell) {
	return {cell[0] + 0.5, cell[1] + 0.5, cell[2] + 0.5};
}

} // namespace meshmaze
