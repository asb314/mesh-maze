#pragma once

#include "core/random.h"
#include "core/vec3.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

// Con lo que se pintan las texturas: qué es un material y los ruidos que le dan aspecto natural. Lo usan texture_maker.cpp y room_textures.cpp.
namespace meshmaze::surface {

using Color = Vec3; // con las tres componentes de 0 a 1

// Cómo es el material en un punto. Todo va de 0 a 1.
struct Surface {
	double height = 0;
	Color color = {0, 0, 0};
	double gloss = 0;
	double joint = 0; // distancia a la junta más cercana, en anchos de panel
};

// Un material es una función: dado un punto (u, v) de la imagen, dice cómo es ahí la superficie.
using SurfaceFunction = std::function<Surface(double u, double v)>;

inline double mix(double a, double b, double t) {
	return a + (b - a) * t;
}

inline Color mixColor(const Color& a, const Color& b, double t) {
	return a + (b - a) * t;
}

// Pasa de 0 a 1 con suavidad mientras `value` va de `from` a `to`.
inline double smooth(double from, double to, double value) {
	const double t = std::clamp((value - from) / (to - from), 0.0, 1.0);
	return t * t * (3 - 2 * t);
}

inline std::vector<double> randomValues(Random& random, int count) {
	std::vector<double> values(static_cast<std::size_t>(count));
	std::generate(values.begin(), values.end(), [&] { return random.next(); });
	return values;
}

// Ruido suave: valores al azar en los nudos de una rejilla y transición suave entre ellos.
// Se repite por los bordes, y por eso la textura casa consigo misma.
class Noise {
public:
	Noise(Random& random, int columns, int rows)
		: m_columns(columns), m_rows(rows), m_knots(randomValues(random, columns * rows)) {}

	double operator()(double u, double v) const {
		const double x = u * m_columns;
		const double y = v * m_rows;
		const int column = static_cast<int>(x);
		const int row = static_cast<int>(y);
		const double tx = smooth(0, 1, x - column);
		const double ty = smooth(0, 1, y - row);
		const double bottom = mix(knot(column, row), knot(column + 1, row), tx);
		const double top = mix(knot(column, row + 1), knot(column + 1, row + 1), tx);
		return mix(bottom, top, ty);
	}

private:
	double knot(int column, int row) const { return m_knots[column % m_columns + row % m_rows * m_columns]; }

	int m_columns;
	int m_rows;
	std::vector<double> m_knots;
};

// Suma de ruidos cada vez más finos y más débiles: da un aspecto natural, como de piedra o manchas.
class FractalNoise {
public:
	FractalNoise(Random& random, int period, int octaves) {
		for (int i = 0; i < octaves; ++i) {
			m_layers.emplace_back(random, period << i, period << i);
		}
	}

	double operator()(double u, double v) const {
		double sum = 0;
		double total = 0;
		double weight = 1;
		for (const Noise& layer : m_layers) {
			sum += layer(u, v) * weight;
			total += weight;
			weight /= 2;
		}
		return sum / total;
	}

private:
	std::vector<Noise> m_layers;
};

} // namespace meshmaze::surface
