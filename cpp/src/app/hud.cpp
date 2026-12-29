#include "app/hud.h"

#include "app/marks.h"
#include "app/palette.h"
#include "core/language.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace meshmaze {

namespace {

// A qué dirección del laberinto se parece más una flecha cualquiera.
int nearestDirection(const Vec3& arrow) {
	int axis = 0;
	for (int i = 1; i < 3; ++i) {
		if (std::abs(arrow[i]) > std::abs(arrow[axis])) {
			axis = i;
		}
	}
	return axis * 2 + (arrow[axis] < 0 ? 1 : 0);
}

// El punto de mira: un punto y, alrededor, cuatro rayas (la pistola) o dos corchetes que abarcan lo que abre el disparo
// (la escopeta). Rojo, si ahora le daría a alguien; gris, sin munición. Al disparar se abre, y al acertar sale un aspa.
void drawSight(Canvas& canvas, const Session& session, Weapon weapon, const Camera& camera) {
	const float middleX = canvas.width() / 2;
	const float middleY = Canvas::kHeight / 2;
	const auto kick = static_cast<float>(10 * std::max(0.0, 1 - session.secondsSinceShot() / 0.25));
	const Rgba color = !session.isLoaded(weapon) ? palette::kTextOff : session.isOnTarget() ? palette::kRed : palette::kText;
	// Con un borde oscuro, para que se vea también sobre una pared clara. Las medidas, desde el centro.
	const auto paint = [&](float x, float y, float width, float height, const Rgba& ink) {
		constexpr float kEdge = 1.5f;
		const Rect rect = {middleX + x - width / 2, middleY + y - height / 2, width, height};
		canvas.fillRect({rect.x - kEdge, rect.y - kEdge, width + 2 * kEdge, height + 2 * kEdge}, {0, 0, 0, 0.55f}, kEdge);
		canvas.fillRect(rect, ink);
	};
	paint(0, 0, 3, 3, color);
	const WeaponTraits& traits = traitsOf(weapon);
	const double halfFan = traits.spread * (traits.pellets - 1) / 2;
	const auto reach = static_cast<float>(std::tan(halfFan) / halfViewOf(camera) * Canvas::kHeight / 2);
	for (const float side : {-1.0f, 1.0f}) {
		if (reach > 0) {
			paint(side * (reach + kick), 0, 2.5f, 44, color);
			paint(side * (reach + kick - 5), -21, 10, 2.5f, color);
			paint(side * (reach + kick - 5), 21, 10, 2.5f, color);
		} else {
			paint(side * (12 + kick), 0, 10, 2.5f, color);
			paint(0, side * (12 + kick), 2.5f, 10, color);
		}
	}
	const std::vector<Impact>& impacts = session.impacts();
	if (std::any_of(impacts.begin(), impacts.end(), [](const Impact& impact) { return impact.isBlood && impact.age < 0.2; })) {
		for (const float x : {-1.0f, 1.0f}) {
			for (const float y : {-1.0f, 1.0f}) {
				for (int step = 0; step < 4; ++step) {
					const float away = 9 + 2.5f * static_cast<float>(step);
					paint(x * away, y * away, 3, 3, {1, 1, 1});
				}
			}
		}
	}
}

// Las botellas que le quedan y su tecla: abajo a la izquierda o, si lleva armas, encima de ellas. Sin armas no hay punto de mira:
// para lanzar basta con un punto.
void drawBottles(Canvas& canvas, const Session& session, const std::string& label) {
	const bool isArmed = session.weapon().has_value();
	const float top = Canvas::kHeight - (isArmed ? 130 : 66);
	const Rect slot = {20, top + 6, 84, 48};
	canvas.fillRect({14, top, 96, 60}, palette::kPanel, 12);
	canvas.fillRect(slot, palette::kButton, 7);
	drawItemIcon(canvas, slot.x + 8, slot.y + 18, ItemKind::Bottles, palette::kItems[static_cast<int>(ItemKind::Bottles)]);
	canvas.drawText(session.hasEndlessAmmo() ? "∞" : std::to_string(session.bottles()), 22, slot.x + slot.w - 9, slot.y + 2, palette::kText, Align::Right);
	canvas.drawTextIn({slot.x + 34, slot.y + 29, slot.w - 34, 18}, label, 14, palette::kTextDim);
	if (!isArmed) {
		const float middleX = canvas.width() / 2;
		const float middleY = Canvas::kHeight / 2;
		canvas.fillRect({middleX - 3.5f, middleY - 3.5f, 7, 7}, {0, 0, 0, 0.55f}, 3.5f);
		canvas.fillRect({middleX - 2, middleY - 2, 4, 4}, palette::kText, 2);
	}
}

// Los corazones, si hay arañas o barriles que los quiten, y la armadura, si la lleva. `right` es hasta dónde pueden llegar.
void drawHearts(Canvas& canvas, const Session& session, float right) {
	const int hearts = session.hasHearts() ? std::max(session.fullHearts(), session.hearts()) : 0;
	if (hearts > 0 || session.hasArmor()) {
		const float width = static_cast<float>(hearts) * 30 + (session.hasArmor() ? 38 : 0) + 14;
		const float left = right - width;
		canvas.fillRect({left, 12, width, 58}, palette::kPanel, 10);
		for (int i = 0; i < hearts; ++i) {
			canvas.drawText("♥", 26, left + 22 + static_cast<float>(i) * 30, 21, i < session.hearts() ? palette::kRed : palette::kTextOff, Align::Center);
		}
		if (session.hasArmor()) {
			drawItemIcon(canvas, left + width - 41, 41, ItemKind::Armor, palette::kItems[static_cast<int>(ItemKind::Armor)], 1);
		}
	}
}

// Si aún está a salvo, recién aparecida.
void drawShield(Canvas& canvas, const Session& session) {
	const float middle = canvas.width() / 2;
	if (const double left = session.player(session.watched()).shield; left > 0) {
		const std::string text = tr("Nobody can hurt you, until you shoot");
		const float width = canvas.textWidth(text, 15) + 24;
		canvas.fillRect({middle - width / 2, 76, width, 34}, palette::kPanel, 10);
		canvas.drawText(text, 15, middle, 78, palette::kGreen, Align::Center);
		canvas.fillRect({middle - width / 2 + 12, 102, (width - 24) * static_cast<float>(left / kShieldSeconds), 4}, palette::kGreen, 2);
	}
}

// Lo que queda de un todos contra todos, y a cuántos puntos es.
void drawVersusClock(Canvas& canvas, const Session& session) {
	const float middle = canvas.width() / 2;
	const Rect clock = {middle - 90, 12, 180, 58};
	const int minutes = session.rules().minutes;
	const bool isHot = session.isSuddenDeath() || (minutes > 0 && session.secondsLeft() < 10);
	canvas.fillRect(clock, isHot ? Rgba{0.75f, 0.06f, 0.04f, 0.9f} : palette::kPanel, 10);
	const std::string goal = tr("First to {} points", session.rules().goal);
	if (session.isSuddenDeath()) {
		canvas.drawText(tr("A tie!"), 24, middle, 10, palette::kText, Align::Center);
		canvas.drawText(tr("The next point decides"), 15, middle, 43, palette::kText, Align::Center);
	} else {
		canvas.drawText(formatTime(minutes > 0 ? std::ceil(session.secondsLeft()) : session.seconds()), 26, middle, 9, palette::kText, Align::Center);
		canvas.drawText(goal, 15, middle, 43, isHot ? palette::kText : palette::kGold, Align::Center);
	}
	drawShield(canvas, session);
}

// Aguantando oleadas: por cuál va y cuántos quedan o, entre una y otra, cuánto falta. Y a la derecha, los puntos. Devuelve su borde izquierdo.
float drawHordeStatus(Canvas& canvas, const Session& session, float right) {
	const float middle = canvas.width() / 2;
	const bool isBreak = session.breakLeft() > 0;
	const int waves = session.rules().waves;
	const int number = session.wave() + (isBreak ? 1 : 0);
	canvas.fillRect({middle - 95, 12, 190, 58}, palette::kPanel, 10);
	canvas.drawText(waves > 0 ? tr("Wave {} of {}", number, waves) : tr("Wave {}", number), 23, middle, 11, palette::kText, Align::Center);
	const std::string below = isBreak ? tr("Starts in {} s", static_cast<int>(std::ceil(session.breakLeft()))) : trCount(session.enemiesLeft(), "1 enemy left", "{} enemies left");
	canvas.drawText(below, 15, middle, 43, isBreak ? palette::kGreen : palette::kGold, Align::Center);
	drawShield(canvas, session);

	const Player& player = session.player(session.watched());
	const Rect box = {right - 134, 12, 140, 58};
	canvas.fillRect(box, palette::kPanel, 10);
	canvas.drawText(std::to_string(player.points), 24, right - 64, 10, palette::kText, Align::Center);
	const bool isStreak = player.streakLeft > 0 && player.streak > 1;
	canvas.drawText(isStreak ? tr("streak ×{}", player.streak) : tr("points"), 15, right - 64, 43, isStreak ? palette::kGold : palette::kTextDim, Align::Center);
	return box.x - 8;
}

} // namespace

