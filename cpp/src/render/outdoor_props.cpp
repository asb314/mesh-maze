#include "render/outdoor_props.h"

#include "core/light.h"
#include "core/outdoors.h"
#include "core/prop.h"
#include "core/stair.h"
#include "core/window.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <numbers>

namespace meshmaze {

namespace {

constexpr double kPi = std::numbers::pi;
constexpr int kSides[] = {East, West, South, North};

// De -1 a 1.
double spread(Random& random) {
	return 2 * random.next() - 1;
}

Vec3 wayOf(int direction) {
	Vec3 way = {0, 0, 0};
	way[axisOf(direction)] = signOf(direction);
	return way;
}

// Hojas sueltas alrededor de una bola: sin ellas, una copa parece de plástico.
void addLeaves(Shape& shape, const Vec3& center, const Vec3& half, int count, double size, const Color& color, Random& random) {
	for (int i = 0; i < count; ++i) {
		const double height = spread(random);
		const double turn = 2 * kPi * random.next();
		const double wide = std::sqrt(1 - height * height);
		const Vec3 way = {wide * std::cos(turn), height, wide * std::sin(turn)};
		const Vec3 place = center + Vec3{way[0] * half[0], way[1] * half[1], way[2] * half[2]};
		const Vec3 side = Vec3{-std::sin(turn), 0.6 * spread(random), std::cos(turn)} * size;
		const Vec3 out = (way * 0.7 + Vec3{0, 0.7 * spread(random), 0}) * size;
		shape.quad(place - side, place - out * 0.5, place + side, place + out, shade(color, 0.7 + 0.6 * random.next()));
	}
}

void addOak(Shape& shape, const Vec3& base, double size, const Color& leaf, Random& random) {
	constexpr Color kBark = {0.33, 0.24, 0.16};
	shape.lathe(base, {
		{{0.062 * size, 0}, {0.042 * size, 0.08 * size}, shade(kBark, 0.8)},
		{{0.042 * size, 0.08 * size}, {0.034 * size, 0.95 * size}, kBark},
	}, true, 8);
	const double start = 2 * kPi * random.next();
	constexpr int kBalls = 5;
	for (int i = 0; i < kBalls; ++i) {
		const double turn = start + 2 * kPi * i / (kBalls - 1);
		const bool isTop = i == kBalls - 1;
		const double reach = isTop ? 0 : 0.15 + 0.04 * random.next();
		const Vec3 center = base + Vec3{reach * std::cos(turn), isTop ? 1.27 : 1.05 + 0.08 * spread(random), reach * std::sin(turn)} * size;
		const Vec3 half = Vec3{0.19 + 0.03 * random.next(), 0.17 + 0.02 * random.next(), 0.19 + 0.03 * random.next()} * size;
		shape.ball(center, half, shade(leaf, 0.62 + 0.2 * random.next() + (isTop ? 0.12 : 0)));
		addLeaves(shape, center, half, 34, 0.034 * size, leaf, random);
	}
}

void addPine(Shape& shape, const Vec3& base, double size, const Color& leaf, Random& random) {
	shape.lathe(base, {{{0.04 * size, 0}, {0.03 * size, 0.6 * size}, {0.3, 0.2, 0.13}}}, true, 7);
	constexpr int kTiers = 5;
	for (int tier = 0; tier < kTiers; ++tier) {
		const double share = static_cast<double>(tier) / kTiers;
		const double foot = (0.5 + 1.05 * share) * size;
		const double radius = (0.3 - 0.21 * share) * size * (0.95 + 0.1 * random.next());
		const Color tone = shade(leaf, 0.7 + 0.35 * share);
		const Vec3 lean = base + Vec3{0.012 * spread(random), 0, 0.012 * spread(random)} * size;
		shape.lathe(lean, {
			{{0.02 * size, foot + 0.05 * size}, {radius, foot}, shade(tone, 0.5)},
			{{radius, foot}, {0.018 * size, foot + 0.38 * size}, tone},
		}, true, 11);
	}
}

void addCypress(Shape& shape, const Vec3& base, double size, const Color& leaf, Random& random) {
	shape.lathe(base, {{{0.02 * size, 0}, {0.018 * size, 0.2 * size}, {0.3, 0.2, 0.13}}}, true, 6);
	const Vec3 center = base + Vec3{0, 0.78 * size, 0};
	const Vec3 half = Vec3{0.072, 0.64, 0.072} * size;
	shape.ball(center, half, shade(leaf, 0.75));
	addLeaves(shape, center, half, 70, 0.022 * size, leaf, random);
}

// Una rama: un palo de `from` a `to` que se va afinando.
void addLimb(Shape& shape, const Vec3& from, const Vec3& to, double thick, double thin, const Color& color) {
	const Vec3 way = to - from;
	const Vec3 side = Vec3{way[2] + 1e-3, 0, -way[0]} * (1 / std::hypot(way[2] + 1e-3, way[0]));
	const Vec3 front = cross(way, side) * (1 / length(way));
	constexpr int kFaces = 5;
	const auto around = [&](int face) { return side * std::cos(2 * kPi * face / kFaces) + front * std::sin(2 * kPi * face / kFaces); };
	for (int face = 0; face < kFaces; ++face) {
		const Color tone = shade(color, 0.85 + 0.3 * (face % 2));
		shape.quad(from + around(face) * thick, from + around(face + 1) * thick, to + around(face + 1) * thin, to + around(face) * thin, tone);
	}
}

// Un árbol seco: del tronco salen ramas, y de cada una, otras dos o tres.
void addDeadTree(Shape& shape, const Vec3& base, double size, Random& random) {
	constexpr Color kBark = {0.3, 0.27, 0.24};
	const auto grow = [&](const auto& self, const Vec3& from, const Vec3& way, double thick, int left) -> void {
		const Vec3 to = from + way;
		addLimb(shape, from, to, thick, 0.62 * thick, shade(kBark, 0.8 + 0.3 * random.next()));
		const int count = left > 0 ? 2 + random.below(2) : 0;
		const double start = 2 * kPi * random.next();
		for (int i = 0; i < count; ++i) {
			const double turn = start + 2 * kPi * i / count + 0.5 * spread(random);
			const double reach = length(way) * (0.6 + 0.2 * random.next());
			const double lean = 0.65 + 0.3 * random.next();
			self(self, to, Vec3{lean * std::cos(turn), 1 - 0.5 * lean, lean * std::sin(turn)} * reach, 0.6 * thick, left - 1);
		}
	};
	grow(grow, base, Vec3{0.04 * spread(random), 0.5, 0.04 * spread(random)} * size, 0.045 * size, 3);
}

// Una palmera: el tronco, algo torcido y con anillos, y un penacho de hojas que caen.
void addPalmTree(Shape& shape, const Vec3& base, double size, Random& random) {
	constexpr Color kBark = {0.45, 0.35, 0.23};
	constexpr int kRings = 9;
	const double lean = 2 * kPi * random.next();
	const double bend = (0.1 + 0.16 * random.next()) * size;
	const auto trunk = [&](double t) { return base + Vec3{bend * t * t * std::cos(lean), 1.35 * size * t, bend * t * t * std::sin(lean)}; };
	for (int ring = 0; ring < kRings; ++ring) {
		const double low = static_cast<double>(ring) / kRings;
		const double wide = (0.05 - 0.02 * low) * size;
		addLimb(shape, trunk(low), trunk(low + 1.0 / kRings), wide, 0.84 * wide, shade(kBark, 0.8 + 0.3 * random.next()));
	}
	const Vec3 crown = trunk(1);
	for (int nut = 0; nut < 3; ++nut) {
		const double turn = 2 * kPi * nut / 3;
		shape.ball(crown + Vec3{0.045 * std::cos(turn), -0.03, 0.045 * std::sin(turn)} * size, Vec3{0.03, 0.034, 0.03} * size, {0.34, 0.24, 0.13});
	}
	constexpr int kFronds = 11;
	constexpr int kParts = 7;
	const double start = 2 * kPi * random.next();
	for (int frond = 0; frond < kFronds; ++frond) {
		const double turn = start + 2 * kPi * frond / kFronds + 0.25 * spread(random);
		const Vec3 way = {std::cos(turn), 0, std::sin(turn)};
		const Vec3 side = {-way[2], 0, way[0]};
		const double reach = (0.5 + 0.14 * random.next()) * size;
		const double rise = (0.12 + 0.24 * random.next()) * size;
		const auto spine = [&](double t) { return crown + way * (reach * t) + Vec3{0, rise * std::sin(2.2 * t) - 0.42 * size * t * t, 0}; };
		const Color leaf = shade({0.24, 0.47, 0.13}, 0.8 + 0.4 * random.next());
		for (int part = 0; part < kParts; ++part) {
			const Vec3 from = spine(static_cast<double>(part) / kParts);
			const Vec3 to = spine(static_cast<double>(part + 1) / kParts);
			const double wide = 0.17 * size * std::sin(kPi * (0.2 + 0.75 * part / kParts));
			for (const int hand : {-1, 1}) { // las hojitas de cada lado, algo caídas y hacia la punta
				const Vec3 out = side * (hand * wide) + way * (0.5 * wide) - Vec3{0, 0.45 * wide, 0};
				shape.quad(from, to, to + out, from + (to - from) * 0.45 + out, shade(leaf, 1.12), shade(leaf, 0.72));
			}
		}
	}
}

// La valla, en los ejes de una pared: postes y dos travesaños, por dentro.
void addFence(Shape& shape, Random& random) {
	constexpr Color kWood = {0.5, 0.37, 0.23};
	for (const double along : {-0.32, 0.0, 0.32}) {
		shape.box({along, 0.2, 0.02}, {0.018, 0.2, 0.014}, 0, shade(kWood, 0.8 + 0.2 * random.next()));
	}
	for (const double height : {0.15, 0.3}) {
		shape.box({0, height, 0.042}, {0.5, 0.02, 0.008}, 0, shade(kWood, 0.92 + 0.2 * random.next()));
	}
}

// En el espacio, un pasamanos de tubo, con franjas para no perderlo de vista. `foot` es la altura a la que empiezan los postes.
void addHandrail(Shape& shape, double foot) {
	constexpr Color kTube = {0.8, 0.82, 0.86};
	constexpr Color kStripe = {0.95, 0.5, 0.1};
	constexpr double kTop = 0.46;
	for (const double along : {-0.4, 0.0, 0.4}) {
		addLimb(shape, {along, foot, 0}, {along, kTop, 0}, 0.009, 0.009, shade(kTube, 0.75));
	}
	for (const double height : {(foot + kTop) / 2, kTop}) {
		for (int part = 0; part < 6; ++part) {
			addLimb(shape, {part / 6.0 - 0.5, height, 0}, {(part + 1) / 6.0 - 0.5, height, 0}, 0.012, 0.012, height == kTop && part % 2 == 0 ? kStripe : kTube);
		}
	}
}

// Una peña de la Luna: unas cuantas bolas achatadas, medio enterradas.
void addBoulder(Shape& shape, const Vec3& base, double size, Random& random) {
	const Color stone = shade({0.47, 0.46, 0.45}, 0.8 + 0.35 * random.next());
	const double rise = size < 0.5 ? 1.05 : 0.35; // las pequeñas no se hunden en el suelo
	for (int part = 0; part < 4; ++part) {
		const double share = part == 0 ? 1 : 0.3 + 0.35 * random.next();
		const double turn = 2 * kPi * random.next();
		const double reach = part == 0 ? 0 : 0.2 * size;
		const Vec3 half = Vec3{0.24 + 0.06 * random.next(), 0.2 + 0.1 * random.next(), 0.24 + 0.06 * random.next()} * (share * size);
		shape.ball(base + Vec3{reach * std::cos(turn), rise * half[1], reach * std::sin(turn)}, half, shade(stone, 0.85 + 0.3 * random.next()));
	}
}

// Lo alto de un muro de roca, en la Luna. Y si está suelto, sus dos cantos.
void addRockTop(Shape& shape, bool isLoose, Random& random) {
	constexpr Color kRock = {0.45, 0.44, 0.43};
	for (int part = 0; part < 7; ++part) {
		const Vec3 half = {0.09 + 0.05 * random.next(), 0.05 + 0.05 * random.next(), 0.055 + 0.03 * random.next()};
		shape.ball({(part + 0.5) / 7 - 0.5, 0.97, 0.01 * spread(random)}, half, shade(kRock, 0.75 + 0.45 * random.next()));
	}
	for (int part = 0; part < 14 && isLoose; ++part) {
		const double tall = 0.07 + 0.04 * random.next();
		shape.ball({part % 2 == 0 ? 0.5 : -0.5, (part / 2 + 0.5) / 7, 0}, {0.05, tall, 0.06}, shade(kRock, 0.75 + 0.45 * random.next()));
	}
}

Color stoneOf(Material material) {
	switch (material) {
	case Material::Brick:
		return {0.6, 0.31, 0.22};
	case Material::Metal:
		return {0.5, 0.54, 0.6};
	case Material::Wood:
		return {0.48, 0.32, 0.17};
	case Material::Tile:
		return {0.42, 0.6, 0.57};
	case Material::Hotel:
		return {0.34, 0.18, 0.1};
	case Material::Marble:
		return {0.72, 0.65, 0.53};
	case Material::Kitchen:
	case Material::Pool:
		return {0.72, 0.76, 0.76};
	case Material::Garage:
		return {0.5, 0.5, 0.48};
	case Material::Gym:
		return {0.62, 0.42, 0.22};
	default:
		return {0.55, 0.51, 0.44};
	}
}

// Lo que va encima del murete de una azotea, que es una pared más, pero baja: el borde y tres almenas.
void addBattlement(Shape& shape, const Color& stone, Random& random) {
	constexpr double kThick = 0.055; // a cada lado
	shape.box({0, kRailHeight + 0.012, 0}, {0.5, 0.014, kThick + 0.008}, 0, shade(stone, 1.05));
	for (const double along : {-1.0 / 3, 0.0, 1.0 / 3}) {
		const double foot = kRailHeight + 0.026;
		const double half = 0.09;
		constexpr double kCourse = 0.05; // la mitad de cada hilada
		shape.box({along, foot + kCourse, 0}, {half, kCourse, kThick}, 0, shade(stone, 0.82 + 0.2 * random.next()));
		shape.box({along, foot + 3 * kCourse, 0}, {half, kCourse, kThick}, 0, shade(stone, 0.82 + 0.2 * random.next()));
		shape.box({along, foot + 4 * kCourse + 0.012, 0}, {half + 0.012, 0.014, kThick + 0.012}, 0, shade(stone, 1.08));
	}
}

// Y en un muelle: un bordillo con un noray, y una cadena de uno a otro.
void addQuayEdge(Shape& shape, const Color& stone) {
	constexpr Color kIron = {0.13, 0.14, 0.16};
	constexpr double kTop = kRailHeight + 0.026;
	shape.box({0, kRailHeight + 0.012, 0}, {0.5, 0.014, 0.07}, 0, shade(stone, 1.05));
	shape.lathe({0, kTop, 0}, {{{0.045, 0}, {0.034, 0.02}, kIron}, {{0.034, 0.02}, {0.034, 0.1}, kIron}, {{0.052, 0.1}, {0.052, 0.125}, kIron}, {{0.052, 0.125}, {0, 0.145}, shade(kIron, 1.5)}}, false, 10);
	constexpr int kLinks = 10;
	const auto chain = [&](int link) { // de la mitad de la celda a sus dos lados
		const double t = 2.0 * link / kLinks - 1;
		return Vec3{0.5 * t, kTop + 0.02 + 0.065 * (1 - std::abs(t)) * (1 - std::abs(t)), 0};
	};
	for (int link = 0; link < kLinks; ++link) {
		addLimb(shape, chain(link), chain(link + 1), 0.008, 0.008, shade(kIron, link % 2 == 0 ? 1.8 : 1.2));
	}
}

// En la selva, el borde de unas ruinas: un bordillo de piedras desiguales, con musgo y alguna enredadera que cuelga.
void addRuinEdge(Shape& shape, const Color& stone, Random& random) {
	constexpr Color kMoss = {0.2, 0.36, 0.12};
	constexpr int kStones = 4;
	for (int part = 0; part < kStones; ++part) {
		const double along = (part + 0.5) / kStones - 0.5;
		const double half = 0.02 + 0.035 * random.next();
		shape.box({along, kRailHeight + half, 0.01 * spread(random)}, {0.5 / kStones - 0.006, half, 0.06}, 0.05 * spread(random), shade(stone, 0.8 + 0.3 * random.next()));
		if (random.next() < 0.6) {
			shape.ball({along, kRailHeight + 2 * half, 0.02 * spread(random)}, {0.08, 0.012, 0.05}, shade(kMoss, 0.8 + 0.5 * random.next()));
		}
	}
	const double along = 0.4 * spread(random);
	for (int leaf = 0; leaf < 14 && along > 0; ++leaf) {
		const double drop = 0.025 * leaf;
		const Vec3 place = {along + 0.02 * spread(random), kRailHeight + 0.05 - drop, 0.066 + 0.008 * random.next()};
		shape.quad(place + Vec3{-0.02, 0, 0}, place + Vec3{0, -0.018, 0.004}, place + Vec3{0.02, 0, 0}, place + Vec3{0, 0.018, 0.004}, shade(kMoss, 0.9 + 0.8 * random.next()));
	}
}

// Lo mismo en una casa: una barandilla de madera. En una sala alta también las hay de piedra.
void addBalustrade(Shape& shape, const Color& color, Random& random) {
	constexpr double kTop = 0.47;
	shape.box({0, kRailHeight + 0.01, 0}, {0.5, 0.012, 0.035}, 0, shade(color, 0.9));
	shape.box({0, kTop, 0}, {0.5, 0.014, 0.03}, 0, shade(color, 1.15));
	for (int post = 0; post < 8; ++post) {
		const double along = (post + 0.5) / 8 - 0.5;
		shape.box({along, (kRailHeight + kTop) / 2, 0}, {0.012, (kTop - kRailHeight) / 2, 0.012}, 0, shade(color, 0.85 + 0.25 * random.next()));
	}
}

// Lo alto de un muro de maíz: las puntas de las cañas, con su espiga.
void addCornTop(Shape& shape, Random& random) {
	constexpr Color kLeaf = {0.45, 0.5, 0.17};
	constexpr Color kTassel = {0.84, 0.68, 0.32};
	constexpr int kStalks = 9;
	shape.box({0, 0.96, 0}, {0.53, 0.045, 0.05}, 0, shade(kLeaf, 0.5));
	for (int stalk = 0; stalk < kStalks; ++stalk) {
		const Vec3 foot = {(stalk + 0.2 + 0.6 * random.next()) / kStalks - 0.5, 0.97, 0.045 * spread(random)};
		const Vec3 top = foot + Vec3{0.02 * spread(random), 0.12 + 0.07 * random.next(), 0.02 * spread(random)};
		addLimb(shape, foot, top, 0.006, 0.004, kLeaf);
		for (int leaf = 0; leaf < 3; ++leaf) {
			const double turn = 2 * kPi * random.next();
			const Vec3 way = {std::cos(turn), 0, std::sin(turn)};
			const Vec3 side = Vec3{-way[2], 0, way[0]} * 0.012;
			const Vec3 middle = foot + way * 0.07 + Vec3{0, 0.07 + 0.03 * random.next(), 0};
			const Vec3 tip = foot + way * 0.15 + Vec3{0, 0.02 * random.next(), 0};
			const Color color = shade(kLeaf, 0.75 + 0.5 * random.next());
			shape.quad(foot - side, foot + side, middle + side, middle - side, shade(color, 0.8), color);
			shape.quad(middle - side, middle + side, tip, tip, color);
		}
		for (int tuft = 0; tuft < 4; ++tuft) {
			const double turn = 2 * kPi * random.next();
			const Vec3 tip = top + Vec3{0.028 * std::cos(turn), 0.05 + 0.02 * random.next(), 0.028 * std::sin(turn)};
			const Vec3 side = Vec3{-std::sin(turn), 0, std::cos(turn)} * 0.005;
			shape.quad(top - side, top + side, tip + side, tip - side, shade(kTassel, 0.8), kTassel);
		}
	}
}

// Las hojas grandes que asoman por encima de la maleza, en la selva.
void addFrondTop(Shape& shape, Random& random) {
	constexpr Color kLeaf = {0.17, 0.41, 0.12};
	shape.box({0, 0.96, 0}, {0.53, 0.05, 0.06}, 0, shade(kLeaf, 0.4));
	constexpr int kParts = 4;
	for (int leaf = 0; leaf < 16; ++leaf) {
		const Vec3 foot = {0.5 * spread(random), 0.96, 0.03 * spread(random)};
		const double turn = 2 * kPi * random.next();
		const Vec3 way = {std::cos(turn), 0, 0.55 * std::sin(turn)};
		const Vec3 side = Vec3{-std::sin(turn), 0, std::cos(turn)} * 0.035;
		const double reach = 0.15 + 0.12 * random.next();
		const double rise = 0.12 + 0.12 * random.next();
		const Color color = shade(kLeaf, 0.7 + 0.7 * random.next());
		const auto at = [&](int part) {
			const double t = static_cast<double>(part) / kParts;
			return foot + way * (reach * t) + Vec3{0, rise * std::sin(2.4 * t), 0};
		};
		const auto wideAt = [&](int part) { return side * std::sin(kPi * (0.12 + 0.88 * part / kParts)); };
		for (int part = 0; part < kParts; ++part) {
			shape.quad(at(part) - wideAt(part), at(part) + wideAt(part), at(part + 1) + wideAt(part + 1), at(part + 1) - wideAt(part + 1), shade(color, 0.7 + 0.1 * part), shade(color, 0.8 + 0.1 * part));
		}
	}
}

// La nieve que se queda encima de un seto, a montones.
void addSnowTop(Shape& shape, Random& random) {
	constexpr Color kLeaf = {0.09, 0.17, 0.09};
	constexpr Color kSnow = {0.86, 0.91, 1};
	shape.box({0, 0.95, 0}, {0.53, 0.045, 0.06}, 0, kLeaf);
	shape.box({0, 0.995, 0}, {0.53, 0.02, 0.066}, 0, kSnow);
	for (int heap = 0; heap < 5; ++heap) {
		const double wide = 0.11 + 0.07 * random.next();
		shape.ball({(heap + 0.5) / 5 - 0.5 + 0.03 * spread(random), 1.005, 0.012 * spread(random)}, {wide, 0.03 + 0.025 * random.next(), 0.075}, kSnow);
	}
}

// Lo alto de un seto, que tiene su grueso. Y si está suelto, sus dos cantos, de arriba abajo.
void addHedgeTop(Shape& shape, bool isLoose, Land land, Random& random) {
	if (land == Land::Farm) {
		addCornTop(shape, random);
		return;
	}
	if (land == Land::Jungle) {
		addFrondTop(shape, random);
		return;
	}
	if (land == Land::Snow) {
		addSnowTop(shape, random);
		return;
	}
	if (land == Land::Space) {
		addRockTop(shape, isLoose, random);
		return;
	}
	constexpr Color kLeaf = {0.24, 0.42, 0.13};
	shape.box({0, 0.965, 0}, {0.53, 0.05, 0.06}, 0, shade(kLeaf, 0.6));
	addLeaves(shape, {0, 0.98, 0}, {0.53, 0.05, 0.07}, 60, 0.024, kLeaf, random);
	for (const int side : {-1, 1}) {
		if (isLoose) {
			shape.box({side * 0.5, 0.49, 0}, {0.035, 0.49, 0.035}, 0, shade(kLeaf, 0.6));
			addLeaves(shape, {side * 0.5, 0.5, 0}, {0.05, 0.6, 0.05}, 60, 0.024, kLeaf, random);
		}
	}
}

// Matas de hierba y alguna flor, repartidas por la celda. En la nieve no asoma nada; en la arena, poco; en la selva, más y más altas, y en la Luna,
// solo piedras.
void addGrass(Shape& shape, const Vec3& corner, Land land, Random& random) {
	constexpr Color kFlowers[] = {{0.95, 0.9, 0.85}, {0.95, 0.78, 0.2}, {0.62, 0.4, 0.8}, {0.85, 0.25, 0.22}};
	constexpr Color kBlades[] = {{0.4, 0.56, 0.2}, {0.62, 0.62, 0.36}, {0.72, 0.6, 0.27}, {0.2, 0.44, 0.14}, {0, 0, 0}, {0, 0, 0}}; // una por Land
	constexpr int kCounts[] = {7, 2, 8, 9, 0, 0};
	for (int stone = 0; stone < 5 && land == Land::Space; ++stone) {
		const double size = 0.006 + 0.016 * random.next();
		const Vec3 foot = corner + Vec3{0.08 + 0.84 * random.next(), 0.3 * size, 0.08 + 0.84 * random.next()};
		shape.ball(foot, {size, 0.7 * size, 0.8 * size}, shade({0.5, 0.49, 0.48}, 0.7 + 0.5 * random.next()));
	}
	const int tufts = kCounts[static_cast<int>(land)];
	const double size = land == Land::Jungle ? 1.7 : 1;
	const double flowers = land == Land::Meadow ? 0.22 : land == Land::Jungle ? 0.12 : 0;
	for (int tuft = 0; tuft < tufts; ++tuft) {
		const Vec3 foot = corner + Vec3{0.08 + 0.84 * random.next(), 0, 0.08 + 0.84 * random.next()};
		const Color color = shade(kBlades[static_cast<int>(land)], 0.7 + 0.5 * random.next());
		for (int blade = 0; blade < 5; ++blade) {
			const double turn = 2 * kPi * random.next();
			const double tall = (0.03 + 0.045 * random.next()) * size;
			const Vec3 side = Vec3{std::cos(turn), 0, std::sin(turn)} * (0.004 * size);
			const Vec3 tip = foot + Vec3{0.03 * spread(random), tall, 0.03 * spread(random)};
			shape.quad(foot - side, foot + side, tip + side * 0.2, tip - side * 0.2, shade(color, 0.7), color);
		}
		if (random.next() < flowers) {
			const Vec3 top = foot + Vec3{0.01, 0.07, 0};
			shape.box(top, {0.009, 0.006, 0.009}, 0.6, kFlowers[random.below(static_cast<int>(std::size(kFlowers)))]);
			shape.box(foot + Vec3{0.01, 0.034, 0}, {0.0015, 0.034, 0.0015}, 0, {0.3, 0.45, 0.16});
		}
	}
}

// El tejado de una casa: cada celda pone el suyo, según lo que mida la casa ahí a lo ancho. Lo llevan las que no son de castillo ni de metal,
// donde encima solo hay aire.
struct RoofPlan {
	const Maze& maze;
	const std::vector<Material>& materials;
	const std::vector<Space>& spaces;

