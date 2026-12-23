#include "render/texture_maker.h"

#include "core/random.h"
#include "core/vec3.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>

namespace meshmaze {

namespace {

// Color con las tres componentes de 0 a 1.
using Color = Vec3;

// Cómo es el material en un punto. Todo va de 0 a 1.
struct Surface {
	double height = 0;
	Color color = {0, 0, 0};
	double gloss = 0;
};

// Un material es una función: dado un punto (u, v) de la imagen, dice cómo es ahí la superficie.
using SurfaceFunction = std::function<Surface(double u, double v)>;

double mix(double a, double b, double t) {
	return a + (b - a) * t;
}

Color mixColor(const Color& a, const Color& b, double t) {
	return a + (b - a) * t;
}

// Pasa de 0 a 1 con suavidad mientras `value` va de `from` a `to`.
double smooth(double from, double to, double value) {
	const double t = std::clamp((value - from) / (to - from), 0.0, 1.0);
	return t * t * (3 - 2 * t);
}

std::vector<double> randomValues(Random& random, int count) {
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

SurfaceFunction makeBrick(Random& random) {
	constexpr int columns = 4;
	constexpr int rows = 8;
	const std::vector<double> tones = randomValues(random, columns * rows);
	const FractalNoise grain(random, 16, 4);
	const FractalNoise stain(random, 3, 4);
	return [=](double u, double v) {
		const double grainHere = grain(u, v);
		const int row = static_cast<int>(v * rows);
		const double x = u * columns + (row % 2) * 0.5; // las filas impares, corridas medio ladrillo
		const int column = static_cast<int>(x);
		const double alongX = x - column;
		const double alongY = v * rows - row;
		// Distancia al borde. El ladrillo mide el doble de ancho que de alto: se iguala la junta.
		const double edge = std::min(std::min(alongX, 1 - alongX) * 2, std::min(alongY, 1 - alongY));
		const double body = smooth(0.06, 0.17, edge + (grainHere - 0.5) * 0.05); // 0 en la junta, 1 en el ladrillo
		const double tone = tones[column % columns + row * columns];
		const Color brick = mixColor({0.5, 0.2, 0.14}, {0.83, 0.42, 0.28}, tone);
		const double shade = 0.7 + 0.35 * grainHere + 0.25 * (stain(u, v) - 0.5);
		return Surface{
			body * (0.75 + 0.15 * tone) + 0.14 * grainHere,
			mixColor({0.58, 0.55, 0.5}, brick, body) * shade,
			0.04,
		};
	};
}

SurfaceFunction makeStone(Random& random) {
	constexpr int count = 5; // piedras por lado
	const std::vector<double> centersX = randomValues(random, count * count);
	const std::vector<double> centersY = randomValues(random, count * count);
	const std::vector<double> tones = randomValues(random, count * count);
	const FractalNoise grain(random, 12, 5);
	const FractalNoise stain(random, 4, 4);
	return [=](double u, double v) {
		const double grainHere = grain(u, v);
		const double x = u * count + (stain(u, v) - 0.5) * 0.5;
		const double y = v * count + (stain(v, u) - 0.5) * 0.5;
		// Diagrama de Voronoi: cada punto es de la piedra cuyo centro queda más cerca, y la junta
		// está donde empatan las dos más cercanas.
		double nearest = std::numeric_limits<double>::max();
		double second = nearest;
		double tone = 0;
		const int column = static_cast<int>(std::floor(x));
		const int row = static_cast<int>(std::floor(y));
		for (int j = row - 1; j <= row + 1; ++j) {
			for (int i = column - 1; i <= column + 1; ++i) {
				const int index = (i + count) % count + (j + count) % count * count;
				const double dx = i + 0.15 + 0.7 * centersX[index] - x;
				const double dy = j + 0.15 + 0.7 * centersY[index] - y;
				const double distance = std::sqrt(dx * dx + dy * dy);
				if (distance < nearest) {
					second = nearest;
					nearest = distance;
					tone = tones[index];
				} else if (distance < second) {
					second = distance;
				}
			}
		}
		const double gap = second - nearest;
		const double body = smooth(0.03, 0.2, gap); // 0 en la junta, 1 en la piedra
		const Color stone = mixColor({0.46, 0.47, 0.5}, {0.78, 0.74, 0.67}, tone);
		return Surface{
			body * 0.55 + 0.2 * smooth(0.1, 0.8, gap) + 0.28 * grainHere,
			mixColor({0.2, 0.19, 0.17}, stone, body) * (0.55 + 0.6 * grainHere),
			0.08 * body,
		};
	};
}

SurfaceFunction makeMetal(Random& random) {
	constexpr int plates = 2; // planchas por lado
	const std::vector<double> tones = randomValues(random, plates * plates);
	const Noise brushed(random, 6, 256); // rayas del cepillado: ruido muy estirado a lo ancho
	const FractalNoise fine(random, 24, 4);
	const FractalNoise stain(random, 4, 5);
	return [=](double u, double v) {
		const int column = static_cast<int>(u * plates);
		const int row = static_cast<int>(v * plates);
		const double alongX = u * plates - column;
		const double alongY = v * plates - row;
		const double edgeX = std::min(alongX, 1 - alongX);
		const double edgeY = std::min(alongY, 1 - alongY);
		const double plate = smooth(0.012, 0.035, std::min(edgeX, edgeY)); // 0 en la junta, 1 en la plancha
		// Un remache, media esfera, en cada esquina de la plancha.
		const double rivetDistance = std::hypot(edgeX - 0.11, edgeY - 0.11) / 0.04;
		const double rivet = std::sqrt(std::max(0.0, 1 - rivetDistance * rivetDistance));
		// El óxido sale de las juntas.
		const double nearEdge = 1 - smooth(0, 0.3, std::min(edgeX, edgeY));
		const double rust = smooth(0.58, 0.72, stain(u, v) + 0.16 * nearEdge);
		const double fineHere = fine(u, v);
		const double brushedHere = brushed(u, v);
		const Color steel = mixColor({0.5, 0.54, 0.6}, {0.68, 0.71, 0.75}, tones[column + row * plates]);
		const Color rusty = Color{0.5, 0.26, 0.12} * (0.5 + 0.9 * fineHere);
		return Surface{
			plate * 0.5 + rivet * 0.35 + rust * 0.12 * fineHere + 0.01 * brushedHere,
			mixColor({0.1, 0.1, 0.11}, mixColor(steel * (0.78 + 0.3 * brushedHere), rusty, rust), plate),
			0.75 * plate * (1 - 0.92 * rust),
		};
	};
}

std::uint8_t toByte(double value) {
	return static_cast<std::uint8_t>(std::lround(255 * std::clamp(value, 0.0, 1.0)));
}

} // namespace

TextureImage makeTexture(Material material, int size) {
	SurfaceFunction getSurface;
	double relief = 0; // cuánto sobresale lo más alto, en anchos de panel
	if (material == Material::Stone) {
		Random random("stone");
		getSurface = makeStone(random);
		relief = 0.035;
	} else if (material == Material::Metal) {
		Random random("metal");
		getSurface = makeMetal(random);
		relief = 0.018;
	} else {
		Random random("brick");
		getSurface = makeBrick(random);
		relief = 0.022;
	}

	const std::size_t pointCount = static_cast<std::size_t>(size) * size;
	TextureImage image{size, std::vector<std::uint8_t>(pointCount * 4), std::vector<std::uint8_t>(pointCount * 4)};
	std::vector<double> heights(pointCount);
	for (int y = 0; y < size; ++y) {
		for (int x = 0; x < size; ++x) {
			const std::size_t point = static_cast<std::size_t>(y) * size + x;
			const Surface surface = getSurface((x + 0.5) / size, (y + 0.5) / size);
			heights[point] = surface.height;
			for (int channel = 0; channel < 3; ++channel) {
				image.color[point * 4 + channel] = toByte(surface.color[channel]);
			}
			image.color[point * 4 + 3] = toByte(surface.gloss);
		}
	}

	// El relieve sale de comparar la altura de cada punto con la de sus vecinos: eso es la pendiente.
	const auto heightAt = [&](int x, int y) {
		return heights[static_cast<std::size_t>((y + size) % size) * size + (x + size) % size];
	};
	const double scale = relief * size / 2;
	for (int y = 0; y < size; ++y) {
		for (int x = 0; x < size; ++x) {
			const double slopeX = (heightAt(x - 1, y) - heightAt(x + 1, y)) * scale;
			const double slopeY = (heightAt(x, y - 1) - heightAt(x, y + 1)) * scale;
			const Vec3 normal = {slopeX, slopeY, 1};
			const double size3 = length(normal);
			const std::size_t point = (static_cast<std::size_t>(y) * size + x) * 4;
			for (int channel = 0; channel < 3; ++channel) {
				image.normal[point + channel] = toByte(normal[channel] / size3 / 2 + 0.5);
			}
			image.normal[point + 3] = 255;
		}
	}
	return image;
}

} // namespace meshmaze
