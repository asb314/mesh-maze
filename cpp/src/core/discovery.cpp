#include "core/discovery.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace meshmaze {

namespace {

constexpr int kGlances = 4;			  // en cada instante; son 480 por segundo
constexpr double kScreenShape = 1.78; // ancho entre alto
// Hasta cuántas celdas se distinguen las paredes, según la luz de su celda (Light), y con la linterna, si apunta ahí.
constexpr double kReach[] = {10, 5, 1.3};
static_assert(std::size(kReach) == kLightCount);
constexpr double kBeamReach = 7;
constexpr double kBeamCosine = 0.88;
constexpr double kFogReach = 2.2; // a través de cuánta niebla se distingue algo

// Los números 0, 1, 2... repartidos entre -1 y 1 sin dejar huecos ni repetirse.
double spreadOut(unsigned number, double step) {
	const double place = number * step;
	return 2 * (place - std::floor(place)) - 1;
}

} // namespace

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

void Discovery::look(const Maze& walls, bool gravity, const Vec3& eye, const Look& look, const std::vector<Light>& lights, const std::vector<bool>& foggy, bool hasFlashlightOn) {
	const Basis basis = basisOf(look);
	const double half = std::tan(kFieldOfView / 2);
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

		// La mirada pasa de una celda a otra al cruzar un número entero en alguno de los ejes. `next` es a qué distancia
		// cruza el siguiente de cada eje, y `stride`, lo que hay entre uno y otro.
		int cell = walls.indexAt(eye);
		const Cell from = walls.cellOf(cell);
		Vec3 next;
		Vec3 stride;
		double fog = 0; // la que lleva atravesada
		double passed = 0;
		for (int axis = 0; axis < 3; ++axis) {
			const bool isMoving = std::abs(aim[axis]) > 1e-9;
			stride[axis] = isMoving ? 1 / std::abs(aim[axis]) : std::numeric_limits<double>::infinity();
			next[axis] = isMoving ? (from[axis] + (aim[axis] > 0 ? 1 : 0) - eye[axis]) / aim[axis] : stride[axis];
		}
		while (true) {
			const int axis = next[0] < next[1] ? (next[0] < next[2] ? 0 : 2) : (next[1] < next[2] ? 1 : 2);
			const double distance = next[axis];
			fog += foggy[cell] ? distance - passed : 0;
			passed = distance;
			if (distance > kReach[0] || fog > kFogReach) {
				break;
			}
			const int direction = axis * 2 + (aim[axis] > 0 ? 0 : 1);
			if (isVisible(cell, distance)) {
				m_sides[cell] |= static_cast<std::uint8_t>(1 << direction);
			}
			const Vec3 point = eye + aim * distance;
			if (walls.hasLink(cell, direction) && !(gravity && axis == 1 && !isInHatch(point))) {
				cell = walls.neighborOf(cell, direction);
			} else if (const int beyond = walls.beyondWindow(cell, direction); beyond >= 0 && isInWindow(point, axis)) {
				cell = beyond;
			} else {
				break;
			}
			m_insides[cell] = true;
			if (isVisible(cell, distance)) {
				m_sides[cell] |= static_cast<std::uint8_t>(1 << oppositeOf(direction));
			}
			next[axis] += stride[axis];
		}
	}
}

} // namespace meshmaze
