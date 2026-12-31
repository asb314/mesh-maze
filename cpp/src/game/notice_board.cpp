#include "game/notice_board.h"

#include "core/language.h"
#include "core/lock.h"
#include "game/hud.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr double kTipSeconds = 7;
constexpr double kCaughtSeconds = 3;
constexpr double kHurtSeconds = 2;
constexpr double kSpeechSeconds = 3;
constexpr double kSecretSeconds = 4;
constexpr double kEmptySeconds = 1.5;
constexpr double kNewsSeconds = 2.5;
constexpr double kCleanSeconds = 4; // con la careta puesta y sin gas cerca, cuándo decirle que se la puede quitar
constexpr float kLow = 164;		// desde abajo, dónde empiezan los avisos
constexpr float kSpeechLow = 242; // y lo que dice alguien, encima de un aviso de dos líneas
constexpr float kNewsTop = 246; // debajo del marcador, de los poderes y de la flecha

// ¿Sigue con el mareo, ya fuera del gas?
bool isDizzyOutside(const Session& session) {
	return session.dizziness() > 0.1 && !session.isByGas();
}

// Un aviso se va apagando en su último segundo.
float fade(double left) {
	return static_cast<float>(std::min(1.0, left));
}

std::string describeEnd(Harm harm, const std::string& partner) {
	switch (harm) {
	case Harm::Partner:
		return tr("{} has brought you down! Back to the start, with your crystals", partner);
	case Harm::Blast:
		return tr("Too close to the blast! Back to the start, with your crystals");
	case Harm::Fire:
		return tr("The floor has burned you! Back to the start, with your crystals");
	case Harm::Toxic:
		return tr("The toxic water has finished you off! Back to the start, with your crystals");
	case Harm::Gas:
		return tr("The gas has knocked you out! Back to the start, with your crystals");
	case Harm::Fireball:
		return tr("Shot down! Back to the start, with your crystals");
	case Harm::Nails:
		return tr("Nailed! Back to the start, with your crystals");
	case Harm::Water:
		return tr("You ran out of air! Back to the start, with your crystals");
	case Harm::Crusher:
		return tr("Flattened! Back to the start, with your crystals");
	case Harm::Cable:
		return tr("Electrocuted! Back to the start, with your crystals");
	case Harm::Fall:
		return tr("What a fall! Back to the start, with your crystals");
	case Harm::Clock:
		return tr("Time is up! The idol is back in its place, and you at the start");
	default:
		return tr("You've been caught! Back to the start, with your crystals");
	}
}

std::string describeHurt(Harm harm, int hearts, const std::string& partner) {
	switch (harm) {
	case Harm::Guard:
		return trCount(hearts, "A guard has hit you! You have 1 heart left", "A guard has hit you! You have {} hearts left");
	case Harm::Partner:
		return tr("{} has hit you!", partner) + " " + trCount(hearts, "You have 1 heart left", "You have {} hearts left");
	case Harm::Blast:
		return trCount(hearts, "The blast got you! You have 1 heart left", "The blast got you! You have {} hearts left");
	case Harm::Fire:
		return trCount(hearts, "You are burning! You have 1 heart left", "You are burning! You have {} hearts left");
	case Harm::Toxic:
		return trCount(hearts, "The water is poisoning you! You have 1 heart left", "The water is poisoning you! You have {} hearts left");
	case Harm::Gas:
		return trCount(hearts, "The gas is choking you! You have 1 heart left", "The gas is choking you! You have {} hearts left");
	case Harm::Fireball:
		return trCount(hearts, "A ball of fire! You have 1 heart left", "A ball of fire! You have {} hearts left");
	case Harm::Nails:
		return trCount(hearts, "The nails got you! You have 1 heart left", "The nails got you! You have {} hearts left");
	case Harm::Cable:
		return trCount(hearts, "The cable gave you a shock! You have 1 heart left", "The cable gave you a shock! You have {} hearts left");
	case Harm::Fall:
		return trCount(hearts, "That was a long way down! You have 1 heart left", "That was a long way down! You have {} hearts left");
	case Harm::Water:
		return trCount(hearts, "You are drowning! You have 1 heart left", "You are drowning! You have {} hearts left");
	case Harm::Boss:
		return trCount(hearts, "What a blow! You have 1 heart left", "What a blow! You have {} hearts left");
	case Harm::Wraith:
		return trCount(hearts, "Something you can't see! You have 1 heart left", "Something you can't see! You have {} hearts left");
	case Harm::Flyer:
		return trCount(hearts, "What teeth! You have 1 heart left", "What teeth! You have {} hearts left");
	case Harm::Zombie:
		return trCount(hearts, "It grabbed you! You have 1 heart left", "It grabbed you! You have {} hearts left");
	default:
		return trCount(hearts, "A bite! You have 1 heart left", "A bite! You have {} hearts left");
	}
}