	bool has(int cell) const {
		const Material material = facadeOf(materials[cell]);
		const bool isHouse = material == Material::Brick || material == Material::Stone || material == Material::Wood || material == Material::Tile || material == Material::Plain;
		const int above = maze.neighborOf(cell, Up);
		return isHouse && spaces[cell] == Space::Inside && (maze.isInUse(cell) || maze.isHollow(cell)) && (above < 0 || (spaces[above] == Space::Open && !maze.isInUse(above)));
	}
	// ¿Sigue por ese lado el mismo tejado?
	bool goesOn(int cell, int direction) const {
		const int beyond = maze.neighborOf(cell, direction);
		return beyond >= 0 && has(beyond) && facadeOf(materials[beyond]) == facadeOf(materials[cell]);
	}
	// ¿Da por ese lado contra la pared de un edificio más alto? Ahí el tejado no asoma: se metería dentro.
	bool isAgainstWall(int cell, int direction) const {
		const int above = maze.neighborOf(cell, Up);
		const int beside = above < 0 ? -1 : maze.neighborOf(above, direction);
		return beside >= 0 && spaces[beside] == Space::Inside && (maze.isInUse(beside) || maze.isHollow(beside));
	}
	// Cuántas celdas le quedan por ese lado.
	int countPast(int cell, int direction) const {
		int count = 0;
		for (int at = cell; goesOn(at, direction); at = maze.neighborOf(at, direction)) {
			++count;
		}
		return count;
	}
};

void addRoof(Shape& shape, const RoofPlan& plan, int cell, Random& random) {
	constexpr double kEaves = 0.09; // lo que asoma por fuera de las paredes
	constexpr double kSlope = 0.62;
	constexpr double kTallest = 0.93; // sin llegar a la planta siguiente
	constexpr int kRows = 6; // las hiladas de tejas de cada celda
	constexpr int kTiles = 6;
	const Material material = facadeOf(plan.materials[cell]);
	const Color cover = material == Material::Brick ? Color{0.62, 0.27, 0.16} : material == Material::Stone ? Color{0.3, 0.34, 0.41} : material == Material::Wood ? Color{0.62, 0.5, 0.27} : material == Material::Tile ? Color{0.24, 0.42, 0.38} : Color{0.42, 0.3, 0.19};
	const Cell place = plan.maze.cellOf(cell);
	const int counts[] = {plan.countPast(cell, East), plan.countPast(cell, West), plan.countPast(cell, South), plan.countPast(cell, North)};
	const double base = place[1] + 1;
	const auto tint = [&] { return shade(cover, 0.78 + 0.4 * random.next()); };
	// Una casa de una sola celda, como lo alto de una torre, lleva un chapitel de cuatro caras.
	if (counts[0] + counts[1] + counts[2] + counts[3] == 0) {
		const Vec3 top = {place[0] + 0.5, base + 1.15, place[2] + 0.5};
		const auto corner = [&](int turn, double share) {
			const double x = turn % 4 == 0 || turn % 4 == 3 ? -1 : 1;
			const double z = turn % 4 < 2 ? 1 : -1;
			const Vec3 foot = {top[0] + x * (0.5 + kEaves), base - 0.05, top[2] + z * (0.5 + kEaves)};
			return foot + (top - foot) * share;
		};
		constexpr int kCourses = 9;
		for (int turn = 0; turn < 4; ++turn) {
			for (int course = 0; course < kCourses; ++course) {
				const double low = static_cast<double>(course) / kCourses;
				const double high = static_cast<double>(course + 1) / kCourses;
				shape.quad(corner(turn, low), corner(turn + 1, low), corner(turn + 1, high), corner(turn, high), tint());
			}
			shape.quad(corner(turn + 1, 0), corner(turn, 0), {top[0], base - 0.05, top[2]}, {top[0], base - 0.05, top[2]}, shade(cover, 0.45));
		}
		shape.ball(top, {0.03, 0.05, 0.03}, {0.8, 0.65, 0.3});
		return;
	}
	// El caballete va a lo largo de la casa. `u` es a lo largo y `v`, a lo ancho.
	const bool isAlongX = counts[0] + counts[1] >= counts[2] + counts[3];
	const int ahead = isAlongX ? East : South;
	const int aside = isAlongX ? South : East;
	const double u0 = isAlongX ? place[0] : place[2];
	const double v0 = isAlongX ? place[2] : place[0];
	const int after = counts[isAlongX ? 2 : 0];
	const int before = counts[isAlongX ? 3 : 1];
	const double from = v0 - before;
	const double to = v0 + 1 + after;
	const double middle = (from + to) / 2;
	const double slope = std::min(kSlope, kTallest / (middle - from));
	const auto heightAt = [&](double v) { return base + slope * (middle - from - std::abs(v - middle)); };
	const auto at = [&](double u, double v, double lift) {
		const double y = heightAt(v) + lift;
		return isAlongX ? Vec3{u, y, v} : Vec3{v, y, u};
	};
	// Una casa igual de ancha al lado sigue el mismo tejado; si no, ahí se acaba.
	const auto isEnd = [&](int direction) {
		const int beyond = plan.maze.neighborOf(cell, direction);
		return !plan.goesOn(cell, direction) || plan.countPast(beyond, aside) != after || plan.countPast(beyond, aside + 1) != before;
	};
	const bool isFirst = isEnd(ahead + 1);
	const bool isLast = isEnd(ahead);
	const auto eavesAt = [&](bool isEdge, int direction) { return isEdge && !plan.isAgainstWall(cell, direction) ? kEaves : 0; };
	const double start = u0 - eavesAt(isFirst, ahead + 1);
	const double stop = u0 + 1 + eavesAt(isLast, ahead);
	std::vector<double> edges = {v0 - eavesAt(before == 0, aside + 1)};
	for (int row = 1; row < kRows; ++row) {
		edges.push_back(v0 + static_cast<double>(row) / kRows);
	}
	edges.push_back(v0 + 1 + eavesAt(after == 0, aside));
	for (std::size_t row = 1; row < edges.size(); ++row) {
		// Una hilada, que con la casa de ancho impar parte por la mitad el caballete.
		const double low = edges[row - 1];
		const double high = edges[row];
		const bool isFar = (low + high) / 2 > middle; // la vertiente de más allá
		const double foot = isFar ? high : low;
		const double head = isFar ? low : high;
		for (int tile = 0; tile < kTiles; ++tile) {
			const double a = start + (stop - start) * tile / kTiles;
			const double b = start + (stop - start) * (tile + 1) / kTiles;
			const Color color = tint();
			const bool isTurned = isFar == isAlongX;
			shape.quad(at(isTurned ? a : b, foot, 0.035), at(isTurned ? b : a, foot, 0.035), at(isTurned ? b : a, head, 0.018), at(isTurned ? a : b, head, 0.018), shade(color, 0.72), color); // cada hilada pisa a la de abajo
		}
		shape.quad(at(start, low, 0), at(stop, low, 0), at(stop, high, 0), at(start, high, 0), shade(cover, 0.45)); // por debajo
	}
	// Los hastiales: la pared que cierra cada punta.
	const Color wall = shade(stoneOf(material), 1.05);
	for (const bool isFarEnd : {false, true}) {
		if (!(isFarEnd ? isLast : isFirst)) {
			continue;
		}
		const double u = u0 + (isFarEnd ? 1 : 0);
		for (int part = 0; part < kRows; ++part) {
			const double a = v0 + static_cast<double>(part) / kRows;
			const double b = v0 + static_cast<double>(part + 1) / kRows;
			const auto footAt = [&](double v) { return isAlongX ? Vec3{u, base, v} : Vec3{v, base, u}; };
			const bool isTurned = isFarEnd == isAlongX;
			shape.quad(footAt(isTurned ? b : a), footAt(isTurned ? a : b), at(u, isTurned ? a : b, 0.005), at(u, isTurned ? b : a, 0.005), shade(wall, 0.9 + 0.12 * (part % 2)));
		}
	}
}

} // namespace

void addTombstones(Shape& shape, int variant, Random& random) {
	constexpr Color kStones[] = {{0.5, 0.51, 0.52}, {0.42, 0.44, 0.43}, {0.56, 0.54, 0.49}};
	constexpr Color kMoss = {0.27, 0.36, 0.2};
	for (const int side : {-1, 1}) {
		const int model = (variant + (side > 0 ? 2 : 0)) % 4;
		const Color stone = shade(kStones[(variant + (side > 0 ? 1 : 0)) % 3], 0.85 + 0.25 * random.next());
		const Vec3 foot = {0.31 * side, 0, (variant < 3 ? 0.3 : -0.3) * side};
		const double turn = 0.12 * spread(random);
		shape.ball(foot + Vec3{0, 0.004, 0.0}, {0.12, 0.03, 0.13}, {0.25, 0.22, 0.14}); // la tierra
		const Vec3 head = foot + Vec3{0, 0, -0.07};
		shape.box(head + Vec3{0, 0.02, 0}, {0.095, 0.02, 0.04}, turn, shade(stone, 0.75));
		switch (model) {
		case 0: // una losa redondeada, con unas letras
			shape.box(head + Vec3{0, 0.12, 0}, {0.072, 0.085, 0.018}, turn, stone);
			shape.ball(head + Vec3{0, 0.205, 0}, {0.072, 0.06, 0.018}, stone);
			for (int line = 0; line < 3; ++line) {
				shape.box(head + Vec3{0, 0.17 - 0.03 * line, 0}, {0.045 - 0.008 * line, 0.004, 0.0195}, turn, shade(stone, 0.45));
			}
			break;
		case 1: // una cruz
			shape.box(head + Vec3{0, 0.18, 0}, {0.017, 0.145, 0.015}, turn, stone);
			shape.box(head + Vec3{0, 0.225, 0}, {0.07, 0.017, 0.015}, turn, stone);
			break;
		case 2: // un pilar en punta
			shape.lathe(head, {{{0.045, 0.04}, {0.032, 0.25}, stone}, {{0.032, 0.25}, {0, 0.31}, shade(stone, 1.1)}}, true, 4);
			break;
		default: // una losa partida, con su trozo en el suelo
			shape.box(head + Vec3{-0.012, 0.09, 0}, {0.06, 0.055, 0.018}, turn, stone);
			shape.box(head + Vec3{-0.035, 0.155, 0}, {0.034, 0.025, 0.018}, turn, shade(stone, 0.95));
			shape.box(foot + Vec3{0.03, 0.035, 0.05}, {0.05, 0.012, 0.04}, turn + 0.6, shade(stone, 0.9));
			break;
		}
		shape.ball(head + Vec3{0.05 * spread(random), 0.045, 0.012}, {0.045, 0.014, 0.03}, kMoss);
	}
}

void addHay(Shape& shape, int variant, Random& random) {
	constexpr Color kStraw = {0.8, 0.64, 0.28};
	constexpr Color kTwine = {0.42, 0.28, 0.14};
	const auto addBale = [&](double x, double y) {
		const Color straw = shade(kStraw, 0.85 + 0.25 * random.next());
		const Vec3 center = {x, y + 0.058, 0.08};
		shape.box(center, {0.105, 0.056, 0.066}, 0, straw);
		for (const int side : {-1, 1}) {
			shape.box(center + Vec3{0.05 * side, 0, 0}, {0.004, 0.0585, 0.0685}, 0, kTwine);
		}
		for (int straws = 0; straws < 26; ++straws) { // las que se salen, por delante
			const Vec3 foot = center + Vec3{0.1 * spread(random), 0.04 * spread(random), 0.066};
			const Vec3 tip = foot + Vec3{0.03 * spread(random), 0.015 * spread(random), 0.012 * random.next()};
			shape.quad(foot, foot + Vec3{0, 0.004, 0}, tip + Vec3{0, 0.003, 0}, tip, shade(straw, 0.7 + 0.6 * random.next()));
		}
	};
	const int count = 1 + variant % 3; // una, dos o tres pacas; a partir de la mitad, corridas hacia el otro lado
	const double shift = variant < 3 ? 0.0 : 0.02;
	addBale(shift, 0.004);
	if (count > 1) {
		addBale(shift + 0.012, 0.12);
	}
	if (count > 2) {
		addBale(shift - 0.01, 0.236);
	}
}

void addTree(Shape& shape, const Vec3& base, double size, int variant, Random& random) {
	constexpr Color kGreens[] = {{0.27, 0.45, 0.14}, {0.38, 0.5, 0.15}};
	constexpr Color kDarks[] = {{0.13, 0.32, 0.17}, {0.2, 0.36, 0.2}};
	if (variant == kBoulder) {
		addBoulder(shape, base, size, random);
	} else if (variant == kDeadTree) {
		addDeadTree(shape, base, size, random);
	} else if (variant == kSlimTree) {
		addCypress(shape, base, size, {0.15, 0.32, 0.14}, random);
	} else if (variant == kPalm) {
		addPalmTree(shape, base, size, random);
	} else if (variant == 2 || variant == 3) {
		addPine(shape, base, size, kDarks[variant - 2], random);
	} else {
		addOak(shape, base, size, variant == kAutumnOak ? Color{0.78, 0.46, 0.14} : kGreens[variant], random);
	}
}

void addBush(Shape& shape, const Vec3& base, int variant, Random& random) {
	constexpr Color kGreens[] = {{0.26, 0.46, 0.15}, {0.36, 0.5, 0.18}, {0.18, 0.38, 0.2}};
	constexpr Color kPetals[] = {{0.95, 0.45, 0.6}, {0.97, 0.95, 0.9}, {0.95, 0.75, 0.2}};
	const Color leaf = kGreens[variant % 3];
	for (const double side : {-1.0, 0.0, 1.0}) {
		const double tall = side == 0 ? 0.14 : 0.1;
		const Vec3 center = base + Vec3{0.075 * side, tall + 0.018, 0.008 * spread(random)}; // que ninguna hoja se meta en el suelo
		const Vec3 half = {0.075, tall, 0.052};
		shape.ball(center, half, shade(leaf, 0.65));
		addLeaves(shape, center, half, 45, 0.016, leaf, random);
		for (int flower = 0; flower < 5 && variant >= 3; ++flower) {
			const double turn = 2 * kPi * random.next();
			const double height = 0.3 + 0.65 * random.next();
			const double wide = std::sqrt(1 - height * height);
			shape.ball(center + Vec3{wide * std::cos(turn) * half[0], height * half[1], wide * std::sin(turn) * half[2]}, {0.012, 0.01, 0.012}, kPetals[variant - 3]);
		}
	}
}

// Las rocas que asoman del mar alrededor del laberinto.
void addRocks(Shape& shape, const Blueprint& plan, double sea, Random& random) {
	constexpr double kNearest = 1.6;
	constexpr double kFarthest = 13;
	const Maze& maze = plan.layout;
	for (int i = 0; i < 26; ++i) {
		const Vec3 foot = {(maze.size[0] + 2 * kFarthest) * random.next() - kFarthest, sea, (maze.size[2] + 2 * kFarthest) * random.next() - kFarthest};
		const double size = 0.2 + 0.5 * random.next();
		const Color stone = shade({0.42, 0.39, 0.36}, 0.8 + 0.4 * random.next());
		const double away = std::max({-foot[0], foot[0] - maze.size[0], -foot[2], foot[2] - maze.size[2]});
		for (int part = 0; part < 3; ++part) {
			const Vec3 center = foot + Vec3{0.8 * spread(random), -0.1, 0.8 * spread(random)} * size;
			const Vec3 half = Vec3{0.5 + 0.4 * random.next(), 0.3 + 0.5 * random.next(), 0.5 + 0.4 * random.next()} * size;
			if (away > kNearest) {
				shape.ball(center, half, shade(stone, 0.85 + 0.3 * random.next()));
			}
		}
	}
}

// Lo que lleva una estación espacial encima de sus módulos: paneles solares, antenas y radiadores.
void addStationGear(Shape& shape, const Blueprint& plan, const std::vector<Space>& spaces, Random& random) {
	constexpr Color kMetal = {0.72, 0.74, 0.78};
	constexpr Color kCells = {0.1, 0.16, 0.42};
	const Maze& maze = plan.layout;
	const auto isFree = [&](int cell) { return cell < 0 || (spaces[cell] == Space::Open && !maze.isInUse(cell)); };
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		const int above = maze.neighborOf(cell, Up);
		if (spaces[cell] != Space::Inside || !(maze.isInUse(cell) || maze.isHollow(cell)) || !isFree(above)) {
			continue;
		}
		const Vec3 foot = centerOf(maze.cellOf(cell)) + Vec3{0, 0.5, 0};
		const double kind = random.next();
		const bool isWide = above < 0 || (isFree(maze.neighborOf(above, East)) && isFree(maze.neighborOf(above, West)));
		if (kind < 0.22 && isWide) { // dos alas de paneles, inclinadas hacia el sol
			addLimb(shape, foot, foot + Vec3{0, 0.42, 0}, 0.025, 0.02, kMetal);
			for (const int side : {-1, 1}) {
				const Vec3 along = {0.32 * side, 0, 0};
				const Vec3 deep = {0, 0.1, -0.17};
				const Vec3 middle = foot + Vec3{0, 0.42, 0} + along * 0.25;
				addLimb(shape, foot + Vec3{0, 0.42, 0}, middle + along * 3, 0.012, 0.012, kMetal);
				for (int part = 0; part < 3; ++part) {
					const Vec3 from = middle + along * (part + 0.04) + Vec3{0, 0.014, 0};
					const Vec3 to = middle + along * (part + 0.96) + Vec3{0, 0.014, 0};
					shape.quad(from - deep, to - deep, to + deep, from + deep, shade(kCells, 0.85 + 0.3 * random.next()), shade(kCells, 1.7));
				}
			}
		} else if (kind < 0.36) { // una antena de plato
			const Vec3 top = foot + Vec3{0, 0.24, 0};
			addLimb(shape, foot, top, 0.022, 0.018, kMetal);
			shape.lathe(top, {{{0.02, 0}, {0.13, 0.035}, kMetal}, {{0.13, 0.035}, {0.2, 0.1}, shade(kMetal, 1.15)}, {{0.19, 0.1}, {0.02, 0.03}, shade(kMetal, 0.7)}});
			addLimb(shape, top, top + Vec3{0, 0.2, 0}, 0.008, 0.004, shade(kMetal, 0.8));
		} else if (kind < 0.52) { // un mástil con su luz
			const double tall = 0.35 + 0.35 * random.next();
			addLimb(shape, foot, foot + Vec3{0, tall, 0}, 0.014, 0.006, kMetal);
			shape.box(foot + Vec3{0, 0.7 * tall, 0}, {0.1, 0.006, 0.006}, 0.7 * spread(random), kMetal);
			shape.ball(foot + Vec3{0, tall, 0}, {0.018, 0.018, 0.018}, {1, 0.25, 0.15});
		} else if (kind < 0.8) { // una caja con aletas
			const double turn = random.next() < 0.5 ? 0 : kPi / 2;
			shape.box(foot + Vec3{0, 0.05, 0}, {0.26, 0.05, 0.18}, turn, shade(kMetal, 0.85 + 0.2 * random.next()));
			for (int fin = 0; fin < 5; ++fin) {
				const double at = 0.1 * (fin - 2);
				shape.box(foot + Vec3{turn == 0 ? at : 0, 0.12, turn == 0 ? 0 : at}, {0.008, 0.03, 0.15}, turn, shade(kMetal, 0.6));
			}
		}
	}
}

