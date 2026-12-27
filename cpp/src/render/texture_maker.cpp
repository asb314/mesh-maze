#include "render/texture_maker.h"

#include "core/random.h"
#include "core/vec3.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <iterator>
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
	double joint = 0; // distancia a la junta más cercana, en anchos de panel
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
			edge / rows,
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
			gap / 2 / count,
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
			std::min(edgeX, edgeY) / plates,
		};
	};
}

SurfaceFunction makeWood(Random& random) {
	constexpr int rows = 5; // tablas, tumbadas
	const std::vector<double> tones = randomValues(random, rows);
	const std::vector<double> ends = randomValues(random, rows); // dónde acaba una tabla y empieza la siguiente
	const Noise fiber(random, 4, 128);							 // vetas: ruido muy estirado a lo largo
	const FractalNoise wave(random, 3, 3);
	const FractalNoise grain(random, 24, 3);
	return [=](double u, double v) {
		const int row = static_cast<int>(v * rows);
		const double alongY = v * rows - row;
		const double alongX = u - ends[row] + (u < ends[row] ? 1 : 0); // desde el extremo de la tabla
		const double edgeX = std::min(alongX, 1 - alongX);
		const double edge = std::min(edgeX, std::min(alongY, 1 - alongY) / rows);
		const double plank = smooth(0.003, 0.012, edge); // 0 en la junta, 1 en la tabla
		// Las vetas más marcadas son los anillos del árbol: ondas que siguen la tabla y se tuercen un poco.
		const double ring = 0.5 + 0.5 * std::sin(40 * (alongY / rows + 0.35 * wave(u, v)) + 30 * tones[row]);
		const double veins = 0.55 * ring + 0.45 * fiber(u, v);
		// Un clavo cerca de cada extremo.
		const double nail = 1 - smooth(0.006, 0.01, std::hypot(edgeX - 0.035, (alongY - 0.5) / rows));
		const Color board = mixColor({0.34, 0.2, 0.09}, {0.72, 0.5, 0.27}, 0.35 * tones[row] + 0.65 * veins);
		return Surface{
			plank * (0.7 + 0.12 * veins) + 0.08 * grain(u, v) + 0.1 * nail,
			mixColor({0.07, 0.045, 0.03}, mixColor(board, {0.2, 0.2, 0.22}, nail), plank) * (0.8 + 0.3 * grain(u, v)),
			0.12 * plank + 0.4 * nail,
			edge,
		};
	};
}

// Azulejos puestos en rombo, en dos tonos, con alguno roto.
SurfaceFunction makeTile(Random& random) {
	constexpr int count = 3;
	const std::vector<double> tones = randomValues(random, 4 * count * count);
	const FractalNoise stain(random, 4, 4);
	const FractalNoise grain(random, 32, 3);
	return [=](double u, double v) {
		// Ejes girados 45 grados. Al avanzar un panel entero suman `count` cada uno, o suma uno y resta el otro.
		const double a = (u + v) * count;
		const double b = (u - v) * count + count; // sin negativos
		const int column = static_cast<int>(a);
		const int row = static_cast<int>(b);
		const double alongA = a - column;
		const double alongB = b - row;
		const double edge = std::min(std::min(alongA, 1 - alongA), std::min(alongB, 1 - alongB));
		// El mismo azulejo tiene que salir igual por los dos bordes de la imagen: se identifica por su centro.
		const double centerU = (column + row - count + 1) / (2.0 * count);
		const double centerV = (column - row + count) / (2.0 * count);
		const int columnHere = static_cast<int>(std::lround((centerU - std::floor(centerU)) * 2 * count)) % (2 * count);
		const int rowHere = static_cast<int>(std::lround((centerV - std::floor(centerV)) * 2 * count)) % (2 * count);
		const double tone = tones[columnHere / 2 + rowHere * count];
		const bool isBroken = tone > 0.9;
		const double body = isBroken ? 0 : smooth(0.03, 0.07, edge); // 0 en la junta, 1 en el azulejo
		const double grainHere = grain(u, v);
		const Color glaze = (column + row) % 2 == 0 ? Color{0.62, 0.8, 0.74} : Color{0.16, 0.42, 0.42};
		const double dirt = smooth(0.45, 0.75, stain(u, v));
		return Surface{
			body * (0.6 + 0.1 * smooth(0.05, 0.3, edge)) + (1 - body) * 0.25 * grainHere,
			mixColor(Color{0.42, 0.4, 0.36} * (0.6 + 0.6 * grainHere), glaze * (0.9 + 0.2 * tone), body) * (1 - 0.45 * dirt),
			0.8 * body * (1 - 0.6 * dirt),
			edge / (count * std::sqrt(2.0)),
		};
	};
}

