#include "render/figure.h"

#include "core/weapon.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <numbers>
#include <span>
#include <string_view>

namespace meshmaze {

namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kStepLength = 0.17; // lo que anda con cada dibujo
// Andando solo se inclina un poco hacia quien la mira desde arriba: más, y se metería en las paredes.
constexpr double kMostTilt = 0.45;
// Lo que se acerca al ojo, para que al arrimarse a una pared no la corte. Va por la línea de la mirada, así que se ve
// igual de grande.
constexpr double kPull = 0.14;
constexpr double kHoverHeight = 0.28; // a lo que vuela un bicho sobre el suelo
constexpr double kFlyerHeight = 0.2;	  // y un volador
constexpr double kDropSeconds = 0.4;	  // lo que tarda en llegar al suelo cuando cae
constexpr double kSmallSize = 0.36;	  // una araña pequeña, respecto a su madre
constexpr double kPowerSize = 0.65;	  // los poderes y las provisiones, respecto a las armas: en la hoja van muy grandes
// Las que van en la cara del jugador: a qué distancia del ojo, lo que mide ahí media pantalla de alto y lo que ellas.
constexpr double kFaceDistance = 0.25;
constexpr double kFaceHalf = 0.19;
constexpr double kFaceHeight = 0.09;
constexpr double kDeathFrame = 0.12; // segundos que dura cada dibujo al caer
constexpr double kPuffFrame = 0.07;	 // y los de una chispa
constexpr int kPuffFrames = 4;		 // los de la sangre van detrás, en la misma hoja
constexpr double kItemHeight = 0.16; // a lo que flota sobre el suelo un arma sin dueño
constexpr double kItemMiddle = 0.17; // y, sin gravedad, lo que le queda por debajo del centro de su celda
// Un barril: lo que mide, y sus dibujos. Los dos primeros son él, con las luces encendidas y apagadas; el resto, la explosión.
constexpr double kBarrelHeight = 0.4;
constexpr int kBarrelFrames = 2;
constexpr int kStaveFrames = 2; // en los primeros de la explosión aún se ve el barril: a la de un cohete no le tocan
// Una bola de fuego: lo que mide volando, los dibujos de entonces y lo que dura cada uno. Los demás son de cuando revienta.
constexpr double kBallHeight = 0.18;
constexpr int kBallFrames = 2;
constexpr double kBallFrame = 0.1;
// Una botella va dando vueltas y, al romperse, saltan sus trozos.
constexpr int kBottleFrames = 4;
constexpr double kBottleFrame = 0.075;
// Y un puñal, más deprisa.
constexpr int kKnifeFrames = 8;
constexpr double kKnifeFrame = 0.03;
// Una granada y una bomba de humo dan vueltas según lo que avanzan: paradas en el suelo, no giran.
constexpr int kLobFrames = 8;
constexpr double kLobTurn = 0.6; // las celdas que recorren en una vuelta

// Lo que hace el arma al disparar: qué dibujo toca hasta que han pasado esos segundos. Después, el primero.
struct HeldFrame {
	int column;
	double until;
};
constexpr HeldFrame kPistolFrames[] = {{1, 0.08}, {2, 0.15}, {3, 0.23}, {4, 0.3}};
constexpr HeldFrame kShotgunFrames[] = {{1, 0.05}, {2, 0.11}, {0, 0.24}, {3, 0.34}, {4, 0.44}, {5, 0.64}, {4, 0.74}, {3, 0.84}};
constexpr HeldFrame kAxeFrames[] = {{1, 0.05}, {2, 0.13}, {3, 0.25}, {4, 0.4}};
constexpr HeldFrame kPlasmaFrames[] = {{1, 0.05}, {2, 0.1}, {0, 0.2}, {3, 0.5}}; // al soltar el gatillo, se inclina para enfriarse
constexpr HeldFrame kLauncherFrames[] = {{1, 0.06}, {2, 0.14}, {3, 0.22}, {4, 0.3}};
// La que dispara de las dos. Estos son los de la derecha; los de la izquierda van detrás, en el mismo orden.
constexpr HeldFrame kPistolsFrames[] = {{1, 0.06}, {2, 0.11}, {3, 0.16}, {4, 0.2}};
constexpr int kPistolsShift = 4;
constexpr HeldFrame kStabFrames[] = {{1, 0.04}, {2, 0.14}, {1, 0.2}, {3, 0.26}};
// Dispara, se abre, entran los dos cartuchos y se cierra.
constexpr HeldFrame kDoubleFrames[] = {{1, 0.06}, {2, 0.12}, {0, 0.4}, {3, 0.55}, {4, 0.7}, {5, 0.85}, {6, 1}, {7, 1.15}, {8, 1.3}, {9, 1.42}};
constexpr HeldFrame kRifleFrames[] = {{1, 0.05}, {2, 0.11}, {0, 0.4}, {3, 0.52}, {4, 0.64}, {5, 0.94}, {4, 1.06}, {3, 1.18}}; // como la escopeta, más despacio

std::span<const HeldFrame> framesOf(Sheet sheet) {
	switch (sheet) {
	case Sheet::Pistol:
		return kPistolFrames;
	case Sheet::Shotgun:
		return kShotgunFrames;
	case Sheet::Axe:
		return kAxeFrames;
	case Sheet::Plasma:
		return kPlasmaFrames;
	case Sheet::Launcher:
		return kLauncherFrames;
	case Sheet::Pistols:
		return kPistolsFrames;
	case Sheet::Knife:
		return kStabFrames;
	case Sheet::DoubleShotgun:
		return kDoubleFrames;
	case Sheet::Rifle:
		return kRifleFrames;
	default:
		return {};
	}
}

int heldColumnAt(Sheet sheet, double age) {
	const std::span<const HeldFrame> frames = framesOf(sheet);
	const auto current = std::find_if(frames.begin(), frames.end(), [&](const HeldFrame& frame) { return age < frame.until; });
	return current == frames.end() ? 0 : current->column;
}

// También un barril que ha explotado.
bool isDead(const Figure& figure) {
	return figure.age >= 0;
}

// Una lámina de ese ancho y ese alto que se apoya en `base`.
std::array<Vec3, 4> cornersOf(const Vec3& base, const Vec3& right, const Vec3& up, double width, double height) {
	const Vec3 side = right * (width / 2);
	return {base - side, base + side, base + side + up * height, base - side + up * height};
}

} // namespace