std::string describeWeapon(Weapon weapon) {
	switch (weapon) {
	case Weapon::Shotgun:
		return tr("A shotgun · {fire}: shoot · Deadly up close, and very loud");
	case Weapon::Axe:
		return tr("An axe · {fire}: strike · Nobody hears it, and whoever isn't ready falls in one blow");
	case Weapon::Plasma:
		return tr("A plasma rifle · {fire}: keep it pressed · Aim a little ahead of whoever moves");
	case Weapon::Launcher:
		return tr("A rocket launcher · {fire}: shoot · Never up close: it also hurts you");
	case Weapon::Pistols:
		return tr("Two pistols · {fire}: keep it pressed · Twice as fast, but from afar they miss");
	case Weapon::Knife:
		return tr("A knife · {fire}: stab · {throw}: throw it. Then go and pick it up");
	case Weapon::DoubleShotgun:
		return tr("A double shotgun · {fire}: shoot · Nobody stands it up close, but it takes long to reload");
	case Weapon::Rifle:
		return tr("A precision rifle · {zoom}: look through its sight · One shot, one guard, however far");
	default:
		return tr("A pistol · {fire}: shoot · The guards who hear it will come");
	}
}

// Lo que en una arena se cuenta de otra manera: nada se acaba para siempre.
std::string describeInArena(ItemKind kind) {
	switch (kind) {
	case ItemKind::Invisibility:
		return tr("You are hard to see for a while");
	case ItemKind::Medikit:
		return tr("A medikit: you get two hearts back");
	case ItemKind::Heart:
		return tr("All your hearts, and one more than usual!");
	case ItemKind::Armor:
		return tr("An armor: it takes the next blow for you");
	case ItemKind::Strength:
		return tr("Four times the strength for a while");
	case ItemKind::Fountain:
		return tr("You drink, and get one heart back");
	default:
		return "";
	}
}

std::string describeItem(ItemKind kind) {
	switch (kind) {
	case ItemKind::Idol:
		return tr("The exit has opened! Run, before the time is up");
	case ItemKind::Invisibility:
		return tr("Nobody can see you for a while. Don't shoot, and don't bump into them");
	case ItemKind::NightVision:
		return tr("Night vision goggles · {goggles}: take them off, and the battery lasts");
	case ItemKind::Medikit:
		return tr("A medikit: you get one heart back");
	case ItemKind::Heart:
		return tr("One more heart than usual! If you lose it, there won't be another");
	case ItemKind::Armor:
		return tr("An armor: it takes the next blow for you, even if a guard catches you");
	case ItemKind::Suit:
		return tr("Nothing burns or poisons you for a while, and you can breathe under water");
	case ItemKind::Strength:
		return tr("Four times the strength for a while: one shot brings a guard down");
	case ItemKind::Bottles:
		return tr("Two bottles · {throw}: throw one, and the guards will go to see what broke");
	case ItemKind::Grenades:
		return tr("Two grenades · {throw}: throw one and get away · {pick}: choose what you throw");
	case ItemKind::SmokeBombs:
		return tr("Two smoke bombs · {throw}: nobody sees far through the smoke · {pick}: choose what you throw");
	case ItemKind::Fountain:
		return tr("You drink, and get one heart back. This fountain has no more to give");
	case ItemKind::Mask:
		return tr("A gas mask · {mask}: put it on or take it off. With it you can breathe in the gas, but you see worse");
	case ItemKind::Friend:
		return tr("A friend! They warn you of the guards nearby and, every so often, stop the one chasing you");
	case ItemKind::Survivor:
		return tr("They follow you now. If a guard touches one of them, they get scared and stay there");
	default:
		return tr("A map of the whole maze · {map}: look at it");
	}
}

} // namespace

