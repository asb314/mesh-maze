#include "render/texture_maker.h"

#include "core/random.h"
#include "core/vec3.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <iterator>
#include <limits>
#include <numbers>
#include <utility>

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

// Un punto de un diagrama de Voronoi: es de la piedra cuyo centro queda más cerca, y la junta está donde empatan las dos más cercanas.
struct StonePoint {
	double tone = 0; // el de su piedra
	double gap = 0;	 // cuánto falta para la junta
};

// Las piedras de un panel, `count` por lado, repartidas al azar.
class StonePile {
public:
	StonePile(Random& random, int count)
		: m_count(count), m_centersX(randomValues(random, count * count)), m_centersY(randomValues(random, count * count)), m_tones(randomValues(random, count * count)) {}

	StonePoint at(double x, double y) const {
		double nearest = std::numeric_limits<double>::max();
		double second = nearest;
		double tone = 0;
		const int column = static_cast<int>(std::floor(x));
		const int row = static_cast<int>(std::floor(y));
		for (int j = row - 1; j <= row + 1; ++j) {
			for (int i = column - 1; i <= column + 1; ++i) {
				const int index = (i + m_count) % m_count + (j + m_count) % m_count * m_count;
				const double dx = i + 0.15 + 0.7 * m_centersX[index] - x;
				const double dy = j + 0.15 + 0.7 * m_centersY[index] - y;
				const double distance = std::sqrt(dx * dx + dy * dy);
				if (distance < nearest) {
					second = nearest;
					nearest = distance;
					tone = m_tones[index];
				} else if (distance < second) {
					second = distance;
				}
			}
		}
		return {tone, second - nearest};
	}

private:
	int m_count;
	std::vector<double> m_centersX;
	std::vector<double> m_centersY;
	std::vector<double> m_tones;
};