void drawLockShape(Canvas& canvas, float x, float y, float radius, int lock, const Rgba& color) {
	if (lock == 1) {
		canvas.fillTriangle(x, y + 0.2f * radius, 1.4f * radius, color);
		return;
	}
	const float half = lock == 2 ? 0.88f * radius : radius;
	canvas.fillRect({x - half, y - half, 2 * half, 2 * half}, color, lock == 2 ? 0 : radius);
}

namespace {

void drawKeyIcon(Canvas& canvas, float x, float y, int lock, const Rgba& color, float size) {
	const auto fill = [&](float left, float top, float width, float height) {
		canvas.fillRect({x + left * size, y + top * size, width * size, height * size}, color);
	};
	drawLockShape(canvas, x + 7 * size, y, 8 * size, lock, color);
	drawLockShape(canvas, x + 7 * size, y, 3.2f * size, lock, palette::kDark);
	fill(13, -2, 17, 4);
	fill(21, 2, 3, 5);
	fill(27, 2, 3, 6);
}

void drawLeverIcon(Canvas& canvas, float x, float y, int lock, const Rgba& color, float size) {
	const auto fill = [&](float left, float top, float width, float height, float radius) {
		canvas.fillRect({x + left * size, y + top * size, width * size, height * size}, color, radius * size);
	};
	fill(3, 6, 24, 6, 1.5f); // la caja
	for (int part = 0; part < 6; ++part) { // el brazo, inclinado
		fill(7 + 1.7f * static_cast<float>(part), -6 + 2.2f * static_cast<float>(part), 4, 4, 1);
	}
	drawLockShape(canvas, x + 7.5f * size, y - 6.5f * size, 5.5f * size, lock, color); // la bola
}

void drawTargetIcon(Canvas& canvas, float x, float y, int lock, const Rgba& color, float size) {
	drawLockShape(canvas, x + 15 * size, y, 12 * size, lock, color);
	drawLockShape(canvas, x + 15 * size, y, 8.5f * size, lock, palette::kDark);
	drawLockShape(canvas, x + 15 * size, y, 5 * size, lock, color);
}

} // namespace

void drawLockIcon(Canvas& canvas, float x, float y, int lock, const Rgba& color, bool isLever, bool isTimed, bool isTarget, float size) {
	(isTarget ? drawTargetIcon : isLever ? drawLeverIcon : drawKeyIcon)(canvas, x, y, lock, color, size);
	if (isTimed) {
		canvas.fillRect({x + 17 * size, y - 13 * size, 14 * size, 14 * size}, color, 7 * size);
		canvas.fillRect({x + 23 * size, y - 11 * size, 2 * size, 6 * size}, palette::kDark);
		canvas.fillRect({x + 23 * size, y - 7 * size, 5 * size, 2 * size}, palette::kDark);
	}
}