void NoticeBoard::start() {
	*this = {};
	m_tipLeft = kTipSeconds;
	m_darkLeft = kTipSeconds;
	m_guideLeft = kTipSeconds;
	m_barrelLeft = kTipSeconds;
	m_trapLeft = kTipSeconds;
	m_crusherLeft = kTipSeconds;
	m_lowLeft = kTipSeconds;
	m_platformLeft = kTipSeconds;
	m_hoistLeft = kTipSeconds;
	m_raftLeft = kTipSeconds;
	m_cameraLeft = kTipSeconds;
	m_hiddenLeft = kTipSeconds;
	m_cableLeft = kTipSeconds;
	m_broodLeft = kTipSeconds;
	m_gasLeft = kTipSeconds;
	m_dizzyLeft = kTipSeconds;
	m_unmaskLeft = kTipSeconds;
}

void NoticeBoard::showCaught(Harm harm) {
	m_caughtBy = harm;
	m_caughtLeft = kCaughtSeconds;
	m_fallText.clear();
}

void NoticeBoard::showFall(const std::string& text) {
	m_fallText = text;
	m_caughtLeft = kCaughtSeconds;
	m_hurtLeft = 0;
}

void NoticeBoard::showHurt(Harm harm) {
	m_hurtBy = harm;
	m_hurtLeft = kHurtSeconds;
	m_caughtLeft = 0; // manda lo último
}

void NoticeBoard::showCrack() {
	m_crackLeft = kSecretSeconds;
}

void NoticeBoard::showAmbush() {
	m_ambushLeft = kHurtSeconds;
}

void NoticeBoard::showWall() {
	m_wallLeft = kHurtSeconds;
}

void NoticeBoard::showShutter() {
	m_shutterLeft = kHurtSeconds;
}

void NoticeBoard::showFlood() {
	m_floodLeft = kSecretSeconds;
}

void NoticeBoard::showDrain() {
	m_drainLeft = kSecretSeconds;
}

void NoticeBoard::showFlashlight() {
	m_flashlightLeft = kTipSeconds;
}

void NoticeBoard::showSecret() {
	m_secretLeft = kSecretSeconds;
}

void NoticeBoard::showWeapon(Weapon weapon) {
	m_weapon = weapon;
	m_weaponLeft = kTipSeconds;
}

void NoticeBoard::showEmpty() {
	m_emptyLeft = kEmptySeconds;
}

void NoticeBoard::showLever(int color) {
	m_leverColor = color;
	m_leverLeft = kSecretSeconds;
}

void NoticeBoard::showArmsBack() {
	m_armsLeft = kSecretSeconds;
}

void NoticeBoard::showItem(ItemKind kind) {
	m_item = kind;
	m_itemLeft = kSecretSeconds;
}

void NoticeBoard::showLeftItem() {
	m_leftLeft = m_hasLeft ? m_leftLeft : kHurtSeconds;
	m_hasLeft = true;
}

void NoticeBoard::showBrokenArmor() {
	m_armorLeft = kHurtSeconds;
	m_itemLeft = 0; // si la acababa de coger, ya no importa lo que hace
}

void NoticeBoard::showClosedExit() {
	m_closedLeft = kSecretSeconds;
}

void NoticeBoard::showScared() {
	m_scaredLeft = kSecretSeconds;
	m_itemLeft = 0;
}

void NoticeBoard::showBystander(bool isKilled) {
	(isKilled ? m_killedLeft : m_huntLeft) = kSecretSeconds;
	if (isKilled) {
		m_huntLeft = 0;
	}
}

void NoticeBoard::showCamera(bool isAlarm) {
	(isAlarm ? m_alarmLeft : m_spottedLeft) = kHurtSeconds;
}

void NoticeBoard::showFight() {
	m_fightLeft = m_hasFought ? m_fightLeft : kSecretSeconds;
	m_hasFought = true;
}

void NoticeBoard::showFallenBoss() {
	m_bossLeft = kSecretSeconds;
	m_closedLeft = 0;
}