const SheetPlan& planOf(Sheet sheet) {
	static constexpr SheetPlan kPlans[] = {
		{"monster_serpent", 5, 6, 4, 0.8},
		{"monster_worm", 5, 6, 4, 0.73},
		{"monster_brute", 5, 6, 4, 0.88},
		{"monster_trilobite", 5, 3, 1, 0.8},
		{"monster_soldier", 5, 8, 6, 0.82},
		{"character_explorer", 5, 6, 4, 0.7},
		{"character_robot", 5, 7, 6, 0.34},
		{"character_critter", 5, 3, 2, 0.32},
		{"monster_spider", 5, 8, 6, 0.57},
		{"character_friend", 5, 6, 4, 0.72},
		{"monster_serpent_death", 5, 1, 0, 0.79},
		{"monster_worm_death", 6, 1, 0, 0.73},
		{"monster_brute_death", 7, 1, 0, 0.87},
		{"monster_trilobite_death", 6, 1, 0, 0.89},
		{"monster_soldier_death", 5, 1, 0, 0.7},
		{"monster_spider_death", 9, 1, 0, 0.59},
		{"items", 22, 1, 0, 0.752},
		{"impacts", 7, 1, 0, 0.19},
		{"barrel", 6, 1, 0, 0.79},
		{"shot_fireball", 5, 1, 0, 0.48},
		{"weapon_pistol", 5, 1, 0, 1.07},
		{"weapon_shotgun", 6, 1, 0, 1.69},
		{"monster_colossus", 5, 6, 4, 0.88},
		{"monster_colossus_death", 9, 1, 0, 0.85},
		{"weapon_axe", 5, 1, 0, 1.27},
		{"weapon_plasma", 4, 1, 0, 0.99},
		{"weapon_launcher", 5, 1, 0, 0.93},
		{"shot_plasma", 7, 1, 0, 0.4},
		{"shot_rocket", 5, 1, 1, 0.2},
		{"monster_wraith", 5, 8, 6, 0.95},
		{"monster_wraith_death", 9, 1, 0, 0.85},
		{"shot_bottle", 8, 1, 0, 0.48},
		{"character_survivor", 5, 5, 4, 0.7},
		{"monster_flyer", 5, 6, 4, 0.56},
		{"monster_flyer_death", 6, 1, 0, 0.62},
		{"character_explorer_death", 7, 1, 0, 0.7},
		{"character_explorer_burst", 9, 1, 0, 0.7},
		{"weapon_pistols", 9, 1, 0, 1.07},
		{"weapon_knife", 4, 1, 0, 1.42},
		{"weapon_shotgun_double", 10, 1, 0, 0.89},
		{"shot_knife", 8, 1, 0, 0.48},
		{"weapon_rifle", 6, 1, 0, 1.69},
		{"shot_grenade", 8, 1, 0, 0.3},
		{"shot_smoke", 8, 1, 0, 0.3},
		{"character_bystander", 5, 5, 4, 0.7},
		{"character_bystander_death", 6, 1, 0, 0.64},
		{"monster_pursuer", 5, 5, 4, 0.96},
		{"monster_guest", 5, 6, 4, 0.71},
		{"monster_bellhop", 5, 6, 4, 0.74},
		{"monster_cook", 5, 6, 4, 0.74},
		{"monster_guest_death", 5, 1, 0, 0.69},
		{"monster_bellhop_death", 5, 1, 0, 0.72},
		{"monster_cook_death", 5, 1, 0, 0.72},
		{"monster_guest_burst", 9, 1, 0, 0.76},
		{"monster_bellhop_burst", 9, 1, 0, 0.85},
		{"monster_cook_burst", 9, 1, 0, 0.85},
	};
	static_assert(std::size(kPlans) == kSheetCount);
	return kPlans[static_cast<int>(sheet)];
}

