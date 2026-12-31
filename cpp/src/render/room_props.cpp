#include "render/room_props.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace meshmaze {

namespace {

constexpr double kPi = std::numbers::pi;
constexpr Color kMahogany = {0.36, 0.17, 0.09};
constexpr Color kOak = {0.56, 0.37, 0.2};
constexpr Color kBrass = {0.78, 0.58, 0.26};
constexpr Color kSteel = {0.66, 0.69, 0.72};
constexpr Color kIron = {0.16, 0.17, 0.19};
constexpr Color kCloth = {0.86, 0.84, 0.78};
constexpr Color kMarble = {0.8, 0.75, 0.66};
constexpr Color kGlassOff = {0.4, 0.38, 0.32};
constexpr Color kFabrics[] = {{0.52, 0.09, 0.12}, {0.13, 0.32, 0.24}, {0.16, 0.24, 0.44}};

// Una columna de base cuadrada o un palo, del suelo hacia arriba.
void addPost(Shape& shape, double x, double z, double low, double high, double half, const Color& color) {
	shape.box({x, (low + high) / 2, z}, {half, (high - low) / 2, half}, 0, color);
}

// Un cilindro de pie.
void addDrum(Shape& shape, const Vec3& foot, double radius, double height, const Color& color, int sides = 12) {
	shape.lathe(foot, {{{radius, 0}, {radius, height}, color}, {{radius, height}, {0, height}, shade(color, 1.12)}}, false, sides);
}

// Un disco de canto: una rueda, una pesa. Su eje va a lo largo de x, o de z si `isTurned`.
void addWheel(Shape& shape, const Vec3& center, double radius, double half, const Color& rim, const Color& hub, bool isTurned = false) {
	constexpr int kSides = 14;
	const auto at = [&](int turn, double reach, double away) {
		const double angle = 2 * kPi * turn / kSides;
		const double flat = reach * std::cos(angle);
		return center + (isTurned ? Vec3{flat, reach * std::sin(angle), away} : Vec3{away, reach * std::sin(angle), flat});
	};
	for (int turn = 0; turn < kSides; ++turn) {
		shape.quad(at(turn, radius, -half), at(turn + 1, radius, -half), at(turn + 1, radius, half), at(turn, radius, half), shade(rim, 0.9));
		for (const int side : {-1, 1}) {
			shape.quad(at(turn, radius, side * half), at(turn + 1, radius, side * half), at(turn + 1, 0.6 * radius, side * half), at(turn, 0.6 * radius, side * half), rim);
			shape.quad(at(turn, 0.6 * radius, side * half), at(turn + 1, 0.6 * radius, side * half), at(turn + 1, 0, side * half * 1.08), at(turn, 0, side * half * 1.08), hub);
		}
	}
}

// Un perfil {fondo, alto} estirado a lo ancho. `half` es la mitad de lo que mide en cada punto: así la carrocería se estrecha hacia el techo.
struct ProfilePoint {
	double z;
	double y;
	double half;
};
void addHull(Shape& shape, const std::vector<ProfilePoint>& points, const Color& color) {
	Vec3 middle = {0, 0, 0};
	double half = 0;
	for (const ProfilePoint& point : points) {
		middle = middle + Vec3{0, point.y, point.z} * (1.0 / points.size());
		half += point.half / points.size();
	}
	for (std::size_t i = 0; i < points.size(); ++i) {
		const ProfilePoint& a = points[i];
		const ProfilePoint& b = points[(i + 1) % points.size()];
		shape.quad({-a.half, a.y, a.z}, {a.half, a.y, a.z}, {b.half, b.y, b.z}, {-b.half, b.y, b.z}, color);
		for (const int side : {-1, 1}) {
			const Vec3 center = {side * half, middle[1], middle[2]};
			shape.quad({side * a.half, a.y, a.z}, {side * b.half, b.y, b.z}, center, center, shade(color, 0.92));
		}
	}
}

// Una silla, mirando hacia `angle` (0, hacia +z).
void addChair(Shape& shape, double x, double z, double angle, const Color& wood, const Color& seat) {
	const auto at = [&](double along, double y, double out) { return Vec3{x + along * std::cos(angle) + out * std::sin(angle), y, z - along * std::sin(angle) + out * std::cos(angle)}; };
	for (const int side : {-1, 1}) {
		shape.box(at(side * 0.055, 0.09, 0.055), {0.007, 0.09, 0.007}, angle, wood);
		shape.box(at(side * 0.055, 0.2, -0.055), {0.007, 0.2, 0.007}, angle, wood);
	}
	shape.box(at(0, 0.185, 0), {0.066, 0.014, 0.066}, angle, seat);
	shape.box(at(0, 0.335, -0.055), {0.052, 0.05, 0.008}, angle, seat);
	shape.box(at(0, 0.4, -0.055), {0.062, 0.01, 0.01}, angle, wood);
}

// Una lamparita de mesa, apagada: la luz del cuarto la pone la del techo.
void addTableLamp(Shape& shape, const Vec3& foot, double size) {
	shape.lathe(foot, {
		{{0.03 * size, 0}, {0.03 * size, 0.012 * size}, kBrass},
		{{0.03 * size, 0.012 * size}, {0.007 * size, 0.025 * size}, kBrass},
		{{0.007 * size, 0.025 * size}, {0.007 * size, 0.09 * size}, kBrass},
		{{0.055 * size, 0.085 * size}, {0.034 * size, 0.155 * size}, {0.9, 0.8, 0.58}},
	}, false, 10);
}

// Puertas de armario, `count` seguidas, con su tirador.
void addDoors(Shape& shape, double left, double right, double low, double high, double face, int count, const Color& color, const Color& knob) {
	const double wide = (right - left) / count;
	for (int i = 0; i < count; ++i) {
		const double middle = left + (i + 0.5) * wide;
		shape.box({middle, (low + high) / 2, face}, {wide / 2 - 0.006, (high - low) / 2 - 0.006, 0.004}, 0, color);
		shape.box({middle, (low + high) / 2, face + 0.003}, {wide / 2 - 0.026, (high - low) / 2 - 0.026, 0.003}, 0, shade(color, 1.15));
		const double side = i % 2 == 0 ? 1 : -1;
		shape.ball({middle + side * (wide / 2 - 0.016), (low + high) / 2, face + 0.007}, {0.006, 0.006, 0.004}, knob);
	}
}

} // namespace

