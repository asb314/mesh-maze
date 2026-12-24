#include "core/weapon.h"

#include "core/language.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace meshmaze {

namespace {

constexpr WeaponTraits kTraits[] = {
	// Precisa de lejos, y solo se oye cerca.
	{.pellets = 1, .spread = 0, .help = 0.04, .seconds = 0.4, .noise = 6, .loaded = 10, .box = 8},
	// De un tiro, a quien esté al lado. De lejos casi todo se pierde, y la oye medio laberinto.
	{.pellets = 7, .spread = 0.07, .help = 0, .seconds = 1, .noise = 14, .loaded = 4, .box = 3},
};
static_assert(std::size(kTraits) == kWeaponCount);

constexpr double kStep = 0.01;	   // avanza la bala a saltos de esto
constexpr double kWidest = 0.48;   // un blanco no asoma por detrás de una pared
constexpr double kHalfHeight = 0.5;

// Lo que hace traceShot, con los blancos siempre así de anchos.
Hit follow(const Maze& walls, bool gravity, const Vec3& from, const Vec3& aim, const std::vector<Target>& targets, double help) {
	Hit hit;
	Vec3 point = from;
	int cell = walls.indexAt(from);
	for (double range = 0;; range += kStep) {
		for (std::size_t i = 0; i < targets.size(); ++i) {
			const Vec3 way = targets[i].position - point;
			const double radius = std::min(kWidest, targets[i].radius + help * range);
			if (targets[i].radius > 0 && way[0] * way[0] + way[2] * way[2] < radius * radius && std::abs(way[1]) < kHalfHeight) {
				hit.position = point;
				hit.target = static_cast<int>(i);
				return hit;
			}
		}
		// Al salir de una celda tiene que haber paso o ventana. Por las esquinas se cruzan dos a la vez: se miran de uno en uno.
		const Vec3 next = point + aim * kStep;
		for (int axis = 0; axis < 3; ++axis) {
			const int change = static_cast<int>(std::floor(next[axis])) - walls.cellOf(cell)[axis];
			if (change == 0) {
				continue;
			}
			const int direction = axis * 2 + (change > 0 ? 0 : 1);
			if (walls.hasLink(cell, direction) && !(gravity && axis == 1 && !isInHatch(next))) {
				cell = walls.neighborOf(cell, direction);
				continue;
			}
			if (!walls.hasWindow(cell, direction) || !isInWindow(next, axis)) {
				hit.position = point - aim * (2 * kStep); // un poco antes, para que la chispa no quede dentro
				return hit;
			}
			hit.windows.push_back({cell, direction});
			cell = walls.beyondWindow(cell, direction);
			if (cell < 0) {
				hit.position = next;
				hit.isOutside = true;
				return hit;
			}
		}
		point = next;
	}
}

} // namespace

const char* nameWeapon(Weapon weapon) {
	const char* names[] = {tr("Pistol"), tr("Shotgun")};
	static_assert(std::size(names) == kWeaponCount);
	return names[static_cast<int>(weapon)];
}

const WeaponTraits& traitsOf(Weapon weapon) {
	return kTraits[static_cast<int>(weapon)];
}

Hit traceShot(const Maze& walls, bool gravity, const Vec3& from, const Vec3& aim, const std::vector<Target>& targets, double help) {
	// Si va derecha a uno, a ese le da. Solo si no, se perdona la puntería: así se puede apuntar a un barril que esté al
	// lado de un vigilante.
	const Hit exact = follow(walls, gravity, from, aim, targets, 0);
	return exact.target >= 0 || help <= 0 ? exact : follow(walls, gravity, from, aim, targets, help);
}

} // namespace meshmaze
