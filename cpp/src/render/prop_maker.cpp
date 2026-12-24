#include "render/prop_maker.h"

#include "core/random.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <numbers>
#include <string>
#include <utility>

namespace meshmaze {

namespace {

using Color = std::array<double, 3>;

constexpr double kPi = std::numbers::pi;

Color shade(const Color& color, double factor) {
	return {color[0] * factor, color[1] * factor, color[2] * factor};
}

Vec3 cross(const Vec3& a, const Vec3& b) {
	return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

// Dibuja junto a una pared. Los puntos van en sus ejes: {a lo largo de la pared, altura desde el suelo, lo que se
// separa de ella}. Así cada objeto se describe una vez y vale para las cuatro paredes.
class Shape {
public:
	Shape(std::vector<float>& values, const Prop& prop, const Maze& maze, double light) : m_values(values), m_light(static_cast<float>(light)) {
		const int axis = axisOf(prop.wall);
		const Cell cell = maze.cellOf(prop.cell);
		m_origin = centerOf(cell);
		m_origin[1] = cell[1];
		m_origin[axis] += signOf(prop.wall) * 0.5;
		m_out[axis] = -signOf(prop.wall);
		m_along[axis == 0 ? 2 : 0] = 1;
		m_origin = m_origin + m_along * placeAlong(maze, prop);
	}

	void triangle(const std::array<Vec3, 3>& points, const std::array<Vec3, 3>& normals, const std::array<Color, 3>& colors) {
		for (int i = 0; i < 3; ++i) {
			append(m_origin + turn(points[i]));
			append(turn(normals[i]));
			append(colors[i]);
			m_values.push_back(m_light);
		}
	}

	// Una cara plana de cuatro esquinas, dadas en círculo. El color puede ser uno abajo (las dos primeras) y otro arriba.
	void quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Color& low, const Color& high) {
		const Vec3 normal = cross(b - a, d - a);
		const double size = length(normal);
		if (size < 1e-12) {
			return;
		}
		const Vec3 n = normal * (1 / size);
		triangle({a, b, c}, {n, n, n}, {low, low, high});
		triangle({a, c, d}, {n, n, n}, {low, high, high});
	}
	void quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Color& color) { quad(a, b, c, d, color, color); }

	// Una caja, girada `angle` radianes sobre su eje vertical. `half` es la mitad de cada lado.
	void box(const Vec3& center, const Vec3& half, double angle, const Color& color) {
		const auto corner = [&](int x, int y, int z) {
			const double u = x * half[0];
			const double w = z * half[2];
			return center + Vec3{u * std::cos(angle) - w * std::sin(angle), y * half[1], u * std::sin(angle) + w * std::cos(angle)};
		};
		quad(corner(-1, -1, 1), corner(1, -1, 1), corner(1, 1, 1), corner(-1, 1, 1), color);
		quad(corner(1, -1, -1), corner(-1, -1, -1), corner(-1, 1, -1), corner(1, 1, -1), color);
		quad(corner(1, -1, 1), corner(1, -1, -1), corner(1, 1, -1), corner(1, 1, 1), color);
		quad(corner(-1, -1, -1), corner(-1, -1, 1), corner(-1, 1, 1), corner(-1, 1, -1), color);
		quad(corner(-1, 1, 1), corner(1, 1, 1), corner(1, 1, -1), corner(-1, 1, -1), color);
		quad(corner(-1, -1, -1), corner(1, -1, -1), corner(1, -1, 1), corner(-1, -1, 1), color);
	}

	// Una figura de torno: gira un perfil alrededor de un eje vertical. Cada tramo une dos puntos {radio, altura} y
	// tiene su color. Por los lados se ve redonda, aunque tenga pocas caras.
	struct Slice {
		std::array<double, 2> low;
		std::array<double, 2> high;
		Color color;
	};
	void lathe(const Vec3& base, const std::vector<Slice>& slices, bool hasStaves = false) {
		constexpr int kSides = 14;
		for (const auto& [low, high, color] : slices) {
			const double rise = high[1] - low[1];
			const double grow = high[0] - low[0];
			const double size = std::max(std::hypot(rise, grow), 1e-9);
			for (int side = 0; side < kSides; ++side) {
				const auto at = [&](int turn, const std::array<double, 2>& ring) {
					const double angle = 2 * kPi * turn / kSides;
					return base + Vec3{ring[0] * std::cos(angle), ring[1], ring[0] * std::sin(angle)};
				};
				const auto normal = [&](int turn) {
					const double angle = 2 * kPi * turn / kSides;
					return Vec3{std::cos(angle) * rise / size, -grow / size, std::sin(angle) * rise / size};
				};
				const Color tone = hasStaves && side % 2 == 0 ? shade(color, 0.8) : color; // las tablas de un barril
				const Vec3 a = normal(side);
				const Vec3 b = normal(side + 1);
				triangle({at(side, low), at(side + 1, low), at(side + 1, high)}, {a, b, b}, {tone, tone, tone});
				triangle({at(side, low), at(side + 1, high), at(side, high)}, {a, b, a}, {tone, tone, tone});
			}
		}
	}

