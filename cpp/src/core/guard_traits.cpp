#include "core/guard_traits.h"

namespace meshmaze {

int healthOf(GuardKind kind, Toughness toughness) {
	const int usual = kind == GuardKind::Boss ? kBossHealth : kind == GuardKind::Spider ? kSpiderHealth : kind == GuardKind::Flyer ? kFlyerHealth : kind == GuardKind::Zombie ? kZombieHealth : kGuardHealth;
	return toughness == Toughness::Weak ? usual / 2 : toughness == Toughness::Tough ? 2 * usual : usual;
}

Eyes eyesOf(GuardKind kind, Eyes eyes) {
	if (eyes != Eyes::Usual) {
		return eyes;
	}
	return kind == GuardKind::Hunter ? Eyes::Flashlight : kind == GuardKind::Wraith || kind == GuardKind::Flyer ? Eyes::Night : Eyes::Plain;
}

double speedOf(Pace pace) {
	return pace == Pace::Slow ? 0.7 : pace == Pace::Fast ? 1.2 : 1;
}

} // namespace meshmaze