void addSofa(Shape& shape, int variant) {
	const Color& fabric = kFabrics[variant % 3];
	if (variant < 2) { // de tres plazas, con botones en el respaldo
		constexpr double kHalf = 0.37;
		shape.box({0, 0.07, 0.085}, {kHalf, 0.04, 0.075}, 0, shade(fabric, 0.75));
		for (const double place : {-1.0, 0.0, 1.0}) {
			shape.box({place * 0.215, 0.135, 0.096}, {0.105, 0.028, 0.066}, 0, shade(fabric, 1.15));
			shape.box({place * 0.215, 0.235, 0.032}, {0.105, 0.08, 0.026}, 0, fabric);
			for (const double button : {-0.05, 0.05}) {
				shape.ball({place * 0.215 + button, 0.25, 0.058}, {0.006, 0.006, 0.004}, shade(fabric, 0.5));
			}
		}
		shape.box({0, 0.322, 0.026}, {kHalf, 0.012, 0.022}, 0, kMahogany);
		for (const int side : {-1, 1}) {
			shape.box({side * (kHalf - 0.026), 0.14, 0.082}, {0.026, 0.075, 0.078}, 0, shade(fabric, 0.9));
			shape.box({side * (kHalf - 0.026), 0.222, 0.082}, {0.032, 0.012, 0.081}, 0, shade(fabric, 1.1));
			for (const double out : {0.02, 0.15}) {
				addPost(shape, side * (kHalf - 0.03), out, 0, 0.03, 0.01, kMahogany);
			}
		}
	} else if (variant == 2) { // una butaca y una mesita con su lámpara
		shape.box({-0.15, 0.075, 0.085}, {0.125, 0.045, 0.075}, 0, shade(fabric, 0.75));
		shape.box({-0.15, 0.142, 0.097}, {0.095, 0.026, 0.066}, 0, shade(fabric, 1.2));
		shape.box({-0.15, 0.25, 0.03}, {0.11, 0.095, 0.026}, 0, fabric);
		for (const int side : {-1, 1}) {
			shape.box({-0.15 + side * 0.105, 0.155, 0.085}, {0.022, 0.07, 0.075}, 0, shade(fabric, 0.92));
			addPost(shape, -0.15 + side * 0.1, 0.145, 0, 0.03, 0.01, kMahogany);
		}
		shape.lathe({0.15, 0, 0.085}, {{{0.045, 0}, {0.012, 0.03}, kMahogany}, {{0.012, 0.03}, {0.012, 0.2}, kMahogany}, {{0.075, 0.2}, {0.075, 0.214}, shade(kMahogany, 1.3)}, {{0.075, 0.214}, {0, 0.214}, shade(kMahogany, 1.5)}});
		addTableLamp(shape, {0.15, 0.214, 0.085}, 1);
	} else { // un banco tapizado, con maletas
		shape.box({0, 0.155, 0.085}, {0.36, 0.022, 0.07}, 0, kFabrics[0]);
		for (const int side : {-1, 1}) {
			for (const double out : {0.03, 0.14}) {
				addPost(shape, side * 0.33, out, 0, 0.135, 0.01, kBrass);
			}
		}
		shape.box({-0.17, 0.245, 0.085}, {0.12, 0.068, 0.05}, 0, {0.42, 0.25, 0.12});
		shape.box({0.12, 0.225, 0.08}, {0.09, 0.048, 0.045}, 0, {0.2, 0.28, 0.24});
		for (const double strap : {-0.23, -0.11}) {
			shape.box({strap, 0.246, 0.086}, {0.008, 0.07, 0.051}, 0, shade({0.42, 0.25, 0.12}, 0.55));
		}
		shape.box({-0.17, 0.318, 0.085}, {0.03, 0.006, 0.008}, 0, kIron);
		shape.box({0.12, 0.278, 0.08}, {0.025, 0.006, 0.008}, 0, kIron);
	}
}

void addCabinet(Shape& shape, int variant) {
	const int model = variant % 6;
	if (model == 0) { // un escritorio con su lámpara, el teléfono y papeles
		shape.box({0, 0.29, 0.085}, {0.3, 0.012, 0.08}, 0, shade(kMahogany, 1.3));
		shape.box({-0.2, 0.14, 0.08}, {0.085, 0.138, 0.07}, 0, kMahogany);
		for (int drawer = 0; drawer < 3; ++drawer) {
			shape.box({-0.2, 0.06 + 0.085 * drawer, 0.152}, {0.072, 0.034, 0.004}, 0, shade(kMahogany, 1.2));
			shape.ball({-0.2, 0.06 + 0.085 * drawer, 0.158}, {0.012, 0.005, 0.005}, kBrass);
		}
		for (const double out : {0.02, 0.145}) {
			addPost(shape, 0.28, out, 0, 0.28, 0.011, kMahogany);
		}
		addTableLamp(shape, {0.2, 0.302, 0.07}, 1.1);
		shape.box({-0.16, 0.315, 0.07}, {0.04, 0.013, 0.032}, 0.2, kIron);
		shape.box({-0.16, 0.335, 0.07}, {0.05, 0.008, 0.011}, 0.2, kIron);
		shape.box({0.03, 0.304, 0.1}, {0.05, 0.002, 0.036}, -0.2, kCloth);
	} else if (model == 1) { // un armario de dos puertas
		shape.box({0, 0.4, 0.075}, {0.26, 0.38, 0.072}, 0, kMahogany);
		shape.box({0, 0.8, 0.085}, {0.285, 0.022, 0.082}, 0, shade(kMahogany, 1.25));
		shape.box({0, 0.022, 0.084}, {0.275, 0.022, 0.08}, 0, shade(kMahogany, 0.8));
		addDoors(shape, -0.25, 0.25, 0.06, 0.76, 0.15, 2, shade(kMahogany, 1.1), kBrass);
	} else if (model == 2) { // un mueble bar con la televisión encima
		shape.box({0, 0.13, 0.08}, {0.32, 0.13, 0.075}, 0, kOak);
		shape.box({0, 0.266, 0.084}, {0.335, 0.008, 0.082}, 0, shade(kOak, 1.25));
		addDoors(shape, -0.31, 0.31, 0.02, 0.25, 0.157, 3, shade(kOak, 0.95), kBrass);
		shape.box({-0.04, 0.4, 0.075}, {0.17, 0.118, 0.06}, 0, {0.22, 0.2, 0.19});
		shape.box({-0.07, 0.405, 0.137}, {0.115, 0.088, 0.004}, 0, {0.1, 0.13, 0.15});
		for (const double knob : {0.36, 0.4, 0.44}) {
			shape.ball({0.09, knob, 0.137}, {0.009, 0.009, 0.006}, kSteel);
		}
		addDrum(shape, {0.23, 0.274, 0.08}, 0.018, 0.1, {0.16, 0.34, 0.16}, 8);
		addDrum(shape, {0.28, 0.274, 0.1}, 0.018, 0.075, {0.46, 0.25, 0.08}, 8);
	} else if (model == 3) { // el casillero de las llaves de la recepción
		shape.box({0, 0.6, 0.02}, {0.4, 0.23, 0.018}, 0, shade(kMahogany, 0.6));
		for (int line = 0; line <= 4; ++line) {
			shape.box({0, 0.38 + 0.11 * line, 0.05}, {0.41, 0.008, 0.045}, 0, kMahogany);
		}
		for (int post = 0; post <= 8; ++post) {
			shape.box({-0.4 + 0.1 * post, 0.6, 0.05}, {0.006, 0.22, 0.044}, 0, kMahogany);
		}
		for (int box = 0; box < 32; ++box) { // en unas hay una llave, en otras una carta y en otras nada
			const Vec3 spot = {-0.35 + 0.1 * (box % 8), 0.42 + 0.11 * (box / 8), 0.075};
			const int what = (box * 7 + box / 8 * 3) % 5;
			if (what < 2) {
				shape.box(spot + Vec3{0, 0.02, 0}, {0.004, 0.018, 0.004}, 0, kBrass);
				shape.box(spot + Vec3{0, -0.008, 0}, {0.012, 0.016, 0.005}, 0, shade(kBrass, 1.2));
			} else if (what == 2) {
				shape.box(spot + Vec3{0.01, 0, -0.01}, {0.026, 0.028, 0.004}, 0.4, kCloth);
			}
		}
	} else if (model == 4) { // las taquillas de un vestuario
		for (int i = 0; i < 4; ++i) {
			const double x = -0.285 + 0.19 * i;
			const Color paint = i % 2 == 0 ? Color{0.2, 0.42, 0.56} : Color{0.24, 0.48, 0.62};
			shape.box({x, 0.4, 0.07}, {0.093, 0.4, 0.068}, 0, paint);
			shape.box({x, 0.4, 0.141}, {0.083, 0.385, 0.004}, 0, shade(paint, 1.2));
			for (int slot = 0; slot < 4; ++slot) {
				shape.box({x, 0.68 + 0.022 * slot, 0.147}, {0.045, 0.005, 0.002}, 0, shade(paint, 0.4));
			}
			shape.box({x + 0.055, 0.42, 0.15}, {0.007, 0.03, 0.006}, 0, kSteel);
		}
	} else { // las botellas de un bar, sobre baldas y con un espejo detrás
		shape.box({0, 0.17, 0.08}, {0.4, 0.17, 0.075}, 0, kMahogany);
		addDoors(shape, -0.39, 0.39, 0.02, 0.32, 0.157, 4, shade(kMahogany, 1.15), kBrass);
		shape.box({0, 0.62, 0.008}, {0.38, 0.25, 0.005}, 0, {0.42, 0.5, 0.52});
		constexpr Color kBottles[] = {{0.12, 0.32, 0.14}, {0.5, 0.26, 0.07}, {0.72, 0.68, 0.5}, {0.16, 0.18, 0.3}, {0.55, 0.12, 0.1}};
		for (int shelf = 0; shelf < 3; ++shelf) {
			const double y = 0.35 + 0.17 * shelf;
			shape.box({0, y, 0.055}, {0.39, 0.007, 0.05}, 0, shade(kMahogany, 1.4));
			for (int i = 0; i < 11; ++i) {
				const int pick = (i * 3 + shelf * 5) % 7;
				if (pick < 6) {
					const Color& glass = kBottles[pick % 5];
					shape.lathe({-0.35 + 0.07 * i, y + 0.007, 0.06}, {{{0.018, 0}, {0.018, 0.06 + 0.01 * (pick % 3)}, glass}, {{0.018, 0.06 + 0.01 * (pick % 3)}, {0.007, 0.09}, shade(glass, 1.2)}, {{0.007, 0.09}, {0.007, 0.115}, shade(glass, 0.8)}}, false, 8);
				}
			}
		}
		for (const int side : {-1, 1}) {
			shape.box({side * 0.4, 0.61, 0.055}, {0.012, 0.27, 0.05}, 0, kMahogany);
		}
		shape.box({0, 0.885, 0.06}, {0.42, 0.016, 0.06}, 0, shade(kMahogany, 1.2));
	}
}