void drawItemIcon(Canvas& canvas, float x, float y, ItemKind kind, const Rgba& color, float size) {
	const auto fill = [&](float left, float top, float width, float height, float radius) {
		canvas.fillRect({x + left * size, y + top * size, width * size, height * size}, color, radius * size);
	};
	switch (kind) {
	case ItemKind::Pistol:
		fill(3, -8, 23, 7, 1.5f); // el cañón, la empuñadura y el gatillo
		fill(4, -3, 7, 12, 1.5f);
		fill(12, -2, 2, 4, 0);
		fill(10, 1, 5, 1.5f, 0);
		break;
	case ItemKind::Shotgun:
		fill(8, -6, 22, 3.5f, 1); // el cañón, la corredera, el cajón y la culata
		fill(15, -1.5f, 11, 4, 1.5f);
		fill(6, -5, 8, 6.5f, 1);
		fill(0, -2.5f, 7, 8, 2);
		break;
	case ItemKind::Ammo:
		for (const float left : {4.0f, 12.0f, 20.0f}) { // tres balas
			fill(left, -9, 6, 8, 3);
			fill(left, -3, 6, 11, 0.5f);
		}
		break;
	case ItemKind::Barrel: // con sus dos aros
		fill(7, -13, 16, 4, 1.5f);
		fill(5, -8, 20, 9, 1.5f);
		fill(5, 2, 20, 9, 1.5f);
		fill(7, 12, 16, 3, 1.5f);
		break;
	case ItemKind::Idol: // la cabeza con su corona, los brazos, el cuerpo y la peana
		fill(10, -13, 10, 9, 2);
		fill(7, -15, 16, 3, 1);
		fill(6, -3, 18, 4, 1.5f);
		fill(11, -4, 8, 11, 1);
		fill(5, 8, 20, 5, 1);
		break;
	case ItemKind::Invisibility: // un aro con un punto
		canvas.fillRect({x + 4 * size, y - 11 * size, 22 * size, 22 * size}, color, 11 * size);
		canvas.fillRect({x + 7 * size, y - 8 * size, 16 * size, 16 * size}, palette::kDark, 8 * size);
		fill(11, -4, 8, 8, 4);
		break;
	case ItemKind::NightVision: // unas gafas
		for (const float left : {2.0f, 16.0f}) {
			fill(left, -6, 12, 12, 6);
			canvas.fillRect({x + (left + 3) * size, y - 3 * size, 6 * size, 6 * size}, palette::kDark, 3 * size);
		}
		fill(12, -2, 6, 3, 0);
		break;
	case ItemKind::Friend: // la gorra, la cara y los hombros
		fill(8, -13, 14, 5, 2.5f);
		fill(10, -9, 10, 9, 4);
		fill(5, 1, 20, 11, 4);
		break;
	case ItemKind::Survivor: // con los brazos en alto
		fill(10, -11, 10, 9, 4);
		fill(9, 0, 12, 12, 3);
		fill(3, -12, 4, 15, 2);
		fill(23, -12, 4, 15, 2);
		fill(3, 0, 24, 4, 2);
		break;
	case ItemKind::Camera: // el soporte, el cuerpo y el objetivo
		fill(11, -13, 5, 7, 0);
		fill(2, -7, 20, 13, 3);
		fill(21, -4, 7, 7, 1);
		canvas.fillRect({x + 5 * size, y - 3 * size, 5 * size, 5 * size}, palette::kDark, 2.5f * size);
		break;
	case ItemKind::Cable: // el cable, torcido, y el rayo que le salta
		fill(4, -13, 4, 9, 1);
		fill(6, -6, 9, 4, 1);
		fill(12, -5, 4, 7, 1);
		fill(17, 0, 7, 4, 0);
		fill(14, 4, 7, 4, 0);
		fill(11, 8, 6, 5, 0);
		break;
	case ItemKind::Mask: // las correas, la cara, los dos cristales y el filtro
		fill(0, -9, 30, 4, 2);
		fill(5, -13, 20, 19, 8);
		for (const float left : {7.0f, 16.0f}) {
			canvas.fillRect({x + left * size, y - 8 * size, 7 * size, 7 * size}, palette::kDark, 3.5f * size);
		}
		fill(9, 2, 12, 11, 3);
		canvas.fillRect({x + 11 * size, y + 6 * size, 8 * size, 2 * size}, palette::kDark);
		break;
	case ItemKind::Medikit: // un maletín con su asa y su cruz
		fill(10, -12, 10, 5, 2);
		fill(3, -8, 24, 18, 3);
		canvas.fillRect({x + 13 * size, y - 5 * size, 4 * size, 12 * size}, palette::kDark);
		canvas.fillRect({x + 9 * size, y - 1 * size, 12 * size, 4 * size}, palette::kDark);
		break;
	case ItemKind::Heart:
		canvas.drawTextIn({x, y - 15 * size, 30 * size, 30 * size}, "♥", 30 * size, color);
		break;
	case ItemKind::Armor: // las hombreras y el peto, con su cuello
		fill(2, -10, 26, 8, 3);
		fill(7, -9, 16, 19, 3);
		canvas.fillRect({x + 11 * size, y - 10 * size, 8 * size, 5 * size}, palette::kDark, 2 * size);
		break;
	case ItemKind::Suit: // el casco con su visera, los brazos, el cuerpo y las piernas
		fill(10, -14, 10, 9, 4);
		canvas.fillRect({x + 12 * size, y - 11 * size, 6 * size, 3 * size}, palette::kDark, size);
		fill(6, -4, 18, 8, 3);
		fill(9, -4, 12, 11, 2);
		fill(9, 6, 5, 7, 1);
		fill(16, 6, 5, 7, 1);
		break;
	case ItemKind::Strength: // una esfera con lo que multiplica
		fill(3, -12, 24, 24, 12);
		canvas.drawTextIn({x + 3 * size, y - 12 * size, 24 * size, 24 * size}, "×" + std::to_string(kStrength), 16 * size, palette::kDark);
		break;
	case ItemKind::Axe: // el mango, inclinado, y la hoja
		for (int part = 0; part < 9; ++part) {
			fill(10 + 1.7f * static_cast<float>(part), -11 + 2.7f * static_cast<float>(part), 4, 4, 1);
		}
		fill(9, -13, 9, 8, 1);
		fill(3, -14, 8, 13, 3);
		break;
	case ItemKind::Plasma: // el cañón con sus bobinas, la caja y la empuñadura
		fill(1, -6, 28, 8, 2);
		for (const float left : {13.0f, 18.0f, 23.0f}) {
			canvas.fillRect({x + left * size, y - 4 * size, 2.5f * size, 4 * size}, palette::kDark);
		}
		fill(5, 1, 5, 8, 1.5f);
		fill(13, 1, 9, 4, 1);
		break;
	case ItemKind::Launcher: // el tubo, con la boca más ancha, y la empuñadura
		fill(0, -7, 26, 8, 2);
		fill(24, -10, 6, 14, 2);
		canvas.fillRect({x + 26.5f * size, y - 7 * size, 2 * size, 8 * size}, palette::kDark, size);
		fill(8, 0, 5, 9, 1.5f);
		fill(16, 0, 4, 6, 1.5f);
		break;
	case ItemKind::Bottles: // dos: el corcho, el cuello, el cuerpo y la etiqueta
		for (const float left : {3.0f, 17.0f}) {
			fill(left + 3, -14, 4, 9, 1);
			fill(left, -5, 10, 18, 2.5f);
			canvas.fillRect({x + (left + 2) * size, y + 2 * size, 6 * size, 5 * size}, palette::kDark, size);
		}
		break;
	case ItemKind::Fountain: // los dos chorros, el pilón y el pie
		for (const float left : {8.0f, 19.0f}) {
			fill(left, -9, 3, 11, 1.5f);
		}
		fill(11, -13, 8, 5, 2.5f);
		fill(2, 2, 26, 5, 2);
		fill(12, 6, 6, 5, 0);
		fill(7, 10, 16, 3, 1);
		break;
	case ItemKind::Plan: // una hoja con un camino
		fill(3, -10, 24, 20, 2);
		canvas.fillRect({x + 7 * size, y - 5 * size, 3 * size, 11 * size}, palette::kDark);
		canvas.fillRect({x + 7 * size, y - 5 * size, 12 * size, 3 * size}, palette::kDark);
		canvas.fillRect({x + 17 * size, y - 5 * size, 3 * size, 8 * size}, palette::kDark);
		canvas.fillRect({x + 17 * size, y + 1 * size, 6 * size, 3 * size}, palette::kDark);
		break;
	}
}

std::string formatTime(double seconds, bool withTenths) {
	const int tenths = static_cast<int>(seconds * 10);
	char text[32];
	if (withTenths) {
		std::snprintf(text, sizeof(text), "%d:%02d.%d", tenths / 600, tenths / 10 % 60, tenths % 10);
	} else {
		std::snprintf(text, sizeof(text), "%d:%02d", tenths / 600, tenths / 10 % 60);
	}
	return text;
}

std::string describeRecord(const LevelRecord& record) {
	if (record.bestSeconds > 0) {
		return formatTime(record.bestSeconds, true);
	}
	return record.stars != 0 ? tr("Finished with cheats") : tr("Not finished yet");
}

void drawStars(Canvas& canvas, unsigned stars, float size, float x, float y) {
	const float step = size * 1.15f;
	float left = x - step;
	for (const unsigned star : {StarExit, StarCrystals, StarTime}) {
		const bool isWon = (stars & star) != 0;
		canvas.drawText(isWon ? "★" : "☆", size, left, y, isWon ? palette::kGold : palette::kTextOff, Align::Center);
		left += step;
	}
}

void drawMedals(Canvas& canvas, unsigned medals, float size, float x, float y) {
	for (int i = 0; i < kMedalCount; ++i) {
		if ((medals >> i & 1) != 0) {
			canvas.fillRect({x - size / 2, y + static_cast<float>(i) * size * 1.25f, size, size}, palette::kMedal, size / 2);
		}
	}
}

const char* nameSkill(Skill skill) {
	const char* names[] = {tr("Calm"), tr("Normal"), tr("Nightmare"), tr("Stroll")};
	static_assert(std::size(names) == kSkillCount);
	return names[static_cast<int>(skill)];
}

