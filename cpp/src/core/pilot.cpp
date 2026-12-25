#include "core/pilot.h"

#include "core/session.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace meshmaze {

namespace {

constexpr double kWaitOffset = 0.2;	   // lo que se acerca, desde el medio de la celda, a una puerta que se está abriendo
constexpr double kOpenEnough = 0.85;   // y cuánto tiene que haberse abierto para pasar
constexpr double kHatchMargin = 0.06;  // lo centrado que hay que estar para pasar por una trampilla
constexpr double kHeightMargin = 0.25; // y a qué distancia de media altura, para pasar por un lado

// ¿Hay ahí una puerta que aún no deja pasar?
template <typename Doors>
bool isShut(const Maze& maze, const Doors& doors, int from, int to) {
	return std::any_of(doors.begin(), doors.end(), [&](const auto& door) {
		return maze.joins(door.cell, door.direction, from, to) && (!door.isOpen || door.openness < kOpenEnough);
	});
}

} // namespace

Steering steer(const Session& session, const std::vector<int>& path) {
	const Maze& maze = session.maze();
	const int current = session.currentCell();
	const Vec3 center = centerOf(maze.cellOf(current));
	Steering steering;
	steering.target = center;
	steering.sight = center;
	steering.isLost = path.empty();
	if (path.size() < 2 || maze.jumpFrom(current) == path[1]) {
		// Lo que busca está en el medio de esta celda: una llave, el ídolo, un teletransporte... o una palanca, y tira de ella.
		const int lever = session.leverHere();
		steering.pullsLever = path.size() == 1 && lever >= 0 && !session.locks()[lever].isOpen;
		return steering;
	}

	const Vec3& here = session.position();
	const Vec3 next = centerOf(maze.cellOf(path[1]));
	const Vec3 way = next - center; // mide 1 y va por un solo eje
	const bool isVertical = way[1] != 0;
	const bool isWaiting = isShut(session.layout(), session.locks(), current, path[1]) || isShut(session.layout(), session.doors(), current, path[1]);
	steering.sight = centerOf(maze.cellOf(path[std::min<std::size_t>(path.size() - 1, 2)]));
	if (isVertical && session.hasGravity()) {
		// Por la trampilla, que está en una esquina: primero se pone debajo o encima. Ahí ya se abre la puerta, si la hay.
		const Vec3 corner = {std::floor(center[0]) + kHatchCenter, center[1], std::floor(center[2]) + kHatchCenter};
		const bool isCentered = std::hypot(corner[0] - here[0], corner[2] - here[2]) < kHatchMargin;
		steering.target = isCentered && !isWaiting ? corner + way : corner;
	} else if (!isVertical && std::abs(here[1] - center[1]) > kHeightMargin) {
		steering.target = {here[0], center[1], here[2]}; // viene de otra planta: antes, a media altura
	} else {
		steering.target = isWaiting ? center + way * kWaitOffset : next;
	}
	return steering;
}

} // namespace meshmaze