void addCurtain(Shape& shape, int variant, bool isOnWindow) {
	constexpr Color kDrapes[] = {{0.5, 0.08, 0.11}, {0.2, 0.34, 0.27}, {0.62, 0.06, 0.08}};
	const bool isStage = variant == 2;
	const Color& cloth = kDrapes[variant % 3];
	const double top = isStage ? 0.985 : 0.88;
	const double foot = isStage ? 0.004 : 0.03;
	const double wide = isStage ? 0.498 : 0.44;
	// Los pliegues: tiras de tela que entran y salen.
	const auto hang = [&](double from, double to, int folds, double low, double high) {
		const int strips = folds * 4;
		const auto at = [&](int strip, double y) {
			const double share = static_cast<double>(strip) / strips;
			return Vec3{from + (to - from) * share, y, 0.042 + 0.026 * std::sin(2 * kPi * folds * share)};
		};
		for (int strip = 0; strip < strips; ++strip) {
			const double light = 0.72 + 0.42 * (0.5 + 0.5 * std::sin(2 * kPi * folds * (strip + 0.5) / strips));
			shape.quad(at(strip, low), at(strip + 1, low), at(strip + 1, high), at(strip, high), shade(cloth, 0.85 * light), shade(cloth, light));
			if (isStage) { // un galón dorado abajo
				shape.quad(at(strip, low + 0.02) + Vec3{0, 0, 0.002}, at(strip + 1, low + 0.02) + Vec3{0, 0, 0.002}, at(strip + 1, low + 0.06) + Vec3{0, 0, 0.002}, at(strip, low + 0.06) + Vec3{0, 0, 0.002}, shade(kBrass, light));
			}
		}
	};
	if (isOnWindow) {
		for (const int side : {-1, 1}) {
			hang(side * wide, side * 0.27, 3, foot, top);
			shape.box({side * 0.35, 0.42, 0.045}, {0.09, 0.012, 0.034}, 0, kBrass); // el alzapaños
		}
	} else {
		hang(-wide, wide, isStage ? 11 : 9, foot, top);
	}
	if (isStage) { // la bambalina, en ondas
		for (int swag = 0; swag < 3; ++swag) {
			const double middle = (swag - 1) / 3.0;
			for (int part = 0; part < 6; ++part) {
				const auto drop = [&](int point) { return 0.985 - 0.06 - 0.075 * std::sin(kPi * point / 6); };
				const auto along = [&](int point) { return middle + (point / 6.0 - 0.5) / 3; };
				shape.quad({along(part), drop(part), 0.082}, {along(part + 1), drop(part + 1), 0.082}, {along(part + 1), 0.99, 0.074}, {along(part), 0.99, 0.074}, shade(cloth, 0.75), shade(cloth, 1.15));
				shape.quad({along(part), drop(part) - 0.014, 0.083}, {along(part + 1), drop(part + 1) - 0.014, 0.083}, {along(part + 1), drop(part + 1), 0.083}, {along(part), drop(part), 0.083}, kBrass);
			}
		}
	} else {
		shape.box({0, top + 0.012, 0.042}, {wide + 0.025, 0.009, 0.009}, 0, kBrass); // la barra
		for (const int side : {-1, 1}) {
			shape.ball({side * (wide + 0.03), top + 0.012, 0.042}, {0.016, 0.016, 0.016}, kBrass);
		}
	}
}

