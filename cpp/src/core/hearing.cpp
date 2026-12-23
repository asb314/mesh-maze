#include "core/hearing.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

// Más lejos de estas celdas de camino no se oye nada.
constexpr double kHearingRange = 9;
// Lo que se carga a un oído un sonido que viene justo de su lado. Con 1, el otro no oiría nada.
constexpr double kSideShare = 0.85;

} // namespace

Hearing hearGuards(const Session& session) {
	Hearing total;
	const Maze& maze = session.layout(); // las puertas no paran ni a los vigilantes ni a su zumbido
	const Vec3 right = basisOf(session.look()).right;
	for (const Guard& guard : session.guards()) {
		const std::vector<int> path = findPath(maze, session.currentCell(), maze.indexAt(guard.position()));
		const double steps = static_cast<double>(path.size()) - 1;
		const double distance = std::max(length(guard.position() - session.position()), steps - 0.5);
		if (distance >= kHearingRange) {
			continue;
		}
		const double loudness = std::pow(1 - distance / kHearingRange, 2);
		// De dónde viene: del propio vigilante si está al lado; si no, de la primera puerta del camino.
		const Vec3 source = steps <= 1 ? guard.position() : centerOf(maze.cellOf(path[1]));
		const Vec3 way = source - session.position();
		const double side = kSideShare * dot(way, right) / std::max(length(way), 0.3); // -1 izquierda, 1 derecha
		// Con raíces, la fuerza total es la misma venga de donde venga.
		total.left += loudness * std::sqrt((1 - side) / 2);
		total.right += loudness * std::sqrt((1 + side) / 2);
	}
	return {std::min(total.left, 1.0), std::min(total.right, 1.0)};
}

} // namespace meshmaze
