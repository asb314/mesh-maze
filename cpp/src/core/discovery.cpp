#include "core/discovery.h"

#include "core/trig.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace meshmaze {

namespace {

constexpr int kGlances = 4;			  // en cada instante; son 480 por segundo
constexpr double kScreenShape = 1.78; // ancho entre alto
// Hasta cuántas celdas se distinguen las paredes, según la luz de su celda (Light), y con la linterna, si apunta ahí.
constexpr double kReach[] = {10, 5, 1.3, 10};
static_assert(std::size(kReach) == kLightCount);
constexpr double kBeamReach = 7;
constexpr double kBeamCosine = 0.88;
constexpr double kFogReach = 2.2; // a través de cuánta niebla se distingue algo

// Los números 0, 1, 2... repartidos entre -1 y 1 sin dejar huecos ni repetirse.
double spreadOut(unsigned number, double step) {
	const double place = number * step;
	return 2 * (place - std::floor(place)) - 1;
}

// Sigue una mirada de celda en celda, hasta que topa con algo. Cada vez que sale de una celda, llama a `cross` con la celda, el
// lado por el que sale, a qué distancia y a qué celda pasa, o -1 si no hay por dónde. Si devuelve false, se acaba.
template <typename Cross>
void followGlance(const Maze& walls, bool gravity, const Vec3& eye, const Vec3& aim, Cross cross) {
	// La mirada pasa de una celda a otra al cruzar un número entero en alguno de los ejes. `next` es a qué distancia
	// cruza el siguiente de cada eje, y `stride`, lo que hay entre uno y otro.
	int cell = walls.indexAt(eye);
	const Cell from = walls.cellOf(cell);
	Vec3 next;
	Vec3 stride;
	for (int axis = 0; axis < 3; ++axis) {
		const bool isMoving = std::abs(aim[axis]) > 1e-9;
		stride[axis] = isMoving ? 1 / std::abs(aim[axis]) : std::numeric_limits<double>::infinity();
		next[axis] = isMoving ? (from[axis] + (aim[axis] > 0 ? 1 : 0) - eye[axis]) / aim[axis] : stride[axis];
	}
	constexpr double kEdge = 1e-6;
	double entered = 0; // a qué distancia ha entrado en la celda
	while (true) {
		const int axis = next[0] < next[1] ? (next[0] < next[2] ? 0 : 2) : (next[1] < next[2] ? 1 : 2);
		const double distance = next[axis];
		const int direction = axis * 2 + (aim[axis] > 0 ? 0 : 1);
		const Vec3 point = eye + aim * distance;
		if (aim[1] > 0 && walls.isOverhead(cell, point)) { // antes de salir da en el techo, que está más bajo
			cross(cell, Up, (walls.cellOf(cell)[1] + walls.ceilingOf(cell) - eye[1]) / aim[1], -1);
			return;
		}
		if (!walls.platforms.empty() && std::abs(aim[1]) > 1e-9) { // o en la plataforma de un montacargas
			const double from = eye[1] + aim[1] * entered;
			const Maze::Platform* platform = walls.platformBetween(cell, std::min(from, point[1]) - kEdge, std::max(from, point[1]) + kEdge);
			if (platform) {
				cross(cell, aim[1] > 0 ? Up : Down, (platform->height - eye[1]) / aim[1], -1);
				return;
			}
		}
		if (walls.hasRelief(cell)) { // o en los peldaños, o en un suelo elevado
			const Vec3 start = eye + aim * entered;
			const double above = std::max(0.0, start[1] - walls.floorIn(cell, start));
			const double below = walls.floorIn(cell, point) - point[1];
			if (below > kEdge) {
				cross(cell, Down, entered + (distance - entered) * above / (above + below), -1);
				return;
			}
		}
		int beyond = -1;
		if (walls.hasLink(cell, direction) && !(gravity && axis == 1 && !walls.isInOpening(cell, direction, point))) {
			beyond = walls.neighborOf(cell, direction);
		} else if (walls.isOpenAt(cell, direction, point)) {
			beyond = walls.beyondWindow(cell, direction);
		}
		if (beyond >= 0 && walls.isOverhead(beyond, point)) {
			beyond = -1; // da en la pared que hay sobre la boca de un pasadizo bajo, o en el canto de un techo
		}
		if (beyond >= 0 && walls.raiseAt(beyond) > 0 && point[1] < walls.floorIn(beyond, point)) {
			beyond = -1; // o en el canto de un suelo elevado
		}
		if (!cross(cell, direction, distance, beyond) || beyond < 0) {
			return;
		}
		cell = beyond;
		entered = distance;
		next[axis] += stride[axis];
	}
}

} // namespace