void addCooker(Shape& shape, int variant) {
	const int model = variant % 7;
	const auto addBase = [&](const Color& front) { // los armarios de abajo, con la encimera
		shape.box({0, 0.16, 0.078}, {0.4, 0.15, 0.072}, 0, shade(front, 0.8));
		shape.box({0, 0.32, 0.082}, {0.41, 0.012, 0.081}, 0, kSteel);
	};
	const auto addPan = [&](const Vec3& foot, double size, const Color& color) {
		shape.lathe(foot, {{{0.042 * size, 0}, {0.048 * size, 0.042 * size}, color}, {{0.048 * size, 0.042 * size}, {0, 0.042 * size}, shade(color, 1.2)}}, false, 12);
		shape.box(foot + Vec3{0.075 * size, 0.034 * size, 0}, {0.032 * size, 0.004, 0.005}, 0, kIron);
	};
	if (model == 0 || model == 5) { // los fogones con su horno y, encima, la campana
		shape.box({0, 0.155, 0.08}, {0.36, 0.15, 0.076}, 0, {0.2, 0.21, 0.23});
		shape.box({0, 0.315, 0.082}, {0.37, 0.012, 0.081}, 0, kSteel);
		for (const int side : {-1, 1}) {
			shape.box({side * 0.18, 0.13, 0.158}, {0.155, 0.088, 0.004}, 0, {0.3, 0.32, 0.34});
			shape.box({side * 0.18, 0.12, 0.162}, {0.1, 0.045, 0.002}, 0, {0.05, 0.05, 0.06});
			shape.box({side * 0.18, 0.2, 0.162}, {0.12, 0.006, 0.005}, 0, kSteel);
		}
		for (int i = 0; i < 6; ++i) {
			shape.ball({-0.3 + 0.12 * i, 0.262, 0.16}, {0.014, 0.014, 0.008}, {0.62, 0.12, 0.1});
		}
		for (int i = 0; i < 4; ++i) {
			shape.lathe({-0.27 + 0.18 * i, 0.327, 0.085}, {{{0.055, 0}, {0.055, 0.006}, kIron}, {{0.055, 0.006}, {0.02, 0.006}, kIron}, {{0.02, 0.012}, {0, 0.012}, {0.3, 0.2, 0.16}}}, false, 12);
		}
		addPan({-0.27, 0.334, 0.085}, 1.2, {0.6, 0.3, 0.16});
		addDrum(shape, {0.09, 0.334, 0.085}, 0.055, 0.085, kSteel, 14);
		addHull(shape, {{0.004, 0.72, 0.36}, {0.165, 0.72, 0.36}, {0.165, 0.76, 0.36}, {0.09, 0.88, 0.16}, {0.09, 0.99, 0.16}, {0.004, 0.99, 0.16}}, kSteel);
	} else if (model == 6) { // tres lavadoras, con la colada encima
		for (int i = 0; i < 3; ++i) {
			const double x = -0.26 + 0.26 * i;
			shape.box({x, 0.19, 0.08}, {0.122, 0.188, 0.074}, 0, {0.8, 0.82, 0.83});
			shape.box({x, 0.34, 0.156}, {0.115, 0.026, 0.003}, 0, {0.5, 0.54, 0.58});
			shape.ball({x + 0.07, 0.34, 0.16}, {0.014, 0.014, 0.006}, kIron);
			shape.box({x - 0.05, 0.34, 0.16}, {0.028, 0.009, 0.002}, 0, {0.14, 0.4, 0.3});
			addWheel(shape, {x, 0.18, 0.156}, 0.088, 0.008, kSteel, {0.16, 0.22, 0.28}, true);
		}
		shape.box({-0.26, 0.4, 0.08}, {0.09, 0.02, 0.055}, 0.1, kCloth);
		shape.box({-0.25, 0.435, 0.08}, {0.08, 0.016, 0.05}, -0.1, {0.6, 0.72, 0.78});
		addDrum(shape, {0.24, 0.378, 0.08}, 0.045, 0.1, {0.2, 0.44, 0.6}, 10);
	} else if (model == 1) { // el fregadero
		addBase({0.62, 0.65, 0.66});
		addDoors(shape, -0.39, 0.39, 0.02, 0.3, 0.154, 4, {0.6, 0.63, 0.65}, kIron);
		for (const int side : {-1, 1}) {
			shape.box({side * 0.17, 0.3335, 0.085}, {0.13, 0.0015, 0.055}, 0, {0.24, 0.26, 0.28});
			shape.box({side * 0.17, 0.335, 0.143}, {0.135, 0.003, 0.004}, 0, shade(kSteel, 1.2));
		}
		shape.box({0, 0.4, 0.02}, {0.009, 0.075, 0.009}, 0, shade(kSteel, 1.2));
		shape.box({0, 0.47, 0.05}, {0.008, 0.008, 0.038}, 0, shade(kSteel, 1.2));
		shape.box({0, 0.455, 0.085}, {0.008, 0.02, 0.008}, 0, shade(kSteel, 1.2));
		for (int plate = 0; plate < 5; ++plate) {
			addWheel(shape, {0.3, 0.375, 0.05 + 0.018 * plate}, 0.04, 0.003, kCloth, kCloth, true);
		}
	} else if (model == 2) { // una cámara frigorífica de dos puertas
		shape.box({0, 0.42, 0.078}, {0.33, 0.41, 0.074}, 0, shade(kSteel, 0.9));
		for (const int side : {-1, 1}) {
			shape.box({side * 0.163, 0.44, 0.155}, {0.155, 0.36, 0.006}, 0, kSteel);
			shape.box({side * 0.03, 0.46, 0.164}, {0.007, 0.1, 0.004}, 0, kIron);
		}
		shape.box({0, 0.045, 0.153}, {0.31, 0.022, 0.003}, 0, kIron);
		shape.box({0.2, 0.7, 0.163}, {0.05, 0.022, 0.002}, 0, {0.12, 0.3, 0.2});
	} else { // la mesa de trabajo, con una balda de cacharros
		addBase({0.55, 0.58, 0.6});
		addDoors(shape, -0.39, 0.39, 0.02, 0.3, 0.154, 3, {0.56, 0.59, 0.61}, kIron);
		shape.box({0, 0.62, 0.05}, {0.38, 0.008, 0.048}, 0, kSteel);
		for (const int side : {-1, 1}) {
			shape.box({side * 0.3, 0.6, 0.03}, {0.006, 0.02, 0.028}, 0, kIron);
		}
		if (model == 3) { // con un cuchillo, una tabla y verduras
			shape.box({-0.1, 0.338, 0.09}, {0.1, 0.006, 0.05}, 0.1, kOak);
			shape.box({-0.08, 0.346, 0.1}, {0.045, 0.002, 0.008}, 0.5, shade(kSteel, 1.3));
			for (int i = 0; i < 4; ++i) {
				shape.ball({0.13 + 0.045 * i, 0.352, 0.075 + 0.02 * (i % 2)}, {0.021, 0.019, 0.021}, i % 2 == 0 ? Color{0.75, 0.16, 0.08} : Color{0.32, 0.52, 0.14});
			}
			for (int i = 0; i < 5; ++i) {
				addDrum(shape, {-0.3 + 0.15 * i, 0.628, 0.05}, 0.032, 0.05 + 0.02 * (i % 3), i % 2 == 0 ? kSteel : Color{0.6, 0.3, 0.16});
			}
		} else { // con platos, y las sartenes colgadas
			for (int pile = 0; pile < 3; ++pile) {
				for (int plate = 0; plate < 4 + pile; ++plate) {
					addDrum(shape, {-0.28 + 0.15 * pile, 0.333 + 0.009 * plate, 0.085}, 0.055, 0.006, kCloth);
				}
			}
			for (int i = 0; i < 5; ++i) {
				const double x = -0.29 + 0.145 * i;
				shape.box({x, 0.575, 0.075}, {0.003, 0.035, 0.003}, 0, kIron);
				addWheel(shape, {x, 0.5, 0.075}, 0.045 - 0.004 * (i % 3), 0.008, {0.22, 0.22, 0.24}, i % 2 == 0 ? Color{0.62, 0.32, 0.17} : Color{0.3, 0.3, 0.32}, true);
			}
			addDrum(shape, {0.24, 0.332, 0.085}, 0.06, 0.11, kSteel, 14);
		}
	}
}

void addRack(Shape& shape, int variant) {
	if (variant == 0) { // espalderas
		for (const double post : {-0.38, 0.0, 0.38}) {
			shape.box({post, 0.45, 0.045}, {0.012, 0.445, 0.04}, 0, kOak);
		}
		for (int bar = 0; bar < 13; ++bar) {
			shape.box({0, 0.08 + 0.066 * bar, 0.062}, {0.38, 0.009, 0.01}, 0, shade(kOak, 1.3));
		}
	} else if (variant == 1) { // mancuernas en su estante
		for (const int side : {-1, 1}) {
			shape.box({side * 0.38, 0.17, 0.08}, {0.012, 0.17, 0.07}, 0, kIron);
		}
		for (int shelf = 0; shelf < 3; ++shelf) {
			const double y = 0.08 + 0.115 * shelf;
			shape.box({0, y - 0.03, 0.115 - 0.028 * shelf}, {0.38, 0.006, 0.045}, 0, {0.3, 0.32, 0.35});
			for (int i = 0; i < 6; ++i) {
				const double x = -0.31 + 0.124 * i;
				const double size = 0.026 + 0.002 * i - 0.003 * shelf;
				for (const int end : {-1, 1}) {
					addWheel(shape, {x + end * 0.03, y, 0.115 - 0.028 * shelf}, size, 0.012, {0.09, 0.09, 0.1}, {0.6, 0.14, 0.1});
				}
				shape.box({x, y, 0.115 - 0.028 * shelf}, {0.022, 0.006, 0.006}, 0, kSteel);
			}
		}
	} else if (variant == 2) { // colchonetas enrolladas y balones
		constexpr Color kBalls[] = {{0.72, 0.36, 0.1}, {0.16, 0.36, 0.62}, {0.62, 0.12, 0.12}};
		for (int i = 0; i < 3; ++i) {
			addDrum(shape, {-0.33 + 0.105 * i, 0, 0.08}, 0.046, 0.36 - 0.03 * i, kFabrics[(i + 1) % 3], 14);
			shape.ball({0.06 + 0.13 * i, 0.066, 0.09}, {0.064, 0.064, 0.064}, kBalls[i]);
		}
		shape.ball({0.125, 0.17, 0.085}, {0.058, 0.058, 0.058}, kBalls[2]);
	} else { // un saco de boxeo, colgado de su brazo
		shape.box({0, 0.93, 0.02}, {0.05, 0.05, 0.012}, 0, kIron);
		shape.box({0, 0.94, 0.06}, {0.009, 0.009, 0.045}, 0, kIron);
		shape.box({0, 0.88, 0.098}, {0.004, 0.055, 0.004}, 0, kSteel);
		shape.lathe({0, 0.34, 0.098}, {
			{{0.05, 0}, {0.064, 0.02}, {0.12, 0.11, 0.12}}, {{0.064, 0.02}, {0.064, 0.2}, {0.55, 0.11, 0.1}},
			{{0.064, 0.2}, {0.064, 0.26}, {0.78, 0.74, 0.66}}, {{0.064, 0.26}, {0.064, 0.46}, {0.55, 0.11, 0.1}}, {{0.064, 0.46}, {0, 0.49}, {0.12, 0.11, 0.12}},
		});
	}
}