// El pasamanos de una escalera de peldaños, a un lado: barrotes en cada peldaño y una barra que sube con ellos. `along` va hacia arriba.
void addBanister(Shape& shape, const Color& color, bool isMetal, Random& random) {
	constexpr double kTop = 0.34;
	const double thick = isMetal ? 0.008 : 0.012;
	for (int step = 0; step < kStairSteps; ++step) {
		const double along = (step + 1.0) / kStairSteps - 0.5;
		const double foot = (step + 1.0) / kStairSteps;
		const bool isPost = step == 0 || step == kStairSteps - 1; // el primero y el último, más gordos
		shape.box({along, foot + kTop / 2, 0}, {isPost ? 2 * thick : thick, kTop / 2, isPost ? 2 * thick : thick}, 0, shade(color, 0.85 + 0.25 * random.next()));
	}
	const double first = 1.0 / kStairSteps - 0.5;
	addLimb(shape, {first - 0.06, 1.0 / kStairSteps + kTop - 0.06, 0}, {0.5, 1 + kTop, 0}, 1.8 * thick, 1.8 * thick, shade(color, 1.15));
}

// Lo que va encima de un muro bajo: su borde y, en la punta que no toca otra pared, un pilar.
void addCoping(Shape& shape, const Color& color, const std::array<bool, 2>& isLoose) {
	constexpr double kThick = 0.05; // a cada lado
	shape.box({0, kRailHeight + 0.012, 0}, {0.5, 0.014, kThick}, 0, shade(color, 1.05));
	for (const int end : {0, 1}) {
		if (isLoose[end]) {
			const double along = end - 0.5;
			shape.box({along, kRailHeight / 2, 0}, {kThick, kRailHeight / 2, kThick}, 0, shade(color, 0.85));
			shape.box({along, kRailHeight + 0.014, 0}, {kThick + 0.012, 0.022, kThick + 0.012}, 0, shade(color, 1.1));
		}
	}
}

