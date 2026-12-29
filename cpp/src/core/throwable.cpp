#include "core/throwable.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace meshmaze {

namespace {

constexpr ItemKind kItems[] = {ItemKind::Bottles, ItemKind::Grenades, ItemKind::SmokeBombs}; // en el orden de Throwable
constexpr MissileKind kMissiles[] = {MissileKind::Bottle, MissileKind::Grenade, MissileKind::SmokeBomb};
static_assert(std::size(kItems) == kThrowableCount && std::size(kMissiles) == kThrowableCount);

constexpr double kLobSpeed = 5.5; // celdas por segundo
constexpr double kLobRise = 1;	  // y hacia arriba, además: así va en arco
constexpr double kGravity = 6;	  // la misma con la que cae el jugador (movement.cpp)
constexpr double kRadius = 0.05;
constexpr double kBounce = 0.45;	// la velocidad que le queda después de un golpe
constexpr double kScrape = 0.8;		// y la de los lados, si el golpe es en el suelo
constexpr double kRollFriction = 2; // lo que pierde rodando, por segundo
constexpr double kAirFriction = 0.5; // y volando sin peso, para que no se vaya tan lejos
constexpr double kWaterFriction = 4;
constexpr double kSettleSpeed = 0.6; // si cae más despacio que esto, ya no bota
constexpr double kLoudSpeed = 1;

} // namespace

ItemKind itemOf(Throwable kind) {
	return kItems[static_cast<int>(kind)];
}

std::optional<Throwable> throwableOf(ItemKind kind) {
	const auto found = std::find(std::begin(kItems), std::end(kItems), kind);
	return found == std::end(kItems) ? std::nullopt : std::optional(static_cast<Throwable>(found - std::begin(kItems)));
}

MissileKind missileOf(Throwable kind) {
	return kMissiles[static_cast<int>(kind)];
}

Vec3 lobTowards(const Vec3& forward, bool gravity) {
	return forward * kLobSpeed + Vec3{0, gravity ? kLobRise : 0, 0};
}

// Primero hacia los lados y después arriba o abajo, de uno en uno: así se sabe en qué pared ha dado.
Bounce stepLob(const Maze& walls, bool gravity, bool isWet, Missile& missile, double seconds) {
	Bounce bounce;
	Vec3& velocity = missile.velocity;
	velocity[1] -= gravity ? kGravity * seconds : 0;
	for (const int axis : {0, 2, 1}) {
		const double way = std::abs(velocity[axis]) * seconds;
		if (way <= 0) {
			continue;
		}
		Vec3 aim = {0, 0, 0};
		aim[axis] = velocity[axis] > 0 ? 1 : -1;
		const Hit hit = traceShot(walls, gravity, missile.position, aim, {}, 0, way + 2 * kRadius);
		const double reach = dot(hit.position - missile.position, aim);
		if (hit.isOutside && reach <= way) {
			bounce.isOutside = true;
			return bounce;
		}
		const double room = hit.isMiss || hit.isOutside ? way : reach + kHitMargin - kRadius;
		const double moved = std::clamp(room, 0.0, way);
		for (const Hit::Crossing& crossing : hit.windows) {
			const double plane = centerOf(walls.cellOf(crossing.cell))[axis] + 0.5 * signOf(crossing.direction);
			if (std::abs(plane - missile.position[axis]) <= moved) {
				bounce.windows.push_back(crossing);
			}
		}
		missile.position = missile.position + aim * moved;
		missile.rolled += axis == 1 ? 0 : moved;
		if (room >= way) {
			continue;
		}
		const double speed = std::abs(velocity[axis]);
		const bool isFloor = gravity && axis == 1 && aim[1] < 0;
		bounce.isOnFloor = bounce.isOnFloor || isFloor;
		bounce.isLoud = bounce.isLoud || speed > kLoudSpeed;
		velocity[axis] = isFloor && speed < kSettleSpeed ? 0 : -velocity[axis] * kBounce;
		if (isFloor && speed > kLoudSpeed) {
			velocity[0] *= kScrape;
			velocity[2] *= kScrape;
		}
	}
	if (bounce.isOnFloor) {
		velocity[0] *= 1 - kRollFriction * seconds;
		velocity[2] *= 1 - kRollFriction * seconds;
	}
	velocity = velocity * (1 - (isWet ? kWaterFriction : gravity ? 0 : kAirFriction) * seconds);
	missile.bounceAge = bounce.isLoud ? 0 : missile.bounceAge + seconds;
	return bounce;
}

} // namespace meshmaze