std::string describeGuards(const Blueprint& blueprint) {
	const std::vector<GuardPlan>& guards = blueprint.guards;
	const auto count = [&](GuardKind kind) { return std::count_if(guards.begin(), guards.end(), [&](const GuardPlan& guard) { return guard.kind == kind; }); };
	const auto spiders = count(GuardKind::Spider);
	const auto bosses = count(GuardKind::Boss);
	const auto wraiths = count(GuardKind::Wraith);
	const auto flyers = count(GuardKind::Flyer);
	const auto others = static_cast<long long>(guards.size()) - spiders - bosses - wraiths - flyers;
	const bool areClever = blueprint.hasCleverGuards();
	std::string text;
	if (others > 0) {
		text = areClever ? trCount(others, "1 clever guard", "{} clever guards") : trCount(others, "1 guard", "{} guards");
	}
	if (spiders > 0) {
		text += others > 0 ? " · " : "";
		text += areClever ? trCount(spiders, "1 clever spider", "{} clever spiders") : trCount(spiders, "1 spider", "{} spiders");
	}
	if (bosses > 0) {
		text += (text.empty() ? "" : " · ") + trCount(bosses, "1 boss", "{} bosses");
	}
	if (wraiths > 0) {
		text += (text.empty() ? "" : " · ") + trCount(wraiths, "1 wraith", "{} wraiths");
	}
	if (flyers > 0) {
		text += (text.empty() ? "" : " · ") + trCount(flyers, "1 flyer", "{} flyers");
	}
	return text;
}

void drawStatus(Canvas& canvas, const Session& session, const std::string& fullTitle) {
	const float right = canvas.width() - 20;
	const float middle = canvas.width() / 2;
	const std::string title = canvas.shorten(fullTitle, 20, middle - 130); // sin llegar al reloj

	const Skill skill = session.blueprint().skill;
	std::string rules = skill == Skill::Normal ? "" : std::string(nameSkill(skill)) + " · ";
	rules += session.hasGravity() ? tr("With gravity") : tr("Flying");
	if (session.hasGravity() && session.blueprint().hardFalls) {
		rules += std::string(" · ") + tr("dangerous falls");
	}
	if (const std::string guards = describeGuards(session.blueprint()); !guards.empty() && !session.isHorde()) { // en las oleadas, van llegando
		rules += " · " + guards;
	}
	if (session.hasCheated()) {
		rules += std::string(" · ") + tr("cheats");
	}
	const float textWidth = std::max(canvas.textWidth(title, 20), canvas.textWidth(rules, 15));
	canvas.fillRect({14, 12, std::max(150.0f, textWidth + 28), 58}, palette::kPanel, 10);
	canvas.drawText(title, 20, 28, 15, palette::kText);
	canvas.drawText(rules, 15, 28, 43, palette::kTextDim);

	if (session.isVersus()) {
		drawVersusClock(canvas, session);
		drawHearts(canvas, session, right + 6);
		return;
	}
	if (session.isHorde()) {
		drawHearts(canvas, session, drawHordeStatus(canvas, session, right));
		return;
	}

	// El reloj deja de estar en blanco cuando se pierde la estrella del tiempo. Con el ídolo, su sitio es para la cuenta atrás.
	const bool isLate = session.seconds() > session.targetSeconds();
	const Rect clock = {middle - 75, 12, 150, 58};
	canvas.fillRect(clock, palette::kPanel, 10);
	const Rgba& timeColor = isLate ? palette::kTextDim : palette::kText;
	const std::string target = (isLate ? "☆ " : "★ ") + formatTime(session.targetSeconds());
	const Rgba& targetColor = isLate ? palette::kTextOff : palette::kGold;
	if (session.isEscaping()) {
		canvas.fillRect(clock, {0.75f, 0.06f, 0.04f, 0.9f}, 10);
		canvas.drawText(formatTime(session.escapeLeft(), true), 30, middle, 7, palette::kText, Align::Center);
		canvas.drawText(formatTime(session.seconds()) + "  " + target, 15, middle, 45, palette::kText, Align::Center);
	} else {
		canvas.drawText(formatTime(session.seconds()), 26, middle, 9, timeColor, Align::Center);
		canvas.drawText(target, 15, middle, 43, targetColor, Align::Center);
	}

	const int total = static_cast<int>(session.crystals().size());
	const std::string crystals = std::to_string(session.takenCount()) + " / " + std::to_string(total);
	canvas.fillRect({right - 134, 12, 140, 58}, palette::kPanel, 10);
	canvas.drawText("◆", 26, right - 112, 20, palette::kCyan, Align::Center);
	const Rgba& crystalColor = session.takenCount() == total ? palette::kGold : palette::kText;
	canvas.drawText(crystals, 24, right - 18, 22, crystalColor, Align::Right);

	// Al lado, una llave por puerta: apagada mientras no se tenga.
	const int count = static_cast<int>(session.locks().size());
	float left = right - 142;
	if (count > 0) {
		const float width = static_cast<float>(count) * 38 + 14;
		left -= width;
		canvas.fillRect({left, 12, width, 58}, palette::kPanel, 10);
		for (int i = 0; i < count; ++i) {
			const Lock& lock = session.locks()[i];
			Rgba color = palette::lockRgba(lock.color);
			color.a = lock.hasKey ? 1 : 0.3f;
			drawLockIcon(canvas, left + 11 + static_cast<float>(i) * 38, 41, lock.color, color, lock.isLever, lock.isTimed(), lock.isTarget);
		}
		left -= 8;
	}
	drawHearts(canvas, session, left);
}

void drawJumpFlash(Canvas& canvas, const Session& session, bool isSoft) {
	const double left = 1 - session.secondsSinceJump() / 0.45;
	if (left > 0) {
		canvas.fillRect({0, 0, canvas.width(), Canvas::kHeight}, {0.75f, 0.9f, 1.0f, static_cast<float>((isSoft ? 0.2 : 0.85) * left * left)});
	}
}

void drawHeat(Canvas& canvas, const Session& session) {
	constexpr int kStrips = 24;
	const auto heat = static_cast<float>(session.heat());
	const float reach = Canvas::kHeight * (0.2f + 0.5f * heat);
	for (int strip = 0; strip < kStrips && heat > 0; ++strip) {
		const float part = static_cast<float>(strip) / kStrips;
		const Color3& gas = palette::kGases[static_cast<int>(session.now().gases[session.currentCell()])];
		Rgba color = session.isChoking() ? Rgba{0.8f * gas[0], 0.8f * gas[1], 0.8f * gas[2]} : session.isPoisoned() ? Rgba{0.3f, 0.85f, 0.05f} : Rgba{1.0f, 0.25f, 0.03f};
		color.a = 0.75f * heat * part * part;
		canvas.fillRect({0, Canvas::kHeight - reach * (1 - part), canvas.width(), reach / kStrips + 0.5f}, color);
	}
}

void drawAir(Canvas& canvas, const Session& session) {
	const auto air = static_cast<float>(session.air());
	if (session.isInWater()) {
		const bool isGreen = isToxic(session.now().waters[session.currentCell()]);
		canvas.fillRect({0, 0, canvas.width(), Canvas::kHeight}, {isGreen ? 0.05f : 0.0f, isGreen ? 0.2f : 0.12f, isGreen ? 0.0f : 0.2f, 0.16f + 0.5f * std::max(0.0f, 0.25f - air)});
	}
	if (!session.isInWater() && air >= 1) {
		return;
	}
	// Una bombona de burbujas en el centro, que se vacía. Con poco aire, parpadea en rojo.
	const bool isLow = air < 0.3f;
	const bool isBlinking = isLow && std::fmod(session.seconds(), 0.5) > 0.3;
	const Rgba color = isLow ? palette::kRed : Rgba{palette::kWater[0], palette::kWater[1], palette::kWater[2]};
	const Rect panel = {canvas.width() / 2 - 120, Canvas::kHeight - 118, 240, 34};
	canvas.fillRect(panel, palette::kPanel, 10);
	canvas.drawText(tr("Air"), 16, panel.x + 14, panel.y + 6, isBlinking ? palette::kTextOff : palette::kText);
	const float left = panel.x + 68;
	const float room = panel.w - 82;
	canvas.fillRect({left, panel.y + 12, room, 10}, palette::kButton, 5);
	canvas.fillRect({left, panel.y + 12, room * air, 10}, color, 5);
}

