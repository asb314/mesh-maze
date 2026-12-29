#include "core/traveler.h"

#include "core/trig.h"

#include <algorithm>
#include <numbers>

namespace meshmaze {

namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kTurnSpeed = 7;   // radianes por segundo
constexpr double kStrideSpeed = 6; // lo deprisa que echa a andar y se para
constexpr double kWaitingPlace = 0.15; // dónde espera a una prensa: a eso del centro de su celda

// Punto al que ir para pasar de una celda a la vecina: un poco más allá de la puerta, para que cambie de celda, y a esa
// distancia de su centro.
Vec3 gateOf(const Maze& maze, bool gravity, int cell, int next, const Vec3& position, double lane) {
	const Vec3 center = centerOf(maze.cellOf(cell));
	const Vec3 step = centerOf(maze.cellOf(next)) - center;
	if (!gravity || step[1] == 0) {
		const Vec3 side = step[1] == 0 ? Vec3{-step[2], 0, step[0]} : Vec3{1, 0, 0};
		const bool isBent = step[1] == 0 && (maze.isBentCell(cell) || maze.isBentCell(next)); // con las esquinas apartadas, la puerta puede estar más allá
		return center + step * (isBent ? 0.55 + kMostBend * kBendStep : 0.55) + side * lane;
	}
	const int stair = step[1] > 0 ? cell : next;
	if (maze.hasStair(stair)) { // por los peldaños, hasta un poco más allá de la mitad
		const int way = maze.stairAt(stair);
		Vec3 half = center;
		half[axisOf(way)] += signOf(way) * step[1] * 0.05;
		half[axisOf(way) == 0 ? 2 : 0] += lane;
		half[1] = maze.slopeIn(cell, half) + 0.5;
		return half;
	}
	// Por una trampilla: primero se pone debajo (o encima) y luego sube o baja.
	const double aside = maze.hasShaft(step[1] > 0 ? cell : next) ? 0 : kHatchCenter - 0.5;
	const Vec3 hatch = {center[0] + aside, position[1], center[2] + aside};
	return length(hatch - position) > 0.01 ? hatch : hatch + Vec3{0, center[1] + step[1] * 0.55 - position[1], 0};
}

} // namespace

void Traveler::placeIn(const Maze& maze, int cell) {
	m_now.position = centerOf(maze.cellOf(cell)) + Vec3{0, maze.raiseOf(cell), 0};
	m_now.stride = 0;
	int longest = 0;
	for (const int direction : {North, East, South, West}) {
		int steps = 0;
		for (int next = cell; maze.hasLink(next, direction); next = maze.neighborOf(next, direction)) {
			++steps;
		}
		if (steps > longest) {
			longest = steps;
			m_now.yaw = direction == North ? 0 : direction == East ? kPi / 2 : direction == South ? kPi : -kPi / 2;
		}
	}
	m_previous = m_now;
}

bool Traveler::moveTo(const Maze& layout, bool gravity, int cell, const Vec3& point, double distance, double lane, bool isRash) {
	// Las cuentas, como si todos los suelos estuvieran abajo; al final, a la altura del que pisa.
	const auto raiseAt = [&](const Vec3& place) { return gravity ? layout.raiseUnder(place) : 0; };
	Vec3 position = m_now.position;
	position[1] -= raiseAt(position);
	Vec3 goal = point;
	goal[1] -= raiseAt(point);
	const int current = layout.indexAt(position);
	if (current != cell) {
		if (m_routeFrom != current || m_routeTo != cell || !layout.areLinked(current, m_routeNext)) {
			const std::vector<int> path = findPath(layout, current, cell);
			if (path.empty()) {
				return false; // el jugador, con el truco de las paredes, se ha metido donde no se llega; o se ha cerrado el paso
			}
			m_routeFrom = current;
			m_routeTo = cell;
			m_routeNext = path[1];
		}
		const Maze::Peril peril = layout.perilOf(m_routeNext);
		if (peril == Maze::Peril::Now || (peril == Maze::Peril::Soon && !isRash)) {
			const Vec3 center = centerOf(layout.cellOf(current));
			goal = center + (centerOf(layout.cellOf(m_routeNext)) - center) * kWaitingPlace;
		} else {
			goal = gateOf(layout, gravity, current, m_routeNext, position, lane);
		}
	}
	const Vec3 way = goal - position;
	const double left = length(way);
	if (gravity && std::abs(way[1]) > 0.9 * left) {
		distance *= m_climb; // va casi en vertical: está en una trampilla
	}
	position = left <= distance ? goal : position + way * (distance / left);
	const std::optional<double> slope = gravity ? layout.slopeAt(position) : std::nullopt;
	position[1] = slope ? *slope + 0.5 : position[1] + raiseAt(position); // pisa los peldaños, o el suelo que haya
	m_now.position = left <= distance && current == cell && !slope ? point : position; // al llegar, justo ahí: hay quien lo comprueba
	return true;
}

void Traveler::finish(double seconds, const std::optional<Vec3>& gaze) {
	const Vec3 step = m_now.position - m_previous.position;
	const double distance = length(step);
	m_now.walked += distance;
	const double change = distance > 1e-9 ? kStrideSpeed * seconds : -kStrideSpeed * seconds;
	m_now.stride = std::clamp(m_now.stride + change, 0.0, 1.0);

	const Vec3 way = gaze ? *gaze - m_now.position : step;
	if (lengthOf(way[0], way[2]) < 1e-6) {
		return; // quieto, o subiendo recto: sigue mirando a donde miraba
	}
	// Por el lado más corto. El ángulo no se recorta a una vuelta: así stanceAt puede mezclar dos seguidos.
	const double turn = std::remainder(angleOf(way[0], -way[2]) - m_now.yaw, 2 * kPi);
	m_now.yaw += std::clamp(turn, -kTurnSpeed * seconds, kTurnSpeed * seconds);
}

int Traveler::facing() const {
	const double turn = std::remainder(m_now.yaw, 2 * kPi);
	return std::abs(turn) < kPi / 4 ? North : std::abs(turn) > 3 * kPi / 4 ? South : turn > 0 ? East : West;
}

Stance Traveler::stanceAt(double blend) const {
	const auto mix = [&](double before, double after) { return before + (after - before) * blend; };
	return {
		m_previous.position + (m_now.position - m_previous.position) * blend,
		mix(m_previous.yaw, m_now.yaw),
		mix(m_previous.walked, m_now.walked),
		mix(m_previous.stride, m_now.stride),
	};
}

} // namespace meshmaze
