#include "render/room_textures.h"

#include <numbers>

namespace meshmaze::surface {

namespace {

constexpr double kTurn = 2 * std::numbers::pi;

// Lo que falta hasta el borde de su casilla, si se reparten `count` por lado: 0 en el borde y 0,5 en medio.
double edgeIn(double place, double count) {
	const double along = place * count - std::floor(place * count);
	return std::min(along, 1 - along);
}

// Una moldura: 1 en su centro y 0 a `half` de él.
double ridge(double place, double center, double half) {
	const double away = std::abs(place - center) / half;
	return away < 1 ? std::sqrt(1 - away * away) : 0;
}

// Un cuarterón, en una puerta o en un zócalo: 0 fuera, sube en bisel y queda plano por dentro.
double panel(double x, double y, double halfX, double halfY, double bevel) {
	return smooth(0, bevel, std::min(halfX - std::abs(x), halfY - std::abs(y)));
}

// El mármol: vetas finas y torcidas sobre un fondo con nubes.
class Marble {
public:
	explicit Marble(Random& random) : m_cloud(random, 3, 5), m_bend(random, 2, 5) {}

	Color at(double u, double v, const Color& pale, const Color& deep) const {
		const double vein = std::abs(std::sin(kTurn / 2 * (u + 2 * v + 2.4 * (m_bend(u, v) - 0.5))));
		const double thin = 1 - smooth(0, 0.09, vein);
		return mixColor(mixColor(pale, deep, 0.35 * smooth(0.35, 0.75, m_cloud(u, v))), deep, 0.55 * thin);
	}

private:
	FractalNoise m_cloud;
	FractalNoise m_bend;
};

// Azulejos iguales, `columns` × `rows`, cada fila corrida `shift`. Cada uno con su tono, y con el canto redondeado.
struct Tiles {
	int columns;
	int rows;
	double shift;
	std::vector<double> tones;

	Tiles(Random& random, int columns, int rows, double shift = 0) : columns(columns), rows(rows), shift(shift), tones(randomValues(random, columns * rows)) {}

