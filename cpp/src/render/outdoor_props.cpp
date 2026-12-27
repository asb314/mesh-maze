#include "render/outdoor_props.h"

#include "core/light.h"
#include "core/outdoors.h"
#include "core/prop.h"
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

// Lo mismo en una casa: una barandilla de madera.
void addBalustrade(Shape& shape, Random& random) {
	constexpr Color kWood = {0.45, 0.31, 0.18};
	constexpr double kTop = 0.47;
	shape.box({0, kRailHeight + 0.01, 0}, {0.5, 0.012, 0.035}, 0, shade(kWood, 0.9));
	shape.box({0, kTop, 0}, {0.5, 0.014, 0.03}, 0, shade(kWood, 1.15));
	for (int post = 0; post < 8; ++post) {
		const double along = (post + 0.5) / 8 - 0.5;
		shape.box({along, (kRailHeight + kTop) / 2, 0}, {0.012, (kTop - kRailHeight) / 2, 0.012}, 0, shade(kWood, 0.85 + 0.25 * random.next()));
	}
}

// Lo alto de un seto, que tiene su grueso. Y si está suelto, sus dos cantos, de arriba abajo.
void addHedgeTop(Shape& shape, bool isLoose, Random& random) {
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

// Matas de hierba y alguna flor, repartidas por la celda.
void addGrass(Shape& shape, const Vec3& corner, Random& random) {
	constexpr int kTufts = 7;
	constexpr Color kFlowers[] = {{0.95, 0.9, 0.85}, {0.95, 0.78, 0.2}, {0.62, 0.4, 0.8}, {0.85, 0.25, 0.22}};
	for (int tuft = 0; tuft < kTufts; ++tuft) {
		const Vec3 foot = corner + Vec3{0.08 + 0.84 * random.next(), 0, 0.08 + 0.84 * random.next()};
		const Color color = shade({0.4, 0.56, 0.2}, 0.7 + 0.5 * random.next());
		for (int blade = 0; blade < 5; ++blade) {
			const double turn = 2 * kPi * random.next();
			const double tall = 0.03 + 0.045 * random.next();
			const Vec3 side = Vec3{std::cos(turn), 0, std::sin(turn)} * 0.004;
			const Vec3 tip = foot + Vec3{0.03 * spread(random), tall, 0.03 * spread(random)};
			shape.quad(foot - side, foot + side, tip + side * 0.2, tip - side * 0.2, shade(color, 0.7), color);
		}
		if (random.next() < 0.22) {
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
		const Material material = materials[cell];
		const bool isHouse = material == Material::Brick || material == Material::Stone || material == Material::Wood || material == Material::Tile || material == Material::Plain;
		const int above = maze.neighborOf(cell, Up);
		return isHouse && spaces[cell] == Space::Inside && maze.isInUse(cell) && (above < 0 || (spaces[above] == Space::Open && !maze.isInUse(above)));
	}
	// ¿Sigue por ese lado el mismo tejado?
	bool goesOn(int cell, int direction) const {
		const int beyond = maze.neighborOf(cell, direction);
		return beyond >= 0 && has(beyond) && materials[beyond] == materials[cell];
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
	const Material material = plan.materials[cell];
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
	const double start = u0 - (isFirst ? kEaves : 0);
	const double stop = u0 + 1 + (isLast ? kEaves : 0);
	std::vector<double> edges = {v0 - (before == 0 ? kEaves : 0)};
	for (int row = 1; row < kRows; ++row) {
		edges.push_back(v0 + static_cast<double>(row) / kRows);
	}
	edges.push_back(v0 + 1 + (after == 0 ? kEaves : 0));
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
			const auto footAt = [&](double v) { return isAlongX ? Vec3{u, base - 0.01, v} : Vec3{v, base - 0.01, u}; };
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
	if (variant == kDeadTree) {
		addDeadTree(shape, base, size, random);
	} else if (variant == kSlimTree) {
		addCypress(shape, base, size, {0.15, 0.32, 0.14}, random);
	} else if (variant == 2 || variant == 3) {
		addPine(shape, base, size, kDarks[variant - 2], random);
	} else {
		addOak(shape, base, size, variant == 5 ? Color{0.78, 0.46, 0.14} : kGreens[variant], random); // el último, en otoño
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

void addScenery(std::vector<float>& values, const Blueprint& plan) {
	const Maze& maze = plan.layout;
	if (!hasOutdoors(plan.materials)) {
		return;
	}
	const std::vector<Space> spaces = spacesOf(maze, plan.materials);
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
		return frame;
	};
	for (const Railing& railing : listRailings(maze, plan.materials)) {
		Shape shape(values, frameAt(railing.cell, railing.direction), tail);
		const bool isHouse = railing.material == Material::Wood || railing.material == Material::Brick || railing.material == Material::Tile || railing.material == Material::Plain;
		if (railing.isBattlement && isHouse) {
			addBalustrade(shape, random);
		} else if (railing.isBattlement) {
			addBattlement(shape, stoneOf(railing.material), random);
		} else {
			addFence(shape, random);
		}
	}
	Shape world(values, {}, tail);
	const RoofPlan roofs = {maze, plan.materials, spaces};
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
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
				const bool isDead = isNight && variant < 2; // de noche dan más miedo
				addTree(world, foot, 0.95 + 0.4 * random.next(), isDead ? kDeadTree : isWalled ? kSlimTree : variant, random);
			}
			continue;
		}
		const bool isBare = maze.hasLink(cell, Down) || plan.burning[cell] || plan.waters[cell] != Water::None;
		if (!isBare) {
			addGrass(world, corner + Vec3{0, 0.001, 0}, random);
		}
		for (const int direction : kSides) {
			const int beyond = maze.neighborOf(cell, direction);
			const bool isGrove = beyond >= 0 && spaces[beyond] == Space::Grove;
			const bool isHedge = beyond >= 0 && direction % 2 == 0 && plan.materials[beyond] == Material::Field && maze.isInUse(beyond) && !maze.hasLink(cell, direction);
			if (isGrove || isHedge) {
				Shape shape(values, frameAt(cell, direction), tail);
				addHedgeTop(shape, isHedge, random);
			}
		}
	}
	// Alrededor del laberinto, un bosque poco espeso.
	const double ground = groundOutside(maze, plan.materials);
	if (ground < 0) {
		return;
	}
	constexpr double kNearest = 0.7;
	constexpr double kFarthest = 9;
	const double wide = maze.size[0] + 2 * kFarthest;
	const double deep = maze.size[2] + 2 * kFarthest;
	const int count = std::min(110, static_cast<int>(wide * deep * 0.16));
	for (int i = 0; i < count; ++i) {
		const Vec3 foot = {wide * random.next() - kFarthest, ground, deep * random.next() - kFarthest};
		const double size = 0.9 + 0.7 * random.next();
		const int variant = random.below(12);
		const double away = std::max({-foot[0], foot[0] - maze.size[0], -foot[2], foot[2] - maze.size[2]});
		if (away > kNearest) {
			addTree(world, foot, size, variant < 6 ? variant % 2 : variant < 11 ? 2 + variant % 2 : 5, random);
		}
	}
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
// son cosa de cada instante (addTorches, en app/scene_builder.cpp).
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