void drawEscapeAlarm(Canvas& canvas, const Session& session) {
	const bool isEnding = session.isVersus() && session.rules().minutes > 0 && session.secondsLeft() > 0;
	const double left = isEnding ? session.secondsLeft() : session.escapeLeft();
	if ((!session.isEscaping() && !isEnding) || left > 10) {
		return;
	}
	// Late una vez por segundo, al compás de la cuenta.
	const double beat = left - std::floor(left);
	constexpr int kStrips = 12;
	constexpr float kStrip = 7;
	for (int strip = 0; strip < kStrips; ++strip) {
		const float part = 1 - static_cast<float>(strip) / kStrips;
		const Rgba color = {0.9f, 0.05f, 0.03f, 0.5f * static_cast<float>(beat) * part * part};
		const float edge = kStrip * static_cast<float>(strip);
		const float inner = Canvas::kHeight - 2 * edge;
		canvas.fillRect({edge, edge, canvas.width() - 2 * edge, kStrip}, color);
		canvas.fillRect({edge, Canvas::kHeight - edge - kStrip, canvas.width() - 2 * edge, kStrip}, color);
		canvas.fillRect({edge, edge + kStrip, kStrip, inner - 2 * kStrip}, color);
		canvas.fillRect({canvas.width() - edge - kStrip, edge + kStrip, kStrip, inner - 2 * kStrip}, color);
	}
}

// Una casilla con lo que lleva el jugador: el dibujo y una barra que se vacía o se llena.
void drawGauge(Canvas& canvas, float top, ItemKind kind, double part) {
	const Rgba& color = palette::kItems[static_cast<int>(kind)];
	canvas.fillRect({14, top, 150, 34}, palette::kPanel, 10);
	drawItemIcon(canvas, 22, top + 17, kind, color, 0.9f);
	canvas.fillRect({58, top + 13, 94, 8}, palette::kButton, 4);
	canvas.fillRect({58, top + 13, 94 * static_cast<float>(part), 8}, color, 4);
}

// Los poderes, con lo que les queda; el amigo, con lo que lleva recargado; y las personas rescatadas.
void drawPowers(Canvas& canvas, const Session& session) {
	const Rgba veils[] = {{0.55f, 0.65f, 1.0f, 0.13f}, {0.05f, 0.8f, 0.2f, 0.16f}, {1.0f, 0.6f, 0.2f, 0.09f}, {0.8f, 0.15f, 1.0f, 0.11f}}; // en el orden de Power
	const ItemKind kinds[] = {ItemKind::Invisibility, ItemKind::NightVision, ItemKind::Suit, ItemKind::Strength};
	static_assert(std::size(veils) == kPowerCount && std::size(kinds) == kPowerCount);
	float top = 78;
	for (int i = 0; i < kPowerCount; ++i) {
		const double left = session.powerLeft(static_cast<Power>(i));
		if (left <= 0) {
			continue;
		}
		// En los últimos segundos parpadea, para avisar.
		if (left > 4 || std::fmod(left, 0.5) > 0.2) {
			canvas.fillRect({0, 0, canvas.width(), Canvas::kHeight}, veils[i]);
		}
		drawGauge(canvas, top, kinds[i], left / kPowerSeconds[i]);
		top += 40;
	}
	if (session.hasCompanion()) {
		drawGauge(canvas, top, ItemKind::Friend, session.companion()->readiness());
		top += 40;
	}
	if (const auto count = static_cast<int>(session.survivors().size()); count > 0) { // cuántas personas lo siguen ya
		const Rgba& color = palette::kItems[static_cast<int>(ItemKind::Survivor)];
		canvas.fillRect({14, top, 150, 34}, palette::kPanel, 10);
		drawItemIcon(canvas, 22, top + 17, ItemKind::Survivor, color, 0.9f);
		canvas.drawText(tr("{} of {}", count - session.missingCount(), count), 17, 66, top + 6, session.needsRescue() ? palette::kText : palette::kGold);
	}
}

void drawBossBar(Canvas& canvas, const Session& session) {
	const Guard* boss = session.boss();
	const bool isMet = boss && (boss->isChasing() || boss->isFighting() || boss->health() < kBossHealth);
	if (!isMet) {
		return;
	}
	const Rect panel = {canvas.width() / 2 - 170, 76, 340, 40};
	const Rect track = {panel.x + 14, panel.y + 25, panel.w - 28, 8};
	canvas.fillRect(panel, palette::kPanel, 10);
	canvas.drawText(tr("The colossus"), 16, canvas.width() / 2, panel.y + 3, palette::kText, Align::Center);
	canvas.fillRect(track, palette::kButton, 4);
	canvas.fillRect({track.x, track.y, track.w * static_cast<float>(boss->health()) / kBossHealth, track.h}, palette::kRed, 4);
}

// A dónde hay que ir ahora. En inglés, para tr.
const char* nameGoal(const Session& session) {
	return session.needsRescue() ? "person" : session.needsIdol() ? "idol" : "exit";
}

void addGoal(std::vector<Label>& labels, const Session& session) {
	labels.push_back({tr(nameGoal(session)), centerOf(session.maze().cellOf(session.goal())), palette::kGold});
}

void addPartners(std::vector<Label>& labels, const Session& session, const std::vector<std::string>& names, double blend) {
	for (int number = 0; number < session.playerCount(); ++number) {
		if (number != session.watched() && !session.player(number).isAway()) {
			const Color3& own = palette::kPlayers[number];
			labels.push_back({names[number], session.bodyAt(number, blend), {own[0], own[1], own[2]}});
		}
	}
}

void addGuards(std::vector<Label>& labels, const Session& session) {
	// Con un amigo, también los que están cerca aunque no hayan visto al jugador: es él quien avisa.
	const std::vector<int> steps = session.hasCompanion() ? stepsFrom(session.layout(), session.currentCell()) : std::vector<int>();
	const Rgba& warning = palette::kItems[static_cast<int>(ItemKind::Friend)];
	for (const Guard& guard : session.guards()) {
		if (guard.isUnseen()) {
			continue; // a un espectro hay que buscarlo en los espejos
		}
		const auto add = [&](const std::string& name, const Rgba& color) { labels.push_back({name, guard.position(), color, true}); };
		const bool isNear = guard.isAlive() && !steps.empty() && steps[session.layout().indexAt(guard.position())] <= kFriendWarning;
		if (guard.isFighting()) {
			add(tr("fighting"), palette::kGreen);
		} else if (isNear && guard.isResting()) {
			add(tr("stunned"), warning);
		} else if (guard.isChasing()) {
			add(guard.isAiming() ? tr("aiming") : tr("chasing"), palette::kRed);
		} else if (guard.isCutting()) {
			add(tr("cutting you off"), palette::kPlanHatch);
		} else if (guard.isLooking()) {
			add(tr("looking for you"), palette::kPlanHatch);
		} else if (guard.isSearching()) {
			add(tr("heard you"), palette::kPlanHatch);
		} else if (isNear) {
			add(tr("nearby"), warning);
		}
	}
}