	struct Point {
		double body; // 0 en la junta, 1 en el azulejo
		double tone;
		double edge; // lo que falta hasta la junta, en anchos de panel
		int column;
		int row;
	};
	Point at(double u, double v) const {
		const int row = std::min(static_cast<int>(v * rows), rows - 1);
		const double x = u * columns + (row % 2) * shift;
		const int column = static_cast<int>(x) % columns;
		const double edge = std::min(edgeIn(x, 1) / columns, edgeIn(v, rows) / rows);
		const double joint = 0.02 / std::max(columns, rows);
		return {smooth(joint, 3 * joint, edge), tones[column + row * columns], edge, column, row};
	}
};

} // namespace

// Zócalo de madera hasta la cintura, papel con rayas y un dibujo de rombos con una flor, y moldura en el techo.
SurfaceFunction makeWallpaper(Random& random) {
	const Noise fiber(random, 48, 5); // las vetas del zócalo, de pie
	const FractalNoise wave(random, 4, 3);
	const FractalNoise dirt(random, 3, 5);
	const FractalNoise weave(random, 64, 2);
	return [=](double u, double v) {
		constexpr double kRail = 0.35;
		if (v < kRail + 0.02) {
			const double veins = 0.6 * fiber(u, v) + 0.4 * wave(u, v);
			const Color board = mixColor({0.2, 0.09, 0.05}, {0.44, 0.24, 0.12}, veins);
			const double x = std::abs(u - std::floor(u * 2) / 2 - 0.25); // dos cuarterones por celda
			const double inner = panel(x, v - 0.195, 0.185, 0.105, 0.035);
			const double groove = 1 - smooth(0, 0.012, std::abs(std::min(0.185 - x, 0.105 - std::abs(v - 0.195)) + 0.012));
			const double skirting = smooth(0.062, 0.055, v);
			const double rail = ridge(v, kRail, 0.02);
			const double height = 0.35 + 0.3 * inner - 0.3 * groove + 0.35 * skirting + 0.65 * rail;
			return Surface{height, board * (0.85 + 0.3 * rail + 0.15 * inner - 0.45 * groove), 0.35, 1};
		}
		if (v > 0.93) {
			const double curve = smooth(0.93, 1, v);
			const double step = ridge(v, 0.938, 0.012);
			return Surface{0.3 + 0.7 * curve + 0.3 * step, Color{0.78, 0.73, 0.62} * (0.75 + 0.25 * curve + 0.1 * step), 0.05, 1};
		}
		// El papel: rayas anchas, y en los nudos de una rejilla en rombo, una flor de lis.
		const double stripe = smooth(-0.15, 0.15, std::sin(kTurn * u * 8));
		Color paper = mixColor({0.56, 0.42, 0.24}, {0.66, 0.53, 0.33}, stripe);
		const double x = u * 8;
		const double y = (v - kRail) * 8;
		const int row = static_cast<int>(std::floor(y));
		const double dx = x + 0.5 * (row & 1) - std::floor(x + 0.5 * (row & 1)) - 0.5;
		const double dy = y - row - 0.5;
		const double reach = std::hypot(dx, dy);
		const double turn = std::atan2(dx, dy);
		const double petals = 0.16 + 0.2 * std::pow(std::abs(std::cos(1.5 * turn)), 0.8);
		const double flower = std::max(smooth(petals + 0.02, petals - 0.02, reach) * smooth(0.05, 0.08, std::abs(reach - 0.13)), smooth(0.07, 0.05, reach));
		paper = mixColor(paper, {0.42, 0.12, 0.1}, 0.72 * flower);
		const double stain = 1 - 0.35 * smooth(0.55, 0.85, dirt(u, v)) - 0.2 * smooth(0.12, 0, v - kRail); // con los años, amarillea
		return Surface{0.2 + 0.05 * flower + 0.03 * weave(u, v), paper * (stain * (0.92 + 0.12 * weave(u, v))), 0.03 + 0.06 * flower, 1};
	};
}

// Moqueta granate con una rejilla de rombos dorados y un medallón en cada uno.
SurfaceFunction makeCarpet(Random& random) {
	const FractalNoise pile(random, 96, 2);
	const FractalNoise wear(random, 3, 4);
	return [=](double u, double v) {
		const double x = 2 * (u + v);
		const double y = 2 * (u - v + 1);
		const double edgeX = edgeIn(x, 1);
		const double edgeY = edgeIn(y, 1);
		const double lattice = smooth(0.045, 0.03, std::min(edgeX, edgeY));
		const double dx = x - std::floor(x) - 0.5;
		const double dy = y - std::floor(y) - 0.5;
		const double reach = std::hypot(dx, dy);
		const double turn = std::atan2(dy, dx);
		const double star = 0.2 + 0.07 * std::cos(8 * turn);
		const double ring = smooth(0.03, 0.018, std::abs(reach - star));
		const double heart = smooth(0.075, 0.06, reach);
		const double corner = smooth(0.13, 0.11, std::hypot(edgeX, edgeY)); // un cuadradito donde se cruzan
		Color wool = mixColor({0.4, 0.06, 0.08}, {0.24, 0.03, 0.07}, smooth(0.33, 0.31, reach));
		wool = mixColor(wool, {0.74, 0.53, 0.22}, std::max({lattice, ring, heart}));
		wool = mixColor(wool, {0.13, 0.17, 0.3}, corner * smooth(0.055, 0.07, std::hypot(edgeX, edgeY)));
		const double fuzz = pile(u, v);
		return Surface{fuzz, wool * ((0.7 + 0.5 * fuzz) * (1 - 0.25 * smooth(0.5, 0.8, wear(u, v)))), 0, 1};
	};
}

// Techo de escayola: un recuadro de moldura y un florón en medio, del que cuelga la lámpara.
SurfaceFunction makePlaster(Random& random) {
	const FractalNoise stain(random, 3, 5);
	const FractalNoise grain(random, 32, 3);
	return [=](double u, double v) {
		const double x = u - 0.5;
		const double y = v - 0.5;
		const double side = std::max(std::abs(x), std::abs(y));
		const double reach = std::hypot(x, y);
		const double frame = std::max(ridge(side, 0.4, 0.018), 0.6 * ridge(side, 0.37, 0.008));
		const double leaves = 0.5 + 0.5 * std::cos(16 * std::atan2(y, x));
		const double rose = std::max(ridge(reach, 0.15, 0.012), smooth(0.14, 0.07, reach) * (0.35 + 0.4 * leaves));
		const double damp = smooth(0.62, 0.8, stain(u, v)); // alguna gotera
		const Color paint = mixColor({0.84, 0.78, 0.66}, {0.56, 0.45, 0.3}, 0.6 * damp);
		return Surface{0.3 + 0.6 * std::max(frame, rose) + 0.02 * grain(u, v), paint * (0.88 + 0.14 * std::max(frame, rose) + 0.05 * grain(u, v)), 0.02, 1};
	};
}

// Las paredes del vestíbulo: rodapié de mármol verde, paneles de color crema con filete dorado y, cada celda, una pilastra a los lados.
SurfaceFunction makeMarbleWall(Random& random) {
	const Marble pale(random);
	const Marble dark(random);
	return [=](double u, double v) {
		constexpr Color kGold = {0.78, 0.57, 0.24};
		const double side = std::min(u, 1 - u); // hasta el borde de la celda, que es el medio de la pilastra
		if (v < 0.12) {
			const double lip = ridge(v, 0.112, 0.012);
			return Surface{0.75 + 0.25 * lip, dark.at(u, v, {0.1, 0.24, 0.19}, {0.42, 0.55, 0.48}) * (0.85 + 0.3 * lip), 0.7, 1};
		}
		if (v > 0.92) {
			const double curve = smooth(0.92, 1, v);
			const double line = ridge(v, 0.925, 0.008);
			return Surface{0.5 + 0.5 * curve + 0.2 * line, mixColor(Color{0.8, 0.75, 0.64} * (0.8 + 0.2 * curve), kGold, line), 0.2, 1};
		}
		if (side < 0.085) {
			const double flute = 0.5 + 0.5 * std::cos(kTurn * side / 0.034); // las estrías
			const double cap = smooth(0.845, 0.85, v);
			const Color stone = pale.at(v, u, {0.78, 0.71, 0.6}, {0.58, 0.47, 0.36});
			return Surface{0.8 + 0.15 * flute * (1 - cap), mixColor(stone * (0.8 + 0.2 * flute), kGold, cap * (0.55 + 0.45 * ridge(v, 0.87, 0.02))), 0.45, 1};
		}
		const double gap = std::min(0.5 - 0.085 - std::abs(u - 0.5), std::min(v - 0.12, 0.92 - v));
		const double line = ridge(gap, 0.06, 0.009);
		return Surface{0.4 + 0.25 * line, mixColor(pale.at(u, v, {0.72, 0.64, 0.5}, {0.52, 0.42, 0.3}), kGold, line) * (0.75 + 0.25 * smooth(0, 0.03, gap)), 0.4 + 0.3 * line, 1};
	};
}

// Suelo de mármol en damero, claro y verde oscuro, pulido.
SurfaceFunction makeMarbleFloor(Random& random) {
	const Marble pale(random);
	const Marble dark(random);
	const FractalNoise wear(random, 4, 4);
	return [=](double u, double v) {
		constexpr int kTiles = 2;
		const bool isDark = (static_cast<int>(u * kTiles) + static_cast<int>(v * kTiles)) % 2 == 1;
		const double edge = std::min(edgeIn(u, kTiles), edgeIn(v, kTiles)) / kTiles;
		const double body = smooth(0.001, 0.004, edge);
		const Color stone = isDark ? dark.at(v, u, {0.09, 0.2, 0.17}, {0.36, 0.48, 0.42}) : pale.at(u, v, {0.76, 0.7, 0.59}, {0.5, 0.41, 0.31});
		return Surface{body, mixColor({0.2, 0.17, 0.13}, stone, body) * (0.88 + 0.2 * wear(u, v)), 0.85 * body, edge};
	};
}

// Techo de casetones: un cuadro hundido, con filete dorado, en cada cuarto de celda.
SurfaceFunction makeCoffer(Random& random) {
	const FractalNoise grain(random, 16, 4);
	return [=](double u, double v) {
		const double gap = std::min(edgeIn(u, 2), edgeIn(v, 2)) / 2; // hasta la viga
		const double beam = smooth(0.062, 0.052, gap);
		const double step = smooth(0.1, 0.09, gap);
		const double line = ridge(gap, 0.1, 0.008);
		const double x = std::abs(u * 2 - std::floor(u * 2) - 0.5);
		const double y = std::abs(v * 2 - std::floor(v * 2) - 0.5);
		const double rose = smooth(0.12, 0.07, std::hypot(x, y));
		const Color paint = mixColor({0.52, 0.4, 0.27}, {0.78, 0.72, 0.6}, 0.35 * step + 0.65 * beam);
		return Surface{0.4 * beam + 0.3 * step + 0.25 * rose, mixColor(paint * (0.88 + 0.16 * grain(u, v)), {0.78, 0.57, 0.24}, std::max(line, 0.8 * rose)), 0.1 + 0.4 * line, 1};
	};
}

// Azulejo blanco biselado, de cocina antigua, con una cenefa negra a media altura.
SurfaceFunction makeKitchenWall(Random& random) {
	const Tiles tiles(random, 6, 12, 0.5);
	const FractalNoise grease(random, 3, 5);
	return [=](double u, double v) {
		const Tiles::Point tile = tiles.at(u, v);
		const bool isBand = tile.row == 6;
		const Color glaze = isBand ? Color{0.09, 0.1, 0.12} : mixColor({0.68, 0.69, 0.66}, {0.82, 0.83, 0.8}, tile.tone);
		const double dirt = 0.4 * smooth(0.5, 0.8, grease(u, v)) + 0.25 * smooth(0.12, 0, v);
		return Surface{tile.body * (0.6 + 0.4 * smooth(0, 0.02, tile.edge)), mixColor({0.46, 0.43, 0.37}, mixColor(glaze, {0.45, 0.36, 0.2}, dirt), tile.body), 0.65 * tile.body * (1 - dirt), tile.edge};
	};
}

// Baldosa pequeña en damero, crema y roja.
SurfaceFunction makeKitchenFloor(Random& random) {
	const Tiles tiles(random, 6, 6);
	const FractalNoise dirt(random, 3, 5);
	return [=](double u, double v) {
		const Tiles::Point tile = tiles.at(u, v);
		const Color clay = (tile.column + tile.row) % 2 == 0 ? Color{0.66, 0.6, 0.47} : Color{0.4, 0.12, 0.09};
		return Surface{tile.body, mixColor({0.24, 0.2, 0.16}, clay * (0.8 + 0.3 * tile.tone), tile.body) * (1 - 0.4 * smooth(0.5, 0.8, dirt(u, v))), 0.35 * tile.body, tile.edge};
	};
}

// Placas de techo desmontable, con agujeritos, en su rejilla de aluminio.
SurfaceFunction makeOfficeCeiling(Random& random) {
	const std::vector<double> tones = randomValues(random, 4);
	const FractalNoise stain(random, 3, 5);
	const FractalNoise holes(random, 96, 1);
	return [=](double u, double v) {
		const double edge = std::min(edgeIn(u, 2), edgeIn(v, 2)) / 2;
		const double rail = smooth(0.014, 0.01, edge);
		const double hole = 0.35 * smooth(0.6, 0.75, holes(u, v));
		const double damp = smooth(0.62, 0.78, stain(u, v));
		const Color plate = mixColor({0.7, 0.71, 0.68}, {0.78, 0.78, 0.74}, tones[static_cast<int>(u * 2) + 2 * static_cast<int>(v * 2)]);
		return Surface{0.6 - 0.25 * hole + 0.4 * rail, mixColor(mixColor(plate, {0.42, 0.33, 0.18}, 0.6 * damp) * (1 - 0.35 * hole), {0.74, 0.76, 0.78}, rail), 0.3 * rail, edge};
	};
}

// La pared de una piscina cubierta: gresite azul hasta la cintura, una cenefa de olas y azulejo blanco hasta arriba.
SurfaceFunction makePoolWall(Random& random) {
	const Tiles small(random, 20, 20);
	const Tiles large(random, 5, 5);
	const FractalNoise damp(random, 3, 5);
	return [=](double u, double v) {
		constexpr double kTop = 0.4;
		const bool isLarge = v > kTop;
		const Tiles::Point tile = isLarge ? large.at(u, v) : small.at(u, v);
		const double wave = kTop - 0.075 + 0.02 * std::sin(kTurn * 5 * u);
		Color glaze = isLarge ? mixColor({0.7, 0.76, 0.76}, {0.8, 0.84, 0.83}, tile.tone) : mixColor({0.05, 0.27, 0.42}, {0.16, 0.5, 0.64}, tile.tone);
		glaze = !isLarge && std::abs(v - wave) < 0.026 ? Color{0.8, 0.85, 0.83} : glaze;
		const double mold = 0.55 * smooth(0.55, 0.8, damp(u, v)); // el moho de la humedad
		return Surface{tile.body, mixColor({0.42, 0.46, 0.44}, mixColor(glaze, {0.12, 0.22, 0.15}, mold), tile.body), 0.75 * tile.body * (1 - mold), tile.edge};
	};
}

// Gresite en el suelo, en dos azules claros.
SurfaceFunction makePoolFloor(Random& random) {
	const Tiles tiles(random, 16, 16);
	const FractalNoise damp(random, 4, 4);
	return [=](double u, double v) {
		const Tiles::Point tile = tiles.at(u, v);
		const Color glaze = tile.tone < 0.12 ? Color{0.12, 0.42, 0.58} : mixColor({0.46, 0.64, 0.68}, {0.66, 0.78, 0.78}, tile.tone);
		return Surface{tile.body, mixColor({0.3, 0.36, 0.36}, glaze, tile.body) * (1 - 0.3 * smooth(0.5, 0.75, damp(u, v))), 0.6 * tile.body, tile.edge};
	};
}

// El hormigón de un garaje: las marcas del encofrado, una franja amarilla y negra, y lo de abajo pintado de gris azulado.
SurfaceFunction makeGarageWall(Random& random) {
	const FractalNoise grain(random, 12, 5);
	const FractalNoise stain(random, 3, 5);
	return [=](double u, double v) {
		const double rough = grain(u, v);
		const double seam = smooth(0.006, 0.002, std::min(edgeIn(u, 2) / 2, std::abs(v - 0.68)));
		const double hole = smooth(0.016, 0.012, std::hypot(edgeIn(u, 2) / 2 - 0.09, std::abs(v - 0.8) - 0.0));
		Color wall = Color{0.7, 0.7, 0.67} * (0.75 + 0.4 * rough);
		if (v < 0.34) {
			wall = Color{0.32, 0.43, 0.54} * (0.85 + 0.25 * rough);
		} else if (v < 0.42) {
			const double slant = (u + v) * 8;
			wall = slant - std::floor(slant) < 0.5 ? Color{0.8, 0.6, 0.08} : Color{0.07, 0.07, 0.08};
		}
		const double peeled = smooth(0.63, 0.7, stain(u, v)) * smooth(0.45, 0.4, v);
		const double soot = 0.35 * smooth(0.45, 0.8, stain(v, u));
		return Surface{0.6 + 0.15 * rough - 0.4 * seam - 0.6 * hole - 0.1 * peeled, mixColor(wall, Color{0.5, 0.49, 0.46} * (0.7 + 0.4 * rough), peeled) * ((1 - soot) * (1 - 0.6 * std::max(seam, hole))), 0.08, 1};
	};
}

// Hormigón pulido, con manchas de aceite. En el suelo y en el techo.
SurfaceFunction makeConcrete(Random& random) {
	const FractalNoise grain(random, 16, 5);
	const FractalNoise cloud(random, 3, 5);
	return [=](double u, double v) {
		const double rough = grain(u, v);
		const double edge = std::min(std::min(u, 1 - u), std::min(v, 1 - v));
		const double seam = smooth(0.006, 0.002, edge);
		const double oil = smooth(0.64, 0.76, cloud(u, v));
		return Surface{0.5 + 0.1 * rough - 0.4 * seam, Color{0.68, 0.68, 0.66} * ((0.8 + 0.3 * rough) * (1 - 0.6 * oil) * (1 - 0.6 * seam)), 0.15 + 0.35 * oil, edge};
	};
}

// El gimnasio: colchonetas azules hasta la cintura, con sus costuras, y arriba pared clara con una raya roja.
SurfaceFunction makeGymWall(Random& random) {
	const FractalNoise grain(random, 24, 3);
	const FractalNoise stain(random, 3, 5);
	return [=](double u, double v) {
		constexpr double kTop = 0.46;
		if (v < kTop) {
			const double x = edgeIn(u, 3) / 3;
			const double y = std::min(v - 0.03, kTop - v);
			const double edge = std::min(x, y);
			const double pad = std::sqrt(smooth(0, 0.07, edge));
			return Surface{0.2 + 0.8 * pad, Color{0.08, 0.2, 0.46} * ((0.45 + 0.6 * pad) * (0.92 + 0.12 * grain(u, v))), 0.3 * pad, 1};
		}
		const double line = smooth(0.026, 0.022, std::abs(v - 0.56));
		const Color paint = mixColor({0.66, 0.64, 0.56}, {0.62, 0.16, 0.12}, line);
		return Surface{0.2 + 0.05 * grain(u, v), paint * ((0.86 + 0.16 * grain(u, v)) * (1 - 0.25 * smooth(0.5, 0.8, stain(u, v)))), 0.06, 1};
	};
}

// Parqué: tablillas en cuadros, cada cuadro girado respecto al de al lado, y barnizadas.
SurfaceFunction makeParquet(Random& random) {
	constexpr int kSquares = 4;
	constexpr int kStrips = 5;
	const std::vector<double> tones = randomValues(random, kSquares * kSquares * kStrips);
	const Noise fiber(random, 8, 128);
	const FractalNoise wear(random, 3, 4);
	return [=](double u, double v) {
		const int column = static_cast<int>(u * kSquares);
		const int row = static_cast<int>(v * kSquares);
		const bool isTurned = (column + row) % 2 == 1;
		const double across = isTurned ? u : v;
		const double along = isTurned ? v : u;
		const int strip = static_cast<int>((across * kSquares - std::floor(across * kSquares)) * kStrips);
		const double edge = std::min(edgeIn(across, kSquares * kStrips) / kSquares / kStrips, edgeIn(along, kSquares) / kSquares);
		const double body = smooth(0.0005, 0.002, edge);
		const double tone = tones[(column + row * kSquares) * kStrips + strip];
		const Color wood = mixColor({0.48, 0.3, 0.15}, {0.74, 0.53, 0.3}, 0.6 * tone + 0.4 * fiber(along, across));
		return Surface{body, mixColor({0.14, 0.08, 0.04}, wood, body) * (1 - 0.25 * smooth(0.5, 0.8, wear(u, v))), 0.5 * body, edge};
	};
}

} // namespace meshmaze::surface