	// Una hoja: sale de `base`, sube y se va doblando hacia `turn`.
	void leaf(const Vec3& base, double turn, double reach, double height, double width, const Color& color) {
		constexpr int kParts = 4;
		const Vec3 way = {std::cos(turn), 0, std::sin(turn)};
		const Vec3 side = {-std::sin(turn), 0, std::cos(turn)};
		const auto at = [&](int part, int edge) {
			const double t = static_cast<double>(part) / kParts;
			const double wide = width * std::sin(kPi * (0.15 + 0.85 * t)); // más ancha por el medio, y acaba en punta
			const Vec3 out = way * (reach * t * t);
			// A lo largo de la pared hay más sitio que hacia el pasillo: ahí se abren el doble.
			return base + Vec3{out[0] * 2, height * (1.7 * t - 0.7 * t * t), out[2]} + side * (edge * wide);
		};
		for (int part = 0; part < kParts; ++part) {
			const double low = 0.6 + 0.4 * part / kParts;
			const double high = 0.6 + 0.4 * (part + 1) / kParts;
			quad(at(part, -1), at(part, 1), at(part + 1, 1), at(part + 1, -1), shade(color, low), shade(color, high));
		}
	}

private:
	Vec3 turn(const Vec3& point) const {
		Vec3 turned = m_along * point[0] + m_out * point[2];
		turned[1] += point[1];
		return turned;
	}
	void append(const std::array<double, 3>& numbers) {
		for (const double number : numbers) {
			m_values.push_back(static_cast<float>(number));
		}
	}