SurfaceFunction makeStone(Random& random) {
	constexpr int count = 5; // piedras por lado
	const StonePile stones(random, count);
	const FractalNoise grain(random, 12, 5);
	const FractalNoise stain(random, 4, 4);
	return [=](double u, double v) {
		const double grainHere = grain(u, v);
		const double x = u * count + (stain(u, v) - 0.5) * 0.5;
		const double y = v * count + (stain(v, u) - 0.5) * 0.5;
		const auto [tone, gap] = stones.at(x, y);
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

// Hojas largas en arco: cada una sale de un punto y va cayendo hacia un lado. Se ve la que está más arriba. Valen para el maíz y para la
// selva: cambia cuántas hay, lo largas que son y desde dónde salen.
class BladePile {
public:
	struct Blade {
		double x = 0;	  // de dónde sale
		double y = 0;
		double reach = 0; // lo que avanza hacia un lado; negativo, hacia el otro
		double rise = 0;  // lo que sube
		double drop = 0;  // y lo que cae desde ahí
		double width = 0; // la mitad de lo ancha que es
		double tone = 0;  // de 0 a 1
	};
	struct Spot {
		int blade = -1;	   // cuál se ve en ese punto; -1, ninguna
		double along = 0;  // a lo largo, de 0 a 1
		double across = 0; // a lo ancho, de -1 a 1
	};

	explicit BladePile(std::vector<Blade> blades) : m_blades(std::move(blades)) {}

	Spot operator()(double u, double v) const {
		for (int i = static_cast<int>(m_blades.size()) - 1; i >= 0; --i) { // las últimas van por delante
			const Blade& blade = m_blades[i];
			for (const double shift : {-1.0, 0.0, 1.0}) { // las que se salen por un lado vuelven por el otro
				const double along = (u + shift - blade.x) / blade.reach;
				if (along < 0 || along > 1) {
					continue;
				}
				for (const double lift : {-1.0, 0.0, 1.0}) {
					const double middle = blade.y + blade.rise * std::sin(kArc * along) - blade.drop * along * along;
					const double wide = blade.width * std::pow(std::sin(3.1416 * std::min(1.0, 0.12 + 0.88 * along)), 0.7);
					const double across = (v + lift - middle) / std::max(wide, 1e-6);
					if (std::abs(across) < 1) {
						return {i, along, across};
					}
				}
			}
		}
		return {};
	}

	const Blade& at(int index) const { return m_blades[index]; }

private:
	static constexpr double kArc = 1.9;
	std::vector<Blade> m_blades;
};

// Un muro de maíz: cañas, hojas que cuelgan a los dos lados y alguna mazorca.
SurfaceFunction makeCorn(Random& random) {
	constexpr int kStalks = 9;
	constexpr int kLeaves = 7; // de cada caña
	std::vector<double> stalks;
	std::vector<BladePile::Blade> blades;
	for (int stalk = 0; stalk < kStalks; ++stalk) {
		stalks.push_back((stalk + 0.25 + 0.5 * random.next()) / kStalks);
	}
	for (int leaf = 0; leaf < kLeaves; ++leaf) {
		for (int stalk = 0; stalk < kStalks; ++stalk) {
			const double side = random.next() < 0.5 ? -1 : 1;
			blades.push_back({stalks[stalk], (leaf + random.next()) / kLeaves, side * (0.1 + 0.09 * random.next()), 0.09 + 0.05 * random.next(), 0.14 + 0.12 * random.next(), 0.011 + 0.006 * random.next(), random.next()});
		}
	}
	struct Cob {
		double x;
		double y;
		double lean;
	};
	std::vector<Cob> cobs;
	for (int stalk = 0; stalk < kStalks; stalk += 2) {
		cobs.push_back({stalks[stalk] + 0.018, 0.3 + 0.35 * random.next(), 0.25 * (random.next() - 0.5)});
	}
	const BladePile pile(blades);
	const FractalNoise clump(random, 5, 4);
	return [=](double u, double v) {
		const double clumpHere = clump(u, v);
		for (const Cob& cob : cobs) {
			const double y = (v - cob.y) / 0.062;
			const double x = (u - cob.x - cob.lean * (v - cob.y)) / 0.019;
			const double inside = 1 - x * x - y * y;
			if (inside > 0) {
				const bool isHusk = y < -0.15 + 0.35 * std::abs(x);
				const double kernel = 0.5 + 0.5 * std::sin(9 * x) * std::sin(34 * y);
				const Color color = isHusk ? Color{0.42, 0.52, 0.2} : mixColor({0.72, 0.48, 0.08}, {0.98, 0.8, 0.26}, kernel);
				return Surface{0.75 + 0.25 * inside, color * (0.55 + 0.45 * inside), 0.25, 1};
			}
		}
		if (const BladePile::Spot spot = pile(u, v); spot.blade >= 0) {
			const double tone = pile.at(spot.blade).tone;
			const double depth = static_cast<double>(spot.blade) / (kStalks * kLeaves); // las de detrás, a la sombra
			const double rib = std::abs(spot.across) < 0.14 ? 1.25 : 1;
			const Color leaf = mixColor({0.27, 0.42, 0.1}, {0.62, 0.62, 0.22}, 0.55 * tone + 0.45 * smooth(0.55, 1, spot.along));
			return Surface{0.3 + 0.3 * depth + 0.2 * (1 - std::abs(spot.across)), leaf * (rib * (0.5 + 0.4 * depth + 0.2 * clumpHere) * (1 - 0.35 * spot.across * spot.across)), 0.1, 1};
		}
		for (const double stalk : stalks) {
			const double across = (u - stalk) / 0.012;
			if (std::abs(across) < 1) {
				const double knot = smooth(0.4, 0.5, std::abs(v * 6 - std::floor(v * 6) - 0.5));
				return Surface{0.2 + 0.15 * (1 - across * across), Color{0.42, 0.5, 0.2} * ((0.55 + 0.35 * (1 - across * across)) * (1 - 0.4 * knot)), 0.05, 1};
			}
		}
		return Surface{0, Color{0.07, 0.1, 0.03} * (0.6 + 0.9 * clumpHere), 0, 1};
	};
}

// La maleza de la selva: hojas anchas que caen unas sobre otras y, por delante, alguna liana.
SurfaceFunction makeFronds(Random& random) {
	constexpr int kRows = 7;
	constexpr int kColumns = 6;
	std::vector<BladePile::Blade> blades;
	for (int row = kRows - 1; row >= 0; --row) {
		for (int column = 0; column < kColumns; ++column) {
			const double side = random.next() < 0.5 ? -1 : 1;
			blades.push_back({(column + random.next()) / kColumns, (row + random.next()) / kRows, side * (0.16 + 0.14 * random.next()), 0.05 + 0.08 * random.next(), 0.1 + 0.16 * random.next(), 0.03 + 0.024 * random.next(), random.next()});
		}
	}
	const BladePile pile(blades);
	const LeafPile moss(random, 30, 0.9, 0.5);
	const FractalNoise clump(random, 5, 4);
	const std::vector<double> vines = randomValues(random, 4);
	return [=](double u, double v) {
		const double clumpHere = clump(u, v);
		for (std::size_t i = 0; i < vines.size(); ++i) {
			const double turns = static_cast<double>(1 + i % 2);
			const double across = (u - (i + 0.2 + 0.6 * vines[i]) / vines.size() - 0.03 * std::sin(6.2832 * turns * (v + vines[i]))) / 0.011;
			if (std::abs(across) < 1) {
				const double body = 1 - across * across;
				return Surface{0.8 + 0.2 * body, Color{0.36, 0.27, 0.14} * (0.45 + 0.6 * body), 0.05, 1};
			}
		}
		if (const BladePile::Spot spot = pile(u, v); spot.blade >= 0) {
			const double tone = pile.at(spot.blade).tone;
			const double depth = static_cast<double>(spot.blade) / (kRows * kColumns);
			const double vein = std::abs(std::sin(26 * spot.along - 3.5 * std::abs(spot.across)));
			const double rib = std::abs(spot.across) < 0.07 ? 1.35 : 0.88 + 0.12 * vein;
			const Color leaf = mixColor({0.05, 0.27, 0.09}, {0.3, 0.56, 0.14}, 0.75 * tone + 0.25 * clumpHere);
			return Surface{0.25 + 0.3 * depth + 0.25 * (1 - spot.across * spot.across), leaf * (rib * (0.5 + 0.45 * depth) * (1 - 0.45 * spot.across * spot.across)), 0.35, 1};
		}
		const LeafPile::Leaf small = moss(u, v);
		const double body = smooth(0, 0.3, small.height);
		return Surface{0.2 * body, mixColor({0.02, 0.07, 0.03}, Color{0.1, 0.25, 0.08} * (0.6 + 0.8 * clumpHere), body), 0, 1};
	};
}

std::uint8_t toByte(double value) {
	return static_cast<std::uint8_t>(std::lround(255 * std::clamp(value, 0.0, 1.0)));
}

// Hielo: bloques lisos y azulados, con las grietas blancas y escarcha a su alrededor.
SurfaceFunction makeIce(Random& random) {
	constexpr int count = 3; // bloques por lado
	const StonePile blocks(random, count);
	const FractalNoise cloud(random, 3, 4);
	const FractalNoise bend(random, 5, 3);
	const FractalNoise frost(random, 24, 3);
	return [=](double u, double v) {
		const double x = u * count + (bend(u, v) - 0.5) * 0.7;
		const double y = v * count + (bend(v, u) - 0.5) * 0.7;
		const auto [tone, gap] = blocks.at(x, y);
		const double body = smooth(0.01, 0.07, gap); // 0 en la grieta, 1 en el hielo
		const double deep = smooth(0.3, 0.7, cloud(u, v));
		const double white = smooth(0.5, 0.66, frost(u, v)) * (1 - smooth(0.05, 0.4, gap));
		const Color ice = mixColor({0.3, 0.56, 0.72}, {0.66, 0.85, 0.93}, 0.65 * deep + 0.35 * tone);
		return Surface{
			0.3 * body + 0.35 * tone * smooth(0, 0.5, gap) + 0.12 * white,
			mixColor(mixColor({0.86, 0.94, 0.98}, ice, body), {0.92, 0.96, 1}, 0.7 * white),
			0.85 * body * (1 - white),
			gap / 2 / count,
		};
	};
}

// Una nave: planchas blancas con tornillos. Una de cada cuatro va partida en dos, y otra tiene una rejilla.
SurfaceFunction makeHull(Random& random) {
	constexpr int plates = 2; // por lado
	const std::vector<double> tones = randomValues(random, plates * plates + 1);
	const FractalNoise dirt(random, 4, 4);
	const FractalNoise grain(random, 48, 2);
	return [=](double u, double v) {
		const int column = static_cast<int>(u * plates);
		const int row = static_cast<int>(v * plates);
		const int plate = column + row * plates;
		const double alongX = u * plates - column;
		const double alongY = v * plates - row;
		const double edgeX = std::min(alongX, 1 - alongX);
		const double edgeY = std::min(alongY, 1 - alongY);
		const bool isLower = plate == 1 && alongY > 0.5;
		const double split = plate == 1 ? std::abs(alongY - 0.5) : 1;
		const double seam = std::min({edgeX, edgeY, split});
		const double body = smooth(0.006, 0.02, seam); // 0 en la junta, 1 en la plancha
		const double screwDistance = std::hypot(edgeX - 0.07, edgeY - 0.07) / 0.018;
		const double screw = 1 - smooth(0.7, 1, screwDistance);
		const bool isVent = plate == 2 && edgeX > 0.2 && edgeY > 0.28;
		const double slot = isVent ? smooth(-0.35, 0.35, std::sin(2 * std::numbers::pi * alongY * 14)) : 1; // las ranuras de la rejilla
		const double stained = 0.12 * smooth(0.45, 0.75, dirt(u, v)) + 0.04 * grain(u, v);
		const Color white = mixColor({0.66, 0.69, 0.73}, {0.82, 0.84, 0.86}, tones[isLower ? plates * plates : plate]);
		return Surface{
			0.6 * body - 0.4 * (1 - slot) + 0.12 * screw,
			mixColor({0.13, 0.15, 0.18}, white * (1 - stained - 0.35 * screw), body * (0.25 + 0.75 * slot)),
			0.55 * body * slot,
			seam / plates,
		};
	};
}

} // namespace

int patternOf(Material material, int axis, Land land) {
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
		return static_cast<int>(land == Land::Snow ? Pattern::Ice : land == Land::Space ? Pattern::Hull : Pattern::Tile);
	case Material::Castle:
		return static_cast<int>(Pattern::Castle);
	case Material::Field:
		return static_cast<int>(axis == 1 ? Pattern::Grass : land == Land::Space ? Pattern::Stone : land == Land::Farm ? Pattern::Corn : land == Land::Jungle || land == Land::Coast ? Pattern::Fronds : Pattern::Hedge);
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
		{"corn", makeCorn, 0.03}, {"fronds", makeFronds, 0.035}, {"ice", makeIce, 0.02},
		{"hull", makeHull, 0.012},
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
