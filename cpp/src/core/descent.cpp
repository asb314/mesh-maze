#include "core/descent.h"

#include "core/horde.h"
#include "core/language.h"
#include "core/random.h"
#include "core/session.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace meshmaze {

const char* const kDescentTip = "You have only one life. Hearts and weapons go down with you, and here nobody gives you back the hearts you lose.";

namespace {

constexpr int kFloorPoints = 100;  // por cuál es
constexpr int kCrystalPoints = 25; // por cada uno
constexpr int kHastePoints = 100;  // por llegar antes del tiempo que en otros laberintos da la estrella
constexpr double kSwiftShare = 0.1;
constexpr int kLoads = 2;		   // las cargas que da la mejora de la munición
constexpr int kGrenadesGiven = 3;
constexpr int kTreasurePoints = 75; // por el piso al que se llega: sin ayuda, pero con más puntos
constexpr int kDeepFloor = 4; // las mejores armas no se ofrecen antes de llegar a este piso

bool isHeavy(Weapon weapon) {
	return weapon == Weapon::Plasma || weapon == Weapon::Launcher || weapon == Weapon::Rifle;
}

bool hasGun(const Kit& kit) {
	for (int i = 0; i < kWeaponCount; ++i) {
		if (kit.hasWeapon[i] && traitsOf(static_cast<Weapon>(i)).needsAmmo()) {
			return true;
		}
	}
	return false;
}

std::vector<Weapon> listMissingWeapons(const Kit& kit) {
	std::vector<Weapon> missing;
	for (int i = 0; i < kWeaponCount; ++i) {
		if (const auto weapon = static_cast<Weapon>(i); !kit.hasWeapon[i] && (kit.floor >= kDeepFloor || !isHeavy(weapon))) {
			missing.push_back(weapon);
		}
	}
	return missing;
}

bool isUseful(Boon boon, const Kit& kit, Skill skill) {
	switch (boon) {
	case Boon::Heart:
		return kit.extraHearts < kMostExtraHearts;
	case Boon::Cure:
		return kit.hearts < kit.fullHearts(skill);
	case Boon::Armor:
		return !kit.hasArmor;
	case Boon::Weapon:
		return !listMissingWeapons(kit).empty();
	case Boon::Ammo:
		return hasGun(kit);
	case Boon::Grenades:
	case Boon::Treasure: // así nunca hay menos de tres
		return true;
	case Boon::Swiftness:
		return kit.swiftness < kMostSwiftness;
	case Boon::Map:
		return !kit.knowsMazes;
	case Boon::Friend:
		return !kit.hasFriend;
	case Boon::Mask:
		return !kit.hasMask;
	}
	return false;
}

} // namespace

int Kit::fullHearts(Skill skill) const {
	return traitsOf(skill).hearts + extraHearts;
}

double Kit::pace() const {
	return 1 + kSwiftShare * swiftness;
}

std::string Kit::toText() const {
	std::ostringstream text;
	text << floor << ' ' << hearts << ' ' << extraHearts << ' ' << swiftness << ' ' << hasArmor << ' ' << hasMask << ' ' << hasFriend << ' ' << knowsMazes << ' ' << hasCheated << ' ' << points << ' ' << std::lround(seconds * 100) << ' ' << static_cast<int>(weapon);
	for (int i = 0; i < kWeaponCount; ++i) {
		text << ' ' << (hasWeapon[i] ? ammo[i] : -1); // sin ella, -1
	}
	for (const int count : throwables) {
		text << ' ' << count;
	}
	return text.str();
}

// Vacío si no se entiende. Lo que se ha cambiado a mano se queda dentro de lo que se puede tener.
std::optional<Kit> Kit::fromText(const std::string& text) {
	std::istringstream words(text);
	Kit kit;
	long hundredths = 0;
	int held = 0;
	words >> kit.floor >> kit.hearts >> kit.extraHearts >> kit.swiftness >> kit.hasArmor >> kit.hasMask >> kit.hasFriend >> kit.knowsMazes >> kit.hasCheated >> kit.points >> hundredths >> held;
	constexpr int kMost = 9999;
	for (int i = 0; i < kWeaponCount; ++i) {
		int count = -1;
		words >> count;
		kit.hasWeapon[i] = count >= 0;
		kit.ammo[i] = std::clamp(count, 0, kMost);
	}
	for (int& count : kit.throwables) {
		words >> count;
		count = std::clamp(count, 0, kMost);
	}
	if (!words || kit.floor < 1 || kit.floor > kMost || kit.hearts < 1 || held < 0 || held >= kWeaponCount || kit.points < 0 || hundredths < 0) {
		return std::nullopt;
	}
	kit.weapon = static_cast<Weapon>(held);
	kit.extraHearts = std::clamp(kit.extraHearts, 0, kMostExtraHearts);
	kit.swiftness = std::clamp(kit.swiftness, 0, kMostSwiftness);
	kit.hearts = std::min(kit.hearts, kit.fullHearts(Skill::Calm) + 1);
	kit.seconds = static_cast<double>(hundredths) / 100;
	return kit;
}

Kit startingKit(Skill skill) {
	Kit kit;
	kit.hearts = kit.fullHearts(skill);
	constexpr auto kPistol = static_cast<std::size_t>(Weapon::Pistol);
	kit.hasWeapon[kPistol] = true;
	kit.ammo[kPistol] = traitsOf(Weapon::Pistol).loaded;
	return kit;
}