void addRug(Shape& shape, int variant) {
	const Color& field = kFabrics[variant % 3];
	const auto lay = [&](double halfX, double halfZ, double height, const Color& color) { shape.quad({-halfX, height, halfZ}, {halfX, height, halfZ}, {halfX, height, -halfZ}, {-halfX, height, -halfZ}, color); };
	if (variant == 3) { // redonda
		const auto ring = [&](double radius, double height, const Color& color) { shape.lathe({0, height, 0}, {{{radius, 0}, {0, 0}, color}}, false, 28); };
		ring(0.42, 0.005, kBrass);
		ring(0.39, 0.0065, {0.36, 0.07, 0.1});
		ring(0.25, 0.008, {0.72, 0.6, 0.4});
		ring(0.22, 0.0095, {0.14, 0.2, 0.34});
		ring(0.08, 0.011, kBrass);
		return;
	}
	lay(0.46, 0.33, 0.005, shade(kBrass, 0.9));
	lay(0.44, 0.31, 0.0065, shade(field, 0.7));
	lay(0.385, 0.255, 0.008, {0.72, 0.62, 0.42});
	lay(0.37, 0.24, 0.0095, field);
	for (const double x : {-0.22, 0.0, 0.22}) { // tres rombos
		const double half = x == 0 ? 0.13 : 0.075;
		shape.quad({x - half, 0.011, 0}, {x, 0.011, half * 1.1}, {x + half, 0.011, 0}, {x, 0.011, -half * 1.1}, {0.72, 0.62, 0.42});
		shape.quad({x - 0.65 * half, 0.0125, 0}, {x, 0.0125, half * 0.72}, {x + 0.65 * half, 0.0125, 0}, {x, 0.0125, -half * 0.72}, shade(field, 0.7));
	}
	for (int thread = 0; thread < 24; ++thread) { // los flecos
		for (const int end : {-1, 1}) {
			shape.box({end * 0.472, 0.003, -0.32 + 0.0278 * thread}, {0.012, 0.0015, 0.004}, 0, kCloth);
		}
	}
}

// Las rayas de una pista, en trozos para juntarlos: los lados norte, sur, oeste y este; las esquinas noroeste, noreste, suroeste y sureste; las del
// medio, de norte a sur y de este a oeste; y las T: un lado, y la del medio que llega a él. Y cuatro flechas. Los lados, las T y las flechas, en el
// mismo orden: norte, sur, oeste y este. Al girarlas las cambia turnMarking (prop.h).
void addMarking(Shape& shape, int variant) {
	constexpr double kHalf = 0.017;
	constexpr double kEdge = 0.5 - kHalf;
	constexpr double kHeight = 0.004;
	constexpr Color kPaint = {0.9, 0.9, 0.86};
	const auto paint = [&](double x0, double z0, double x1, double z1) {
		shape.quad({x0, kHeight, z1}, {x1, kHeight, z1}, {x1, kHeight, z0}, {x0, kHeight, z0}, kPaint);
	};
	if (variant >= 14) {
		const auto at = [&](double along, double aside) { // `along`, hacia donde apunta
			return variant == 14 ? Vec3{aside, kHeight, -along} : variant == 15 ? Vec3{-aside, kHeight, along} : variant == 16 ? Vec3{-along, kHeight, -aside} : Vec3{along, kHeight, aside};
		};
		shape.quad(at(-0.34, -0.045), at(-0.34, 0.045), at(0.08, 0.045), at(0.08, -0.045), kPaint);
		shape.quad(at(0.08, -0.14), at(0.08, 0.14), at(0.34, 0), at(0.34, 0), kPaint);
		return;
	}
	const bool isNorth = variant == 0 || variant == 4 || variant == 5 || variant == 10;
	const bool isSouth = variant == 1 || variant == 6 || variant == 7 || variant == 11;
	const bool isWest = variant == 2 || variant == 4 || variant == 6 || variant == 12;
	const bool isEast = variant == 3 || variant == 5 || variant == 7 || variant == 13;
	if (isNorth) {
		paint(-0.5, -kEdge - kHalf, 0.5, -kEdge + kHalf);
	}
	if (isSouth) {
		paint(-0.5, kEdge - kHalf, 0.5, kEdge + kHalf);
	}
	if (isWest) {
		paint(-kEdge - kHalf, -0.5, -kEdge + kHalf, 0.5);
	}
	if (isEast) {
		paint(kEdge - kHalf, -0.5, kEdge + kHalf, 0.5);
	}
	if (variant == 8 || variant == 10 || variant == 11) {
		paint(-kHalf, -0.5, kHalf, 0.5);
	}
	if (variant == 9 || variant == 12 || variant == 13) {
		paint(-0.5, -kHalf, 0.5, kHalf);
	}
}

void addBarrier(Shape& shape, int variant) {
	if (variant == 0) { // la red de una pista de tenis
		constexpr Color kCord = {0.12, 0.13, 0.13};
		for (int thread = 0; thread <= 24; ++thread) {
			shape.box({-0.5 + thread / 24.0, 0.15, 0}, {0.0018, 0.14, 0.0018}, 0, kCord);
		}
		for (int line = 0; line < 7; ++line) {
			shape.box({0, 0.02 + 0.042 * line, 0}, {0.5, 0.0018, 0.0018}, 0, kCord);
		}
		shape.box({0, 0.293, 0}, {0.5, 0.013, 0.005}, 0, {0.92, 0.92, 0.9});
		shape.box({0, 0.15, 0}, {0.012, 0.14, 0.004}, 0, {0.92, 0.92, 0.9});
	} else if (variant == 3) { // una fila de butacas, de espaldas a su muro
		constexpr Color kSeat = {0.5, 0.08, 0.1};
		for (int i = 0; i < 4; ++i) {
			const double x = -0.375 + 0.25 * i;
			shape.box({x, 0.27, 0.016}, {0.1, 0.11, 0.018}, 0, kSeat);
			shape.box({x, 0.385, 0.016}, {0.1, 0.012, 0.022}, 0, kMahogany);
			shape.box({x, 0.17, 0.086}, {0.098, 0.02, 0.058}, 0, shade(kSeat, 1.25));
			shape.box({x, 0.14, 0.086}, {0.09, 0.014, 0.054}, 0, shade(kSeat, 0.6));
			shape.ball({x, 0.33, 0.036}, {0.014, 0.01, 0.004}, kBrass); // el número
		}
		for (int i = 0; i <= 4; ++i) {
			const double x = std::clamp(-0.5 + 0.25 * i, -0.484, 0.484);
			shape.box({x, 0.13, 0.075}, {0.01, 0.13, 0.05}, 0, kIron);
			shape.box({x, 0.268, 0.075}, {0.015, 0.009, 0.062}, 0, kMahogany);
		}
	} else { // un mostrador: el de la recepción o el bar, de caoba y mármol, o el de una cocina, de acero
		const bool isSteel = variant == 2;
		const Color front = isSteel ? shade(kSteel, 0.85) : kMahogany;
		shape.box({0, 0.15, 0}, {0.5, 0.15, 0.09}, 0, front);
		shape.box({0, 0.018, 0}, {0.5, 0.018, 0.1}, 0, isSteel ? kIron : shade(kMahogany, 0.6));
		shape.box({0, 0.312, 0}, {0.5, 0.013, 0.135}, 0, isSteel ? shade(kSteel, 1.15) : kMarble);
		for (const int face : {-1, 1}) {
			for (const double x : {-0.25, 0.25}) {
				shape.box({x, 0.16, face * 0.092}, {0.21, 0.1, 0.004}, 0, shade(front, isSteel ? 1.12 : 1.3));
				shape.box({x, 0.16, face * 0.096}, {0.185, 0.078, 0.002}, 0, shade(front, isSteel ? 1.02 : 1.05));
			}
			if (!isSteel) { // el tubo de latón para los pies
				shape.box({0, 0.06, face * 0.125}, {0.5, 0.006, 0.006}, 0, kBrass);
			}
		}
	}
}

