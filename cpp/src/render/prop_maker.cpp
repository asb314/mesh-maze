#include "render/prop_maker.h"

#include "core/fountain.h"
#include "core/outdoors.h"
#include "core/random.h"
#include "core/window.h"
#include "render/ceiling_maker.h"
#include "render/outdoor_props.h"
#include "render/shape.h"
#include "render/sign_maker.h"
#include "render/room_props.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <numbers>
#include <string>

namespace meshmaze {

namespace {

constexpr double kPi = std::numbers::pi;
constexpr float kOwnLight = 2; // en vez de la luz de la celda: la superficie brilla sola (ver shaders.h)

// Los objetos no llegan a tocar la pared, el suelo ni el techo: a ras, su cara de detrás asomaría por el otro lado.
constexpr double kPropGap = 0.002;

// Lo que sube un objeto con el suelo de su celda. Los más altos, un escalón como mucho: hasta el techo no queda más. Lo que cuelga de una pared,
// nada, y lo que cuelga del techo baja con él.
double raiseUnder(const Maze& maze, const Prop& prop) {
	switch (prop.kind) {
	case PropKind::Picture:
	case PropKind::Mirror:
	case PropKind::Banner:
	case PropKind::Curtain:
	case PropKind::Sconce:
	case PropKind::Outlet:
	case PropKind::Prow:
	case PropKind::Sails:
		return 0;
	case PropKind::Lamp:
	case PropKind::Vine:
		return -maze.dropAt(prop.cell) * kRaiseStep;
	case PropKind::Shelf:
	case PropKind::Cabinet:
	case PropKind::Cooker:
	case PropKind::Rack:
	case PropKind::SuitOfArmor:
	case PropKind::Statue:
	case PropKind::Tree:
		return std::min(kRaiseStep, maze.raiseOf(prop.cell));
	case PropKind::Barrier:
		return maze.railBase(prop.cell, prop.wall) - maze.cellOf(prop.cell)[1];
	default:
		return maze.raiseOf(prop.cell);
	}
}

// Los ejes de un objeto: a lo largo de la pared, hacia arriba y lo que se separa de ella. Así cada uno se describe una
// vez y vale para las cuatro paredes.
Frame frameOf(const Maze& maze, const Prop& prop) {
	const int axis = axisOf(prop.wall);
	const Cell cell = maze.cellOf(prop.cell);
	Frame frame;
	if (axis == 1) { // en el techo o en el suelo: en medio de la celda, contando la altura desde el suelo
		frame.origin = {cell[0] + 0.5, cell[1] + raiseUnder(maze, prop) - signOf(prop.wall) * kPropGap, cell[2] + 0.5};
		return frame;
	}
	const int side = isOutward(prop.kind) ? 1 : -1; // hacia fuera de su celda o hacia dentro
	frame.along = {axis == 0 ? 0.0 : 1.0, 0, axis == 0 ? 1.0 : 0.0};
	frame.out = {0, 0, 0};
	frame.out[axis] = side * signOf(prop.wall);
	frame.origin = centerOf(cell);
	frame.origin[1] = cell[1] + raiseUnder(maze, prop) + (prop.kind == PropKind::Vine ? -kPropGap : kPropGap); // la enredadera cuelga del techo
	frame.origin[axis] += fillsCell(prop.kind) ? 0 : signOf(prop.wall) * (0.5 + (prop.kind == PropKind::Barrier ? 0 : side * kPropGap)); // los grandes, en medio
	frame.origin = frame.origin + frame.along * placeAlong(maze, prop);
	if (maze.isBentWall(prop.cell, prop.wall)) { // se gira con su pared
		frame.along = maze.lineOf(prop.cell, prop.wall).way();
		frame.out = Vec3{frame.along[2], 0, -frame.along[0]} * (axis == 0 ? frame.out[0] : -frame.out[2]);
		frame.origin = maze.pointOnWall(prop.cell, prop.wall, placeAlong(maze, prop), frame.origin[1] - cell[1], kPropGap);
	}
	return frame;
}

// Una hoja: sale de `base`, sube y se va doblando hacia `turn`.
void addLeaf(Shape& shape, const Vec3& base, double turn, double reach, double height, double width, const Color& color) {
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
		shape.quad(at(part, -1), at(part, 1), at(part + 1, 1), at(part + 1, -1), shade(color, low), shade(color, high));
	}
}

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
	addCrate(shape, {-0.08, 0.08, 0.083}, 0.08, 0.05, colorOf(0));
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
		addLeaf(shape, base + Vec3{0, 0.11, 0}, turn, reach, height, isTall ? 0.014 : 0.017, shade(leaf, 0.75 + 0.45 * random.next()));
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
constexpr Color kVases[] = {{0.76, 0.42, 0.24}, {0.86, 0.85, 0.8}, {0.16, 0.42, 0.46}};

void addVase(Shape& shape, int variant) {
	constexpr Color kBands[] = {{0.16, 0.1, 0.08}, {0.15, 0.3, 0.62}, {0.9, 0.7, 0.25}};
	const Color body = kVases[variant % 3];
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

// Una cama, a lo largo de la pared: de hospital, con barrotes y ruedas, o de madera.
void addBed(Shape& shape, int variant) {
	constexpr Color kBlankets[] = {{0.55, 0.72, 0.68}, {0.8, 0.82, 0.86}, {0.36, 0.5, 0.68}, {0.6, 0.18, 0.16}, {0.2, 0.32, 0.2}, {0.62, 0.5, 0.32}};
	constexpr Color kSheet = {0.88, 0.88, 0.85};
	constexpr double kHalfLong = 0.2;
	constexpr double kHalfWide = 0.078;
	constexpr double kMiddle = 0.084; // lo que se aparta de la pared
	constexpr double kFrame = 0.09;	  // a qué altura va el somier
	const bool isHospital = variant < 3;
	const Color frame = isHospital ? Color{0.78, 0.8, 0.82} : Color{0.42, 0.26, 0.14};
	shape.box({0, kFrame, kMiddle}, {kHalfLong, 0.012, kHalfWide}, 0, shade(frame, 0.8));
	shape.box({0, kFrame + 0.03, kMiddle}, {kHalfLong - 0.008, 0.02, kHalfWide - 0.004}, 0, kSheet); // el colchón
	shape.box({0.05, kFrame + 0.036, kMiddle}, {0.142, 0.019, kHalfWide}, 0, kBlankets[variant % 6]);
	shape.box({-0.085, kFrame + 0.054, kMiddle}, {0.018, 0.005, kHalfWide}, 0, kSheet); // el embozo
	shape.box({-0.148, kFrame + 0.06, kMiddle}, {0.034, 0.014, 0.055}, 0, shade(kSheet, 1.08));
	for (const int end : {-1, 1}) {
		const double top = end < 0 ? 0.23 : 0.17; // la cabecera es más alta
		for (const int side : {-1, 1}) {
			shape.box({end * kHalfLong, top / 2, kMiddle + side * 0.07}, {0.007, top / 2, 0.007}, 0, frame);
			if (isHospital) {
				shape.ball({end * kHalfLong, 0.012, kMiddle + side * 0.07}, {0.014, 0.012, 0.008}, {0.12, 0.12, 0.13});
			}
		}
		if (isHospital) {
			shape.box({end * kHalfLong, top, kMiddle}, {0.007, 0.007, 0.077}, 0, frame);
			for (const double across : {-0.035, 0.0, 0.035}) {
				shape.box({end * kHalfLong, (kFrame + top) / 2, kMiddle + across}, {0.004, (top - kFrame) / 2, 0.004}, 0, frame);
			}
		} else {
			shape.box({end * kHalfLong, (kFrame + top) / 2, kMiddle}, {0.006, (top - kFrame) / 2, 0.066}, 0, shade(frame, 1.15));
		}
	}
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

// El marco de un espejo, con una tabla detrás. El cristal va aparte (render/reflection.h): aquí solo se dejaría ver roto.
void addMirror(Shape& shape, int variant) {
	const MirrorShape glass = mirrorShapeOf(variant);
	const bool isSecond = variant >= kMirrorShapes && variant != kWallMirror;
	constexpr Color kFronts[] = {{0.72, 0.53, 0.22}, {0.36, 0.2, 0.1}, {0.62, 0.65, 0.7}}; // dorado, de madera y de plata
	const Color frame = kFronts[(variant % kMirrorShapes + (isSecond ? 1 : 0)) % 3];
	constexpr Color kBack = {0.13, 0.1, 0.08};
	constexpr double kBorder = 0.016;
	constexpr double kDeep = 0.014; // la mitad del grosor del marco
	const double width = glass.halfWidth;
	const double height = glass.halfHeight;
	if (!glass.isOval) {
		shape.quad({-width, glass.middle - height, 0.002}, {width, glass.middle - height, 0.002}, {width, glass.middle + height, 0.002}, {-width, glass.middle + height, 0.002}, kBack);
		for (const int side : {-1, 1}) {
			shape.box({side * (width + kBorder), glass.middle, kDeep}, {kBorder, height + 2 * kBorder, kDeep}, 0, frame);
			shape.box({0, glass.middle + side * (height + kBorder), kDeep}, {width, kBorder, kDeep * 0.9}, 0, shade(frame, 0.88));
		}
		if (isSecond) { // un remate arriba
			shape.ball({0, glass.middle + height + 2 * kBorder, kDeep}, {0.05, 0.026, kDeep}, shade(frame, 1.1));
		}
		return;
	}
	// El ovalado: un aro de sección redondeada, con sus dos caras inclinadas.
	constexpr int kSides = 36;
	const auto rim = [&](int side, double beyond, double out) {
		const double angle = 2 * kPi * side / kSides;
		return Vec3{(width + beyond) * std::cos(angle), glass.middle + (height + beyond) * std::sin(angle), out};
	};
	for (int side = 0; side < kSides; ++side) {
		const auto strip = [&](double from, double fromOut, double to, double toOut, const Color& color) {
			shape.quad(rim(side, from, fromOut), rim(side + 1, from, fromOut), rim(side + 1, to, toOut), rim(side, to, toOut), color);
		};
		strip(-0.004, 0.006, 0.012, 2 * kDeep, shade(frame, 0.8));
		strip(0.012, 2 * kDeep, 0.03, 0.002, frame);
		shape.quad({0, glass.middle, 0.002}, {0, glass.middle, 0.002}, rim(side, 0, 0.002), rim(side + 1, 0, 0.002), kBack);
	}
	if (isSecond) {
		for (int side = 0; side < kSides; side += 3) { // con cuentas alrededor
			shape.ball(rim(side, 0.016, 2 * kDeep - 0.004), {0.011, 0.011, 0.008}, shade(frame, 1.15));
		}
	}
}

// Una alcantarilla en el suelo: una tapa redonda de hierro o una rejilla.
void addDrain(Shape& shape, int variant) {
	constexpr Color kIrons[] = {{0.36, 0.38, 0.4}, {0.45, 0.3, 0.2}, {0.3, 0.38, 0.32}};
	constexpr Color kHole = {0.02, 0.025, 0.02};
	const Color iron = kIrons[variant % 3];
	if (variant >= 3) {
		constexpr double kHalf = 0.15;
		constexpr double kBorder = 0.014;
		shape.quad({-kHalf, 0.003, kHalf}, {kHalf, 0.003, kHalf}, {kHalf, 0.003, -kHalf}, {-kHalf, 0.003, -kHalf}, kHole);
		for (const int side : {-1, 1}) {
			shape.box({0, 0.006, side * kHalf}, {kHalf + kBorder, 0.006, kBorder}, 0, shade(iron, 0.8));
			shape.box({side * kHalf, 0.006, 0}, {kBorder, 0.006, kHalf}, 0, shade(iron, 0.8));
		}
		constexpr int kBars = 6;
		for (int i = 0; i < kBars; ++i) {
			shape.box({-kHalf + 2 * kHalf * (i + 0.5) / kBars, 0.005, 0}, {0.009, 0.005, kHalf}, 0, iron);
		}
		return;
	}
	constexpr double kRadius = 0.15;
	shape.lathe({0, 0, 0}, {
		{{kRadius + 0.02, 0}, {kRadius + 0.016, 0.008}, shade(iron, 0.7)},
		{{kRadius + 0.016, 0.008}, {kRadius, 0.008}, shade(iron, 0.7)},
		{{kRadius, 0.004}, {kRadius - 0.008, 0.004}, kHole}, // la junta
		{{kRadius - 0.008, 0.007}, {0, 0.007}, shade(iron, 0.75)},
	}, false, 24);
	for (const auto& [reach, count] : {std::pair{0.115, 12}, {0.065, 8}}) {
		for (int i = 0; i < count; ++i) {
			const double angle = 2 * kPi * i / count;
			shape.box({reach * std::cos(angle), 0.009, reach * std::sin(angle)}, {0.016, 0.003, 0.007}, angle, iron);
		}
	}
	for (const int side : {-1, 1}) {
		shape.box({side * 0.09, 0.0085, 0}, {0.008, 0.002, 0.012}, 0, kHole); // por donde se levanta
	}
}

// Un desagüe: la boca de una tubería, a veces con barrotes, de la que cae algo que mejor no pisar.
void addOutlet(Shape& shape, int variant) {
	constexpr Color kPipe = {0.5, 0.5, 0.47};
	constexpr Color kSlimes[] = {{0.3, 0.42, 0.1}, {0.16, 0.34, 0.4}};
	constexpr int kSides = 18;
	constexpr double kMiddle = 0.24;
	constexpr double kOuter = 0.135;
	constexpr double kInner = 0.108;
	constexpr double kLength = 0.1;
	const auto rim = [&](int side, double radius, double out) {
		const double angle = 2 * kPi * side / kSides;
		return Vec3{radius * std::cos(angle), kMiddle + radius * std::sin(angle), out};
	};
	for (int side = 0; side < kSides; ++side) {
		const auto strip = [&](double fromRadius, double fromOut, double toRadius, double toOut, const Color& color) {
			shape.quad(rim(side, fromRadius, fromOut), rim(side + 1, fromRadius, fromOut), rim(side + 1, toRadius, toOut), rim(side, toRadius, toOut), color);
		};
		strip(kOuter, 0, kOuter, kLength, shade(kPipe, 0.8));
		strip(kOuter + 0.012, kLength - 0.03, kOuter + 0.012, kLength, kPipe); // el reborde
		strip(kOuter + 0.012, kLength - 0.03, kOuter, kLength - 0.03, kPipe);
		strip(kOuter + 0.012, kLength, kInner, kLength, shade(kPipe, 1.15));
		strip(kInner, kLength, kInner, 0.004, shade(kPipe, 0.25));
		strip(kInner, 0.004, 0, 0.004, {0.012, 0.014, 0.012});
	}
	if (variant < 3) {
		for (const double x : {-0.054, 0.0, 0.054}) {
			const double half = std::sqrt(kInner * kInner - x * x);
			shape.box({x, kMiddle, kLength - 0.014}, {0.007, half, 0.007}, 0, {0.24, 0.17, 0.12});
		}
	}
	if (variant % 3 == 2) {
		return; // seco
	}
	const Color slime = kSlimes[variant % 3];
	const double lip = kMiddle - kInner + 0.004;
	shape.quad({-0.04, lip, 0.01}, {0.04, lip, 0.01}, {0.032, lip, kLength + 0.006}, {-0.032, lip, kLength + 0.006}, shade(slime, 0.6), slime);
	shape.quad({-0.02, 0, 0.118}, {0.026, 0, 0.118}, {0.032, lip, kLength + 0.006}, {-0.032, lip, kLength + 0.006}, shade(slime, 1.2), slime);
	// El charco.
	const auto edge = [&](int side) {
		const double angle = 2 * kPi * side / kSides;
		return Vec3{(0.15 + 0.02 * std::sin(3 * angle)) * std::cos(angle), 0.003, 0.09 + 0.072 * std::sin(angle)};
	};
	for (int side = 0; side < kSides; side += 2) {
		shape.quad({0, 0.003, 0.09}, edge(side + 2), edge(side + 1), edge(side), shade(slime, 1.1), slime);
	}
}

// Una fuente: una losa con una cabeza de león, que echa el agua, y debajo medio pilón con su pie. Las hay de tres piedras.
void addFountain(Shape& shape, int variant) {
	constexpr Color kStones[] = {{0.74, 0.65, 0.5}, {0.5, 0.54, 0.58}, {0.73, 0.72, 0.68}};
	constexpr Color kWater = {0.3, 0.56, 0.7};
	constexpr Color kDark = {0.06, 0.06, 0.07};
	const Color stone = kStones[variant % 3];
	shape.box({0, 0.34, 0.01}, {0.17, 0.34, 0.01}, 0, shade(stone, 0.8));
	shape.ball({0, 0.68, 0.006}, {0.17, 0.1, 0.016}, shade(stone, 0.8));
	for (const int side : {-1, 1}) {
		shape.box({side * 0.18, 0.33, 0.018}, {0.022, 0.33, 0.018}, 0, stone);
		shape.box({side * 0.18, 0.674, 0.021}, {0.03, 0.014, 0.021}, 0, shade(stone, 1.1));
	}
	// El león: la melena, la cara, el morro, los ojos y la boca.
	constexpr double kFace = 0.565;
	constexpr int kCurls = 11;
	for (int curl = 0; curl < kCurls; ++curl) {
		const double angle = 2 * kPi * (curl + 0.5) / kCurls;
		shape.ball({0.064 * std::cos(angle), kFace + 0.064 * std::sin(angle), 0.028}, {0.026, 0.026, 0.016}, shade(stone, 0.72));
	}
	shape.ball({0, kFace, 0.036}, {0.052, 0.056, 0.03}, stone);
	shape.ball({0, kFace - 0.022, 0.062}, {0.027, 0.02, 0.016}, shade(stone, 1.12));
	for (const int side : {-1, 1}) {
		shape.ball({side * 0.021, kFace + 0.014, 0.062}, {0.0075, 0.006, 0.005}, kDark);
	}
	shape.ball({0, kFountainMouth[1], 0.066}, {0.015, 0.011, 0.012}, kDark);
	// El pilón: media figura de torno, para que no salga por el otro lado de la pared.
	const auto turn = [&](double fromRadius, double fromHeight, double toRadius, double toHeight, const Color& color) {
		constexpr int kSides = 12;
		const auto at = [&](int side, double radius, double height) {
			const double angle = kPi * side / kSides;
			return Vec3{radius * std::cos(angle), height, radius * std::sin(angle)};
		};
		for (int side = 0; side < kSides; ++side) {
			shape.quad(at(side + 1, fromRadius, fromHeight), at(side, fromRadius, fromHeight), at(side, toRadius, toHeight), at(side + 1, toRadius, toHeight), color);
		}
	};
	constexpr double kBrim = 0.355;
	turn(0.1, 0, 0.1, 0.035, shade(stone, 0.85));
	turn(0.1, 0.035, 0.055, 0.05, shade(stone, 0.95));
	turn(0.055, 0.05, 0.045, 0.19, shade(stone, 0.8));
	turn(0.045, 0.19, 0.125, 0.25, shade(stone, 0.7));
	turn(0.125, 0.25, 0.155, 0.325, stone);
	turn(0.167, 0.325, 0.167, kBrim, shade(stone, 1.05));
	turn(0.155, 0.325, 0.167, 0.325, shade(stone, 0.6));
	turn(0.167, kBrim, 0.145, kBrim, shade(stone, 1.15));
	turn(0.145, kBrim, 0.145, kFountainWater[1], shade(stone, 0.6));
	turn(0.145, kFountainWater[1], 0, kFountainWater[1], kWater);
	// El chorro. Las gotas que caen por él son cosa de cada instante (view/scene_builder.cpp).
	constexpr int kParts = 5;
	const auto fall = [&](int part, int side) {
		const double t = static_cast<double>(part) / kParts;
		const double wide = 0.013 - 0.004 * t;
		return Vec3{side * wide, kFountainMouth[1] + (kFountainWater[1] - kFountainMouth[1]) * t * t, kFountainMouth[2] + (kFountainWater[2] - kFountainMouth[2]) * t};
	};
	for (int part = 0; part < kParts; ++part) {
		shape.quad(fall(part + 1, -1), fall(part + 1, 1), fall(part, 1), fall(part, -1), shade(kWater, 1.5), shade(kWater, 1.3));
	}
}

// Una lámpara tiene dos partes: el armazón, y el cristal, que si está encendida brilla solo.
constexpr Color kGlassOff = {0.4, 0.42, 0.44};

// Las del techo: un globo, una pantalla de chapa o un fluorescente.
void addLamp(Shape& body, Shape& glass, int model, bool isOn) {
	const Color light = isOn ? Color{1, 0.84, 0.52} : kGlassOff;
	if (model == 0) {
		constexpr Color kBrass = {0.62, 0.47, 0.22};
		body.lathe({0, 0, 0}, {{{0.07, 0.975}, {0.075, 1}, kBrass}, {{0, 0.975}, {0.07, 0.975}, kBrass}});
		glass.ball({0, 0.95, 0}, {0.062, 0.045, 0.062}, light);
	} else if (model == 1) {
		constexpr Color kEnamel = {0.16, 0.36, 0.28};
		body.lathe({0, 0, 0}, {
			{{0.112, 0.905}, {0.034, 0.965}, kEnamel},
			{{0.034, 0.965}, {0.02, 1}, shade(kEnamel, 0.8)},
		}, false, 20);
		(isOn ? glass : body).lathe({0, 0, 0}, {{{0.106, 0.906}, {0.03, 0.962}, isOn ? Color{0.95, 0.72, 0.4} : Color{0.7, 0.7, 0.66}}}, false, 20);
		glass.ball({0, 0.924, 0}, {0.03, 0.03, 0.03}, light);
	} else {
		body.box({0, 0.985, 0}, {0.21, 0.015, 0.05}, 0, {0.72, 0.74, 0.74});
		for (const int side : {-1, 1}) {
			body.box({side * 0.195, 0.955, 0}, {0.008, 0.017, 0.036}, 0, {0.55, 0.57, 0.58});
			glass.box({0, 0.953, side * 0.021}, {0.186, 0.01, 0.01}, 0, isOn ? Color{0.8, 0.92, 1} : kGlassOff);
		}
	}
}

// Los de la pared: una tulipa, un farol o un foco con rejilla.
void addSconce(Shape& body, Shape& glass, int model, bool isOn) {
	const Color light = isOn ? Color{1, 0.8, 0.45} : kGlassOff;
	const double y = kSconceHeight;
	if (model == 0) {
		constexpr Color kBrass = {0.7, 0.52, 0.24};
		body.box({0, y - 0.03, 0.007}, {0.024, 0.062, 0.007}, 0, kBrass);
		body.box({0, y - 0.055, 0.045}, {0.008, 0.008, 0.04}, 0, shade(kBrass, 0.85));
		body.lathe({0, y, 0.088}, {{{0.012, -0.07}, {0.024, -0.04}, kBrass}});
		glass.lathe({0, y, 0.088}, {
			{{0.024, -0.04}, {0.05, 0.01}, shade(light, 0.95)},
			{{0.05, 0.01}, {0.066, 0.055}, light},
			{{0.066, 0.055}, {0, 0.02}, shade(light, isOn ? 1 : 0.7)},
		});
	} else if (model == 1) {
		constexpr Color kIron = {0.17, 0.17, 0.19};
		constexpr double kOut = 0.085;
		body.box({0, y + 0.02, 0.006}, {0.028, 0.075, 0.006}, 0, kIron);
		body.box({0, y + 0.075, 0.045}, {0.007, 0.007, 0.045}, 0, kIron);
		body.lathe({0, y, kOut}, {{{0.062, 0.05}, {0.012, 0.085}, kIron}, {{0, 0.05}, {0.062, 0.05}, kIron}}, false, 4);
		body.box({0, y - 0.062, kOut}, {0.044, 0.007, 0.044}, 0, kIron);
		for (const int a : {-1, 1}) {
			for (const int b : {-1, 1}) {
				body.box({a * 0.038, y - 0.006, kOut + b * 0.038}, {0.005, 0.056, 0.005}, 0, kIron);
			}
		}
		glass.box({0, y - 0.006, kOut}, {0.033, 0.054, 0.033}, 0, light);
	} else {
		constexpr Color kSteel = {0.45, 0.48, 0.5};
		body.ball({0, y, 0.021}, {0.098, 0.07, 0.02}, shade(kSteel, 0.75));
		glass.ball({0, y, 0.032}, {0.076, 0.05, 0.03}, light);
		for (const double x : {-0.036, 0.0, 0.036}) {
			body.box({x, y, 0.066}, {0.004, 0.052, 0.004}, 0, kSteel);
			for (const int side : {-1, 1}) {
				body.box({x, y + side * 0.052, 0.036}, {0.004, 0.004, 0.034}, 0, kSteel);
			}
		}
		body.box({0, y, 0.068}, {0.08, 0.004, 0.004}, 0, kSteel);
		for (const int side : {-1, 1}) {
			body.box({side * 0.08, y, 0.036}, {0.004, 0.004, 0.034}, 0, kSteel);
		}
	}
}

// La mitad de un marco: la que asoma por una de las caras de la pared. Con vidrio lleva también travesaños, arriba, para que
// no tapen lo que se mira de frente.
void addWindow(Shape& shape, Material material, bool hasGlass) {
	const auto colorOf = [&]() -> Color {
		switch (material) {
		case Material::Brick:
			return {0.78, 0.74, 0.66};
		case Material::Stone:
			return {0.5, 0.5, 0.52};
		case Material::Metal:
			return {0.4, 0.45, 0.52};
		case Material::Wood:
			return {0.46, 0.29, 0.15};
		case Material::Tile:
			return {0.86, 0.88, 0.86};
		case Material::Castle:
		case Material::Field:
		case Material::OpenAir:
			return {0.6, 0.55, 0.46};
		default:
			return {0.8, 0.82, 0.88};
		}
	};
	constexpr double kDepth = 0.045;
	constexpr double kHalfWidth = (kWindowTo - kWindowFrom) / 2;
	constexpr double kHalfHeight = (kWindowHigh - kWindowLow) / 2;
	constexpr double kMiddle = (kWindowHigh + kWindowLow) / 2;
	const Color color = colorOf();
	const double wide = hasGlass ? 0.016 : 0.028; // la mitad de lo ancho que es el marco; sin vidrio, más recio
	for (const int side : {-1, 1}) {
		shape.box({side * (kHalfWidth + wide), kMiddle, kDepth / 2}, {wide, kHalfHeight, kDepth / 2}, 0, color);
	}
	shape.box({0, kWindowHigh + wide, kDepth / 2}, {kHalfWidth + 2 * wide, wide, kDepth / 2}, 0, shade(color, 0.92));
	// El alféizar sobresale.
	shape.box({0, kWindowLow - 0.018, 0.04}, {kHalfWidth + 2 * wide + 0.02, 0.018, 0.04}, 0, shade(color, 1.08));
	if (hasGlass) {
		constexpr double kBar = kWindowHigh - 0.14;
		shape.box({0, (kBar + kWindowHigh) / 2, 0.005}, {0.008, (kWindowHigh - kBar) / 2, 0.005}, 0, shade(color, 0.9));
		shape.box({0, kBar, 0.005}, {kHalfWidth, 0.008, 0.005}, 0, shade(color, 0.9));
	}
}

// Y en una nave, que son todas iguales: un marco de acero con las esquinas cortadas, y sus tornillos.
void addPorthole(Shape& shape) {
	constexpr Color kSteel = {0.36, 0.39, 0.44};
	constexpr double kDepth = 0.03;
	constexpr double kHalfWidth = (kWindowTo - kWindowFrom) / 2;
	constexpr double kHalfHeight = (kWindowHigh - kWindowLow) / 2;
	constexpr double kMiddle = (kWindowHigh + kWindowLow) / 2;
	constexpr double kCut = 0.09;
	constexpr double kWide = 0.02;
	for (const int side : {-1, 1}) {
		shape.box({side * (kHalfWidth + kWide), kMiddle, kDepth / 2}, {kWide, kHalfHeight + 2 * kWide, kDepth / 2}, 0, kSteel);
		shape.box({0, kMiddle + side * (kHalfHeight + kWide), kDepth / 2}, {kHalfWidth, kWide, kDepth / 2}, 0, shade(kSteel, 0.94));
		for (const int end : {-1, 1}) {
			const Vec3 corner = {side * kHalfWidth, kMiddle + end * kHalfHeight, kDepth};
			const Vec3 aside = corner - Vec3{side * kCut, 0, 0};
			const Vec3 along = corner - Vec3{0, end * kCut, 0};
			const Vec3 back = {0, 0, -kDepth};
			shape.quad(corner, aside, along, corner, shade(kSteel, 1.08));
			shape.quad(aside, along, along + back, aside + back, shade(kSteel, 0.7)); // el canto
			shape.ball(corner + Vec3{side * kWide, end * kWide, 0}, {0.009, 0.009, 0.006}, shade(kSteel, 1.6));
		}
	}
}

// Lo que queda en el suelo de un objeto roto: tablas o trozos de jarrón o de espejo.
void addScraps(Shape& shape, const Prop& prop, Random& random) {
	const bool isMirror = prop.kind == PropKind::Mirror;
	const bool isVase = prop.kind == PropKind::Vase || isMirror;
	const Color color = isMirror ? Color{0.72, 0.82, 0.86} : isVase ? kVases[prop.variant % 3] : Color{0.55, 0.37, 0.2};
	const int count = isVase ? 11 : 8;
	for (int i = 0; i < count; ++i) {
		const double size = 0.5 + 0.5 * random.next();
		const Vec3 half = isVase ? Vec3{0.026 * size, 0.004, 0.017 * size} : Vec3{0.085 * size, 0.006, 0.016};
		const Vec3 center = {0.28 * (random.next() - 0.5), 0.008 + 0.004 * i, 0.09 + 0.17 * random.next()}; // unos encima de otros
		shape.box(center, half, kPi * random.next(), shade(color, 0.7 + 0.4 * random.next()));
	}
}

} // namespace

std::vector<float> buildProps(const Blueprint& plan, const std::vector<Prop>& broken) {
	std::vector<float> values;
	const std::vector<Light> lights = lightsOf(plan);
	const std::vector<Space> spaces = spacesOf(plan.layout, plan.materials);
	const auto lightIn = [&](int cell) { return spaces[cell] == Space::Open ? static_cast<float>(kDaylight) : packLight(lights[cell]); };
	for (const Prop& prop : propsOf(plan)) {
		const float light = isOutward(prop.kind) ? static_cast<float>(kDaylight) : lightIn(prop.cell);
		const float ownLight = lights[prop.cell] == Light::Flickering ? packLight(brightnessOf(Light::Dark), kOwnLight) : kOwnLight;
		Shape shape(values, frameOf(plan.layout, prop), {light});
		Shape glass(values, frameOf(plan.layout, prop), {isLit(prop) ? ownLight : light});
		const bool isCastle = materialUnder(plan.layout, plan.materials, prop.cell) == Material::Castle; // antorchas en vez de apliques, y velas en vez de lámparas
		const Material material = plan.materials[prop.cell];
		const bool isElegant = material == Material::Hotel || material == Material::Marble;
		const bool isMetal = hasMetalCrates(material, plan.land); // bidones en vez de barriles, y cajas de chapa
		Random random("objeto:" + std::to_string(prop.cell) + ":" + std::to_string(prop.variant)); // las hojas, distintas en cada uno
		if (std::find(broken.begin(), broken.end(), prop) != broken.end()) {
			if (prop.kind != PropKind::Mirror) {
				addScraps(shape, prop, random);
				continue;
			}
			if (!plan.layout.hasLink(prop.cell, Down)) { // el marco sigue colgado; los trozos, si hay suelo, en él
				addScraps(shape, prop, random);
			}
		}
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
		case PropKind::Bed:
			addBed(shape, prop.variant);
			break;
		case PropKind::Sofa:
			addSofa(shape, prop.variant);
			break;
		case PropKind::Cabinet:
			addCabinet(shape, prop.variant);
			break;
		case PropKind::Curtain:
			addCurtain(shape, prop.variant, plan.findWindow(prop.cell, prop.wall) != nullptr);
			break;
		case PropKind::Cooker:
			addCooker(shape, prop.variant);
			break;
		case PropKind::Rack:
			addRack(shape, prop.variant);
			break;
		case PropKind::Rug:
			addRug(shape, prop.variant);
			break;
		case PropKind::Marking:
			addMarking(shape, prop.variant);
			break;
		case PropKind::Barrier:
			addBarrier(shape, prop.variant);
			break;
		case PropKind::Car:
			addCar(shape, prop.variant);
			break;
		case PropKind::Furniture:
			addFurniture(shape, prop.variant);
			break;
		case PropKind::Machine:
			addMachine(shape, prop.variant);
			break;
		case PropKind::Picture:
			addPicture(shape, prop.variant);
			break;
		case PropKind::Mirror:
			addMirror(shape, prop.variant);
			break;
		case PropKind::Puddle:
			break; // es solo agua: se dibuja con su reflejo (render/reflection.h)
		case PropKind::Drain:
			addDrain(shape, prop.variant);
			break;
		case PropKind::Outlet:
			addOutlet(shape, prop.variant);
			break;
		case PropKind::Tree: {
			// Junto a un edificio, un ciprés, para que la copa no se meta en él; y bajo techo, uno pequeño.
			const int aside = axisOf(prop.wall) == 0 ? (placeAlong(plan.layout, prop) > 0 ? South : North) : (placeAlong(plan.layout, prop) > 0 ? East : West);
			const auto isWalled = [&](int direction) {
				const int beyond = plan.layout.neighborOf(prop.cell, direction);
				return beyond >= 0 && spaces[beyond] == Space::Inside;
			};
			const bool isIndoors = spaces[prop.cell] != Space::Open;
			const bool isTight = isIndoors || isWalled(prop.wall) || isWalled(aside);
			const int variant = isTight && prop.variant != kBoulder ? kSlimTree : prop.variant;
			const double size = !isTight ? 1.05 : variant == kBoulder ? 0.2 : isIndoors ? 0.66 : 1.05; // una peña grande se metería en la pared
			addTree(shape, {0, 0, 0.09}, size, variant, random);
			break;
		}
		case PropKind::Bush:
			addBush(shape, {0, 0, 0.085}, prop.variant, random);
			break;
		case PropKind::Banner:
			addBanner(shape, prop.variant);
			break;
		case PropKind::SuitOfArmor:
			addSuitOfArmor(shape, prop.variant);
			break;
		case PropKind::Tombstone:
			addTombstones(shape, prop.variant, random);
			break;
		case PropKind::Hay:
			addHay(shape, prop.variant, random);
			break;
		case PropKind::Statue:
			addStatue(shape, prop.variant, random);
			break;
		case PropKind::Snowman:
			addSnowman(shape, prop.variant);
			break;
		case PropKind::Mast:
			addMast(shape, prop.variant);
			break;
		case PropKind::Prow:
			addProw(shape, prop.variant);
			break;
		case PropKind::Sails:
			addMillShaft(shape);
			break;
		case PropKind::Lamp:
			if (isCastle) {
				addChandelier(shape, glass, isLit(prop));
			} else if (isElegant) {
				addHotelLamp(shape, glass, isLit(prop), plan.layout.isHollow(prop.cell));
			} else {
				addLamp(shape, glass, isRoom(material) ? kLampModels - 1 : prop.variant % kLampModels, isLit(prop)); // en las demás habitaciones, tubos
			}
			break;
		case PropKind::Sconce:
			if (isCastle) {
				addTorch(shape, glass, isLit(prop));
			} else if (isElegant) {
				addHotelSconce(shape, glass, prop.variant % kLampModels, isLit(prop));
			} else {
				addSconce(shape, glass, isRoom(material) ? kLampModels - 1 : prop.variant % kLampModels, isLit(prop));
			}
			break;
		}
	}
	const Maze& maze = plan.layout;
	for (const ItemPlan& item : plan.items) {
		const int wall = item.kind == ItemKind::Fountain ? wallOfFountain(plan, item.cell) : -1;
		if (wall >= 0) {
			Shape shape(values, frameOf(maze, {PropKind::Picture, item.cell, wall}), {lightIn(item.cell)});
			addFountain(shape, item.cell);
		}
	}
	const std::vector<std::uint8_t> airs = listAirs(maze, plan.materials);
	for (const SignPlan& sign : plan.signs) {
		Shape shape(values, frameOf(maze, {PropKind::Picture, sign.cell, sign.wall}), {lightIn(sign.cell)});
		addSign(shape, sign, !airs.empty() && (airs[sign.cell] >> sign.wall & 1) != 0);
	}
	for (const WindowPlan& window : plan.windows) {
		const int beyond = maze.neighborOf(window.cell, window.direction);
		if (!maze.isInUse(window.cell) && (beyond < 0 || !maze.isInUse(beyond))) {
			continue; // ahí no hay ni pared
		}
		// Medio marco por cada cara, con la luz de su celda. Por la de fuera, la misma que por dentro.
		for (const bool isBeyond : {false, true}) {
			const int cell = isBeyond && beyond >= 0 ? beyond : window.cell;
			Frame frame = frameOf(maze, {PropKind::Picture, window.cell, window.direction});
			frame.origin[axisOf(window.direction)] = panelAt(maze, window.cell, window.direction).corner[axisOf(window.direction)];
			frame.origin[1] = maze.cellOf(window.cell)[1];
			frame.out = isBeyond ? frame.out * -1 : frame.out;
			Shape shape(values, frame, {lightIn(cell)});
			if (plan.land == Land::Space) {
				addPorthole(shape);
			} else {
				addWindow(shape, plan.materials[cell], window.hasGlass);
			}
		}
	}
	addScenery(values, plan);
	addCeilings(values, plan);
	return values;
}

} // namespace meshmaze