// Sillares: piedras grandes y labradas, en hiladas. Con los años les han saltado los cantos y ha salido musgo en las juntas.
SurfaceFunction makeCastle(Random& random) {
	constexpr int rows = 5;
	constexpr int perRow = 3;
	const std::vector<double> widths = randomValues(random, rows * perRow);
	const std::vector<double> shifts = randomValues(random, rows);
	const std::vector<double> tones = randomValues(random, rows * perRow);
	const std::vector<double> hues = randomValues(random, rows * perRow);
	const FractalNoise grain(random, 16, 5);
	const FractalNoise wear(random, 6, 4);
	const FractalNoise moss(random, 3, 5);
	return [=](double u, double v) {
		const int row = static_cast<int>(v * rows);
		const double alongY = v * rows - row;
		// En cada hilada, tres piedras de anchos distintos, y la hilada empieza en cualquier sitio.
		double total = 0;
		for (int i = 0; i < perRow; ++i) {
			total += 0.75 + widths[row * perRow + i];
		}
		double left = (u + shifts[row] - std::floor(u + shifts[row])) * total;
		int block = 0;
		while (block + 1 < perRow && left > 0.75 + widths[row * perRow + block]) {
			left -= 0.75 + widths[row * perRow + block];
			++block;
		}
		const double wide = (0.75 + widths[row * perRow + block]) / total; // en anchos de panel
		const double alongX = left / total;
		const double edge = std::min(std::min(alongX, wide - alongX), std::min(alongY, 1 - alongY) / rows);
		const double grainHere = grain(u, v);
		const double wearHere = wear(u, v);
		const double chip = 0.012 * smooth(0.5, 0.75, wearHere); // donde han saltado los cantos, la junta es más ancha
		const double body = smooth(0.004 + chip, 0.016 + chip, edge + 0.004 * (grainHere - 0.5)); // 0 en la junta, 1 en la piedra
		const double cushion = smooth(0.01, 0.05, edge);									  // el centro sobresale un poco
		const int index = row * perRow + block;
		const Color stone = mixColor(mixColor({0.44, 0.42, 0.39}, {0.68, 0.64, 0.56}, tones[index]), {0.66, 0.55, 0.4}, 0.45 * hues[index]);
		const double green = smooth(0.58, 0.76, moss(u, v) + 0.14 * (1 - smooth(0, 0.03, edge)));
		const Color lichen = mixColor({0.2, 0.24, 0.12}, {0.4, 0.42, 0.24}, grainHere);
		const Color face = stone * (0.62 + 0.5 * grainHere + 0.2 * (wearHere - 0.5));
		return Surface{
			body * (0.55 + 0.14 * cushion + 0.1 * tones[index]) + 0.2 * grainHere + 0.06 * green,
			mixColor(mixColor(Color{0.24, 0.22, 0.19} * (0.7 + 0.5 * grainHere), face, body), lichen, 0.7 * green),
			0.04 * body,
			edge,
		};
	};
}

// Hojas sueltas, todas iguales, tiradas de cualquier manera: una por cuadro de una cuadrícula de `count` por lado. De las que pasan por un
// punto se ve la que está más arriba.
class LeafPile {
public:
	struct Leaf {
		double height = -1; // con menos de 0, ahí no hay ninguna
		double tone = 0;	// de 0 a 1, distinto en cada una
		double across = 0;	// lo que se aparta de su nervio
		double middle = 0;	// 1 en el centro y 0 en el borde
	};

	LeafPile(Random& random, int count, double halfLength, double halfWidth)
		: m_count(count), m_halfLength(halfLength), m_halfWidth(halfWidth), m_centersX(randomValues(random, count * count)), m_centersY(randomValues(random, count * count)),
		  m_tones(randomValues(random, count * count)), m_turns(randomValues(random, count * count)) {}

	Leaf operator()(double u, double v) const {
		const double x = u * m_count;
		const double y = v * m_count;
		const int column = static_cast<int>(x);
		const int row = static_cast<int>(y);
		Leaf top;
		for (int j = row - 1; j <= row + 1; ++j) {
			for (int i = column - 1; i <= column + 1; ++i) {
				const int index = (i + m_count) % m_count + (j + m_count) % m_count * m_count;
				const double dx = x - (i + m_centersX[index]);
				const double dy = y - (j + m_centersY[index]);
				const double angle = 6.2832 * m_turns[index];
				const double along = dx * std::cos(angle) + dy * std::sin(angle);
				const double across = dy * std::cos(angle) - dx * std::sin(angle);
				const double middle = 1 - std::hypot(along / m_halfLength, across / m_halfWidth); // 1 en el centro y 0 en el borde: un óvalo
				const double height = middle > 0 ? 0.35 + 0.5 * m_tones[index] + 0.25 * middle : -1;
				if (height > top.height) {
					top = {height, m_tones[index], std::abs(across), middle};
				}
			}
		}
		return top;
	}

private:
	int m_count;
	double m_halfLength;
	double m_halfWidth;
	std::vector<double> m_centersX;
	std::vector<double> m_centersY;
	std::vector<double> m_tones;
	std::vector<double> m_turns;
};