void drawLabels(Canvas& canvas, const Session& session, const Camera& camera, const std::vector<Label>& labels) {
	constexpr float kSize = 15;
	std::vector<std::string> texts;
	std::vector<Mark> marks;
	for (const Label& label : labels) {
		char range[16];
		std::snprintf(range, sizeof(range), " · %.1f", length(label.body - camera.eye));
		texts.push_back(label.name + range);
		marks.push_back(placeMark(camera, canvas.width(), label.body, std::max(104.0f, canvas.textWidth(texts.back(), kSize) + 20)));
	}
	spreadMarks(marks, canvas.width());
	for (std::size_t i = 0; i < marks.size(); ++i) {
		const Mark& mark = marks[i];
		// Rellena de su color, si no hay nada en medio; si lo tapa una pared, solo las letras.
		const bool isSeen = isPersonInSight(session.walls(), session.hasGravity(), camera.eye, labels[i].body);
		Rgba color = labels[i].color;
		Rgba paper = isSeen ? color : palette::kPanel;
		Rgba ink = isSeen ? palette::kDark : color;
		if (session.weapon() && !labels[i].isEnemy && std::hypot(mark.x - canvas.width() / 2, mark.y - Canvas::kHeight / 2) < 70) {
			color.a = paper.a = ink.a = 0.25f; // que no tape a lo que se apunta
		}
		const Rect box = {mark.x - mark.width / 2, mark.y - kMarkHeight / 2, mark.width, kMarkHeight};
		canvas.fillRect(box, paper, kMarkHeight / 2);
		canvas.drawTextIn(box, texts[i], kSize, ink);
		// La flecha, pegada a la etiqueta por el lado hacia el que señala.
		const float away = std::min(box.w / 2 / std::max(std::abs(mark.aimX), 1e-3f), box.h / 2 / std::max(std::abs(mark.aimY), 1e-3f)) + kMarkArrow;
		canvas.fillArrow(mark.x + mark.aimX * away, mark.y + mark.aimY * away, kMarkArrow, mark.aimX, mark.aimY, color);
	}
}

// La puerta de color con la que tiene que ver el final del camino: por su llave, por su palanca, porque desde ahí se da a su diana o porque la cruza. Sin
// ninguna, nullptr: lleva a una persona, al ídolo o a la salida.
const Lock* lockAtEnd(const Session& session, const std::vector<int>& way) {
	const auto isAtEnd = [&](const Lock& lock) {
		if (lock.isOpen || way.empty()) {
			return false;
		}
		return lock.hasKey ? way.size() > 1 && session.maze().joins(lock.cell, lock.direction, way[way.size() - 2], way.back()) : lock.keyCell == way.back();
	};
	const auto isAimed = [&](const Lock& lock) {
		return !lock.isOpen && !lock.hasKey && !way.empty() && way.back() != session.goal() && std::find(lock.aims.begin(), lock.aims.end(), way.back()) != lock.aims.end();
	};
	const std::vector<Lock>& locks = session.locks();
	const auto found = std::find_if(locks.begin(), locks.end(), isAtEnd);
	const auto aimed = found == locks.end() ? std::find_if(locks.begin(), locks.end(), isAimed) : found;
	return aimed == locks.end() ? nullptr : &*aimed;
}

Rgba arrowColor(const Session& session, const std::vector<int>& way) {
	const Lock* lock = lockAtEnd(session, way);
	return lock ? palette::lockRgba(lock->color) : palette::kGold;
}

void drawArrowLabel(Canvas& canvas, const Session& session, const std::vector<int>& way, const Vec3& aim) {
	std::string text = tr("There is no way to the exit from here");
	if (!way.empty()) {
		const Lock* lock = lockAtEnd(session, way);
		const std::vector<int> arms = session.listArms().cells;
		const bool isForArms = !lock && way.back() != session.goal() && std::find(arms.begin(), arms.end(), way.back()) != arms.end();
		const char* place = isForArms ? "something to shoot with" : !lock ? nameGoal(session) : lock->hasKey ? "{} door" : lock->isTarget ? "{} target" : lock->isLever ? "{} lever" : "{} key";
		const std::string name = lock ? tr(place, nameLock(lock->color)) : tr(std::string(place));
		const std::size_t steps = way.size() - 1;
		text = steps == 1 ? tr("{} · 1 step", name) : steps > 1 ? tr("{} · {} steps", name, steps) : name;
		if (std::abs(aim[1]) > 0.8) { // dibujada, hacia arriba se parece a hacia delante
			text += std::string(" · ") + (aim[1] > 0 ? tr("go up") : tr("go down"));
		}
	}
	const float width = canvas.textWidth(text, 17) + 28;
	const Rect box = {(canvas.width() - width) / 2, 208, width, 28};
	canvas.fillRect(box, palette::kPanel, 10);
	canvas.drawTextIn(box, text, 17, arrowColor(session, way));
}

std::array<std::string, 6> moveLabels(const ControlNames& names) {
	const std::string up = names.of(Action::Up);
	const std::string down = names.of(Action::Down);
	if (!names.usesGamepad()) {
		return {names.of(Action::Forward), names.of(Action::Left), names.of(Action::Backward), names.of(Action::Right), up + " ↑", down + " ↓"};
	}
	return {"↑", "←", "↓", "→", up + " " + tr("up"), down + " " + tr("down")};
}

// Por qué paso se va con la tecla que lleva hacia ese lado. Una escalera de peldaños se sube y se baja andando: a lo de arriba se va de frente, y
// a lo de abajo, de espaldas.
int passageOf(const Maze& maze, int cell, int direction) {
	const int flight = maze.flightAt(cell);
	const int side = maze.hasStair(cell) ? flight : flight < 0 ? -1 : oppositeOf(flight);
	const int level = maze.hasStair(cell) ? Up : Down;
	return side < 0 ? direction : direction == side ? level : direction == level ? side : direction;
}