void addCar(Shape& shape, int variant) {
	constexpr Color kPaints[] = {{0.62, 0.08, 0.08}, {0.1, 0.24, 0.46}, {0.78, 0.76, 0.7}, {0.1, 0.32, 0.22}, {0.72, 0.52, 0.1}, {0.13, 0.14, 0.16}};
	constexpr Color kPane = {0.13, 0.18, 0.21};
	constexpr Color kTire = {0.06, 0.06, 0.07};
	const Color& paint = kPaints[variant % 6];
	// La carrocería, de lado: el morro mira hacia +z.
	addHull(shape, {{0.46, 0.1, 0.25}, {0.47, 0.19, 0.26}, {0.42, 0.26, 0.26}, {0.2, 0.3, 0.265}, {-0.42, 0.31, 0.265}, {-0.47, 0.24, 0.26}, {-0.46, 0.1, 0.25}}, paint);
	// Las ventanas, y el techo encima.
	addHull(shape, {{0.2, 0.295, 0.252}, {0.05, 0.455, 0.215}, {-0.27, 0.465, 0.215}, {-0.41, 0.305, 0.25}}, kPane);
	addHull(shape, {{0.07, 0.45, 0.222}, {0.04, 0.478, 0.2}, {-0.26, 0.485, 0.2}, {-0.3, 0.45, 0.222}}, paint);
	for (const int side : {-1, 1}) {
		shape.box({side * 0.24, 0.38, -0.1}, {0.012, 0.085, 0.016}, 0, paint); // el montante
		for (const double wheel : {0.29, -0.29}) {
			shape.box({side * 0.245, 0.155, wheel}, {0.022, 0.085, 0.1}, 0, shade(paint, 0.35));
			addWheel(shape, {side * 0.245, 0.088, wheel}, 0.086, 0.032, kTire, kSteel);
		}
		shape.ball({side * 0.185, 0.215, 0.445}, {0.045, 0.036, 0.025}, {0.9, 0.88, 0.78}); // los faros
		shape.box({side * 0.2, 0.235, -0.468}, {0.035, 0.026, 0.008}, 0, {0.66, 0.06, 0.05});
		shape.ball({side * 0.285, 0.33, 0.17}, {0.022, 0.018, 0.012}, paint); // el retrovisor
		shape.box({side * 0.268, 0.26, -0.02}, {0.004, 0.006, 0.03}, 0, kSteel);
	}
	shape.box({0, 0.12, 0.468}, {0.24, 0.02, 0.016}, 0, kSteel); // los parachoques, la rejilla y la matrícula
	shape.box({0, 0.12, -0.468}, {0.24, 0.02, 0.016}, 0, kSteel);
	shape.box({0, 0.195, 0.466}, {0.1, 0.026, 0.008}, 0, kIron);
	shape.box({0, 0.165, -0.474}, {0.055, 0.018, 0.005}, 0, kCloth);
}