bool isHeld(Sheet sheet) {
	return !framesOf(sheet).empty();
}

bool isRound(Sheet sheet) {
	const std::string_view file = planOf(sheet).file;
	return file.starts_with("monster") || file.starts_with("character") || file == "barrel";
}

Sheet sheetOf(const Figure& figure) {
	switch (figure.kind) {
	case FigureKind::Guard: {
		constexpr Sheet kGuards[kFigureVariants] = {Sheet::Serpent, Sheet::Worm, Sheet::Brute};
		constexpr Sheet kDeaths[kFigureVariants] = {Sheet::SerpentDeath, Sheet::WormDeath, Sheet::BruteDeath};
		return (isDead(figure) ? kDeaths : kGuards)[figure.variant % kFigureVariants];
	}
	case FigureKind::Shooter:
		return isDead(figure) ? Sheet::TrilobiteDeath : Sheet::Trilobite;
	case FigureKind::Hunter:
		return isDead(figure) ? Sheet::SoldierDeath : Sheet::Soldier;
	case FigureKind::Boss:
		return isDead(figure) ? Sheet::ColossusDeath : Sheet::Colossus;
	case FigureKind::Wraith:
		return isDead(figure) ? Sheet::WraithDeath : Sheet::Wraith;
	case FigureKind::Flyer:
		return isDead(figure) ? Sheet::FlyerDeath : Sheet::Flyer;
	case FigureKind::Pursuer:
		return Sheet::Pursuer;
	case FigureKind::Zombie: {
		const Sheet first = !isDead(figure) ? Sheet::Guest : figure.isBurst ? Sheet::GuestBurst : Sheet::GuestDeath;
		return static_cast<Sheet>(static_cast<int>(first) + figure.variant % kFigureVariants);
	}
	case FigureKind::Missile: {
		constexpr Sheet kMissiles[] = {Sheet::Fireball, Sheet::PlasmaBolt, Sheet::Rocket, Sheet::Bottle, Sheet::ThrownKnife, Sheet::ThrownGrenade, Sheet::ThrownSmokeBomb}; // en el orden de MissileKind
		static_assert(std::size(kMissiles) == kMissileKindCount);
		return kMissiles[figure.variant];
	}
	case FigureKind::Player:
		return !isDead(figure) ? Sheet::Explorer : figure.isBurst ? Sheet::ExplorerBurst : Sheet::ExplorerDeath;
	case FigureKind::Explorer:
	case FigureKind::Ghost:
		return Sheet::Explorer;
	case FigureKind::Friend:
		return Sheet::Friend;
	case FigureKind::Survivor:
		return Sheet::Survivor;
	case FigureKind::Bystander:
		return isDead(figure) ? Sheet::BystanderDeath : Sheet::Bystander;
	case FigureKind::Robot:
		return Sheet::Robot;
	case FigureKind::Critter:
		return Sheet::Critter;
	case FigureKind::Item:
		return Sheet::Items;
	case FigureKind::Impact:
		return Sheet::Impacts;
	case FigureKind::Barrel:
		return Sheet::Barrel;
	case FigureKind::Held: {
		constexpr Sheet kWeapons[] = {Sheet::Pistol, Sheet::Shotgun, Sheet::Axe, Sheet::Plasma, Sheet::Launcher, Sheet::Pistols, Sheet::Knife, Sheet::DoubleShotgun, Sheet::Rifle}; // en el de Weapon
		static_assert(std::size(kWeapons) == kWeaponCount);
		return kWeapons[figure.variant];
	}
	case FigureKind::Spider:
	case FigureKind::Spiderling:
		break;
	}
	return isDead(figure) ? Sheet::SpiderDeath : Sheet::Spider;
}