void drawKeyLights(Canvas& canvas, const Session& session, const std::vector<int>& hint, const std::array<std::string, 6>& labels) {
	// Al andar solo cuenta hacia dónde se mira en horizontal.
	const double pitch = session.hasGravity() ? 0 : session.look().pitch;
	const Basis basis = basisOf({session.look().yaw, pitch});
	const int forward = nearestDirection(basis.forward);
	const int right = nearestDirection(basis.right);
	const Maze& maze = session.maze();
	const int current = session.currentCell();
	const int next = hint.size() > 1 ? hint[1] : -1; // por dónde sigue la pista: hint[0] es la celda actual
	struct Key {
		const std::string& label;
		int direction;
		float width;
	};
	std::array<Key, 6> keys = {{
		{labels[0], forward, 40},
		{labels[1], oppositeOf(right), 40},
		{labels[2], oppositeOf(forward), 40},
		{labels[3], right, 40},
		{labels[4], Up, 104},
		{labels[5], Down, 92},
	}};
	float total = 0;
	for (Key& key : keys) {
		key.width = std::max(key.width, canvas.textWidth(key.label, 18) + 14); // una tecla puede llamarse «Bloq Mayús»
		total += key.width + 8;
	}
	float x = (canvas.width() - total + 8) / 2;
	const float y = Canvas::kHeight - 54;
	canvas.fillRect({x - 12, y - 8, total + 16, 52}, palette::kPanel, 12);
	for (const Key& key : keys) {
		const int passage = passageOf(maze, current, key.direction);
		const int neighbor = maze.neighborOf(current, passage); // -1 si ahí se acaba el laberinto
		const bool isOpen = maze.hasLink(current, passage);
		const bool isCrossed = session.hasCrossed(current, passage);
		Rgba background = isCrossed ? palette::kGreen : isOpen ? palette::kText : palette::kButton;
		int door = -1; // la puerta cerrada que hay en esa dirección
		for (int i = 0; i < static_cast<int>(session.locks().size()); ++i) {
			const Lock& lock = session.locks()[i];
			if (!lock.isOpen && maze.joins(lock.cell, lock.direction, current, neighbor)) {
				door = i;
				background = palette::lockRgba(lock.color);
			}
		}
		// La de agacharse, si al lado hay un sitio bajo.
		const bool isToCrouch = key.direction == Down && !isOpen && session.isByLow();
		background = isToCrouch ? Rgba{palette::kLow[0], palette::kLow[1], palette::kLow[2]} : background;
		// Y la de saltar, si hay una tarima.
		const bool isToJump = key.direction == Up && !isOpen && session.isByPlatform();
		background = isToJump ? Rgba{palette::kRaises[1][0], palette::kRaises[1][1], palette::kRaises[1][2]} : background;
		if (next >= 0 && (neighbor == next || (isToCrouch && maze.needsCrouch(current, next)) || (isToJump && maze.raiseAt(next) - maze.raiseAt(current) > 1))) {
			background = palette::kGold;
		}
		const Rect box = {x, y, key.width, 36};
		canvas.fillRect(box, background, 7);
		if (door >= 0) {
			// Hueca, para no confundirla con un paso abierto.
			canvas.fillRect({box.x + 3, box.y + 3, box.w - 6, box.h - 6}, palette::kDark, 5);
			canvas.drawTextIn(box, key.label, 18, background);
		} else {
			canvas.drawTextIn(box, key.label, 18, isOpen || isToCrouch || isToJump ? palette::kDark : palette::kTextOff);
		}
		x += key.width + 8;
	}
}

std::array<std::string, 5> toolLabels(const ControlNames& names) {
	return {names.of(Action::Light), names.of(Action::Map), names.of(Action::Hint), names.of(Action::View), names.of(Action::Mask)};
}

void drawTools(Canvas& canvas, const Session& session, WallView view, const std::array<std::string, 5>& labels) {
	std::vector<int> tools = {0, 1, 2, 3};
	if (session.isArena()) {
		std::erase(tools, 2); // no hay a dónde señalar
	}
	if (session.hasMask() || session.blueprint().hasItem(ItemKind::Mask)) { // la careta, solo donde la hay
		tools.push_back(4);
	}
	const auto count = static_cast<int>(tools.size());
	const float size = count == 5 ? 43.0f : 46.0f; // con cinco, algo más estrechas: en una ventana pequeña no cabrían
	const float step = size + 5;
	const float width = static_cast<float>(count) * step + 7;
	const float left = canvas.width() - 14 - width;
	const float top = Canvas::kHeight - 66;
	canvas.fillRect({left, top, width, 60}, palette::kPanel, 12);
	const bool isOn[] = {session.isFlashlightOn(), false, session.isHintVisible(), false, session.isMaskOn()};
	for (int place = 0; place < count; ++place) {
		const int i = tools[place];
		const Rect slot = {left + 6 + static_cast<float>(place) * step, top + 6, size, 48};
		canvas.fillRect(slot, isOn[i] ? palette::kGold : palette::kButton, 7);
		const Rgba ink = isOn[i] ? palette::kDark : palette::kText;
		const auto paint = [&](float x, float y, float width, float height, const Rgba& color, float radius = 0) {
			canvas.fillRect({slot.x + (size - 46) / 2 + x, slot.y + y, width, height}, color, radius); // están dibujadas para 46
		};
		if (i == 0) {
			// Mango, cabeza y, encendida, el haz.
			Rgba body = ink;
			body.a = session.hasFlashlight() ? 1 : 0.22f;
			paint(9, 12, 14, 7, body, 2);
			paint(22, 9, 7, 13, body, 2);
			for (int ray = 0; ray < 3 && isOn[0]; ++ray) {
				paint(32, 8 + 6 * static_cast<float>(ray), 7, 2.5f, ink);
			}
		} else if (i == 1) {
			// Un plano doblado en tres.
			for (int fold = 0; fold < 3; ++fold) {
				paint(10 + 9 * static_cast<float>(fold), fold == 1 ? 9 : 7, 8, 17, ink, 1);
			}
			paint(13, 14, 12, 2.5f, palette::kGreen);
			paint(23, 14, 2.5f, 7, palette::kGreen);
			paint(23, 19, 9, 2.5f, palette::kGreen);
		} else if (i == 2) {
			canvas.drawTextIn({slot.x, slot.y + 2, slot.w, 27}, "?", 24, ink);
		} else if (i == 4) {
			// Las correas, la cara, los cristales y el filtro. Hasta que la encuentre, apagada.
			Rgba body = ink;
			body.a = session.hasMask() ? 1 : 0.22f;
			const Rgba& hole = isOn[i] ? palette::kGold : palette::kButton;
			paint(8, 8, 30, 3, body, 1.5f);
			paint(13, 5, 20, 17, body, 7);
			paint(15, 9, 7, 7, hole, 3.5f);
			paint(24, 9, 7, 7, hole, 3.5f);
			paint(18, 18, 10, 9, body, 2.5f);
			paint(20, 22, 6, 1.5f, hole);
		} else {
			// Una pared, como se ve ahora: a rayas, de ladrillo o en perspectiva.
			paint(10, 6, 26, 20, ink, 2);
			if (view == WallView::Mesh) {
				for (int cell = 0; cell < 6; ++cell) {
					paint(12 + 8 * static_cast<float>(cell % 3), 8 + 8.5f * static_cast<float>(cell / 3), 6.3f, 7, palette::kButton);
				}
			} else if (view == WallView::Solid) {
				for (const float row : {12.0f, 18.5f}) {
					paint(10, row, 26, 1.5f, palette::kButton);
				}
				paint(22, 6, 1.5f, 6, palette::kButton);
				paint(16, 12, 1.5f, 7, palette::kButton);
				paint(28, 12, 1.5f, 7, palette::kButton);
				paint(22, 19, 1.5f, 7, palette::kButton);
			} else {
				paint(13, 8.5f, 20, 15, palette::kButton);
				paint(16, 11, 14, 10, ink);
				paint(18.5f, 13, 9, 6, palette::kButton);
			}
		}
		canvas.drawTextIn({slot.x, slot.y + 29, slot.w, 18}, canvas.shorten(labels[i], 14, slot.w - 4), 14, isOn[i] ? palette::kDark : palette::kTextDim);
	}
	if (session.isHidden() && !session.isChased()) {
		const Rect box = {left, top - 32, width, 26};
		canvas.fillRect(box, palette::kPanel, 12);
		canvas.drawTextIn(box, canvas.shorten(session.isInWater() ? tr("Under water: hidden") : session.isInGas() ? tr("In the gas: hidden") : session.isInFog() ? tr("In the fog: hidden") : tr("In the dark: hidden"), 16, box.w - 16), 16, palette::kGreen);
	}
}

std::array<std::string, 3> weaponLabels(const ControlNames& names) {
	return {names.of(Action::Fire), names.of(Action::Weapon), names.of(Action::Throw)};
}