// Hierba: briznas muy finas. El color de verdad se lo da el sombreador, que es el del prado del paisaje: aquí solo va lo que se aparta de
// él, alrededor de un gris medio.
SurfaceFunction makeGrass(Random& random) {
	const LeafPile blades(random, 38, 1, 0.13);
	const LeafPile others(random, 27, 1, 0.1);
	const FractalNoise clump(random, 6, 5);
	return [=](double u, double v) {
		const LeafPile::Leaf one = blades(u, v);
		const LeafPile::Leaf other = others(u, v);
		const LeafPile::Leaf& top = one.height > other.height ? one : other;
		const double height = std::max(top.height, 0.0);
		const double shadeHere = (top.height < 0 ? 0.32 : 0.4 + 0.24 * top.tone) + 0.22 * (clump(u, v) - 0.5);
		return Surface{0.7 * height + 0.3 * clump(u, v), Color{1, 1, 1} * shadeHere, 0, 1};
	};
}

// Un seto recortado: hojas pequeñas, muy juntas, con huecos oscuros entre ellas.
SurfaceFunction makeHedge(Random& random) {
	const LeafPile leaves(random, 26, 0.95, 0.5);
	const FractalNoise clump(random, 5, 4);
	return [=](double u, double v) {
		const LeafPile::Leaf top = leaves(u, v);
		const double clumpHere = clump(u, v);
		const Color deep = {0.05, 0.11, 0.04};
		const Color leaf = mixColor({0.15, 0.32, 0.09}, {0.36, 0.55, 0.18}, 0.6 * top.tone + 0.4 * clumpHere) * (top.across < 0.05 ? 1.2 : 1.0);
		const double body = smooth(0, 0.3, top.height) * (0.35 + 0.65 * smooth(0, 0.22, top.middle)); // el borde, en sombra
		return Surface{std::max(top.height, 0.0) * 0.8 + 0.2 * clumpHere, mixColor(deep, leaf * (0.6 + 0.8 * clumpHere), body), 0.12 * body, 1};
	};
}

std::uint8_t toByte(double value) {
	return static_cast<std::uint8_t>(std::lround(255 * std::clamp(value, 0.0, 1.0)));
}

} // namespace

int patternOf(Material material, int axis) {
	switch (material) {
	case Material::Brick:
		return static_cast<int>(Pattern::Brick);
	case Material::Stone:
		return static_cast<int>(Pattern::Stone);
	case Material::Metal:
		return static_cast<int>(Pattern::Metal);
	case Material::Wood:
		return static_cast<int>(Pattern::Wood);
	case Material::Tile:
		return static_cast<int>(Pattern::Tile);
	case Material::Castle:
		return static_cast<int>(Pattern::Castle);
	case Material::Field:
		return static_cast<int>(axis == 1 ? Pattern::Grass : Pattern::Hedge);
	case Material::Plain:
	case Material::Mixed:
	case Material::OpenAir:
		break;
	}
	return -1;
}

TextureImage makeTexture(Pattern pattern, int size) {
	// Cómo se pinta cada uno, con qué semilla y cuánto sobresale lo más alto, en anchos de panel.
	struct Recipe {
		const char* seed;
		SurfaceFunction (*make)(Random&);
		double relief;
	};
	constexpr Recipe kRecipes[] = {
		{"brick", makeBrick, 0.022}, {"stone", makeStone, 0.035}, {"metal", makeMetal, 0.018}, {"wood", makeWood, 0.014},
		{"tile", makeTile, 0.012}, {"castle", makeCastle, 0.03}, {"grass", makeGrass, 0.012}, {"hedge", makeHedge, 0.03},
	};
	static_assert(std::size(kRecipes) == kPatternCount);
	const Recipe& recipe = kRecipes[static_cast<int>(pattern)];
	Random random(recipe.seed);
	const SurfaceFunction getSurface = recipe.make(random);
	const double relief = recipe.relief;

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
			image.normal[point * 4 + 3] = toByte(surface.joint / kJointReach);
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
		}
	}
	return image;
}

} // namespace meshmaze