	std::vector<float>& m_values;
	float m_light;
	Vec3 m_origin = {0, 0, 0}; // al pie de la pared
	Vec3 m_along = {0, 0, 0};
	Vec3 m_out = {0, 0, 0};
};

void addBarrel(Shape& shape, const Vec3& base, const Color& body, bool isDrum) {
	constexpr double kRadius = 0.07;
	constexpr double kHeight = 0.24;
	const Color hoop = isDrum ? shade(body, 0.65) : Color{0.24, 0.24, 0.27};
	const double belly = isDrum ? 0 : 0.012; // el de madera es más ancho por el medio
	const auto radiusAt = [&](double y) { return kRadius + belly * std::sin(kPi * y / kHeight); };
	std::vector<Shape::Slice> slices;
	const double rings[] = {0, 0.02, 0.06, 0.08, 0.12, 0.16, 0.18, 0.22, kHeight};
	for (int i = 0; i + 1 < static_cast<int>(std::size(rings)); ++i) {
		const bool isHoop = i == 0 || i == 2 || i == 5 || i == 7;
		const double extra = isHoop ? 0.003 : 0;
		slices.push_back({{radiusAt(rings[i]) + extra, rings[i]}, {radiusAt(rings[i + 1]) + extra, rings[i + 1]}, isHoop ? hoop : body});
	}
	// La tapa, algo hundida.
	slices.push_back({{kRadius, kHeight}, {kRadius - 0.008, kHeight - 0.012}, shade(body, 0.6)});
	slices.push_back({{kRadius - 0.008, kHeight - 0.012}, {0, kHeight - 0.012}, shade(body, 0.85)});
	shape.lathe(base, slices, !isDrum);
}

void addBarrels(Shape& shape, int variant, bool isMetal) {
	constexpr Color kWoods[] = {{0.55, 0.34, 0.17}, {0.44, 0.27, 0.15}, {0.62, 0.42, 0.22}};
	constexpr Color kDrums[] = {{0.16, 0.36, 0.7}, {0.75, 0.2, 0.13}, {0.85, 0.62, 0.12}};
	const auto colorOf = [&](int turn) { return (isMetal ? kDrums : kWoods)[(variant + turn) % 3]; };
	// Uno, dos juntos o dos con otro encima.
	const int count = 1 + variant % 3;
	const double side = count == 1 ? 0 : 0.083;
	addBarrel(shape, {-side, 0, 0.086}, colorOf(0), isMetal);
	if (count > 1) {
		addBarrel(shape, {side, 0, 0.086}, colorOf(isMetal ? 0 : 1), isMetal);
	}
	if (count > 2) {
		addBarrel(shape, {0, 0.24, 0.086}, colorOf(isMetal ? 0 : 2), isMetal);
	}
}

void addCrate(Shape& shape, const Vec3& center, double half, double angle, const Color& color) {
	shape.box(center, {half * 0.93, half * 0.93, half * 0.93}, angle, shade(color, 0.62));
	// Las tablas del borde de cada cara, y una en diagonal en la de delante.
	const double thick = half * 0.14;
	const auto turned = [&](double u, double y, double w) {
		return center + Vec3{u * std::cos(angle) - w * std::sin(angle), y, u * std::sin(angle) + w * std::cos(angle)};
	};
	const double edge = half - thick;
	for (const int a : {-1, 1}) {
		for (const int b : {-1, 1}) {
			shape.box(turned(a * edge, 0, b * edge), {thick, half, thick}, angle, color);
			shape.box(turned(0, a * edge, b * edge), {half, thick, thick}, angle, shade(color, 0.93));
			shape.box(turned(a * edge, b * edge, 0), {thick, thick, half}, angle, shade(color, 0.93));
		}
	}
	const double reach = edge * 0.92;
	const double front = half * 0.965;
	shape.quad(
		turned(-reach, -reach - thick * 0.6, front),
		turned(-reach + thick * 1.6, -reach - thick * 0.6, front),
		turned(reach, reach + thick * 0.6, front),
		turned(reach - thick * 1.6, reach + thick * 0.6, front),
		shade(color, 0.85)
	);
}

void addCrates(Shape& shape, int variant, bool isMetal) {
	constexpr Color kWoods[] = {{0.66, 0.47, 0.27}, {0.56, 0.4, 0.24}};
	constexpr Color kMetals[] = {{0.27, 0.5, 0.2}, {0.16, 0.4, 0.66}};
	const auto colorOf = [&](int turn) { return (isMetal ? kMetals : kWoods)[(variant + turn) % 2]; };
	const int count = 1 + variant % 3;
	addCrate(shape, {-0.08, 0.08, 0.085}, 0.08, 0.05, colorOf(0));
	if (count > 1) {
		addCrate(shape, {0.082, 0.062, 0.085}, 0.062, -0.2, colorOf(1));
	}
	if (count > 2) {
		addCrate(shape, {-0.07, 0.215, 0.085}, 0.055, -0.28, colorOf(1));
	}
}

void addPlant(Shape& shape, int variant, Random& random) {
	constexpr Color kPots[] = {{0.72, 0.36, 0.22}, {0.82, 0.82, 0.78}, {0.2, 0.38, 0.52}};
	constexpr Color kLeaves[] = {{0.24, 0.6, 0.2}, {0.42, 0.66, 0.18}};
	const Color pot = kPots[variant % 3];
	const Vec3 base = {0, 0, 0.082};
	shape.lathe(base, {
		{{0.045, 0}, {0.066, 0.1}, pot},
		{{0.073, 0.1}, {0.073, 0.125}, shade(pot, 1.1)},
		{{0.073, 0.125}, {0.064, 0.125}, shade(pot, 0.9)},
		{{0.064, 0.125}, {0.064, 0.11}, shade(pot, 0.5)},
		{{0.064, 0.11}, {0, 0.11}, {0.17, 0.11, 0.07}}, // la tierra
	});
	const Color leaf = kLeaves[variant % 2];
	const bool isTall = variant >= 3; // de hojas largas y rectas, o baja y abierta
	const int count = isTall ? 13 : 18;
	for (int i = 0; i < count; ++i) {
		const double turn = 2 * kPi * (i + 0.6 * random.next()) / count;
		const double reach = isTall ? 0.03 + 0.045 * random.next() : 0.055 + 0.022 * random.next();
		const double height = isTall ? 0.26 + 0.2 * random.next() : 0.1 + 0.14 * random.next();
		shape.leaf(base + Vec3{0, 0.11, 0}, turn, reach, height, isTall ? 0.014 : 0.017, shade(leaf, 0.75 + 0.45 * random.next()));
	}
	if (!isTall && variant > 0) {
		// Unas flores asoman por encima.
		const Color petals = variant == 1 ? Color{0.95, 0.4, 0.5} : Color{0.98, 0.8, 0.25};
		constexpr int kFlowers = 5;
		for (int i = 0; i < kFlowers; ++i) {
			const double turn = 2 * kPi * (i + random.next()) / kFlowers;
			const Vec3 top = base + Vec3{0.06 * std::cos(turn), 0.27 + 0.06 * random.next(), 0.035 * std::sin(turn)};
			shape.box(top, {0.012, 0.012, 0.012}, turn, petals);
		}
	}
}

// Un jarrón grande con una franja pintada.
void addVase(Shape& shape, int variant) {
	constexpr Color kBodies[] = {{0.76, 0.42, 0.24}, {0.86, 0.85, 0.8}, {0.16, 0.42, 0.46}};
	constexpr Color kBands[] = {{0.16, 0.1, 0.08}, {0.15, 0.3, 0.62}, {0.9, 0.7, 0.25}};
	const Color body = kBodies[variant % 3];
	const Color band = kBands[variant % 3];
	const bool isSlim = variant >= 3; // de cuello largo
	const double top = isSlim ? 0.42 : 0.3;
	const double neck = isSlim ? 0.022 : 0.036;
	shape.lathe({0, 0, 0.084}, {
		{{0.042, 0}, {0.036, 0.02}, band},
		{{0.036, 0.02}, {0.062, 0.08}, body},
		{{0.062, 0.08}, {0.076, 0.14}, body},
		{{0.076, 0.14}, {0.077, 0.155}, band},
		{{0.077, 0.155}, {0.075, 0.175}, shade(body, 1.15)},
		{{0.075, 0.175}, {0.07, 0.19}, band},
		{{0.07, 0.19}, {neck, 0.24}, body},
		{{neck, 0.24}, {neck, top - 0.02}, body},
		{{neck, top - 0.02}, {neck + 0.018, top}, band},
		{{neck + 0.018, top}, {neck, top - 0.01}, shade(band, 0.6)},
		{{neck, top - 0.01}, {0, top - 0.02}, {0.02, 0.02, 0.02}}, // el hueco
	});
}

// Una estantería con libros de todos los colores.
void addShelf(Shape& shape, int variant, Random& random) {
	constexpr Color kWoods[] = {{0.5, 0.31, 0.17}, {0.36, 0.21, 0.12}};
	constexpr Color kBooks[] = {{0.7, 0.16, 0.14}, {0.14, 0.32, 0.6}, {0.16, 0.45, 0.26}, {0.82, 0.62, 0.2}, {0.45, 0.2, 0.5}, {0.85, 0.82, 0.72}};
	constexpr double kHalfWidth = 0.19;
	constexpr double kHalfDepth = 0.055;
	constexpr double kBoard = 0.008; // medio grosor de las tablas
	constexpr double kGap = 0.17;	 // entre balda y balda
	const Color wood = kWoods[variant % 2];
	const int rows = 3 + variant % 2;
	const double height = rows * kGap + 2 * kBoard;
	shape.box({0, height / 2, 0.004}, {kHalfWidth, height / 2, 0.003}, 0, shade(wood, 0.4)); // el fondo
	for (const int side : {-1, 1}) {
		shape.box({side * kHalfWidth, height / 2, kHalfDepth}, {kBoard, height / 2, kHalfDepth}, 0, wood);
	}
	for (int row = 0; row <= rows; ++row) {
		const double foot = row * kGap + kBoard;
		shape.box({0, foot, kHalfDepth}, {kHalfWidth, kBoard, kHalfDepth}, 0, shade(wood, 1.1));
		// Los libros, de izquierda a derecha. De vez en cuando falta uno.
		double at = -kHalfWidth + kBoard + 0.004;
		while (row < rows) {
			const double half = 0.009 + 0.008 * random.next();
			if (at + 2 * half > kHalfWidth - kBoard) {
				break;
			}
			if (random.next() > 0.14) {
				const double tall = 0.05 + 0.02 * random.next();
				const Color cover = shade(kBooks[random.below(static_cast<int>(std::size(kBooks)))], 0.7 + 0.4 * random.next());
				shape.box({at + half, foot + kBoard + tall, 0.05}, {half * 0.94, tall, 0.036 + 0.008 * random.next()}, 0, cover);
			}
			at += 2 * half;
		}
	}
}

// Una enredadera: tallos que cuelgan del techo, pegados a la pared, con hojas a los lados.
void addVine(Shape& shape, int variant, Random& random) {
	const Color leaf = variant % 2 == 0 ? Color{0.22, 0.5, 0.16} : Color{0.36, 0.52, 0.14};
	const int count = 4 + variant % 3;
	for (int i = 0; i < count; ++i) {
		const double at = -0.15 + 0.3 * (i + 0.3 + 0.4 * random.next()) / count;
		const double drop = 0.22 + 0.42 * random.next();
		const double out = 0.02 + 0.03 * random.next();
		const double sway = 6 * random.next();
		const auto stem = [&](double y) { return Vec3{at + 0.012 * std::sin(sway + 14 * y), 1 - y, out}; };
		for (double y = 0; y < drop; y += 0.045) {
			const double next = std::min(y + 0.045, drop);
			const Vec3 half = {0.003, 0, 0};
			shape.quad(stem(next) - half, stem(next) + half, stem(y) + half, stem(y) - half, shade(leaf, 0.55));
			const double side = random.next() < 0.5 ? 1 : -1;
			const double size = 0.028 + 0.016 * random.next();
			const Vec3 tip = stem(y) + Vec3{side * size, -0.6 * size, 0.012};
			const Vec3 wide = Vec3{side * 0.35, 0.5, 0} * size;
			const Vec3 middle = stem(y) + Vec3{side * size * 0.5, -0.3 * size, 0.01};
			const Color tone = shade(leaf, 0.75 + 0.5 * random.next());
			shape.quad(stem(y), middle - wide * 0.6, tip, middle + wide * 0.6, shade(tone, 0.8), tone);
		}
	}
}

// Un cuadro. Lo de dentro se dibuja con manchas de color, en un lienzo que va de -1 a 1.
void addPicture(Shape& shape, int variant) {
	constexpr Color kFrames[kFrameCount] = {{0.8, 0.6, 0.22}, {0.34, 0.2, 0.11}, {0.13, 0.13, 0.15}};
	const int image = variant % kPictureCount;
	const bool isTall = image == 3 || image == 4;
	const double width = isTall ? 0.125 : 0.18;
	const double height = isTall ? 0.165 : 0.13;
	constexpr double kMiddle = 0.52; // por debajo de donde pasan las tuberías
	constexpr double kBorder = 0.018;
	const Color frame = kFrames[(image + variant / kPictureCount) % kFrameCount];
	for (const int side : {-1, 1}) {
		shape.box({side * (width + kBorder), kMiddle, 0.013}, {kBorder, height + 2 * kBorder, 0.013}, 0, frame);
		shape.box({0, kMiddle + side * (height + kBorder), 0.013}, {width, kBorder, 0.011}, 0, shade(frame, 0.88));
	}

	double layer = 0.004; // cada mancha va un poco por delante de la anterior
	using Point = std::array<double, 2>;
	const auto place = [&](const Point& point) { return Vec3{point[0] * width, kMiddle + point[1] * height, layer}; };
	const auto patch = [&](const Point& a, const Point& b, const Point& c, const Point& d, const Color& low, const Color& high) {
		shape.quad(place(a), place(b), place(c), place(d), low, high);
		layer += 0.0009;
	};
	const auto block = [&](double left, double bottom, double right, double top, const Color& low, const Color& high) {
		patch({left, bottom}, {right, bottom}, {right, top}, {left, top}, low, high);
	};
	const auto disc = [&](double x, double y, double radius, const Color& color) {
		constexpr int kSides = 14;
		const double stretch = height / width; // para que salga redondo
		const auto rim = [&](int side) {
			const double angle = 2 * kPi * side / kSides;
			return Point{x + radius * stretch * std::cos(angle), y + radius * std::sin(angle)};
		};
		for (int side = 0; side < kSides; side += 2) {
			shape.quad(place({x, y}), place(rim(side)), place(rim(side + 1)), place(rim(side + 2)), color);
		}
		layer += 0.0009;
	};
	// Un triángulo: dos de las cuatro esquinas, juntas.
	const auto peak = [&](double left, double right, double foot, double x, double top, const Color& low, const Color& high) {
		patch({left, foot}, {right, foot}, {x, top}, {x, top}, low, high);
	};

	switch (image) {
	case 0: // montañas al atardecer
		block(-1, -1, 1, 1, {0.98, 0.7, 0.35}, {0.35, 0.3, 0.6});
		disc(0.35, 0.15, 0.24, {1, 0.93, 0.6});
		peak(-1, 0.35, -0.5, -0.4, 0.55, {0.36, 0.28, 0.45}, {0.55, 0.42, 0.6});
		peak(-0.2, 1, -0.5, 0.5, 0.3, {0.25, 0.2, 0.36}, {0.42, 0.33, 0.5});
		block(-1, -1, 1, -0.45, {0.1, 0.2, 0.14}, {0.2, 0.34, 0.2});
		break;
	case 1: // un barco en el mar
		block(-1, -0.25, 1, 1, {0.8, 0.9, 0.95}, {0.35, 0.62, 0.9});
		block(-1, -1, 1, -0.25, {0.05, 0.2, 0.4}, {0.15, 0.45, 0.65});
		patch({-0.35, -0.5}, {0.3, -0.5}, {0.48, -0.22}, {-0.5, -0.22}, {0.45, 0.16, 0.1}, {0.6, 0.24, 0.14});
		block(-0.03, -0.22, 0.03, 0.72, {0.25, 0.16, 0.1}, {0.25, 0.16, 0.1});
		peak(0.05, 0.42, -0.12, 0.05, 0.68, {0.98, 0.96, 0.9}, {0.98, 0.96, 0.9});
		peak(-0.4, -0.05, -0.12, -0.05, 0.55, {0.9, 0.3, 0.22}, {0.95, 0.4, 0.3});
		break;
	case 2: // la luna sobre la ciudad
		block(-1, -1, 1, 1, {0.2, 0.2, 0.45}, {0.03, 0.04, 0.14});
		disc(-0.5, 0.5, 0.26, {0.96, 0.95, 0.82});
		disc(-0.4, 0.58, 0.21, {0.05, 0.06, 0.18});
		for (const auto& [left, top] : {Point{-1, -0.1}, {-0.6, 0.15}, {-0.25, -0.3}, {0.05, 0.42}, {0.42, -0.05}, {0.72, 0.2}}) {
			block(left, -1, left + 0.3, top, {0.02, 0.02, 0.05}, {0.06, 0.06, 0.12});
			for (double y = -0.8; y < top - 0.15; y += 0.28) {
				block(left + 0.07, y, left + 0.13, y + 0.11, {1, 0.85, 0.4}, {1, 0.85, 0.4});
				block(left + 0.18, y, left + 0.24, y + 0.11, {0.7, 0.55, 0.25}, {0.7, 0.55, 0.25});
			}
		}
		break;
	case 3: // un retrato
		block(-1, -1, 1, 1, {0.16, 0.2, 0.15}, {0.32, 0.38, 0.28});
		patch({-0.85, -1}, {0.85, -1}, {0.45, -0.3}, {-0.45, -0.3}, {0.3, 0.06, 0.08}, {0.5, 0.1, 0.12});
		block(-0.15, -0.4, 0.15, -0.1, {0.78, 0.58, 0.44}, {0.7, 0.5, 0.38});
		disc(0, 0.3, 0.46, {0.2, 0.11, 0.06});
		disc(0, 0.18, 0.38, {0.88, 0.68, 0.53});
		for (const int side : {-1, 1}) {
			disc(side * 0.2, 0.24, 0.05, {0.1, 0.07, 0.05});
		}
		block(-0.14, -0.05, 0.14, -0.01, {0.6, 0.2, 0.18}, {0.6, 0.2, 0.18});
		break;
	case 4: // un jarrón con flores
		block(-1, -1, 1, 1, {0.85, 0.75, 0.55}, {0.95, 0.9, 0.75});
		block(-1, -1, 1, -0.62, {0.4, 0.24, 0.14}, {0.5, 0.32, 0.18});
		for (const double x : {-0.45, -0.05, 0.4}) {
			patch({-0.03, -0.2}, {0.03, -0.2}, {x + 0.03, 0.4}, {x - 0.03, 0.4}, {0.2, 0.42, 0.16}, {0.3, 0.55, 0.2});
		}
		patch({-0.22, -0.8}, {0.22, -0.8}, {0.34, -0.15}, {-0.34, -0.15}, {0.12, 0.3, 0.5}, {0.25, 0.5, 0.7});
		disc(-0.45, 0.42, 0.23, {0.88, 0.25, 0.25});
		disc(-0.45, 0.42, 0.08, {0.98, 0.85, 0.3});
		disc(-0.05, 0.62, 0.25, {0.95, 0.6, 0.15});
		disc(-0.05, 0.62, 0.09, {0.45, 0.2, 0.1});
		disc(0.42, 0.38, 0.21, {0.6, 0.35, 0.8});
		disc(0.42, 0.38, 0.07, {0.98, 0.85, 0.3});
		break;
	case 5: // bloques de colores
		block(-1, -1, 1, 1, {0.05, 0.05, 0.06}, {0.05, 0.05, 0.06});
		block(-0.96, -0.1, 0.1, 0.94, {0.85, 0.12, 0.1}, {0.85, 0.12, 0.1});
		block(0.17, 0.35, 0.96, 0.94, {0.94, 0.93, 0.88}, {0.94, 0.93, 0.88});
		block(0.17, -0.45, 0.96, 0.26, {0.98, 0.82, 0.15}, {0.98, 0.82, 0.15});
		block(-0.96, -0.94, -0.45, -0.19, {0.12, 0.25, 0.65}, {0.12, 0.25, 0.65});
		block(-0.38, -0.94, 0.1, -0.19, {0.94, 0.93, 0.88}, {0.94, 0.93, 0.88});
		block(0.17, -0.94, 0.96, -0.54, {0.94, 0.93, 0.88}, {0.94, 0.93, 0.88});
		break;
	case 6: { // un cubo: el propio laberinto
		block(-1, -1, 1, 1, {0.03, 0.04, 0.09}, {0.06, 0.08, 0.18});
		const Point middle = {0, 0.02};
		const Point ring[] = {{0, 0.86}, {0.52, 0.44}, {0.52, -0.4}, {0, -0.82}, {-0.52, -0.4}, {-0.52, 0.44}};
		patch(middle, ring[1], ring[0], ring[5], {0.25, 0.62, 1}, {0.4, 0.75, 1});
		patch(ring[3], ring[2], ring[1], middle, {0.8, 0.5, 0.12}, {1, 0.72, 0.25});
		patch(ring[4], ring[3], middle, ring[5], {0.65, 0.18, 0.4}, {1, 0.36, 0.62});
		break;
	}
	default: // un vigilante
		block(-1, -1, 1, 1, {0.1, 0.02, 0.03}, {0.02, 0.01, 0.02});
		disc(0, 0, 0.8, {0.28, 0.04, 0.04});
		disc(0, 0, 0.7, {0.1, 0.015, 0.02});
		peak(-0.32, 0.32, 0, 0, 0.55, {0.8, 0.12, 0.08}, {1, 0.4, 0.3});
		peak(-0.32, 0.32, 0, 0, -0.55, {0.6, 0.08, 0.06}, {0.35, 0.03, 0.03});
		break;
	}
}

} // namespace

std::vector<float> buildProps(const Blueprint& plan) {
	std::vector<float> values;
	for (const Prop& prop : propsOf(plan)) {
		Shape shape(values, prop, plan.layout, brightnessOf(plan.lights[prop.cell]));
		const bool isMetal = plan.materials[prop.cell] == Material::Metal; // bidones en vez de barriles, y cajas de chapa
		Random random("objeto:" + std::to_string(prop.cell) + ":" + std::to_string(prop.variant)); // las hojas, distintas en cada uno
		switch (prop.kind) {
		case PropKind::Barrel:
			addBarrels(shape, prop.variant, isMetal);
			break;
		case PropKind::Crate:
			addCrates(shape, prop.variant, isMetal);
			break;
		case PropKind::Plant:
			addPlant(shape, prop.variant, random);
			break;
		case PropKind::Vine:
			addVine(shape, prop.variant, random);
			break;
		case PropKind::Vase:
			addVase(shape, prop.variant);
			break;
		case PropKind::Shelf:
			addShelf(shape, prop.variant, random);
			break;
		case PropKind::Picture:
			addPicture(shape, prop.variant);
			break;
		}
	}
	return values;
}

} // namespace meshmaze
