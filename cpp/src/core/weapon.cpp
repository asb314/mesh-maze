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

bool isInHatch(const Vec3& point) {
	const auto isInside = [](double value) { return value - std::floor(value) > kHatchFrom && value - std::floor(value) < kHatchTo; };
	return isInside(point[0]) && isInside(point[2]);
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
	Vec3 point = from;
	int cell = walls.indexAt(from);
	for (double range = 0;; range += kStep) {
		for (std::size_t i = 0; i < targets.size(); ++i) {
			const Vec3 way = targets[i].position - point;
			const double radius = std::min(kWidest, targets[i].radius + help * range);
			if (std::hypot(way[0], way[2]) < radius && std::abs(way[1]) < kHalfHeight) {
				return {point, static_cast<int>(i)};
			}
		}
		// Al salir de una celda tiene que haber paso. Por las esquinas se cruzan dos a la vez: se miran de uno en uno.
		const Vec3 next = point + aim * kStep;
		for (int axis = 0; axis < 3; ++axis) {
			const int change = static_cast<int>(std::floor(next[axis])) - walls.cellOf(cell)[axis];
			if (change == 0) {
				continue;
			}
			const int direction = axis * 2 + (change > 0 ? 0 : 1);
			if (!walls.hasLink(cell, direction) || (gravity && axis == 1 && !isInHatch(next))) {
				return {point - aim * (2 * kStep), -1}; // un poco antes, para que la chispa no quede dentro
			}
			cell = walls.neighborOf(cell, direction);
		}
		point = next;
	}
}

} // namespace meshmaze