Kit kitAfter(const Session& session) {
	const Player& player = session.player(session.watched());
	Kit kit = session.rules().kit.value_or(startingKit(session.blueprint().skill));
	kit.points += pointsOfFloor(session);
	kit.seconds += session.seconds();
	++kit.floor;
	kit.hearts = std::max(1, player.hearts);
	kit.hasArmor = player.hasArmor;
	kit.hasMask = player.hasMask;
	kit.hasFriend = session.hasCompanion();
	kit.hasCheated = session.hasCheated();
	kit.hasWeapon = player.hasWeapon;
	kit.ammo = player.ammo;
	kit.weapon = player.weapon;
	kit.throwables = player.throwables;
	return kit;
}

int pointsOfFloor(const Session& session) {
	const int floor = session.rules().kit ? session.rules().kit->floor : 1;
	const bool isDone = session.isFinished() && !session.hasLost();
	int points = isDone ? kFloorPoints * floor : 0;
	points += isDone && session.seconds() <= session.targetSeconds() ? kHastePoints : 0;
	points += kCrystalPoints * session.takenCount();
	for (const Guard& guard : session.guards()) {
		points += guard.isAlive() || guard.isAway() ? 0 : pointsFor(guard.kind());
	}
	return points;
}

std::vector<Offer> listOffers(const Kit& kit, Skill skill, const std::string& seed) {
	Random random("mejoras:" + std::to_string(kit.floor) + ":" + seed);
	std::vector<Boon> useful;
	for (int i = 0; i < kBoonCount; ++i) {
		if (const auto boon = static_cast<Boon>(i); isUseful(boon, kit, skill)) {
			useful.push_back(boon);
		}
	}
	std::vector<Offer> offers;
	const auto add = [&](std::size_t place) {
		Offer offer = {useful[place]};
		if (offer.boon == Boon::Weapon) {
			const std::vector<Weapon> missing = listMissingWeapons(kit);
			offer.weapon = missing[random.below(static_cast<int>(missing.size()))];
		}
		offers.push_back(offer);
		useful.erase(useful.begin() + static_cast<std::ptrdiff_t>(place));
	};
	// Con un solo corazón, curarse siempre es una de las tres.
	if (const auto cure = std::find(useful.begin(), useful.end(), Boon::Cure); kit.hearts == 1 && cure != useful.end()) {
		add(static_cast<std::size_t>(cure - useful.begin()));
	}
	while (offers.size() < kOffers && !useful.empty()) {
		add(static_cast<std::size_t>(random.below(static_cast<int>(useful.size()))));
	}
	return offers;
}

void accept(const Offer& offer, Kit& kit, Skill skill) {
	switch (offer.boon) {
	case Boon::Heart:
		++kit.extraHearts;
		++kit.hearts;
		break;
	case Boon::Cure:
		kit.hearts = std::max(kit.hearts, kit.fullHearts(skill));
		break;
	case Boon::Armor:
		kit.hasArmor = true;
		break;
	case Boon::Weapon: {
		const auto weapon = static_cast<std::size_t>(offer.weapon);
		kit.hasWeapon[weapon] = true;
		kit.ammo[weapon] += traitsOf(offer.weapon).loaded;
		kit.weapon = offer.weapon;
		break;
	}
	case Boon::Ammo:
		for (int i = 0; i < kWeaponCount; ++i) {
			kit.ammo[i] += kit.hasWeapon[i] ? kLoads * traitsOf(static_cast<Weapon>(i)).loaded : 0;
		}
		break;
	case Boon::Grenades:
		kit.throwables[static_cast<std::size_t>(Throwable::Grenade)] += kGrenadesGiven;
		break;
	case Boon::Swiftness:
		++kit.swiftness;
		break;
	case Boon::Map:
		kit.knowsMazes = true;
		break;
	case Boon::Friend:
		kit.hasFriend = true;
		break;
	case Boon::Mask:
		kit.hasMask = true;
		break;
	case Boon::Treasure:
		kit.points += kTreasurePoints * kit.floor;
		break;
	}
}

std::string nameOffer(const Offer& offer) {
	const char* names[] = {tr("One more heart"), tr("Cure"), tr("Armor"), "", tr("Ammunition"), tr("Grenades"), tr("Light feet"), tr("Maps"), tr("A friend"), tr("Gas mask"), tr("Treasure")};
	static_assert(std::size(names) == kBoonCount);
	return offer.boon == Boon::Weapon ? nameWeapon(offer.weapon) : names[static_cast<int>(offer.boon)];
}

std::string describeOffer(const Offer& offer, const Kit& kit) {
	if (offer.boon == Boon::Treasure) {
		return tr("{} points more", kTreasurePoints * kit.floor);
	}
	const char* texts[] = {
		tr("From now on you can have one more"), tr("All your hearts are full again"), tr("It takes one blow for you, and breaks"), tr("Loaded, and yours from now on"), tr("Two more loads for each of your weapons"),
		tr("Three, to throw"), tr("You move 10% faster"), tr("You know every maze from the start"), tr("Comes down with you, and stuns whoever chases you"), tr("You can breathe in the toxic gas"), "",
	};
	static_assert(std::size(texts) == kBoonCount);
	return texts[static_cast<int>(offer.boon)];
}

} // namespace meshmaze
