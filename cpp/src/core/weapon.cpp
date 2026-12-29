#include "core/weapon.h"

#include "core/language.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace meshmaze {

namespace {

constexpr WeaponTraits kTraits[] = {
	// Precisa de lejos, y solo se oye cerca.
	{.help = 0.04, .seconds = 0.4, .noise = 6, .loaded = 10, .box = 8},
	// De un tiro, a quien esté al lado. De lejos casi todo se pierde, y la oye medio laberinto.
	{.pellets = 7, .spread = 0.07, .seconds = 1, .noise = 14, .loaded = 4, .box = 3},
	// Ni gasta ni se oye, pero hay que acercarse. Al que no se lo espera, de un golpe.
	{.damage = 2, .surprise = 3, .help = 0.4, .seconds = 0.55, .reach = 0.8},
	// Una ráfaga que se ve ir: a quien se mueve hay que apuntarle un poco por delante.
	{.seconds = 0.14, .noise = 10, .loaded = 40, .box = 15, .speed = 8},
	// Lo que hace el cohete al dar está en Session::explode. El ruido grande es ese, y suena allí.
	{.seconds = 1.1, .noise = 6, .loaded = 3, .box = 1, .speed = 5},
	// Una en cada mano: el doble de rápido que una sola, pero de lejos fallan, y se oyen más.
	{.sway = 0.035, .seconds = 0.2, .noise = 9, .loaded = 20, .box = 12},
	// Pincha deprisa y sin ruido. Lo que hace al lanzarlo está en missile.h.
	{.surprise = 4, .help = 0.4, .seconds = 0.3, .reach = 0.75},
	// Los dos cañones a la vez. Después hay que abrirla y volver a cargarla.
	{.pellets = 14, .each = 2, .spread = 0.045, .seconds = 1.6, .noise = 18, .loaded = 8, .box = 4},
	// Un vigilante, un tiro, por lejos que esté; pero hay que mirar por la mira, tarda en cargarse y se oye en todas partes.
	{.damage = 4, .sway = 0.07, .help = 0.02, .seconds = 1.5, .noise = 20, .loaded = 5, .box = 2, .hasScope = true},
};
static_assert(std::size(kTraits) == kWeaponCount);
constexpr ItemKind kItems[] = {ItemKind::Pistol, ItemKind::Shotgun, ItemKind::Axe, ItemKind::Plasma, ItemKind::Launcher, ItemKind::Pistols, ItemKind::Knife, ItemKind::DoubleShotgun, ItemKind::Rifle}; // en el orden de Weapon
static_assert(std::size(kItems) == kWeaponCount);

constexpr double kStep = 0.01;	   // avanza la bala a saltos de esto
constexpr double kWidest = 0.48;   // un blanco no asoma por detrás de una pared
constexpr double kHalfHeight = 0.5;

// Lo que hace traceShot, con los blancos siempre así de anchos.
Hit follow(const Maze& walls, bool gravity, const Vec3& from, const Vec3& aim, const std::vector<Target>& targets, double help, double farthest) {
	Hit hit;
	Vec3 point = from;
	int cell = walls.indexAt(from);
	for (double range = 0; range <= farthest; range += kStep) {
		for (std::size_t i = 0; i < targets.size(); ++i) {
			const Vec3 way = targets[i].position - point;
			const double radius = std::min(kWidest, targets[i].radius + (targets[i].isExact ? 0 : help * range));
			if (targets[i].radius > 0 && way[0] * way[0] + way[2] * way[2] < radius * radius && std::abs(way[1]) < kHalfHeight) {
				hit.position = point;
				hit.target = static_cast<int>(i);
				return hit;
			}
		}
		// Al salir de una celda tiene que haber paso, ventana o aire libre. Por las esquinas se cruzan dos a la vez: se miran de uno en uno.
		const Vec3 next = point + aim * kStep;
		const Cell place = walls.placeOf(next);
		for (int axis = 0; axis < 3; ++axis) {
			const int change = place[axis] - walls.cellOf(cell)[axis];
			if (change == 0) {
				continue;
			}
			const int direction = axis * 2 + (change > 0 ? 0 : 1);
			if (walls.hasLink(cell, direction) && !(gravity && axis == 1 && !walls.isInOpening(cell, direction, next))) {
				cell = walls.neighborOf(cell, direction);
				continue;
			}
			if (!walls.isOpenAt(cell, direction, next)) {
				hit.position = point - aim * kHitMargin; // un poco antes, para que la chispa no quede dentro
				return hit;
			}
			if (walls.hasWindow(cell, direction)) {
				hit.windows.push_back({cell, direction});
			}
			cell = walls.beyondWindow(cell, direction);
			if (cell < 0) {
				hit.position = next;
				hit.isOutside = true;
				return hit;
			}
		}
		const bool hitsPlatform = !walls.platforms.empty() && walls.platformBetween(cell, std::min(point[1], next[1]), std::max(point[1], next[1]));
		const bool hitsFloor = walls.hasRelief(cell) && next[1] < walls.floorIn(cell, next); // en los peldaños, o en un suelo elevado
		if (hitsPlatform || hitsFloor || walls.isOverhead(cell, next)) {
			hit.position = point - aim * kHitMargin;
			return hit;
		}
		point = next;
	}
	hit.position = point;
	hit.isMiss = true;
	return hit;
}

} // namespace

const char* nameWeapon(Weapon weapon) {
	const char* names[] = {tr("Pistol"), tr("Shotgun"), tr("Axe"), tr("Plasma rifle"), tr("Rocket launcher"), tr("Two pistols"), tr("Knife"), tr("Double shotgun"), tr("Precision rifle")};
	static_assert(std::size(names) == kWeaponCount);
	return names[static_cast<int>(weapon)];
}

const WeaponTraits& traitsOf(Weapon weapon) {
	return kTraits[static_cast<int>(weapon)];
}

ItemKind itemOf(Weapon weapon) {
	return kItems[static_cast<int>(weapon)];
}

std::optional<Weapon> weaponOf(ItemKind kind) {
	const auto found = std::find(std::begin(kItems), std::end(kItems), kind);
	return found == std::end(kItems) ? std::nullopt : std::optional(static_cast<Weapon>(found - std::begin(kItems)));
}

Hit traceShot(const Maze& walls, bool gravity, const Vec3& from, const Vec3& aim, const std::vector<Target>& targets, double help, double range) {
	// Si va derecha a uno, a ese le da. Solo si no, se perdona la puntería: así se puede apuntar a un barril que esté al
	// lado de un vigilante.
	const Hit exact = follow(walls, gravity, from, aim, targets, 0, range);
	return exact.target >= 0 || help <= 0 ? exact : follow(walls, gravity, from, aim, targets, help, range);
}

} // namespace meshmaze