bool isInSight(const Maze& walls, bool gravity, const Vec3& from, const Vec3& to) {
	const Vec3 eye = walls.unbent(from); // las miradas van por la cuadrícula recta: basta con acercarse
	const Vec3 point = walls.unbent(to);
	const Vec3 way = point - eye;
	const double range = length(way);
	bool isReached = false;
	followGlance(walls, gravity, eye, way * (1 / std::max(range, 1e-6)), [&](int, int, double distance, int) {
		isReached = distance >= range; // aún no ha salido de la celda en la que está el punto
		return !isReached;
	});
	return isReached;
}

bool isPersonInSight(const Maze& walls, bool gravity, const Vec3& eye, const Vec3& person) {
	const Vec3 way = person - eye;
	const double range = std::max(1e-6, std::hypot(way[0], way[2]));
	const Vec3 side = {0.12 * way[2] / range, 0, -0.12 * way[0] / range};
	const Vec3 points[] = {person, person + side, person - side, person + Vec3{0, 0.12, 0}, person - Vec3{0, 0.3, 0}};
	return std::any_of(std::begin(points), std::end(points), [&](const Vec3& point) { return isInSight(walls, gravity, eye, point); });
}

void Discovery::enter(int cell) {
	m_sides[cell] = (1 << kDirectionCount) - 1;
	m_insides[cell] = true;
}

void Discovery::learn(const Maze& layout) {
	for (int cell = 0; cell < layout.cellCount(); ++cell) {
		if (layout.links[cell] != 0) {
			enter(cell);
		}
	}
}

bool Discovery::knowsSide(const Maze& maze, int cell, int direction) const {
	const int neighbor = maze.neighborOf(cell, direction);
	return hasSeen(cell, direction) || (neighbor >= 0 && hasSeen(neighbor, oppositeOf(direction)));
}

void Discovery::look(const Maze& walls, bool gravity, const Vec3& eye, const Look& look, const std::vector<Light>& lights, const Blueprint& plan, bool hasFlashlightOn) {
	const Basis basis = basisOf(look);
	const double half = sine(kFieldOfView / 2) / cosine(kFieldOfView / 2);
	const Vec3 from = walls.unbent(eye); // como en isInSight
	for (int i = 0; i < kGlances; ++i) {
		++m_glances;
		const double across = spreadOut(m_glances, 0.754877666) * half * kScreenShape;
		const double upward = spreadOut(m_glances, 0.569840291) * half;
		const Vec3 way = basis.forward + basis.right * across + basis.up * upward;
		const Vec3 aim = way * (1 / length(way));
		const bool isInBeam = hasFlashlightOn && dot(aim, basis.forward) > kBeamCosine;
		const auto isVisible = [&](int cell, double distance) {
			return distance < kReach[static_cast<int>(lights[cell])] || (isInBeam && distance < kBeamReach);
		};

		const auto isPlace = [&](int cell) { return walls.airs.empty() || walls.isInUse(cell) || plan.layout.isHollow(cell); }; // por el aire libre pasa la mirada, pero no hay nada que apuntar
		double fog = 0; // la que lleva atravesada
		double passed = 0;
		followGlance(walls, gravity, from, aim, [&](int cell, int direction, double distance, int beyond) {
			fog += plan.isMisty(cell) ? distance - passed : 0;
			passed = distance;
			if (distance > kReach[0] || fog > kFogReach) {
				return false;
			}
			if (isPlace(cell) && isVisible(cell, distance)) {
				m_sides[cell] |= static_cast<std::uint8_t>(1 << direction);
			}
			if (beyond >= 0 && isPlace(beyond)) {
				m_insides[beyond] = true;
				if (isVisible(beyond, distance)) {
					m_sides[beyond] |= static_cast<std::uint8_t>(1 << oppositeOf(direction));
				}
			}
			return true;
		});
	}
}

} // namespace meshmaze
