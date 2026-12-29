#include "core/pilot.h"

#include "core/low_passage.h"
#include "core/movement.h"
#include "core/session.h"
#include "core/trig.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace meshmaze {

namespace {

constexpr double kWaitOffset = 0.2;	   // lo que se acerca, desde el medio de la celda, a una puerta que se está abriendo o a una prensa
constexpr double kOpenEnough = 0.85;   // y cuánto tiene que haberse abierto para pasar
constexpr double kHatchMargin = 0.06;  // lo centrado que hay que estar para pasar por una trampilla
constexpr double kHeightMargin = 0.25; // y a qué distancia de media altura, para pasar por un lado
// La flecha: desde qué distancia de la trampilla ya señala arriba o abajo, y cuánto se puede apartar uno de su carril sin
// chocar con la esquina. Donde hay un agujero, menos.
constexpr double kUnderHatch = 0.28;
constexpr double kOffLane = 0.25;
constexpr double kOffLaneByHole = 0.12;
constexpr double kRaftMargin = 0.3; // y lo cerca que tiene que estar una plataforma para subir a ella o bajar

// ¿Hay ahí una puerta que aún no deja pasar?
template <typename Doors>
bool isShut(const Maze& maze, const Doors& doors, int from, int to) {
	return std::any_of(doors.begin(), doors.end(), [&](const auto& door) {
		return maze.joins(door.cell, door.direction, from, to) && (!door.isOpen || door.openness < kOpenEnough);
	});
}

// El medio de la trampilla de una celda, a la altura de `center`, que es el de la celda.
Vec3 hatchOf(const Vec3& center) {
	return {std::floor(center[0]) + kHatchCenter, center[1], std::floor(center[2]) + kHatchCenter};
}

// ¿Es el hueco de un montacargas, y no está ahí? Entonces no hay suelo, o no hay con qué subir.
bool lacksPlatform(const Session& session, int cell) {
	const Maze& walls = session.walls();
	const double floor = walls.cellOf(cell)[1];
	return walls.isInShaft(cell) && !walls.platformBetween(cell, floor - 0.001, floor + 0.001);
}

// ¿Tiene que esperar a una plataforma de las que van y vienen, o ir quieto en ella? Quien se ha caído de una, no: que salga de ahí.
bool waitsForRaft(const Session& session, int current, int next) {
	return std::any_of(session.rafts().begin(), session.rafts().end(), [&](const Raft& raft) {
		const bool isIn = raft.passes(current);
		const bool goesIn = raft.passes(next);
		if ((!isIn && !goesIn) || (isIn && !isAboard(raft, session.walker()))) {
			return false;
		}
		const Vec3 place = centerOf(session.maze().cellOf(isIn ? current : next));
		return (isIn && goesIn) || lengthOf(raft.center[0] - place[0], raft.center[2] - place[2]) > kRaftMargin;
	});
}

// A qué altura se vuela de una celda a otra: a la mitad, si ni el suelo ni el techo lo impiden.
double heightFor(const Maze& maze, int from, int to) {
	constexpr double kRoom = 0.2; // lo que hace falta por debajo y por encima
	const bool isOpen = maze.opensHall(from, Up) && maze.opensHall(to, Up);
	const double floor = std::max(maze.raiseOf(from), maze.raiseOf(to));
	const double ceiling = isOpen ? 2 : std::min(maze.ceilingOf(from), maze.ceilingOf(to));
	return std::min(std::max(0.5, floor + kRoom), ceiling - kRoom);
}

Vec3 unit(const Vec3& arrow) {
	const double size = length(arrow);
	return size < 0.05 ? Vec3{0, 0, 0} : arrow * (1 / size);
}

} // namespace

Steering steer(const Session& session, const std::vector<int>& path) {
	const Maze& maze = session.maze();
	const int current = session.currentCell();
	// En un pasadizo bajo, y al entrar en él, todo va más abajo.
	const bool isLow = maze.isLow(current) || (path.size() > 1 && maze.isLow(path[1]));
	const Vec3 drop = {0, isLow ? -kLowDrop : heightFor(maze, current, path.size() > 1 ? path[1] : current) - 0.5, 0};
	const Vec3 center = centerOf(maze.cellOf(current)) + drop;
	Steering steering;
	steering.target = center;
	steering.sight = center;
	steering.isLost = path.empty();
	if (path.size() < 2 || maze.jumpFrom(current) == path[1]) {
		// Lo que busca está en el medio de esta celda: una llave, el ídolo, un teletransporte... o una palanca, y tira de ella.
		const int lever = session.leverHere();
		steering.pullsLever = path.size() == 1 && lever >= 0 && !session.locks()[lever].isOpen;
		if (path.size() == 1 && !steering.pullsLever && session.targetAhead() >= 0) {
			steering.shotAt = session.targetAhead();
			steering.sight = session.leverPosition(steering.shotAt);
		}
		return steering;
	}

	if (maze.isInStair(current) || maze.isInStair(path[1])) { // por encima de los peldaños
		const Vec3 way = centerOf(maze.cellOf(path[1])) - centerOf(maze.cellOf(current));
		const bool isWaiting = isShut(session.layout(), session.locks(), current, path[1]) || isShut(session.layout(), session.doors(), current, path[1]) || session.layout().perilOf(path[1]) != Maze::Peril::None;
		steering.target = isWaiting ? maze.middleOf(current) + way * kWaitOffset : maze.middleOf(path[1]);
		steering.sight = steering.target;
		return steering;
	}
	const Vec3& here = session.position();
	const Vec3 next = centerOf(maze.cellOf(path[1])) + drop;
	const Vec3 way = next - center; // mide 1 y va por un solo eje
	const bool isVertical = way[1] != 0;
	const bool isCrushing = session.layout().perilOf(path[1]) != Maze::Peril::None; // una prensa: espera a que suba
	const bool isWaiting = isCrushing || isShut(session.layout(), session.locks(), current, path[1]) || isShut(session.layout(), session.doors(), current, path[1]);
	steering.sight = centerOf(maze.cellOf(path[std::min<std::size_t>(path.size() - 1, 2)]));
	if (isVertical && session.hasGravity()) {
		// Por la trampilla, que está en una esquina: primero se pone debajo o encima. Ahí ya se abre la puerta, si la hay.
		const Vec3 corner = hatchOf(center);
		const bool isCentered = lengthOf(corner[0] - here[0], corner[2] - here[2]) < kHatchMargin;
		steering.target = isCentered && !isWaiting ? corner + way : corner;
	} else if (!isVertical && std::abs(here[1] - center[1]) > kHeightMargin) {
		steering.target = {here[0], center[1], here[2]}; // viene de otra planta: antes, a media altura
	} else {
		steering.target = isWaiting ? center + way * kWaitOffset : next;
	}
	return steering;
}

