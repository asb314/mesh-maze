#include "core/movement.h"

#include <algorithm>

namespace meshmaze {

namespace {

// Velocidades en celdas por segundo.
constexpr double kFlySpeed = 1.9;
constexpr double kWalkSpeed = 1.7;
constexpr double kClimbSpeed = 1.3;
constexpr double kJumpSpeed = 1.5;
constexpr double kFallLimit = 6;
constexpr double kGravity = 6;
// Margen para agarrarse a la escalera desde arriba y para asomar los pies sobre el suelo.
constexpr double kGrip = 0.03;
// Lo que quedan los pies por encima de un suelo.
constexpr double kSkin = 0.001;

bool isInsideHatch(double value) {
	const double rest = value - std::floor(value);
	return rest > kHatchFrom && rest < kHatchTo;
}

} // namespace

Vec3 standIn(const Maze& maze, int index) {
	const Cell cell = maze.cellOf(index);
	const double side = maze.hasLink(index, Down) || maze.hasLift(index) ? 0.2 : 0.5; // ni sobre la trampilla ni sobre el ascensor
	return {cell[0] + side, cell[1] + kWalkBody.below + kSkin, cell[2] + side};
}

bool isOnLadder(const Maze& maze, const Vec3& position) {
	if (!isInsideHatch(position[0]) || !isInsideHatch(position[2])) {
		return false;
	}
	const double feet = position[1] - kWalkBody.below;
	for (const double height : {feet - kGrip, feet + kGrip}) {
		const int level = static_cast<int>(std::floor(height));
		if (level < 0 || level >= maze.size[1]) {
			continue;
		}
		const Cell cell = {static_cast<int>(position[0]), level, static_cast<int>(position[2])};
		if (maze.hasLink(maze.indexOf(cell), Up) && !maze.hasLift(maze.indexOf(cell))) {
			return true;
		}
	}
	return false;
}

Walker stepWalk(const Maze& maze, const Walker& walker, double walkX, double walkZ, bool up, bool down, double seconds, double platform) {
	// Se agarra a la escalera al subir o bajar por ella, y sigue agarrado al soltar las teclas.
	const bool climbing = isOnLadder(maze, walker.position) && (up || down || walker.climbing);

	double speed = std::max(-kFallLimit, walker.fallSpeed - kGravity * seconds);
	if (climbing) {
		speed = kClimbSpeed * (static_cast<int>(up) - static_cast<int>(down));
	} else if (up && walker.grounded) {
		speed = kJumpSpeed;
	}

	// 1. Movimiento horizontal.
	Vec3 walk = {walkX * kWalkSpeed * seconds, 0, walkZ * kWalkSpeed * seconds};
	if (climbing && speed != 0 && walk[0] == 0 && walk[2] == 0) {
		// Al trepar sin andar se centra en la trampilla, para no engancharse en el borde.
		const double reach = kWalkSpeed * seconds;
		for (const int axis : {0, 2}) {
			const double center = std::floor(walker.position[axis]) + kHatchCenter;
			walk[axis] = std::clamp(center - walker.position[axis], -reach, reach);
		}
	}
	const Vec3 moved = moveBody(maze, walker.position, walk, kWalkBody);
	const Vec3 missing = walker.position + walk - moved;
	if (climbing && !up && !down && std::abs(missing[0]) + std::abs(missing[2]) > 1e-9) {
		// Agarrado y empujando contra el borde de la trampilla: sube, para no quedarse atascado.
		speed = kClimbSpeed;
	}

	// 2. Movimiento vertical.
	double rise = speed * seconds;
	const double feet = moved[1] - kWalkBody.below;
	const bool isHeld = isInHatch(moved) && feet > platform - kGrip && feet + rise < platform + kSkin;
	rise = isHeld ? platform + kSkin - feet : rise;
	Vec3 position = moveBody(maze, moved, {0, rise, 0}, kWalkBody);
	if (climbing && speed > 0 && !isOnLadder(maze, position)) {
		// Se acabó la escalera: se queda arriba, agarrado, hasta que eche a andar.
		position = moved;
	}

	const bool blocked = isHeld || std::abs(position[1] - moved[1] - rise) > 1e-9;
	Walker next;
	next.position = position;
	next.fallSpeed = blocked ? 0 : speed;
	next.grounded = blocked && speed <= 0;
	next.climbing = climbing && !next.grounded && isOnLadder(maze, position);
	return next;
}

Vec3 stepFlight(const Maze& maze, const Vec3& position, const Vec3& direction, double strength, double seconds, bool throughWalls, const Body& body) {
	const double size = length(direction);
	if (size < 1e-6) {
		return position;
	}
	const Vec3 move = direction * (kFlySpeed * strength * seconds / size);
	if (!throughWalls) {
		return moveBody(maze, position, move, body);
	}
	Vec3 moved = position + move;
	for (int axis = 0; axis < 3; ++axis) {
		moved[axis] = std::clamp(moved[axis], kFlyBody.side, maze.size[axis] - kFlyBody.side);
	}
	return moved;
}

} // namespace meshmaze
