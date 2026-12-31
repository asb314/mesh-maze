#include "core/movement.h"

#include <algorithm>

namespace meshmaze {

namespace {

// Velocidades en celdas por segundo.
constexpr double kWalkSpeed = 1.7;
constexpr double kClimbSpeed = 1.3;
constexpr double kJumpSpeed = 1.5;
constexpr double kFallLimit = 6;
constexpr double kCrouchPace = 0.5;	  // a qué parte de su velocidad anda agachado
constexpr double kCrouchSeconds = 0.18; // lo que tarda en agacharse
constexpr double kGravity = 6;
// Margen para agarrarse a la escalera desde arriba y para asomar los pies sobre el suelo.
constexpr double kGrip = 0.03;
// Lo que quedan los pies por encima de un suelo.
constexpr double kSkin = 0.001;
// En una escalera de peldaños no se choca con lo que está más bajo que esto, desde los pies: es a lo que llega el cuerpo por delante. También es lo
// más alto que se sube sin saltar.
constexpr double kStepUp = 0.19;
constexpr double kStepUpSpeed = 1.5; // y lo deprisa que suben los pies: de golpe, la vista daría un salto
constexpr double kStairPace = 0.75; // y se anda algo más despacio

bool isInsideHatch(double value) {
	const double rest = value - std::floor(value);
	return rest > kHatchFrom && rest < kHatchTo;
}

// Lo que choca de quien anda, si está ahí: en una escalera de peldaños, menos por abajo.
Body bodyOn(const Maze& maze, const Vec3& position, Body body) {
	body.below -= maze.slopeAt(position) ? kStepUp : 0;
	return body;
}

// Se agacha o se levanta un poco, sin mover los pies. Si no cabe, se queda como estaba.
void changeCrouch(const Maze& maze, Walker& walker, bool isDown, double seconds) {
	Walker next = walker;
	next.crouch = std::clamp(walker.crouch + (isDown ? seconds : -seconds) / kCrouchSeconds, 0.0, 1.0);
	if (next.crouch == walker.crouch) {
		return;
	}
	next.position[1] = walker.feet() + next.body().below;
	if (isDown || !hitsWall(maze, next.position, bodyOn(maze, next.position, next.body()))) {
		walker = next;
	}
}

} // namespace

Body Walker::body() const {
	Body body = kWalkBody;
	body.below += (kCrouchBody.below - kWalkBody.below) * crouch;
	return body;
}

Walker walkerAt(const Maze& maze, const Vec3& position) {
	Walker walker;
	walker.position = position;
	walker.crouch = maze.needsCrouch(maze.indexAt(position)) || (hitsWall(maze, position, bodyOn(maze, position, kWalkBody)) && !hitsWall(maze, position, kCrouchBody)) ? 1 : 0;
	return walker;
}

Vec3 standIn(const Maze& maze, int index) {
	const Cell cell = maze.cellOf(index);
	if (maze.isInStair(index)) {
		const Vec3 middle = maze.middleOf(index);
		return {middle[0], middle[1] - 0.5 + kWalkBody.below + kSkin, middle[2]};
	}
	const bool isTaken = !maze.isInShaft(index) && (maze.hasLink(index, Down) || maze.hasLift(index)); // ni sobre la trampilla ni sobre el ascensor
	const double side = !isTaken ? 0.5 : maze.isBentCell(index) ? 0.3 : 0.2; // las paredes torcidas se pueden meter un poco
	return {cell[0] + side, cell[1] + maze.raiseOf(index) + (maze.needsCrouch(index) ? kCrouchBody : kWalkBody).below + kSkin, cell[2] + side};
}

bool isOnLadder(const Maze& maze, const Walker& walker) {
	const Vec3& position = walker.position;
	if (!isInsideHatch(position[0]) || !isInsideHatch(position[2])) {
		return false;
	}
	const double feet = walker.feet();
	for (const double height : {feet - kGrip, feet + kGrip}) {
		const int level = static_cast<int>(std::floor(height));
		if (level < 0 || level >= maze.size[1]) {
			continue;
		}
		const Cell cell = {static_cast<int>(position[0]), level, static_cast<int>(position[2])};
		if (maze.hasLink(maze.indexOf(cell), Up) && !maze.hasLift(maze.indexOf(cell)) && !maze.opensWide(maze.indexOf(cell))) {
			return true;
		}
	}
	return false;
}

// ¿Tiene los pies en el suelo del que arranca la escalera? Ahí ya no se puede bajar más: esa tecla sirve para agacharse.
bool isAtFoot(const Maze& maze, const Walker& walker) {
	const Cell cell = {static_cast<int>(walker.position[0]), static_cast<int>(walker.feet() + kGrip), static_cast<int>(walker.position[2])};
	return walker.grounded && !maze.hasLink(maze.indexOf(cell), Down);
}

// ¿Está de pie en el ascensor que tiene esa altura?
bool isOnLift(const Walker& walker, double platform) {
	return isInHatch(walker.position) && std::abs(walker.feet() - platform) < kGrip;
}

bool canCrouch(const Maze& maze, const Walker& walker, double platform) {
	return !isOnLift(walker, platform) && (!isOnLadder(maze, walker) || (isAtFoot(maze, walker) && !walker.climbing));
}

Walker stepWalk(const Maze& maze, const Walker& before, double walkX, double walkZ, bool up, bool down, double seconds, double platform) {
	Walker walker = before;
	// Se agarra a la escalera al subir o bajar por ella, y sigue agarrado al soltar las teclas.
	const std::optional<double> under = maze.shelfUnder(walker.position, walker.body().side);
	const bool isMounting = under && walker.feet() < *under; // ya ha pasado de la escalera a un suelo elevado: le falta subir los pies
	const bool climbing = !isMounting && isOnLadder(maze, walker) && (up || (down && !isAtFoot(maze, walker)) || walker.climbing);
	// En un ascensor, esa tecla lo manda abajo.
	const bool isCrouching = down && !climbing && !isOnLift(walker, platform) && (walker.grounded || walker.crouch > 0);
	changeCrouch(maze, walker, isCrouching, seconds);
	const bool isOnStairs = maze.slopeAt(walker.position).has_value();
	const Body body = bodyOn(maze, walker.position, walker.body());

	double speed = std::max(-kFallLimit, walker.fallSpeed - kGravity * seconds);
	if (climbing) {
		speed = kClimbSpeed * (static_cast<int>(up) - static_cast<int>(down));
	} else if (up && walker.grounded && walker.crouch == 0) {
		speed = kJumpSpeed;
	}

	// 1. Movimiento horizontal.
	const double pace = kWalkSpeed * (1 - (1 - kCrouchPace) * walker.crouch) * (isOnStairs ? kStairPace : 1);
	Vec3 walk = {walkX * pace * seconds, 0, walkZ * pace * seconds};
	if (climbing && speed != 0 && walk[0] == 0 && walk[2] == 0) {
		// Al trepar sin andar se centra en la trampilla, para no engancharse en el borde.
		const double reach = kWalkSpeed * seconds;
		for (const int axis : {0, 2}) {
			const double center = std::floor(walker.position[axis]) + kHatchCenter;
			walk[axis] = std::clamp(center - walker.position[axis], -reach, reach);
		}
	}
	Vec3 moved = moveBody(maze, walker.position, walk, body);
	bool isStepping = false;
	if (!maze.raises.empty() && !isOnStairs && (!climbing || walkX != 0 || walkZ != 0)) {
		// Un escalón no lo para: pasa por encima, y los pies suben luego, abajo.
		Body high = body;
		high.below -= kStepUp;
		const Vec3 over = moveBody(maze, walker.position, walk, high);
		const std::optional<double> shelf = maze.shelfUnder(over, body.side);
		// Arriba también tiene que caber: bajo un techo que ha bajado, puede que solo agachado.
		isStepping = shelf && *shelf > over[1] - body.below && !hitsWall(maze, {over[0], *shelf + kSkin + body.below, over[2]}, body);
		moved = isStepping ? over : moved;
	}
	const Vec3 missing = walker.position + walk - moved;
	if (climbing && !up && !down && std::abs(missing[0]) + std::abs(missing[2]) > 1e-9) {
		// Agarrado y empujando contra el borde de la trampilla: sube, para no quedarse atascado.
		speed = kClimbSpeed;
	}

	// 2. Movimiento vertical.
	double rise = speed * seconds;
	const double feet = moved[1] - walker.body().below;
	const std::optional<double> slope = maze.slopeAt(moved);
	if (slope || (isOnStairs && std::abs(feet - std::round(feet)) < kStepUp && (walker.grounded || feet < std::round(feet)))) {
		// Los peldaños llevan los pies, también al salir de ellos. Al bajar no se despegan, si no salta.
		const double ground = slope.value_or(std::round(feet)) + kSkin;
		if (feet + rise < ground || (walker.grounded && speed <= 0)) {
			moved[1] += ground - feet;
			Walker next = walker;
			next.position = moved;
			next.fallSpeed = 0;
			next.grounded = true;
			next.climbing = false;
			return next;
		}
	}
	if (const std::optional<double> shelf = maze.shelfUnder(moved, body.side); shelf && feet < *shelf && (!climbing || isStepping)) {
		Walker next = walker; // está subiendo un escalón
		next.climbing = false;
		next.position = moved + Vec3{0, std::min(*shelf + kSkin - feet, kStepUpSpeed * seconds), 0};
		next.fallSpeed = 0;
		next.grounded = true;
		return next;
	}
	const bool isHeld = isInHatch(moved) && feet > platform - kGrip && feet + rise < platform + kSkin;
	rise = isHeld ? platform + kSkin - feet : rise;
	Walker next = walker;
	next.position = moveBody(maze, moved, {0, rise, 0}, body);
	if (climbing && speed > 0 && !isOnLadder(maze, next)) {
		// Se acabó la escalera: se queda arriba, agarrado, hasta que eche a andar.
		next.position = moved;
	}

	const bool blocked = isHeld || std::abs(next.position[1] - moved[1] - rise) > 1e-9;
	next.fallSpeed = blocked ? 0 : speed;
	next.grounded = blocked && speed <= 0;
	next.climbing = climbing && !next.grounded && isOnLadder(maze, next);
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