void addFurniture(Shape& shape, int variant) {
	const int model = variant % 6;
	if (model == 0) { // una mesa del comedor, puesta para cuatro
		shape.lathe({0, 0, 0}, {
			{{0.05, 0}, {0.05, 0.26}, kMahogany}, {{0.262, 0.1}, {0.25, 0.27}, shade(kCloth, 0.86)}, {{0.25, 0.27}, {0.246, 0.292}, kCloth}, {{0.246, 0.292}, {0, 0.292}, shade(kCloth, 1.05)},
		}, false, 22);
		for (int place = 0; place < 4; ++place) {
			const double angle = kPi / 2 * place;
			const Vec3 way = {std::sin(angle), 0, std::cos(angle)};
			addDrum(shape, way * 0.165 + Vec3{0, 0.292, 0}, 0.05, 0.005, {0.95, 0.94, 0.9}, 14);
			addDrum(shape, way * 0.1 + Vec3{way[2] * 0.055, 0.292, -way[0] * 0.055}, 0.012, 0.045, {0.7, 0.8, 0.82}, 8);
			addChair(shape, way[0] * 0.36, way[2] * 0.36, angle + kPi, kMahogany, kFabrics[0]);
		}
		shape.lathe({0, 0.292, 0}, {{{0.03, 0}, {0.008, 0.015}, kBrass}, {{0.008, 0.015}, {0.008, 0.05}, kBrass}, {{0.008, 0.05}, {0.008, 0.11}, {0.92, 0.9, 0.8}}}, false, 8); // una vela
	} else if (model == 1) { // una cama de matrimonio, con la cabecera en su pared
		shape.box({0, 0.075, 0.02}, {0.31, 0.055, 0.42}, 0, kMahogany);
		shape.box({0, 0.16, 0.025}, {0.3, 0.042, 0.41}, 0, kCloth);
		shape.box({0, 0.172, 0.12}, {0.31, 0.04, 0.325}, 0, kFabrics[0]); // la colcha
		shape.box({0, 0.209, -0.18}, {0.311, 0.008, 0.05}, 0, kCloth);
		shape.box({0, 0.214, 0.3}, {0.312, 0.004, 0.08}, 0, kBrass);
		for (const int side : {-1, 1}) {
			shape.ball({side * 0.15, 0.226, -0.3}, {0.12, 0.034, 0.075}, shade(kCloth, 1.1));
			shape.box({side * 0.4, 0.1, -0.36}, {0.075, 0.1, 0.075}, 0, kMahogany); // las mesillas
			shape.box({side * 0.4, 0.13, -0.283}, {0.06, 0.03, 0.003}, 0, shade(kMahogany, 1.4));
			addTableLamp(shape, {side * 0.4, 0.2, -0.36}, 1.1);
		}
		shape.box({0, 0.24, -0.44}, {0.33, 0.2, 0.022}, 0, shade(kMahogany, 1.1));
		shape.box({0, 0.26, -0.417}, {0.28, 0.14, 0.004}, 0, kFabrics[0]);
		shape.box({0, 0.448, -0.44}, {0.345, 0.014, 0.03}, 0, shade(kMahogany, 1.4));
	} else if (model == 2) { // un piano de cola: el teclado, hacia fuera
		constexpr Color kLacquer = {0.07, 0.065, 0.075};
		const std::vector<std::array<double, 2>> side = {{-0.3, 0.2}, {0.3, 0.2}, {0.3, -0.05}, {0.22, -0.2}, {0.12, -0.33}, {-0.02, -0.42}, {-0.2, -0.42}, {-0.3, -0.3}}; // visto desde arriba
		for (std::size_t i = 0; i < side.size(); ++i) {
			const auto [ax, az] = side[i];
			const auto [bx, bz] = side[(i + 1) % side.size()];
			shape.quad({ax, 0.2, az}, {bx, 0.2, bz}, {bx, 0.31, bz}, {ax, 0.31, az}, kLacquer);
			shape.quad({ax, 0.31, az}, {bx, 0.31, bz}, {0, 0.31, -0.1}, {0, 0.31, -0.1}, {0.42, 0.28, 0.1}); // las cuerdas y el bastidor
			shape.quad({ax, 0.2, az}, {bx, 0.2, bz}, {0, 0.2, -0.1}, {0, 0.2, -0.1}, kLacquer);
			// La tapa, abierta hacia la derecha: gira sobre el lado izquierdo.
			const auto lift = [](double x, double z) { return Vec3{-0.3 + (x + 0.3) * 0.82, 0.318 + (x + 0.3) * 0.57, z}; };
			shape.quad(lift(ax, std::min(az, 0.08)), lift(bx, std::min(bz, 0.08)), lift(0, -0.1), lift(0, -0.1), {0.13, 0.12, 0.14});
		}
		shape.box({0.12, 0.42, -0.05}, {0.005, 0.12, 0.005}, 0, kLacquer);
		shape.box({0, 0.235, 0.25}, {0.3, 0.02, 0.06}, 0, kLacquer);
		shape.box({0, 0.259, 0.255}, {0.27, 0.005, 0.045}, 0, {0.93, 0.91, 0.84});
		for (int key = 0; key < 20; ++key) {
			if (key % 7 != 2 && key % 7 != 6) {
				shape.box({-0.257 + 0.027 * key, 0.268, 0.238}, {0.006, 0.005, 0.027}, 0, kLacquer);
			}
		}
		for (const auto& [x, z] : {std::array{-0.25, 0.22}, std::array{0.25, 0.22}, std::array{-0.1, -0.33}}) {
			addPost(shape, x, z, 0, 0.21, 0.016, kLacquer);
		}
		shape.box({0, 0.15, 0.4}, {0.09, 0.018, 0.045}, 0, kFabrics[0]);
		for (const int leg : {-1, 1}) {
			addPost(shape, leg * 0.075, 0.4, 0, 0.135, 0.009, kLacquer);
		}
	} else if (model == 3) { // un billar
		constexpr Color kFelt = {0.06, 0.36, 0.2};
		constexpr Color kBalls[] = {{0.85, 0.65, 0.1}, {0.1, 0.2, 0.6}, {0.7, 0.1, 0.1}, {0.4, 0.12, 0.45}, {0.85, 0.35, 0.08}, {0.08, 0.35, 0.18}};
		shape.box({0, 0.25, 0}, {0.25, 0.04, 0.44}, 0, shade(kMahogany, 0.85));
		shape.box({0, 0.297, 0}, {0.215, 0.006, 0.405}, 0, kFelt);
		for (const int side : {-1, 1}) {
			shape.box({side * 0.235, 0.305, 0}, {0.022, 0.016, 0.45}, 0, kMahogany);
			shape.box({0, 0.305, side * 0.43}, {0.255, 0.016, 0.022}, 0, kMahogany);
			for (const int end : {-1, 0, 1}) {
				shape.ball({side * 0.205, 0.305, end * 0.395}, {0.022, 0.004, 0.022}, kIron); // las troneras
			}
			for (const int end : {-1, 1}) {
				shape.lathe({side * 0.2, 0, end * 0.38}, {{{0.02, 0}, {0.032, 0.05}, kMahogany}, {{0.032, 0.05}, {0.022, 0.1}, kMahogany}, {{0.022, 0.1}, {0.034, 0.215}, kMahogany}}, false, 10);
			}
		}
		for (int row = 0, ball = 0; row < 4; ++row) {
			for (int i = 0; i <= row; ++i, ++ball) {
				shape.ball({(i - row / 2.0) * 0.026, 0.314, -0.18 - 0.023 * row}, {0.012, 0.012, 0.012}, kBalls[ball % 6]);
			}
		}
		shape.ball({0.04, 0.314, 0.22}, {0.012, 0.012, 0.012}, kCloth);
		shape.box({-0.06, 0.318, 0.27}, {0.004, 0.004, 0.17}, 0.25, {0.78, 0.6, 0.36});
	} else if (model == 4) { // la mesa de trabajo de una cocina grande, con cacharros
		shape.box({0, 0.325, 0}, {0.42, 0.013, 0.24}, 0, kSteel);
		shape.box({0, 0.09, 0}, {0.4, 0.008, 0.22}, 0, shade(kSteel, 0.8));
		for (const int x : {-1, 1}) {
			for (const int z : {-1, 1}) {
				addPost(shape, x * 0.39, z * 0.21, 0, 0.315, 0.013, shade(kSteel, 0.9));
			}
		}
		addDrum(shape, {-0.28, 0.098, 0}, 0.1, 0.14, shade(kSteel, 1.05), 16);
		addDrum(shape, {0.05, 0.098, 0.05}, 0.08, 0.1, {0.6, 0.3, 0.16}, 16);
		shape.box({0.29, 0.14, 0}, {0.08, 0.042, 0.13}, 0, kOak);
		shape.box({-0.2, 0.344, 0.04}, {0.14, 0.007, 0.09}, 0.15, kOak);
		shape.box({-0.14, 0.353, 0.05}, {0.07, 0.002, 0.012}, 0.7, shade(kSteel, 1.3));
		shape.box({-0.24, 0.36, 0.03}, {0.05, 0.012, 0.035}, 0.3, {0.55, 0.13, 0.11}); // carne
		addDrum(shape, {0.12, 0.338, -0.09}, 0.07, 0.09, kSteel, 16);
		for (int plate = 0; plate < 6; ++plate) {
			addDrum(shape, {0.31, 0.338 + 0.009 * plate, 0.08}, 0.06, 0.006, kCloth, 14);
		}
		for (int i = 0; i < 5; ++i) {
			shape.ball({0.1 + 0.035 * i, 0.355, 0.14 - 0.02 * (i % 2)}, {0.02, 0.018, 0.02}, i % 2 == 0 ? Color{0.75, 0.16, 0.08} : Color{0.82, 0.62, 0.12});
		}
	} else { // una tumbona con su sombrilla
		constexpr double kPole = 0.3;
		shape.box({-0.08, 0.12, 0.1}, {0.11, 0.012, 0.3}, 0, kCloth);
		shape.quad({-0.19, 0.132, -0.18}, {0.03, 0.132, -0.18}, {0.03, 0.3, -0.4}, {-0.19, 0.3, -0.4}, kCloth); // el respaldo
		shape.box({-0.08, 0.137, 0.12}, {0.09, 0.006, 0.24}, 0, {0.2, 0.5, 0.62}); // la toalla
		for (const int side : {-1, 1}) {
			shape.box({-0.08 + side * 0.115, 0.118, 0.02}, {0.008, 0.01, 0.4}, 0, kOak);
			for (const double leg : {-0.3, 0.32}) {
				addPost(shape, -0.08 + side * 0.115, leg, 0, 0.11, 0.009, kOak);
			}
		}
		addDrum(shape, {kPole - 0.05, 0, -0.1}, 0.07, 0.03, {0.5, 0.5, 0.48});
		addDrum(shape, {kPole - 0.05, 0, -0.1}, 0.009, 0.93, kCloth, 8);
		constexpr int kRibs = 12;
		for (int rib = 0; rib < kRibs; ++rib) {
			const auto rim = [&](int turn) { return Vec3{kPole - 0.05 + 0.24 * std::cos(2 * kPi * turn / kRibs), 0.8, -0.1 + 0.34 * std::sin(2 * kPi * turn / kRibs)}; };
			const Color stripe = rib % 2 == 0 ? Color{0.2, 0.5, 0.62} : Color{0.9, 0.88, 0.82};
			shape.quad(rim(rib), rim(rib + 1), {kPole - 0.05, 0.93, -0.1}, {kPole - 0.05, 0.93, -0.1}, stripe);
			shape.quad(rim(rib) - Vec3{0, 0.035, 0}, rim(rib + 1) - Vec3{0, 0.035, 0}, rim(rib + 1), rim(rib), shade(stripe, 0.85));
		}
	}
}