void NoticeBoard::showTeleport() {
	m_teleportLeft = m_hasTeleported ? m_teleportLeft : kSecretSeconds;
	m_hasTeleported = true;
}

void NoticeBoard::showSpeech(Phrase phrase) {
	m_phrase = phrase;
	m_speechLeft = kSpeechSeconds;
}

void NoticeBoard::showNews(const std::string& text) {
	m_news = text;
	m_newsLeft = kNewsSeconds;
}

void NoticeBoard::update(double seconds, const Session& session) {
	if (m_tipLeft <= 0 && session.needsFlashlight()) {
		m_darkLeft -= seconds;
	}
	if (m_tipLeft <= 0 && session.isGuided()) {
		m_guideLeft -= seconds;
	}
	if (m_tipLeft <= 0 && m_weaponLeft <= 0 && session.isByBarrel()) {
		m_barrelLeft -= seconds;
	}
	if (m_tipLeft <= 0 && session.isByTrap()) {
		m_trapLeft -= seconds;
	}
	if (m_tipLeft <= 0 && session.isByCrusher()) {
		m_crusherLeft -= seconds;
	}
	if (m_tipLeft <= 0 && session.isByLow()) {
		m_lowLeft -= seconds;
	}
	if (m_tipLeft <= 0 && session.isByPlatform()) {
		m_platformLeft -= seconds;
	}
	if (m_tipLeft <= 0 && session.isOnHoist()) {
		m_hoistLeft -= seconds;
	}
	if (m_tipLeft <= 0 && session.isByRaft()) {
		m_raftLeft -= seconds;
	}
	if (m_tipLeft <= 0 && session.isByBystander()) {
		m_hiddenLeft -= seconds;
	}
	if (m_tipLeft <= 0 && session.isByCamera()) {
		m_cameraLeft -= seconds;
	}
	if (m_tipLeft <= 0 && session.isByCable()) {
		m_cableLeft -= seconds;
	}
	if (session.clingingCount() > 0) {
		m_broodLeft -= seconds;
	}
	if (session.isByGas() && !session.isMaskOn()) {
		m_gasLeft -= seconds;
	}
	if (isDizzyOutside(session)) {
		m_dizzyLeft -= seconds;
	}
	m_cleanAir = session.isMaskOn() && !session.isByGas() ? m_cleanAir + seconds : 0;
	if (m_cleanAir > kCleanSeconds) {
		m_unmaskLeft -= seconds;
	}
	if (session.isBurning() && !m_hasBurned) {
		m_hasBurned = true;
		m_fireLeft = kSecretSeconds;
	}
	if (session.isPoisoned() && !m_hasBeenPoisoned) {
		m_hasBeenPoisoned = true;
		m_toxicLeft = kSecretSeconds;
	}
	if (session.isWading() && !session.isPoisoned() && !m_hasWaded && !session.guards().empty()) {
		m_hasWaded = true;
		m_pondLeft = kSecretSeconds;
	}
	if (session.plannedLights()[session.currentCell()] == Light::Flickering && !m_hasFlickered && !session.guards().empty()) {
		m_hasFlickered = true;
		m_flickerLeft = kTipSeconds;
	}
	if (session.isInWater() && !m_hasDived) {
		m_hasDived = true;
		m_waterLeft = kTipSeconds;
	}
	if (session.isInCurrent() && !m_hasDrifted) {
		m_hasDrifted = true;
		m_currentLeft = kTipSeconds;
	}
	m_currentLeft -= seconds;
	m_fireLeft -= seconds;
	m_toxicLeft -= seconds;
	m_pondLeft -= seconds;
	m_flickerLeft -= seconds;
	m_waterLeft -= seconds;
	m_tipLeft -= seconds;
	m_caughtLeft -= seconds;
	m_hurtLeft -= seconds;
	m_flashlightLeft -= seconds;
	m_secretLeft -= seconds;
	m_crackLeft -= seconds;
	m_ambushLeft -= seconds;
	m_wallLeft -= seconds;
	m_shutterLeft -= seconds;
	m_floodLeft -= seconds;
	m_drainLeft -= seconds;
	m_weaponLeft -= seconds;
	m_emptyLeft -= seconds;
	m_leverLeft -= seconds;
	m_armsLeft -= seconds;
	m_itemLeft -= seconds;
	m_leftLeft -= seconds;
	m_armorLeft -= seconds;
	m_closedLeft -= seconds;
	m_fightLeft -= seconds;
	m_bossLeft -= seconds;
	m_teleportLeft -= seconds;
	m_newsLeft -= seconds;
	m_scaredLeft -= seconds;
	m_huntLeft -= seconds;
	m_killedLeft -= seconds;
	m_spottedLeft -= seconds;
	m_alarmLeft -= seconds;
	m_speechLeft -= seconds;
}