void addScenery(std::vector<float>& values, const Blueprint& plan) {
	const Maze& maze = plan.layout;
	const bool hasOutside = hasOutdoors(plan.materials);
	if (!hasOutside && maze.halls.empty() && maze.lowWalls.empty()) {
		return;
	}
	const std::vector<Space> spaces = spacesOf(maze, plan.materials);
	const std::vector<Light> lights = lightsOf(plan);
	const std::vector<float> tail = {static_cast<float>(kDaylight)};
	Random random("afueras:" + plan.seed);
	// Unos ejes en ese lado de una celda, por dentro.
	const auto frameAt = [&](int cell, int direction) {
		Frame frame;
		const Vec3 way = wayOf(direction);
		frame.along = {way[2] == 0 ? 0.0 : 1.0, 0, way[0] == 0 ? 0.0 : 1.0};
		frame.out = way * -1;
		frame.origin = centerOf(maze.cellOf(cell)) + way * 0.5;
		frame.origin[1] = maze.cellOf(cell)[1];
		if (maze.isBentWall(cell, direction)) { // sigue a su pared, y se estira o se encoge con ella
			const WallLine line = maze.lineOf(cell, direction);
			frame.along = line.to - line.from;
			frame.out = Vec3{line.way()[2], 0, -line.way()[0]} * (axisOf(direction) == 0 ? frame.out[0] : -frame.out[2]);
			frame.origin = maze.pointOnWall(cell, direction, 0, 0, 0);
		}
		return frame;
	};
	const std::vector<std::uint8_t> airs = listAirs(maze, plan.materials);
	const auto isWhole = [&](int cell, int direction) { return cell >= 0 && !maze.hasLink(cell, direction) && (airs[cell] >> direction & 1) == 0; };
	const std::vector<Prop> props = propsOf(plan);
	for (const Railing& railing : listRailings(maze, plan.materials)) {
		if (isDeep(plan.waters[railing.cell])) {
			continue; // en el fondo del agua no hay vallas
		}
		if (railing.isLowWall && replacesLowWall(props, maze, railing.cell, railing.direction)) {
			continue; // ahí está el mueble
		}
		const bool isIndoors = spaces[railing.cell] == Space::Inside; // la galería de una sala alta
		Frame rail = frameAt(railing.cell, railing.direction);
		rail.origin[1] = maze.railBase(railing.cell, railing.direction);
		Shape shape(values, rail, isIndoors ? std::vector<float>{packLight(lights[railing.cell])} : tail);
		const bool isHouse = railing.material == Material::Wood || railing.material == Material::Brick || railing.material == Material::Tile || railing.material == Material::Plain;
		if (railing.isLowWall && railing.material == Material::Field) {
			Frame low = rail;
			low.origin[1] -= 1 - kRailHeight; // lo mismo que un seto, hundido en el suelo
			Shape hedge(values, low, tail);
			addHedgeTop(hedge, true, plan.land, random);
		} else if (railing.isLowWall) {
			std::array<bool, 2> isLoose = {};
			const int beyond = maze.neighborOf(railing.cell, railing.direction);
			for (const int end : {0, 1}) { // de menor a mayor, como `along`
				const int side = (axisOf(railing.direction) == 0 ? South : East) + 1 - end;
				isLoose[end] = !isWhole(railing.cell, side) && !isWhole(beyond, side) && !isWhole(maze.neighborOf(railing.cell, side), railing.direction);
			}
			addCoping(shape, isHouse && railing.material != Material::Brick && railing.material != Material::Tile ? Color{0.45, 0.31, 0.18} : stoneOf(railing.material), isLoose);
		} else if (plan.land == Land::Space || (isIndoors && railing.material == Material::Metal)) {
			addHandrail(shape, railing.isBattlement ? kRailHeight : 0);
		} else if (railing.isBattlement && (isHouse || isIndoors)) {
			addBalustrade(shape, isHouse ? Color{0.45, 0.31, 0.18} : stoneOf(railing.material), random);
		} else if (railing.isBattlement && plan.land == Land::Coast) {
			addQuayEdge(shape, stoneOf(railing.material));
		} else if (railing.isBattlement && plan.land == Land::Jungle) {
			addRuinEdge(shape, stoneOf(railing.material), random);
		} else if (railing.isBattlement) {
			addBattlement(shape, stoneOf(railing.material), random);
		} else {
			addFence(shape, random);
		}
	}
	for (int cell = 0; cell < maze.cellCount() && !maze.stairs.empty(); ++cell) {
		const int way = maze.stairAt(cell);
		for (const int side : kSides) {
			if (way < 0 || axisOf(side) == axisOf(way)) {
				continue;
			}
			// Si está abierta por ese lado, o si por encima se cae al hueco de una sala.
			const int above = maze.neighborOf(cell, Up);
			const int beyond = maze.neighborOf(above, side);
			const bool isOpen = (airs[cell] >> side & 1) != 0 || ((airs[above] >> side & 1) != 0 && (beyond < 0 || !maze.isInUse(beyond)));
			if (!isOpen) {
				continue;
			}
			const bool isIndoors = spaces[cell] == Space::Inside;
			const Material material = materialOfStair(maze, plan.materials, cell);
			const bool isMetal = plan.land == Land::Space || material == Material::Metal;
			const bool isWood = material == Material::Wood || material == Material::Brick || material == Material::Plain || material == Material::Tile;
			Frame frame = frameAt(cell, side);
			frame.along = wayOf(way);
			Shape shape(values, frame, isIndoors ? std::vector<float>{packLight(lights[cell])} : tail);
			addBanister(shape, isMetal ? Color{0.8, 0.82, 0.86} : isWood ? Color{0.45, 0.31, 0.18} : stoneOf(material), isMetal, random);
		}
	}
	if (!hasOutside) {
		return;
	}
	Shape world(values, {}, tail, &maze);
	const RoofPlan roofs = {maze, plan.materials, spaces};
	if (plan.land == Land::Space) {
		addStationGear(world, plan, spaces, random);
	}
	for (int cell = 0; cell < maze.cellCount() && plan.land != Land::Space; ++cell) { // allí, los tejados son planos
		if (roofs.has(cell)) {
			addRoof(world, roofs, cell, random);
		}
	}
	const bool isNight = skyOf(plan) == Sky::Night;
	const auto isInside = [&](int cell, int direction) {
		const int beyond = maze.neighborOf(cell, direction);
		return beyond >= 0 && spaces[beyond] == Space::Inside;
	};
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (plan.materials[cell] != Material::Field || (spaces[cell] == Space::Open && !maze.isInUse(cell))) {
			continue;
		}
		const Cell place = maze.cellOf(cell);
		const Vec3 corner = {static_cast<double>(place[0]), static_cast<double>(place[1]), static_cast<double>(place[2])};
		const bool isWalled = std::any_of(std::begin(kSides), std::end(kSides), [&](int direction) { return isInside(cell, direction); });
		if (spaces[cell] == Space::Grove) {
			// Dos árboles, o cipreses si tiene un edificio al lado, para que las copas no se metan en él.
			for (const double side : {0.28, 0.72}) {
				const Vec3 foot = corner + Vec3{side, 0, 0.3 + 0.4 * random.next()};
				const int variant = random.below(4);
				const bool isDead = isNight && variant < 2 && plan.land != Land::Space; // de noche dan más miedo
				addTree(world, foot, 0.95 + 0.4 * random.next(), isDead ? kDeadTree : isWalled && plan.land != Land::Space ? kSlimTree : treeFor(plan.land, variant), random);
			}
			continue;
		}
		const bool isBare = maze.hasLink(cell, Down) || maze.hasStair(cell) || plan.burning[cell] || plan.waters[cell] != Water::None;
		if (!isBare) {
			addGrass(world, corner + Vec3{0, 0.001, 0}, plan.land, random);
		}
		for (const int direction : kSides) {
			const int beyond = maze.neighborOf(cell, direction);
			const bool isGrove = beyond >= 0 && spaces[beyond] == Space::Grove;
			const bool isHedge = beyond >= 0 && direction % 2 == 0 && plan.materials[beyond] == Material::Field && maze.isInUse(beyond) && !maze.hasLink(cell, direction) && !maze.hasStair(cell) && !maze.hasStair(beyond);
			if (isGrove || isHedge) {
				Shape shape(values, frameAt(cell, direction), tail);
				if (maze.hasLowWall(cell, direction)) {
					continue; // ya está, más bajo
				}
				if (isDeep(plan.waters[cell])) {
					shape.box({0, 0.95, 0}, {0.5, 0.045, 0.045}, 0, {0.09, 0.16, 0.06}); // son algas, y no salen del agua
				} else {
					addHedgeTop(shape, isHedge, plan.land, random);
				}
			}
		}
	}
	// Alrededor del laberinto, un bosque poco espeso o, en la costa, el mar. En la Luna, peñas.
	const double ground = groundOutside(plan);
	if (plan.land == Land::Coast) {
		addRocks(world, plan, ground, random);
		return;
	}
	if (ground < 0) {
		return;
	}
	constexpr double kNearest = 0.7;
	constexpr double kFarthest = 9;
	const double wide = maze.size[0] + 2 * kFarthest;
	const double deep = maze.size[2] + 2 * kFarthest;
	const bool isJungle = plan.land == Land::Jungle;
	const int count = std::min(isJungle ? 170 : 110, static_cast<int>(wide * deep * (isJungle ? 0.25 : 0.16)));
	for (int i = 0; i < count; ++i) {
		const Vec3 foot = {wide * random.next() - kFarthest, ground, deep * random.next() - kFarthest};
		const double size = 0.9 + 0.7 * random.next();
		const int variant = random.below(12);
		const double away = std::max({-foot[0], foot[0] - maze.size[0], -foot[2], foot[2] - maze.size[2]});
		if (away > kNearest) {
			addTree(world, foot, size * (isJungle ? 1.35 : 1), treeFor(plan.land, variant < 6 ? variant % 2 : variant < 11 ? 2 + variant % 2 : kAutumnOak), random);
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Lo de cada paisaje
// ---------------------------------------------------------------------------------------------

// Un ídolo de piedra con musgo: una cabeza, un tótem de tres caras o una losa con relieves.
void addStatue(Shape& shape, int variant, Random& random) {
	constexpr Color kStone = {0.5, 0.49, 0.42};
	constexpr Color kDark = {0.13, 0.13, 0.1};
	constexpr Color kMoss = {0.24, 0.36, 0.15};
	constexpr double kOut = 0.075; // lo que hay de la pared a su centro
	shape.box({0, 0.02, kOut}, {0.115, 0.02, 0.07}, 0, shade(kStone, 0.75));
	const auto addFace = [&](double foot, double size, const Color& stone) {
		const auto at = [&](double x, double y, double z) { return Vec3{x * size, foot + y * size, kOut + z * size}; };
		const auto addPart = [&](const Vec3& center, const Vec3& half, const Color& color) { shape.box(center, half * size, 0, color); };
		addPart(at(0, 0.13, 0), {0.092, 0.13, 0.055}, stone);
		addPart(at(0, 0.262, -0.005), {0.1, 0.022, 0.06}, shade(stone, 0.85)); // el tocado
		addPart(at(0, 0.185, 0.06), {0.08, 0.018, 0.012}, shade(stone, 1.12)); // las cejas
		addPart(at(0, 0.13, 0.064), {0.02, 0.05, 0.016}, shade(stone, 1.05));  // la nariz
		for (const int side : {-1, 1}) {
			addPart(at(side * 0.045, 0.15, 0.056), {0.022, 0.014, 0.004}, kDark);
			addPart(at(side * 0.1, 0.13, 0.0), {0.012, 0.055, 0.022}, shade(stone, 0.8)); // las orejas
		}
		addPart(at(0, 0.055, 0.057), {0.048, 0.016, 0.004}, kDark);
		for (const double tooth : {-0.03, -0.01, 0.01, 0.03}) {
			addPart(at(tooth, 0.06, 0.06), {0.007, 0.01, 0.003}, shade(stone, 1.2));
		}
	};
	if (variant == 0) {
		addFace(0.04, 1.15, kStone);
	} else if (variant == 1) {
		for (int part = 0; part < 3; ++part) {
			addFace(0.04 + 0.2 * part, 0.72, shade(kStone, 0.88 + 0.14 * part));
		}
	} else {
		shape.box({0, 0.3, kOut - 0.02}, {0.09, 0.26, 0.04}, 0, kStone);
		shape.ball({0, 0.56, kOut - 0.02}, {0.09, 0.05, 0.04}, kStone);
		for (int row = 0; row < 5; ++row) {
			for (const int side : {-1, 1}) { // los signos: un cuadro hundido con algo dentro
				const Vec3 center = {side * 0.042, 0.11 + 0.092 * row, kOut + 0.02};
				shape.box(center, {0.034, 0.036, 0.003}, 0, shade(kStone, 0.62));
				shape.box(center + Vec3{0.012 * spread(random), 0.012 * spread(random), 0.003}, {0.01 + 0.012 * random.next(), 0.01 + 0.012 * random.next(), 0.004}, 0, shade(kStone, 1.15));
			}
		}
	}
	for (int patch = 0; patch < 5; ++patch) {
		shape.ball({0.1 * spread(random), 0.04 + 0.1 * random.next(), kOut + 0.05 + 0.01 * random.next()}, {0.035, 0.014, 0.012}, shade(kMoss, 0.8 + 0.4 * random.next()));
	}
}

// Un muñeco de nieve, con sombrero de copa, con bufanda o con un cubo.
void addSnowman(Shape& shape, int variant) {
	constexpr Color kSnow = {0.9, 0.93, 0.98};
	constexpr Color kCoal = {0.07, 0.07, 0.08};
	constexpr Color kStick = {0.33, 0.23, 0.14};
	constexpr double kOut = 0.085;
	shape.ball({0, 0.085, kOut}, {0.083, 0.083, 0.08}, kSnow);
	shape.ball({0, 0.205, kOut}, {0.063, 0.06, 0.06}, kSnow);
	shape.ball({0, 0.3, kOut}, {0.046, 0.046, 0.046}, kSnow);
	for (const int side : {-1, 1}) {
		shape.box({side * 0.017, 0.314, kOut + 0.042}, {0.005, 0.006, 0.004}, 0, kCoal);
		addLimb(shape, {side * 0.05, 0.215, kOut}, {side * 0.15, 0.29, kOut + 0.02}, 0.006, 0.004, kStick);
		addLimb(shape, {side * 0.12, 0.268, kOut + 0.014}, {side * 0.15, 0.255, kOut + 0.03}, 0.004, 0.002, kStick);
	}
	addLimb(shape, {0, 0.3, kOut + 0.04}, {0, 0.296, kOut + 0.082}, 0.01, 0.001, {0.95, 0.45, 0.1}); // la zanahoria
	for (const double height : {0.18, 0.21, 0.24}) {
		shape.box({0, height, kOut + 0.058}, {0.006, 0.006, 0.005}, 0, kCoal);
	}
	if (variant == 0) {
		shape.lathe({0, 0, kOut}, {{{0.07, 0.335}, {0.068, 0.343}, kCoal}, {{0.042, 0.343}, {0.044, 0.41}, kCoal}, {{0.044, 0.352}, {0.045, 0.365}, {0.7, 0.12, 0.1}}, {{0.044, 0.41}, {0, 0.411}, shade(kCoal, 1.6)}}, false, 14);
		return;
	}
	const Color cloth = variant == 1 ? Color{0.75, 0.13, 0.12} : Color{0.16, 0.34, 0.68};
	shape.lathe({0, 0, kOut}, {{{0.052, 0.248}, {0.054, 0.27}, cloth}, {{0.054, 0.27}, {0.04, 0.275}, shade(cloth, 1.15)}}, false, 14);
	shape.box({0.03, 0.215, kOut + 0.058}, {0.013, 0.04, 0.005}, 0.2, shade(cloth, 0.9));
	if (variant == 2) {
		shape.lathe({0, 0, kOut}, {{{0.048, 0.33}, {0.036, 0.395}, {0.55, 0.58, 0.62}}, {{0.036, 0.395}, {0, 0.396}, {0.4, 0.43, 0.47}}}, false, 14);
	}
}

// Un mástil en una esquina de la celda, con sus velas por encima de las cabezas: desplegadas, recogidas o negras. Los impares van girados. Los
// ejes son los del suelo.
void addMast(Shape& shape, int variant) {
	constexpr Color kWood = {0.42, 0.28, 0.16};
	constexpr Color kRope = {0.55, 0.47, 0.33};
	const bool isTurned = variant % 2 == 1;
	const bool isFurled = variant / 2 == 1;
	const bool isBlack = variant / 2 == 2;
	const Color cloth = isBlack ? Color{0.09, 0.09, 0.1} : Color{0.88, 0.83, 0.7};
	const Vec3 foot = {0.31, 0, 0.31};
	const auto at = [&](double across, double height, double ahead) { return foot + (isTurned ? Vec3{ahead, height, across} : Vec3{across, height, ahead}); };
	shape.lathe(foot, {{{0.05, 0}, {0.045, 0.1}, shade(kWood, 0.7)}, {{0.034, 0.1}, {0.018, 3.35}, kWood}}, true, 8);
	struct Sail {
		double low;
		double high;
		double half; // la mitad de lo ancha que es, arriba
	};
	for (const Sail& sail : {Sail{1.18, 2.12, 0.95}, Sail{2.24, 2.95, 0.68}}) {
		addLimb(shape, at(-sail.half - 0.07, sail.high, 0.03), at(sail.half + 0.07, sail.high, 0.03), 0.018, 0.018, shade(kWood, 0.9)); // la verga
		constexpr int kAcross = 8;
		constexpr int kDown = 6;
		if (isFurled) {
			for (int part = 0; part < 2 * kAcross; ++part) {
				const double x = sail.half * (2 * (part + 0.5) / (2 * kAcross) - 1);
				shape.ball(at(x, sail.high - 0.045, 0.035), isTurned ? Vec3{0.045, 0.045, sail.half / kAcross} : Vec3{sail.half / kAcross, 0.045, 0.045}, shade(cloth, part % 2 == 0 ? 0.9 : 0.75));
			}
			continue;
		}
		const auto point = [&](int column, int row) { // la hincha el viento
			const double s = static_cast<double>(column) / kAcross;
			const double t = static_cast<double>(row) / kDown;
			return at((2 * s - 1) * sail.half * (1 + 0.08 * (1 - t)), sail.low + (sail.high - sail.low) * t, 0.05 + 0.26 * std::sin(kPi * s) * std::sin(kPi * (0.12 + 0.86 * (1 - t))));
		};
		for (int row = 0; row < kDown; ++row) {
			for (int column = 0; column < kAcross; ++column) {
				const Color tone = shade(cloth, (column % 2 == 0 ? 1 : 0.93) * (row == 0 ? 0.92 : 1));
				shape.quad(point(column, row), point(column + 1, row), point(column + 1, row + 1), point(column, row + 1), tone);
			}
		}
		for (const int side : {-1, 1}) { // los cabos
			addLimb(shape, at(side * sail.half * 1.06, sail.low, 0.05), at(side * 0.03, sail.low - 0.3, 0.02), 0.005, 0.005, kRope);
		}
	}
	const Vec3 top = at(0, 3.3, 0);
	const Color flag = isBlack ? cloth : Color{0.72, 0.13, 0.11};
	for (int part = 0; part < 6; ++part) {
		const auto edge = [&](int index, double height) { return at(0.02 + 0.06 * index, 3.3 + height * (1 - index / 6.5), 0.03 * std::sin(1.3 * index)); };
		shape.quad(edge(part, -0.12), edge(part + 1, -0.12), edge(part + 1, 0), edge(part, 0), shade(flag, part % 2 == 0 ? 1 : 0.85));
	}
	shape.ball(top + Vec3{0, 0.06, 0}, {0.025, 0.025, 0.025}, {0.85, 0.66, 0.26});
}

// La proa de un barco, delante de la pared de una celda. El barco mide una, dos o tres celdas de ancho; de dos, su pared es la primera. Las tres
// últimas llevan bauprés y mascarón. En los ejes de la pared, mirando hacia fuera.
void addProw(Shape& shape, int variant) {
	constexpr Color kPlank = {0.44, 0.29, 0.16};
	constexpr Color kGold = {0.86, 0.66, 0.24};
	constexpr int kRows = 8;
	constexpr int kParts = 8;
	constexpr double kRail = 0.3; // lo que sube por encima de la cubierta
	const double half = (1 + variant % 3) / 2.0;
	const double middle = variant % 3 == 1 ? 0.5 : 0;
	const auto lengthAt = [&](double height) { return (0.72 + 0.42 * height) * (0.8 + 0.3 * half); }; // se va abriendo hacia arriba
	const auto at = [&](int side, double share, double height) {
		const double wide = half * std::pow(1 - share, 0.62) * (0.9 + 0.1 * std::min(1.0, height));
		return Vec3{middle + side * wide, height, lengthAt(height) * share};
	};
	for (int row = 0; row < kRows; ++row) {
		const double low = (1 + kRail) * row / kRows;
		const double high = (1 + kRail) * (row + 1) / kRows;
		const Color tone = row == kRows - 2 ? kGold : shade(kPlank, row % 2 == 0 ? 0.92 : 1.12);
		for (int part = 0; part < kParts; ++part) {
			const double from = static_cast<double>(part) / kParts;
			const double to = static_cast<double>(part + 1) / kParts;
			for (const int side : {-1, 1}) {
				const Vec3 a = at(side, from, low);
				const Vec3 b = at(side, to, low);
				const Vec3 c = at(side, to, high);
				const Vec3 d = at(side, from, high);
				if (side > 0) {
					shape.quad(a, b, c, d, shade(tone, 0.88), tone);
				} else {
					shape.quad(b, a, d, c, shade(tone, 0.88), tone);
				}
			}
		}
	}
	for (int part = 0; part < kParts; ++part) { // la cubierta
		const double from = static_cast<double>(part) / kParts;
		const double to = static_cast<double>(part + 1) / kParts;
		shape.quad(at(-1, from, 0.99), at(1, from, 0.99), at(1, to, 0.99), at(-1, to, 0.99), shade(kPlank, part % 2 == 0 ? 1.3 : 1.15));
	}
	addLimb(shape, {middle, 0, lengthAt(0)}, {middle, 1 + kRail, lengthAt(1 + kRail)}, 0.03, 0.035, shade(kPlank, 0.65)); // la roda
	if (variant >= 3) {
		addLimb(shape, {middle, 1.05, 0.6 * lengthAt(1)}, {middle, 1.75, lengthAt(1) + 0.85}, 0.045, 0.02, shade(kPlank, 0.8));
		shape.ball({middle, 1.02, lengthAt(1) + 0.06}, {0.05, 0.1, 0.06}, kGold);
		shape.ball({middle, 1.16, lengthAt(1) + 0.09}, {0.04, 0.045, 0.045}, kGold);
	}
}

// El eje de un molino, que asoma de su pared. Las aspas, que giran, las dibuja scene_builder.cpp.
void addMillShaft(Shape& shape) {
	constexpr Color kWood = {0.36, 0.25, 0.15};
	shape.box({0, kSailsHeight, 0.02}, {0.16, 0.16, 0.02}, 0, shade(kWood, 0.8));
	addLimb(shape, {0, kSailsHeight, 0}, {0, kSailsHeight, kSailsOut + 0.03}, 0.05, 0.04, kWood);
}

// ---------------------------------------------------------------------------------------------
// El castillo
// ---------------------------------------------------------------------------------------------

// Un estandarte que cuelga de una barra, acabado en dos puntas, con un escudo de armas.
void addBanner(Shape& shape, int variant) {
	struct Arms {
		Color field;
		Color mark;
	};
	constexpr Arms kArms[] = {
		{{0.62, 0.07, 0.09}, {0.92, 0.72, 0.25}}, {{0.1, 0.2, 0.52}, {0.9, 0.9, 0.86}}, {{0.08, 0.34, 0.18}, {0.92, 0.75, 0.28}},
		{{0.32, 0.1, 0.42}, {0.86, 0.86, 0.9}}, {{0.12, 0.12, 0.14}, {0.85, 0.2, 0.14}}, {{0.85, 0.65, 0.18}, {0.42, 0.06, 0.08}},
	};
	const auto& [field, mark] = kArms[variant % 6];
	constexpr double kHalf = 0.15;
	constexpr double kTop = 0.86;
	constexpr double kFoot = 0.34;
	constexpr double kTip = 0.24;
	shape.box({0, kTop + 0.012, 0.03}, {kHalf + 0.035, 0.011, 0.011}, 0, {0.4, 0.27, 0.14});
	for (const int side : {-1, 1}) {
		shape.ball({side * (kHalf + 0.045), kTop + 0.012, 0.03}, {0.02, 0.02, 0.02}, {0.85, 0.66, 0.26});
		shape.box({side * 0.1, kTop + 0.012, 0.012}, {0.007, 0.007, 0.012}, 0, {0.25, 0.25, 0.28});
	}
	// La tela hace pliegues: tiras que se acercan y se separan de la pared.
	constexpr int kFolds = 12;
	const auto outOf = [](double x) { return 0.026 + 0.007 * std::sin(34 * x); };
	const auto strip = [&](double from, double to, const auto& lowOf, const auto& highOf, double ahead, const Color& color) {
		for (int fold = 0; fold < kFolds; ++fold) {
			const double a = from + (to - from) * fold / kFolds;
			const double b = from + (to - from) * (fold + 1) / kFolds;
			const Color tone = shade(color, 0.92 + 0.16 * std::cos(34 * (a + b) / 2));
			shape.quad({a, lowOf(a), outOf(a) + ahead}, {b, lowOf(b), outOf(b) + ahead}, {b, highOf(b), outOf(b) + ahead}, {a, highOf(a), outOf(a) + ahead}, shade(tone, 0.85), tone);
		}
	};
	const auto level = [](double height) { return [height](double) { return height; }; };
	const auto footOf = [&](double x) { return kTip + (kFoot - kTip) * (1 - std::abs(x) / kHalf); }; // dos puntas
	strip(-kHalf, kHalf, footOf, level(kTop), 0, field);
	for (const int side : {-1, 1}) { // el ribete
		strip(side * kHalf, side * (kHalf - 0.016), footOf, level(kTop), 0.002, mark);
	}
	constexpr double kMiddle = 0.62;
	const auto disc = [&](double x, double y, double radius, double ahead, const Color& color) {
		constexpr int kTurns = 16;
		const auto rim = [&](int turn) {
			const double angle = 2 * kPi * turn / kTurns;
			const double at = x + radius * std::cos(angle);
			return Vec3{at, y + radius * std::sin(angle), outOf(at) + ahead};
		};
		for (int turn = 0; turn < kTurns; turn += 2) {
			shape.quad({x, y, outOf(x) + ahead}, rim(turn), rim(turn + 1), rim(turn + 2), color);
		}
	};
	switch (variant % 6) {
	case 0: // una torre
		strip(-0.055, 0.055, level(kMiddle - 0.09), level(kMiddle + 0.05), 0.004, mark);
		for (const double x : {-0.055, -0.013, 0.029}) {
			strip(x, x + 0.026, level(kMiddle + 0.05), level(kMiddle + 0.085), 0.004, mark);
		}
		strip(-0.018, 0.018, level(kMiddle - 0.09), level(kMiddle - 0.025), 0.006, field);
		break;
	case 1: // una cruz
		strip(-0.02, 0.02, level(kMiddle - 0.12), level(kMiddle + 0.12), 0.004, mark);
		strip(-0.1, 0.1, level(kMiddle + 0.01), level(kMiddle + 0.05), 0.005, mark);
		break;
	case 2: // tres bandas en punta
		for (const double height : {-0.12, -0.03, 0.06}) {
			const auto peak = [&](double shift) { return [=](double x) { return kMiddle + height + shift + 0.5 * (0.11 - std::abs(x)); }; };
			strip(-0.11, 0.11, peak(-0.02), peak(0.02), 0.004, mark);
		}
		break;
	case 3: // la luna
		disc(0, kMiddle, 0.09, 0.004, mark);
		disc(0.035, kMiddle + 0.018, 0.075, 0.006, field);
		break;
	case 4: // un sol
		for (int ray = 0; ray < 8; ++ray) {
			const double angle = 2 * kPi * ray / 8;
			const Vec3 way = {std::cos(angle), std::sin(angle), 0};
			const Vec3 side = {-way[1], way[0], 0};
			const Vec3 middle = {0, kMiddle, 0.036};
			shape.quad(middle + way * 0.05 - side * 0.02, middle + way * 0.05 + side * 0.02, middle + way * 0.115, middle + way * 0.115, mark);
		}
		disc(0, kMiddle, 0.052, 0.007, mark);
		break;
	default: // cuarteles
		strip(-kHalf + 0.016, 0, level(kMiddle), level(kTop), 0.004, mark);
		strip(0, kHalf - 0.016, [&](double x) { return footOf(x); }, level(kMiddle), 0.004, mark);
		break;
	}
}

// Una armadura de pie en su peana, con una alabarda o con espada y escudo.
void addSuitOfArmor(Shape& shape, int variant) {
	constexpr Color kSteels[] = {{0.62, 0.65, 0.7}, {0.34, 0.36, 0.42}, {0.66, 0.54, 0.3}};
	constexpr Color kPlumes[] = {{0.75, 0.1, 0.1}, {0.14, 0.26, 0.65}, {0.9, 0.88, 0.82}};
	constexpr Color kDark = {0.05, 0.05, 0.06};
	const Color steel = kSteels[variant % 3];
	const Color plume = kPlumes[variant % 3];
	constexpr double kOut = 0.084;
	shape.box({0, 0.015, kOut}, {0.085, 0.015, 0.075}, 0, {0.3, 0.2, 0.12});
	const auto limb = [&](double x, double from, double to, double low, double high, const Color& color) {
		shape.lathe({x, 0, kOut}, {{{low, from}, {high, to}, color}}, false, 10);
	};
	for (const int side : {-1, 1}) {
		const double x = side * 0.03;
		shape.ball({x, 0.04, kOut + 0.016}, {0.02, 0.014, 0.036}, shade(steel, 0.85)); // el pie
		limb(x, 0.04, 0.15, 0.017, 0.023, steel);
		shape.ball({x, 0.155, kOut + 0.007}, {0.023, 0.018, 0.022}, shade(steel, 1.12)); // la rodilla
		limb(x, 0.16, 0.275, 0.021, 0.028, shade(steel, 0.92));
	}
	shape.lathe({0, 0, kOut}, {
		{{0.062, 0.245}, {0.05, 0.31}, shade(steel, 0.82)}, // el faldar
		{{0.05, 0.31}, {0.046, 0.325}, {0.32, 0.2, 0.1}},
		{{0.046, 0.325}, {0.064, 0.42}, steel}, // el peto
		{{0.064, 0.42}, {0.034, 0.468}, shade(steel, 1.05)},
		{{0.034, 0.468}, {0.024, 0.482}, shade(steel, 0.7)},
	}, false, 14);
	for (const int side : {-1, 1}) {
		const double x = side * 0.074;
		shape.ball({side * 0.068, 0.436, kOut}, {0.029, 0.026, 0.03}, shade(steel, 1.12)); // la hombrera
		limb(x, 0.345, 0.43, 0.015, 0.018, steel);
		shape.ball({x, 0.342, kOut}, {0.018, 0.016, 0.019}, shade(steel, 1.05));
		shape.box({x, 0.3, kOut + 0.014}, {0.013, 0.036, 0.014}, 0, shade(steel, 0.92));
		shape.ball({x, 0.262, kOut + 0.024}, {0.017, 0.018, 0.018}, shade(steel, 0.8)); // el guantelete
	}
	// El yelmo, con la rendija para mirar y unos agujeros para respirar.
	shape.ball({0, 0.53, kOut}, {0.038, 0.05, 0.043}, steel);
	shape.box({0, 0.537, kOut + 0.034}, {0.026, 0.0045, 0.009}, 0, kDark);
	shape.box({0, 0.535, kOut + 0.04}, {0.0035, 0.04, 0.005}, 0, shade(steel, 1.2));
	for (const double x : {-0.014, 0.014}) {
		for (const double y : {0.506, 0.518}) {
			shape.box({x, y, kOut + 0.0375}, {0.003, 0.003, 0.003}, 0, kDark);
		}
	}
	for (int feather = 0; feather < 5; ++feather) {
		shape.ball({0, 0.588 + 0.014 * std::sin(0.8 * feather), kOut + 0.026 - 0.02 * feather}, {0.009, 0.021, 0.014}, shade(plume, 0.85 + 0.07 * feather));
	}
	if (variant < 3) { // la alabarda
		constexpr double kSide = 0.098;
		shape.box({kSide, 0.38, kOut + 0.026}, {0.0065, 0.35, 0.0065}, 0, {0.36, 0.23, 0.12});
		shape.quad({kSide, 0.655, kOut + 0.026}, {kSide + 0.05, 0.62, kOut + 0.026}, {kSide + 0.05, 0.735, kOut + 0.026}, {kSide, 0.7, kOut + 0.026}, shade(steel, 1.2));
		shape.quad({kSide, 0.69, kOut + 0.026}, {kSide, 0.665, kOut + 0.026}, {kSide - 0.04, 0.678, kOut + 0.026}, {kSide - 0.04, 0.678, kOut + 0.026}, steel);
		shape.lathe({kSide, 0, kOut + 0.026}, {{{0.012, 0.73}, {0, 0.83}, shade(steel, 1.2)}}, false, 6);
	} else { // el escudo delante y la espada a un lado
		constexpr double kFront = kOut + 0.066;
		shape.quad({-0.062, 0.31, kFront}, {-0.018, 0.21, kFront}, {-0.018, 0.375, kFront + 0.008}, {-0.062, 0.37, kFront}, plume);
		shape.quad({-0.018, 0.21, kFront}, {0.026, 0.31, kFront}, {0.026, 0.37, kFront}, {-0.018, 0.375, kFront + 0.008}, shade(plume, 0.8));
		shape.box({-0.018, 0.33, kFront + 0.008}, {0.036, 0.007, 0.003}, 0, {0.88, 0.7, 0.3});
		shape.box({-0.018, 0.31, kFront + 0.008}, {0.007, 0.06, 0.003}, 0, {0.88, 0.7, 0.3});
		shape.box({0.09, 0.14, kOut + 0.036}, {0.009, 0.11, 0.0025}, 0, shade(steel, 1.25));
		shape.box({0.09, 0.255, kOut + 0.036}, {0.03, 0.006, 0.006}, 0, {0.8, 0.62, 0.25});
		shape.box({0.09, 0.282, kOut + 0.036}, {0.006, 0.022, 0.006}, 0, {0.3, 0.18, 0.1});
	}
}

// En un castillo, los apliques son antorchas, y las lámparas, una rueda de hierro con velas. Las llamas brillan solas; las chispas que suben
// son cosa de cada instante (addTorches, en view/scene_builder.cpp).
void addTorch(Shape& body, Shape& flame, bool isOn) {
	constexpr Color kIron = {0.16, 0.16, 0.18};
	constexpr double kFoot = kSconceHeight - 0.13;
	body.box({0, kSconceHeight - 0.07, 0.006}, {0.022, 0.055, 0.006}, 0, kIron);
	body.box({0, kSconceHeight - 0.075, 0.03}, {0.006, 0.006, 0.026}, 0, kIron);
	body.lathe({0, 0, kTorchOut}, {
		{{0, kFoot - 0.03}, {0.013, kFoot}, {0.34, 0.22, 0.12}},
		{{0.013, kFoot}, {0.02, kSconceHeight - 0.03}, {0.42, 0.28, 0.15}},
		{{0.03, kSconceHeight - 0.045}, {0.036, kSconceHeight - 0.01}, kIron},
		{{0.036, kSconceHeight - 0.01}, {0, kSconceHeight - 0.014}, {0.08, 0.06, 0.05}},
	}, false, 10);
	if (isOn) {
		flame.lathe({0, 0, kTorchOut}, {
			{{0.012, kSconceHeight - 0.012}, {0.028, kSconceHeight + 0.02}, {1, 0.62, 0.18}},
			{{0.028, kSconceHeight + 0.02}, {0.018, kSconceHeight + 0.055}, {1, 0.5, 0.12}},
			{{0.018, kSconceHeight + 0.055}, {0, kSconceHeight + 0.1}, {1, 0.36, 0.08}},
		}, false, 9);
	}
}

void addChandelier(Shape& body, Shape& flame, bool isOn) {
	constexpr Color kIron = {0.16, 0.16, 0.18};
	constexpr double kWheel = 0.915;
	constexpr double kRadius = 0.15;
	constexpr int kCandles = 6;
	body.lathe({0, 0, 0}, {
		{{kRadius, kWheel}, {kRadius, kWheel + 0.014}, kIron},
		{{kRadius, kWheel + 0.014}, {kRadius - 0.014, kWheel + 0.014}, shade(kIron, 1.5)},
		{{kRadius - 0.014, kWheel}, {kRadius, kWheel}, shade(kIron, 0.7)},
	}, false, 24);
	body.box({0, 0.96, 0}, {0.004, 0.04, 0.004}, 0, kIron);
	for (int candle = 0; candle < kCandles; ++candle) {
		const double angle = 2 * kPi * candle / kCandles;
		const Vec3 place = {(kRadius - 0.007) * std::cos(angle), 0, (kRadius - 0.007) * std::sin(angle)};
		if (candle < kCandles / 2) {
			body.box({0, kWheel + 0.005, 0}, {kRadius - 0.01, 0.004, 0.005}, angle, kIron);
		}
		body.lathe(place, {{{0.009, kWheel + 0.012}, {0.008, kWheel + 0.045}, {0.9, 0.86, 0.74}}, {{0.008, kWheel + 0.045}, {0, kWheel + 0.045}, {0.8, 0.74, 0.6}}}, false, 7);
		if (isOn) {
			flame.ball(place + Vec3{0, kWheel + 0.06, 0}, {0.007, 0.015, 0.007}, {1, 0.72, 0.3});
		}
	}
}

} // namespace meshmaze