void addMachine(Shape& shape, int variant) {
	if (variant == 0) { // una cinta de correr
		shape.box({0, 0.045, 0.05}, {0.17, 0.028, 0.4}, 0, kIron);
		shape.box({0, 0.075, 0.07}, {0.125, 0.003, 0.36}, 0, {0.09, 0.09, 0.1});
		for (const int side : {-1, 1}) {
			shape.box({side * 0.15, 0.078, 0.05}, {0.022, 0.006, 0.4}, 0, kSteel);
			addPost(shape, side * 0.16, -0.32, 0.05, 0.48, 0.014, kSteel);
			shape.box({side * 0.16, 0.38, -0.2}, {0.011, 0.011, 0.13}, 0, kIron);
		}
		shape.box({0, 0.48, -0.32}, {0.18, 0.045, 0.025}, 0, kIron);
		shape.box({0, 0.485, -0.293}, {0.09, 0.028, 0.003}, 0, {0.12, 0.42, 0.34});
		shape.box({0, 0.075, -0.36}, {0.17, 0.045, 0.07}, 0, {0.6, 0.12, 0.1});
	} else if (variant == 1) { // una bicicleta estática
		for (const double end : {-0.26, 0.26}) {
			shape.box({0, 0.018, end}, {0.13, 0.014, 0.018}, 0, kIron);
		}
		shape.box({0, 0.045, 0}, {0.014, 0.014, 0.26}, 0, kSteel);
		addWheel(shape, {0, 0.15, -0.19}, 0.12, 0.016, kIron, {0.6, 0.12, 0.1});
		addPost(shape, 0, -0.12, 0.045, 0.45, 0.013, kSteel);
		addPost(shape, 0, 0.1, 0.045, 0.33, 0.013, kSteel);
		shape.box({0, 0.345, 0.12}, {0.045, 0.018, 0.075}, 0, kIron);
		shape.box({0, 0.45, -0.1}, {0.11, 0.011, 0.011}, 0, kIron);
		for (const int side : {-1, 1}) {
			shape.box({side * 0.11, 0.45, -0.06}, {0.011, 0.011, 0.045}, 0, kIron);
			shape.box({side * 0.065, 0.14 + side * 0.055, 0.0}, {0.03, 0.007, 0.022}, 0, kIron); // los pedales
		}
		shape.box({0, 0.14, 0.0}, {0.035, 0.06, 0.007}, 0, kSteel);
		shape.box({0, 0.48, -0.12}, {0.04, 0.028, 0.01}, 0, {0.12, 0.42, 0.34});
	} else { // un banco de pesas, con la barra puesta
		shape.box({0, 0.17, 0.08}, {0.065, 0.022, 0.3}, 0, {0.55, 0.11, 0.1});
		addPost(shape, 0, 0.32, 0, 0.15, 0.016, kIron);
		addPost(shape, 0, -0.1, 0, 0.15, 0.016, kIron);
		shape.box({0, 0.012, 0.32}, {0.12, 0.012, 0.016}, 0, kIron);
		shape.box({0, 0.012, -0.24}, {0.22, 0.012, 0.016}, 0, kIron);
		for (const int side : {-1, 1}) {
			addPost(shape, side * 0.17, -0.24, 0, 0.4, 0.014, kIron);
			shape.box({side * 0.17, 0.385, -0.215}, {0.014, 0.012, 0.024}, 0, kIron);
			addWheel(shape, {side * 0.33, 0.41, -0.215}, 0.12, 0.016, {0.09, 0.09, 0.1}, kSteel);
			addWheel(shape, {side * 0.37, 0.41, -0.215}, 0.085, 0.014, {0.6, 0.12, 0.1}, kSteel);
		}
		shape.box({0, 0.41, -0.215}, {0.45, 0.008, 0.008}, 0, shade(kSteel, 1.2));
	}
}

void addHotelLamp(Shape& body, Shape& glass, bool isOn, bool isHigh) {
	const Color light = isOn ? Color{1, 0.86, 0.56} : kGlassOff;
	constexpr Color kCrystal = {0.82, 0.86, 0.88};
	const double size = isHigh ? 1 : 0.28; // en un cuarto normal casi toca el techo
	const double hub = isHigh ? 0.52 : 0.948;
	const int arms = isHigh ? 10 : 6;
	body.lathe({0, 0, 0}, {{{0.05, 0.985}, {0.06, 1}, kBrass}, {{0, 0.985}, {0.05, 0.985}, kBrass}}, false, 12);
	body.box({0, (hub + 0.99) / 2, 0}, {0.006, (0.99 - hub) / 2, 0.006}, 0, kBrass);
	body.ball({0, hub, 0}, {0.05 * size, 0.06 * size, 0.05 * size}, kBrass);
	const double reach = isHigh ? 0.3 : 0.15;
	for (int arm = 0; arm < arms; ++arm) {
		const double angle = 2 * kPi * arm / arms;
		const Vec3 way = {std::cos(angle), 0, std::sin(angle)};
		body.box(way * (reach / 2) + Vec3{0, hub - 0.012, 0}, {reach / 2, 0.008 * size + 0.002, 0.008 * size + 0.002}, -angle, kBrass);
		const Vec3 cup = way * reach + Vec3{0, hub - 0.012, 0};
		body.lathe(cup, {{{0.012, 0}, {0.022, 0.012}, kBrass}}, false, 8);
		const double flame = isHigh ? 0.06 : 0.018;
		glass.ball(cup + Vec3{0, 0.012 + flame, 0}, {isHigh ? 0.022 : 0.015, flame, isHigh ? 0.022 : 0.015}, light);
		if (isHigh) { // las lágrimas de cristal
			for (int drop = 0; drop < 3; ++drop) {
				body.ball(way * (reach * (0.45 + 0.27 * drop)) + Vec3{0, hub - 0.07 - 0.02 * (2 - drop), 0}, {0.01, 0.028, 0.01}, kCrystal);
			}
		}
	}
	if (isHigh) { // y un segundo piso, más pequeño
		for (int arm = 0; arm < 6; ++arm) {
			const double angle = 2 * kPi * (arm + 0.5) / 6;
			const Vec3 way = {std::cos(angle), 0, std::sin(angle)};
			body.box(way * 0.075 + Vec3{0, hub + 0.17, 0}, {0.075, 0.008, 0.008}, -angle, kBrass);
			glass.ball(way * 0.15 + Vec3{0, hub + 0.23, 0}, {0.02, 0.05, 0.02}, light);
			body.ball(way * 0.1 + Vec3{0, hub + 0.12, 0}, {0.01, 0.026, 0.01}, kCrystal);
		}
		body.ball({0, hub - 0.12, 0}, {0.03, 0.05, 0.03}, kCrystal);
	}
}

void addHotelSconce(Shape& body, Shape& glass, int model, bool isOn) {
	const double y = kSconceHeight;
	const Color shadeColor = isOn ? Color{1, 0.82, 0.5} : Color{0.6, 0.54, 0.42};
	const auto addShade = [&](double x, double out) { // una pantalla de tela, que alumbra entera
		glass.lathe({x, y, out}, {{{0.05, -0.01}, {0.032, 0.06}, shadeColor}, {{0.032, 0.06}, {0, 0.056}, shade(shadeColor, 0.8)}, {{0.048, -0.008}, {0, 0.01}, shade(shadeColor, 1.1)}}, false, 12);
		body.box({x, y - 0.03, out}, {0.006, 0.026, 0.006}, 0, kBrass);
	};
	body.box({0, y - 0.03, 0.006}, {0.02, 0.06, 0.006}, 0, kBrass);
	body.ball({0, y + 0.034, 0.008}, {0.014, 0.014, 0.008}, kBrass);
	body.ball({0, y - 0.094, 0.008}, {0.014, 0.014, 0.008}, kBrass);
	if (model == 0) { // de dos brazos
		body.box({0, y - 0.055, 0.03}, {0.008, 0.008, 0.026}, 0, kBrass);
		body.box({0, y - 0.055, 0.056}, {0.075, 0.006, 0.006}, 0, kBrass);
		addShade(-0.07, 0.058);
		addShade(0.07, 0.058);
	} else if (model == 1) { // de uno
		body.box({0, y - 0.055, 0.04}, {0.008, 0.008, 0.036}, 0, kBrass);
		addShade(0, 0.075);
	} else { // una concha de alabastro que alumbra hacia arriba
		glass.lathe({0, y, 0.06}, {{{0.012, -0.05}, {0.05, -0.02}, shadeColor}, {{0.05, -0.02}, {0.058, 0.03}, shade(shadeColor, 1.08)}, {{0.058, 0.03}, {0, 0.012}, shade(shadeColor, 1.15)}}, false, 14);
		body.ball({0, y - 0.054, 0.06}, {0.013, 0.01, 0.013}, kBrass);
	}
}

} // namespace meshmaze