void drawWeapons(Canvas& canvas, const Session& session, const std::array<std::string, 3>& labels, const Camera& camera) {
	if (session.hasBottle()) {
		drawBottles(canvas, session, labels[2]);
	}
	const std::optional<Weapon> held = session.weapon();
	if (!held) {
		return;
	}
	drawSight(canvas, session, *held, camera);

	// La que lleva en la mano, a lo ancho; las demás se reparten el resto del sitio, que en una ventana estrecha no hay más.
	constexpr float kSlot = 84;
	constexpr float kSpare = 150;
	constexpr float kSmallest = 60; // más estrecha que esto, la munición va debajo del dibujo y no cabe la tecla
	std::vector<Weapon> weapons;
	for (int i = 0; i < kWeaponCount; ++i) {
		if (session.hasWeapon(static_cast<Weapon>(i))) {
			weapons.push_back(static_cast<Weapon>(i));
		}
	}
	const auto others = static_cast<float>(weapons.size() - 1);
	const float room = others > 0 ? std::min(kSlot, kSpare / others - 5) : 0;
	const float top = Canvas::kHeight - 66;
	canvas.fillRect({14, top, kSlot + others * (room + 5) + 12, 60}, palette::kPanel, 12);
	float left = 20;
	for (const Weapon weapon : weapons) {
		const bool isHeld = weapon == *held;
		const Rect slot = {left, top + 6, isHeld ? kSlot : room, 48};
		left += slot.w + 5;
		canvas.fillRect(slot, isHeld ? palette::kGold : palette::kButton, 7);
		const Rgba& ink = isHeld ? palette::kDark : palette::kText;
		const Rgba empty = isHeld ? Rgba{0.65f, 0.05f, 0.02f} : palette::kRed;
		const Rgba& count = session.isLoaded(weapon) ? ink : empty;
		const std::string ammo = !traitsOf(weapon).needsAmmo() ? "" : session.hasEndlessAmmo() ? "∞" : std::to_string(session.ammoOf(weapon));
		if (slot.w < kSmallest) {
			drawItemIcon(canvas, slot.x + (slot.w - 30) / 2, slot.y + 15, itemOf(weapon), ink);
			canvas.drawTextIn({slot.x, slot.y + 28, slot.w, 18}, ammo, 15, count);
			continue;
		}
		drawItemIcon(canvas, slot.x + 8, slot.y + 17, itemOf(weapon), ink);
		canvas.drawText(ammo, 22, slot.x + slot.w - 9, slot.y + 2, count, Align::Right);
		canvas.drawTextIn({slot.x, slot.y + 29, slot.w, 18}, canvas.shorten(labels[isHeld ? 0 : 1], 14, slot.w - 4), 14, isHeld ? palette::kDark : palette::kTextDim);
	}
}

void drawNotice(Canvas& canvas, const std::string& text, float y, float opacity) {
	const float room = canvas.width() - 64;
	std::vector<std::string> lines = {text};
	if (const std::size_t cut = text.rfind(' ', text.size() / 2); cut != std::string::npos && canvas.textWidth(text, 20) > room) {
		lines = {text.substr(0, cut), text.substr(cut + 1)}; // no cabe: en dos líneas
	}
	float longest = 0;
	for (const std::string& line : lines) {
		longest = std::max(longest, canvas.textWidth(line, 20));
	}
	const float size = longest > room ? 20 * room / longest : 20; // y si ni así, más pequeño
	const float width = std::min(longest, room) + 44;
	const float extra = 26 * static_cast<float>(lines.size() - 1);
	Rgba background = palette::kPanel;
	Rgba color = palette::kText;
	background.a *= opacity;
	color.a *= opacity;
	const Rect box = {(canvas.width() - width) / 2, y - extra, width, 42 + extra};
	canvas.fillRect(box, background, 12);
	for (std::size_t i = 0; i < lines.size(); ++i) {
		canvas.drawTextIn({box.x, box.y + 26 * static_cast<float>(i), box.w, 42}, lines[i], size, color);
	}
}

namespace {

// Un texto en las líneas que haga falta, centrado sobre un fondo. Devuelve dónde empieza.
float drawBoard(Canvas& canvas, Rgba back, Rgba ink, float radius, const std::string& text, float bottom, float opacity) {
	constexpr float kSize = 22;
	constexpr float kRow = 30;
	constexpr float kRoom = 560;
	std::vector<std::string> lines(1);
	std::istringstream words(text);
	for (std::string word; words >> word;) {
		const std::string longer = lines.back().empty() ? word : lines.back() + " " + word;
		if (lines.back().empty() || canvas.textWidth(longer, kSize) <= kRoom) {
			lines.back() = longer;
		} else {
			lines.push_back(word);
		}
	}
	float width = 0;
	for (std::string& line : lines) {
		line = canvas.shorten(line, kSize, kRoom); // por si es una sola palabra larguísima
		width = std::max(width, canvas.textWidth(line, kSize));
	}
	Rgba edge = ink;
	back.a = 0.95f * opacity;
	ink.a = opacity;
	edge.a = 0.5f * opacity;
	const float height = kRow * static_cast<float>(lines.size()) + 28;
	const Rect box = {(canvas.width() - width) / 2 - 30, bottom - height, width + 60, height};
	canvas.fillRect({box.x - 2, box.y - 2, box.w + 4, box.h + 4}, edge, radius + 2);
	canvas.fillRect(box, back, radius);
	for (std::size_t i = 0; i < lines.size(); ++i) {
		canvas.drawTextIn({box.x, box.y + 14 + kRow * static_cast<float>(i), box.w, kRow}, lines[i], kSize, ink);
	}
	return box.y;
}

} // namespace

float drawSign(Canvas& canvas, SignKind kind, const std::string& text, float bottom, float opacity) {
	const int index = static_cast<int>(kind);
	return drawBoard(canvas, palette::kSigns[index], palette::kSignInks[index], kind == SignKind::Note ? 2.0f : 8.0f, text, bottom, opacity);
}

float drawMessage(Canvas& canvas, const std::string& text, float bottom, float opacity) {
	return drawBoard(canvas, {0.03f, 0.04f, 0.08f}, palette::kText, 14, text, bottom, opacity);
}

void drawReplayBar(Canvas& canvas, const ReplayStatus& status) {
	const float width = std::min(720.0f, canvas.width() - 360); // a los lados están las armas y, enfrente, nada
	const Rect panel = {(canvas.width() - width) / 2, Canvas::kHeight - 78, width, 72};
	canvas.fillRect(panel, palette::kPanel, 12);
	// Parada, dos barras; en marcha, el punto rojo de los vídeos.
	const float middle = panel.y + 21;
	if (status.isStopped) {
		canvas.fillRect({panel.x + 18, middle - 8, 5, 16}, palette::kText, 1);
		canvas.fillRect({panel.x + 27, middle - 8, 5, 16}, palette::kText, 1);
	} else {
		canvas.fillRect({panel.x + 18, middle - 7, 14, 14}, palette::kRed, 7);
	}
	const Rect track = {panel.x + 46, middle - 3, width - 46 - 214, 6};
	const auto part = static_cast<float>(status.length > 0 ? std::clamp(status.seconds / status.length, 0.0, 1.0) : 1);
	canvas.fillRect(track, palette::kButton, 3);
	canvas.fillRect({track.x, track.y, track.w * part, track.h}, palette::kGold, 3);
	canvas.fillRect({track.x + track.w * part - 6, middle - 6, 12, 12}, palette::kGold, 6);
	canvas.drawText(formatTime(status.seconds) + " / " + formatTime(status.length), 18, panel.x + width - 72, middle - 13, palette::kText, Align::Right);
	canvas.drawText(status.speed, 18, panel.x + width - 16, middle - 13, palette::kGold, Align::Right);
	canvas.drawTextIn({panel.x, panel.y + 40, width, 26}, status.keys, 14, palette::kTextDim);
}

} // namespace meshmaze