Board placeBoard(const Figure& figure, double aspect, const Vec3& eye, const Look& look, double time) {
	const Sheet sheet = sheetOf(figure);
	const SheetPlan& plan = planOf(sheet);
	const Stance& stance = figure.stance;
	const bool isCreature = plan.steps > 0;
	Board board;

	if (figure.kind == FigureKind::Item) {
		// Están en el orden de ItemKind, pero sin lo que se dibuja de otra forma: el barril, el ídolo, el amigo, las fuentes, las
		// personas atrapadas, las cámaras y los cables.
		const auto kind = static_cast<ItemKind>(figure.variant);
		board.column = figure.variant - (kind > ItemKind::Cable ? 7 : kind > ItemKind::Camera ? 6 : kind > ItemKind::Friend ? 3 : kind > ItemKind::Idol ? 2 : 0);
	} else if (figure.kind == FigureKind::Barrel) {
		// Sus luces parpadean: despacio y, cuando arde, muy deprisa.
		const int blink = static_cast<int>(time * (figure.isInPain ? 24 : 1.5)) % kBarrelFrames;
		const int first = kBarrelFrames + (figure.variant == 0 ? 0 : kStaveFrames);
		const int burst = first + static_cast<int>(figure.age / kBlastSeconds * (plan.columns - first));
		board.column = isDead(figure) ? std::min(burst, plan.columns - 1) : blink;
	} else if (sheet == Sheet::ThrownGrenade || sheet == Sheet::ThrownSmokeBomb) {
		board.column = static_cast<int>(stance.walked / kLobTurn * kLobFrames) % kLobFrames;
	} else if (figure.kind == FigureKind::Missile && !isCreature) {
		const int flying = sheet == Sheet::Bottle ? kBottleFrames : sheet == Sheet::ThrownKnife ? kKnifeFrames : kBallFrames;
		const double frame = sheet == Sheet::Bottle ? kBottleFrame : sheet == Sheet::ThrownKnife ? kKnifeFrame : kBallFrame;
		const int burst = flying + static_cast<int>(figure.age / frame);
		board.column = isDead(figure) ? std::min(burst, plan.columns - 1) : static_cast<int>(time / frame) % flying;
	} else if (figure.kind == FigureKind::Held) {
		board.column = heldColumnAt(sheet, figure.age);
		board.column += figure.isLeftHand && sheet == Sheet::Pistols && board.column > 0 ? kPistolsShift : 0;
	} else if (figure.kind == FigureKind::Impact) {
		const int first = figure.variant == 0 ? 0 : kPuffFrames;
		const int last = (figure.variant == 0 ? kPuffFrames : plan.columns) - 1;
		board.column = std::min(first + static_cast<int>(figure.age / kPuffFrame), last);
	} else if (!isCreature) {
		board.column = std::min(static_cast<int>(figure.age / kDeathFrame), plan.columns - 1); // el último se queda en el suelo
	} else {
		// Qué paso toca. Los bichos y los voladores no paran nunca.
		const bool isFlying = figure.kind == FigureKind::Critter || figure.kind == FigureKind::Flyer;
		const double steps = isFlying ? time * (figure.kind == FigureKind::Critter ? 7 : 4) : stance.walked / kStepLength;
		const bool isMoving = isFlying || stance.stride > 0.05;
		const bool isHurting = figure.isInPain && plan.rows > plan.steps + 1;
		board.row = isHurting ? plan.steps + 1 : figure.isGesturing ? plan.steps : isMoving ? static_cast<int>(steps) % plan.steps : 0;
	}

	if (figure.isOnFace) {
		const Basis basis = basisOf(look);
		const Vec3 center = eye + basis.forward * kFaceDistance + (basis.right * stance.position[0] + basis.up * stance.position[1]) * kFaceHalf;
		const Vec3 right = basis.right * std::cos(stance.yaw) + basis.up * std::sin(stance.yaw);
		const Vec3 up = basis.up * std::cos(stance.yaw) - basis.right * std::sin(stance.yaw);
		if (figure.kind == FigureKind::Held) {
			const double height = plan.height * kFaceHalf;
			board.corners = cornersOf(center - basis.up * kFaceHalf, right, up, height * aspect, height); // desde el borde de abajo
		} else {
			board.corners = cornersOf(center - up * (kFaceHeight / 2), right, up, kFaceHeight * aspect, kFaceHeight);
		}
		return board;
	}

	// Y qué lado: de los ocho, contados desde el frente.
	const Vec3 way = stance.position - eye;
	const double sight = std::atan2(way[0], -way[2]);
	const double sides = (stance.yaw - sight - kPi) / (kPi / 4);
	const int side = static_cast<int>(std::lround(sides)) & 7;
	if (isCreature) {
		board.isMirrored = side > 4;
		board.column = board.isMirrored ? 8 - side : side;
		board.turn = (sides - std::round(sides)) * (kPi / 4) * (board.isMirrored ? -1 : 1);
	}

	const Vec3 right = {std::cos(sight), 0, std::sin(sight)};
	const Vec3 ahead = {std::sin(sight), 0, -std::cos(sight)};
	double tilt = std::atan2(-way[1], std::hypot(way[0], way[2])); // desde arriba, positivo
	if (!figure.isFloating) {
		tilt = std::clamp(tilt, -kMostTilt, kMostTilt);
	}
	const Vec3 up = Vec3{0, std::cos(tilt), 0} + ahead * std::sin(tilt);

	const bool isLargeItem = figure.kind == FigureKind::Item && figure.variant != static_cast<int>(ItemKind::Ammo) && !isWeapon(static_cast<ItemKind>(figure.variant));
	const double height = plan.height * (figure.kind == FigureKind::Spiderling ? kSmallSize : isLargeItem ? kPowerSize : 1);
	// Con gravedad la celda se pisa por abajo; sin ella, la figura flota en medio.
	const double flight = kFlyerHeight * std::clamp(1 - figure.age / kDropSeconds, 0.0, 1.0); // muerto, cae
	const double hover = figure.kind == FigureKind::Critter ? kHoverHeight : figure.kind == FigureKind::Flyer ? flight : figure.kind == FigureKind::Item ? kItemHeight : 0;
	const bool isStill = figure.kind == FigureKind::Impact || figure.kind == FigureKind::Missile || (!figure.isFloating && hover == 0);
	const double bob = isStill ? 0 : 0.025 * std::sin(time * 2.2 + 5 * stance.position[0] + 3 * stance.position[2]);
	const double lift = bob + (figure.isFloating ? 0 : hover - 0.5);
	// Un barril entero y una bola ocupan solo la parte de abajo de su dibujo: al flotar, lo que va en medio son ellos.
	const double middle = isDead(figure) ? height / 2 : figure.kind == FigureKind::Barrel ? kBarrelHeight / 2 : sheet == Sheet::Fireball || sheet == Sheet::PlasmaBolt ? kBallHeight / 2 : figure.kind == FigureKind::Item ? kItemMiddle : height / 2;
	const Vec3 base = stance.position + Vec3{0, lift, 0} - up * (figure.isFloating ? middle : 0);
	board.corners = cornersOf(base, right, up, height * aspect, std::min(height, figure.headroom));
	for (Vec3& corner : board.corners) {
		const Vec3 line = corner - eye;
		corner = corner - line * std::min(kPull / std::max(length(line), 1e-6), 0.5);
		if (!figure.isFloating) {
			corner[1] = std::max(corner[1], base[1]); // desde la planta de abajo, sus pies asomarían por el techo
		}
	}
	return board;
}

} // namespace meshmaze