Vec3 pointAlong(const Session& session, const std::vector<int>& path) {
	const Maze& maze = session.maze();
	const bool isWalking = session.hasGravity();
	const Vec3& here = session.position();
	const int current = session.currentCell();
	const Vec3 center = centerOf(maze.cellOf(current));
	const auto towards = [&](const Vec3& point) { return point - (isWalking ? Vec3{here[0], point[1], here[2]} : here); };
	const bool isArriving = path.size() < 2 || maze.jumpFrom(current) == path[1]; // lo que busca está en esta celda
	const Vec3 way = isArriving ? Vec3{0, 0, 0} : centerOf(maze.cellOf(path[1])) - center; // si no, mide 1 y va por un solo eje
	if (isWalking && !isArriving && (maze.isInStair(current) || maze.isInStair(path[1]))) {
		return unit(towards(maze.middleOf(path[1]))); // por los peldaños, de frente
	}
	if (isWalking && way[1] != 0 && maze.isInShaft(current) && maze.isInShaft(path[1])) {
		return way; // en un montacargas
	}
	if (isWalking && !isArriving && !maze.isInShaft(current) && lacksPlatform(session, path[1])) {
		return {0, 0, 0}; // antes hay que llamarlo, y esperar
	}
	if (isWalking && !isArriving && waitsForRaft(session, current, path[1])) {
		return {0, 0, 0};
	}
	if (isWalking && way[1] != 0) {
		const Vec3 side = towards(hatchOf(center));
		if (const std::optional<double> shelf = maze.shelfUnder(here, kWalkBody.side); way[1] < 0 && shelf && here[1] - session.walker().body().below > *shelf) {
			return unit(side); // está de pie en el borde de un suelo elevado: antes tiene que bajarse de él
		}
		// Para subir, a la vez hacia la escalera y hacia arriba: debajo puede haber otra trampilla.
		return length(side) < kUnderHatch ? way : unit(way[1] > 0 ? unit(side) + way : side);
	}
	const double step = isWalking && !isArriving ? std::max(0.0, maze.raiseOf(path[1]) - maze.raiseOf(current)) : 0; // lo que hay que subir para pasar
	const double ceiling = isArriving || maze.needsCrouch(current, path[1]) ? 1 : maze.ceilingOf(path[1]);
	const double spare = ceiling - maze.raiseOf(current) - kWalkBody.below - kWalkBody.above; // y lo que se puede, sin dar en el techo
	if (const double rise = standIn(maze, current)[1] - kWalkBody.below - session.walker().feet(); isWalking && !session.walker().grounded && isOnLadder(maze, session.walker()) && (rise > 0.03 || rise < -std::min(0.1 + step, spare - 0.01))) {
		return {0, rise > 0 ? 1.0 : -1.0, 0}; // aún está en la escalera: primero, al suelo
	}
	if (isArriving) {
		const int leverHere = session.leverHere();
		const int lever = path.size() != 1 ? -1 : leverHere >= 0 ? leverHere : session.targetAhead(); // a una diana, desde donde se la tenga enfrente
		if (lever >= 0 && leverHere < 0 && !session.hasShotAt(lever)) {
			return unit(towards(center)); // desde el borde de la celda, una ventana puede taparla: desde el medio, no
		}
		return unit(towards(lever >= 0 ? session.leverPosition(lever) : isWalking ? standIn(maze, current) : center));
	}
	const auto hasHole = [&](int cell) { return isWalking && ((maze.hasLink(cell, Down) || maze.hasLift(cell)) && !maze.isInShaft(cell)); };
	// El carril: por el medio o, donde hay un agujero, por la orilla. Si está muy apartado, primero vuelve a él.
	const Vec3 lane = !isWalking ? center : standIn(maze, hasHole(current) || !hasHole(path[1]) ? current : path[1]);
	Vec3 aside = towards(lane);
	aside = aside - way * dot(aside, way);
	const bool isOff = length(aside) > (hasHole(current) ? kOffLaneByHole : kOffLane);
	const bool isToJump = step > 1.5 * kRaiseStep; // a una tarima: hacia ella y hacia arriba
	return unit(isOff ? aside : way + aside * 3 + Vec3{0, isToJump ? 1.0 : 0.0, 0});
}

} // namespace meshmaze
