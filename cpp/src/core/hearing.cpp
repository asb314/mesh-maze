#include "core/hearing.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

// Más lejos de estas celdas de camino no se oye nada.
constexpr double kGuardRange = 9;
constexpr double kExitRange = 10;
// Lo que se carga a un oído un sonido que viene justo de su lado. Con 1, el otro no oiría nada.
constexpr double kSideShare = 0.85;

// Cómo llega un sonido desde un punto, siguiendo los pasos de `maze`.
Hearing hearFrom(const Session& session, const Maze& maze, const Vec3& point, double range) {
	const std::vector<int> path = findPath(maze, session.currentCell(), maze.indexAt(point));
	if (path.empty()) {
		return {};
	}
	const double steps = static_cast<double>(path.size()) - 1;
	// Por un teletransporte puede estar mucho más cerca que en línea recta.
	bool isStraight = true;
	for (std::size_t i = 1; i < path.size(); ++i) {
		isStraight = isStraight && maze.jumpFrom(path[i - 1]) != path[i];
	}
	const double distance = std::max(isStraight ? length(point - session.position()) : 0, steps - 0.5);
	if (distance >= range) {
		return {};
	}
	const double loudness = std::pow(1 - distance / range, 2);
	// De dónde viene: del propio punto si está al lado; si no, de la primera puerta del camino.
	const Vec3 source = steps <= 1 ? point : centerOf(maze.cellOf(path[1]));
	const Vec3 way = source - session.position();
	const Vec3 right = basisOf(session.look()).right;
	const double side = kSideShare * dot(way, right) / std::max(length(way), 0.3); // -1 izquierda, 1 derecha
	// Con raíces, la fuerza total es la misma venga de donde venga.
	return {loudness * std::sqrt((1 - side) / 2), loudness * std::sqrt((1 + side) / 2)};
}

} // namespace

Hearing hearGuards(const Session& session) {
	Hearing total;
	for (const Guard& guard : session.guards()) {
		if (!guard.isAlive()) {
			continue;
		}
		// Las puertas no paran ni a los vigilantes ni a su zumbido: por eso, layout().
		const Hearing one = hearFrom(session, session.layout(), guard.position(), kGuardRange);
		total.left += one.left;
		total.right += one.right;
	}
	return {std::min(total.left, 1.0), std::min(total.right, 1.0)};
}

Hearing hearExit(const Session& session) {
	const Maze& maze = session.maze();
	return hearFrom(session, maze, centerOf(maze.cellOf(session.goal())), kExitRange);
}

double measureEcho(const Session& session) {
	const Maze& maze = session.walls();
	int longest = 0;
	for (const int forward : {East, Up, South}) {
		// Celdas seguidas en línea recta, hacia un lado y hacia el otro.
		int run = 1;
		for (const int direction : {forward, oppositeOf(forward)}) {
			for (int cell = session.currentCell(); maze.hasLink(cell, direction); ++run) {
				cell = maze.neighborOf(cell, direction);
			}
		}
		longest = std::max(longest, run);
	}
	return std::clamp((longest - 2) / 5.0, 0.0, 1.0);
}

} // namespace meshmaze