void NoticeBoard::draw(Canvas& canvas, const Session& session, const std::string& tip, const ControlNames& names, float bottom) const {
	const float top = std::min(canvas.height() - kLow, bottom - 54); // sin tapar lo que haya debajo
	const auto show = [&](const std::string& text, double left) {
		drawNotice(canvas, names.fill(text), top, fade(left));
	};
	if (m_speechLeft > 0) {
		const std::string speaker = speakerOf(m_phrase) == Speaker::Friend ? tr("Friend") : speakerOf(m_phrase) == Speaker::Survivor ? tr("Trapped person") : speakerOf(m_phrase) == Speaker::Bystander ? tr("Innocent person") : nameCharacter(CharacterKind::Explorer);
		drawNotice(canvas, speaker + ": " + phraseText(m_phrase), top - (kSpeechLow - kLow), fade(m_speechLeft));
	}
	// La pantalla se tiñe de rojo y se aclara en menos de un segundo.
	const auto flash = [&](double left, double strength) {
		canvas.fillRect({0, 0, canvas.width(), canvas.height()}, {0.8f, 0.05f, 0.03f, static_cast<float>(std::max(0.0, left) * strength)});
	};
	// Del más urgente al menos.
	if (session.isLost()) {
		show(tr("There is no way to the exit from here"), 1);
	} else if (m_caughtLeft > 0) {
		flash(m_caughtLeft - kCaughtSeconds + 0.8, 0.6);
		show(m_fallText.empty() ? describeEnd(m_caughtBy, m_partner) : m_fallText, m_caughtLeft);
	} else if (m_hurtLeft > 0) {
		flash(m_hurtLeft - kHurtSeconds + 0.5, 0.7);
		show(describeHurt(m_hurtBy, session.hearts(), m_partner), m_hurtLeft);
	} else if (session.isWaiting()) {
		show(tr("You have made it to the exit! The maze ends when everybody is here"), 1);
	} else if (m_gasLeft > 0 && session.isByGas() && !session.isMaskOn() && !session.hasPower(Power::Suit)) {
		show(session.hasMask() ? tr("Toxic gas · {mask}: put the gas mask on") : tr("Toxic gas! Don't stay in it: there has to be a gas mask somewhere"), m_gasLeft);
	} else if (m_armorLeft > 0) {
		show(tr("Your armor took the blow, and it is broken. Run!"), m_armorLeft);
	} else if (m_ambushLeft > 0) {
		show(tr("An ambush! A wall is opening"), m_ambushLeft);
	} else if (m_wallLeft > 0) {
		show(tr("A wall is opening somewhere"), m_wallLeft);
	} else if (m_floodLeft > 0) {
		show(tr("The water is rising!"), m_floodLeft);
	} else if (m_drainLeft > 0) {
		show(tr("The water is going down"), m_drainLeft);
	} else if (m_shutterLeft > 0) {
		show(tr("A wall is coming down!"), m_shutterLeft);
	} else if (m_alarmLeft > 0) {
		show(tr("The alarm! Every guard is coming to where the camera sees you"), m_alarmLeft);
	} else if (m_spottedLeft > 0) {
		show(tr("A camera sees you! Get out of its way before it raises the alarm"), m_spottedLeft);
	} else if (m_bossLeft > 0 && session.isHorde() && session.released()) {
		show(session.released() == ItemKind::Plasma ? tr("The colossus has fallen! There is a plasma rifle in the arena now") : tr("The colossus has fallen! There is a rocket launcher in the arena now"), m_bossLeft);
	} else if (m_bossLeft > 0 && session.isHorde()) {
		show(tr("The colossus has fallen!"), m_bossLeft);
	} else if (m_bossLeft > 0) {
		show(session.isExitClosed() ? tr("The colossus has fallen!") : tr("The colossus has fallen! The exit is open"), m_bossLeft);
	} else if (m_secretLeft > 0) {
		show(tr("A secret is revealed! {} of {}", session.foundSecrets(), session.secretCount()), m_secretLeft);
	} else if (m_scaredLeft > 0) {
		show(tr("A guard has scared one of them! They won't move from there: go back for them"), m_scaredLeft);
	} else if (m_killedLeft > 0) {
		show(tr("An innocent person has died. Still alive: {} of {}", session.safeCount(), session.bystanders().size()), m_killedLeft);
	} else if (m_huntLeft > 0) {
		show(tr("A guard is after an innocent person! Shoot it, or make it come for you"), m_huntLeft);
	} else if (m_itemLeft > 0 && m_item == ItemKind::Survivor && !session.needsRescue()) {
		show(tr("Everybody is with you: the exit is open"), m_itemLeft);
	} else if (m_itemLeft > 0) {
		const std::string text = session.isArena() ? describeInArena(m_item) : "";
		show(text.empty() ? describeItem(m_item) : text, m_itemLeft);
	} else if (m_leftLeft > 0) {
		show(tr("You don't need it now: it stays here for later"), m_leftLeft);
	} else if (m_closedLeft > 0 && session.needsRescue()) {
		show(session.missingCount() == 1 ? tr("The exit is closed: there is someone left to rescue") : tr("The exit is closed: there are {} people left to rescue", session.missingCount()), m_closedLeft);
	} else if (m_closedLeft > 0 && session.needsIdol()) {
		show(tr("The exit is closed: bring the idol"), m_closedLeft);
	} else if (m_closedLeft > 0 && session.isExitClosed()) {
		show(tr("The exit is closed until the colossus falls"), m_closedLeft);
	} else if (m_fightLeft > 0) {
		show(tr("They are fighting each other! While they do, they don't look at you"), m_fightLeft);
	} else if (const Lock* closing = session.closingLock()) {
		show(tr("The {} door closes in {} s", nameLock(closing->color), static_cast<int>(std::ceil(closing->closeLeft))), 1);
	} else if (m_leverLeft > 0) {
		show(tr("The {} door has opened", nameLock(m_leverColor)), m_leverLeft);
	} else if (const int lever = session.leverHere(); lever >= 0 && !session.locks()[lever].isOpen) {
		const Lock& lock = session.locks()[lever];
		const std::string use = lock.isTarget ? tr("A target: it opens the {} door. You can also shoot it from afar", nameLock(lock.color))
								: lock.isTimed() ? tr("A lever: it opens the {} door for {} seconds", nameLock(lock.color), static_cast<int>(lock.openSeconds)) : tr("A lever: it opens the {} door", nameLock(lock.color));
		show(use + " · " + (lock.isTarget ? tr("{push}: press it") : tr("{push}: pull it")), 1);
	} else if (session.isUnderHoist()) {
		show(tr("The freight lift is waiting for you to step out from under it"), 1);
	} else if (session.hoistHere() >= 0) {
		show(tr("A freight lift · {push}: call it to this floor"), 1);
	} else if (m_hoistLeft > 0 && session.isOnHoist()) {
		show(tr("{up} and {down}: one floor up or down. Hold it down to go on"), m_hoistLeft);
	} else if (const int number = session.blockingLock(); number >= 0) {
		const Lock& lock = session.locks()[number];
		show(lock.isTimed() ? tr("Locked: a lever opens it for a while, somewhere else") : lock.isTarget ? tr("Locked: a target opens it. Shoot it from wherever you see it") : lock.isLever ? tr("Locked: a lever opens it, somewhere else") : tr("Locked: find the {} key", nameLock(lock.color)), 1);
	} else if (m_crackLeft > 0) {
		show(session.hasWeapon(Weapon::Launcher) ? tr("This wall is cracked: a rocket would bring it down") : tr("This wall is cracked: a barrel exploding next to it would bring it down"), m_crackLeft);
	} else if (m_armsLeft > 0) {
		show(tr("There is something to shoot with again, where you found it"), m_armsLeft);
	} else if (m_emptyLeft > 0) {
		show(tr("No ammunition left"), m_emptyLeft);
	} else if (m_weaponLeft > 0) {
		show(describeWeapon(m_weapon), m_weaponLeft);
	} else if (m_flashlightLeft > 0) {
		show(tr("You have the flashlight · {light}: turn it on and off"), m_flashlightLeft);
	} else if (m_fireLeft > 0) {
		show(session.hasGravity() ? tr("The floor burns here! Don't stop, or jump over it") : tr("The floor burns here! Don't stop"), m_fireLeft);
	} else if (m_toxicLeft > 0) {
		show(tr("Toxic water! Get out quickly: it eats your hearts away"), m_toxicLeft);
	} else if (m_pondLeft > 0) {
		show(tr("The water slows you down, and the guards nearby hear you splash"), m_pondLeft);
	} else if (m_flickerLeft > 0) {
		show(tr("The lamps fail here. When they go out, the guards hardly see you: cross then"), m_flickerLeft);
	} else if (m_currentLeft > 0 && session.isInWater()) {
		show(tr("A current! It carries you along. Against it you hardly move, and your air runs out"), m_currentLeft);
	} else if (m_waterLeft > 0 && session.isInWater()) {
		show(tr("You swim where you look, and nobody sees you down here. Watch your air!"), m_waterLeft);
	} else if (m_teleportLeft > 0) {
		show(tr("A teleporter: you have come out of the other one of its color"), m_teleportLeft);
	} else if (m_tipLeft > 0 && !tip.empty()) {
		show(tip, m_tipLeft);
	} else if (m_dizzyLeft > 0 && isDizzyOutside(session)) {
		show(tr("The gas has made you dizzy. It will pass in a few seconds"), m_dizzyLeft);
	} else if (m_unmaskLeft > 0 && m_cleanAir > kCleanSeconds) {
		show(tr("There is no gas here · {mask}: take the mask off, and you will see better"), m_unmaskLeft);
	} else if (m_broodLeft > 0 && session.clingingCount() > 0) {
		show(tr("The little spiders slow you down. Light scares them: {light}"), m_broodLeft);
	} else if (m_crusherLeft > 0 && session.isByCrusher()) {
		show(tr("A crusher: it shakes before it comes down. Cross as soon as it goes up"), m_crusherLeft);
	} else if (m_raftLeft > 0 && session.isByRaft()) {
		show(tr("A platform that comes and goes · Wait for it here, and get on when it stops"), m_raftLeft);
	} else if (m_lowLeft > 0 && session.isByLow()) {
		show(tr("A low passage · {down}: crouch and go in"), m_lowLeft);
	} else if (m_platformLeft > 0 && session.isByPlatform()) {
		show(tr("A platform · {up}: jump, and you will get onto it"), m_platformLeft);
	} else if (m_hiddenLeft > 0 && session.isByBystander()) {
		show(tr("Someone innocent is hiding here. If a guard sees them, it kills them: keep it away"), m_hiddenLeft);
	} else if (m_cameraLeft > 0 && session.isByCamera()) {
		show(tr("A camera: it sees where its lights run. Cross when it turns, or shoot it down"), m_cameraLeft);
	} else if (m_cableLeft > 0 && session.isByCable()) {
		show(tr("A broken cable: it crackles more and more before the shock. Cross right after"), m_cableLeft);
	} else if (m_trapLeft > 0 && session.isByTrap()) {
		show(tr("A nail trap: it glows red before it shoots. Cross right after"), m_trapLeft);
	} else if (m_barrelLeft > 0 && session.isByBarrel()) {
		show(tr("This barrel explodes · Shoot it from two cells away or more"), m_barrelLeft);
	} else if (m_darkLeft > 0 && session.needsFlashlight()) {
		show(tr("It is dark here · {light}: flashlight"), m_darkLeft);
	} else if (m_guideLeft > 0 && session.isGuided()) {
		show(tr("The explorer points to where you have to go next"), m_guideLeft);
	}
}

void NoticeBoard::drawNews(Canvas& canvas) const {
	if (m_newsLeft > 0) {
		drawNotice(canvas, m_news, kNewsTop, fade(m_newsLeft));
	}
}

} // namespace meshmaze
