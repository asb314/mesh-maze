#include "game/hud.h"

#include "core/language.h"
#include "game/marks.h"
#include "view/icons.h"
#include "view/palette.h"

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

constexpr float kSightGap = 12; // del centro a sus rayas, como poco

// Dibuja un trozo del punto de mira, con un borde oscuro para que se vea también sobre una pared clara. Las medidas, desde el centro de la mira.
class SightPen {
public:
	SightPen(Canvas& canvas, float x, float y, const SightStyle& style, const Rgba& color) : m_canvas(canvas), m_x(x), m_y(y), m_opacity(style.opacity), m_color(color) {}

	void paint(float x, float y, float width, float height) { paint(x, y, width, height, m_color); }
	void paint(float x, float y, float width, float height, Rgba ink) {
		constexpr float kEdge = 1.5f;
		const Rect rect = {m_x + x - width / 2, m_y + y - height / 2, width, height};
		ink.a *= m_opacity;
		m_canvas.fillRect({rect.x - kEdge, rect.y - kEdge, width + 2 * kEdge, height + 2 * kEdge}, {0, 0, 0, 0.55f * m_opacity}, kEdge);
		m_canvas.fillRect(rect, ink);
	}

private:
	Canvas& m_canvas;
	float m_x;
	float m_y;
	float m_opacity;
	Rgba m_color;
};

// El punto de mira: un punto y, alrededor, cuatro rayas (la pistola) o dos corchetes que abarcan lo que abre el disparo
// (la escopeta). Rojo, si ahora le daría a alguien; gris, sin munición. Al disparar se abre, y al acertar sale un aspa.
void drawSight(Canvas& canvas, const Session& session, Weapon weapon, const Camera& camera, const SightStyle& style) {
	const auto kick = static_cast<float>(10 * std::max(0.0, 1 - session.secondsSinceShot() / 0.25));
	const Rgba color = !session.isLoaded(weapon) ? palette::kTextOff : session.isOnTarget() ? palette::kRed : style.color;
	SightPen pen(canvas, canvas.width() / 2, canvas.height() / 2, style, color);
	const float size = style.scale;
	const WeaponTraits& traits = traitsOf(weapon);
	const bool isScoped = traits.hasScope && session.isAiming(); // tiene la suya: ScopeView
	if (!isScoped) {
		pen.paint(0, 0, 3 * size, 3 * size);
	}
	const double halfFan = traits.spread * (traits.pellets - 1) / 2;
	const auto spanOf = [&](double angle) { return static_cast<float>(std::tan(angle) / halfViewOf(camera) * canvas.height() / 2); };
	const float reach = spanOf(halfFan);
	const float gap = std::max(kSightGap * size, spanOf(session.swayOf(weapon))); // con dos pistolas, más abierto: es lo que se desvían
	for (const float side : {-1.0f, 1.0f}) {
		if (isScoped) {
			break;
		}
		if (reach > 0) {
			pen.paint(side * (reach + kick), 0, 2.5f * size, 44 * size);
			pen.paint(side * (reach + kick - 5 * size), -21 * size, 10 * size, 2.5f * size);
			pen.paint(side * (reach + kick - 5 * size), 21 * size, 10 * size, 2.5f * size);
		} else {
			pen.paint(side * (gap + kick), 0, 10 * size, 2.5f * size);
			pen.paint(0, side * (gap + kick), 2.5f * size, 10 * size);
		}
	}
	const std::vector<Impact>& impacts = session.impacts();
	if (std::any_of(impacts.begin(), impacts.end(), [](const Impact& impact) { return impact.isBlood && impact.age < 0.2; })) {
		for (const float x : {-1.0f, 1.0f}) {
			for (const float y : {-1.0f, 1.0f}) {
				for (int step = 0; step < 4; ++step) {
					const float away = (9 + 2.5f * static_cast<float>(step)) * size;
					pen.paint(x * away, y * away, 3 * size, 3 * size, {1, 1, 1});
				}
			}
		}
	}
}

// Lo que lleva para lanzar, abajo a la izquierda o, si lleva armas, encima de ellas: primero lo que lanzaría ahora, con su tecla, y detrás lo
// demás, con la de elegir. Sin armas no hay punto de mira: para lanzar basta con un punto.
void drawThrowables(Canvas& canvas, const Session& session, const std::string& throwLabel, const std::string& pickLabel) {
	const auto first = static_cast<int>(*session.throwable());
	std::vector<Throwable> kinds;
	for (int step = 0; step < kThrowableCount; ++step) {
		if (const auto kind = static_cast<Throwable>((first + step) % kThrowableCount); session.hasThrowable(kind)) {
			kinds.push_back(kind);
		}
	}
	constexpr float kSlot = 84;
	constexpr float kSpare = 68;
	constexpr float kGap = 5;
	const bool isArmed = session.weapon().has_value();
	const float top = canvas.height() - (isArmed ? 130 : 66);
	canvas.fillRect({14, top, 12 + kSlot + static_cast<float>(kinds.size() - 1) * (kSpare + kGap), 60}, palette::kPanel, 12);
	float x = 20;
	for (const Throwable kind : kinds) {
		const bool isNext = kind == kinds.front();
		const Rect slot = {x, top + 6, isNext ? kSlot : kSpare, 48};
		const auto item = static_cast<int>(itemOf(kind));
		canvas.fillRect(slot, palette::kButton, 7);
		drawItemIcon(canvas, slot.x + (isNext ? 8 : 4), slot.y + 18, itemOf(kind), isNext ? palette::kItems[item] : palette::kTextDim);
		canvas.drawText(session.hasEndlessAmmo() ? "∞" : std::to_string(session.countOf(kind)), 22, slot.x + slot.w - 9, slot.y + 2, isNext ? palette::kText : palette::kTextDim, Align::Right);
		canvas.drawTextIn({slot.x + 34, slot.y + 29, slot.w - 34, 18}, canvas.shorten(isNext ? throwLabel : pickLabel, 14, slot.w - 36), 14, palette::kTextDim);
		x += slot.w + kGap;
	}
	if (!isArmed) {
		const float middleX = canvas.width() / 2;
		const float middleY = canvas.height() / 2;
		canvas.fillRect({middleX - 3.5f, middleY - 3.5f, 7, 7}, {0, 0, 0, 0.55f}, 3.5f);
		canvas.fillRect({middleX - 2, middleY - 2, 4, 4}, palette::kText, 2);
	}
}

// Los corazones, si hay arañas o barriles que los quiten, y la armadura, si la lleva. `right` es hasta dónde pueden llegar.
void drawHearts(Canvas& canvas, const Session& session, float right) {
	const int hearts = session.hasHearts() ? std::max(session.fullHearts(), session.hearts()) : 0;
	if (hearts > 0 || session.hasArmor()) {
		const float step = std::min(30.0f, 160.0f / static_cast<float>(std::max(1, hearts))); // en un descenso puede haber muchos: se tapan un poco
		const float width = static_cast<float>(hearts) * step + (session.hasArmor() ? 38 : 0) + 14;
		const float left = right - width;
		canvas.fillRect({left, 12, width, 58}, palette::kPanel, 10);
		for (int i = 0; i < hearts; ++i) {
			canvas.drawText("♥", 26, left + 7 + step / 2 + static_cast<float>(i) * step, 21, i < session.hearts() ? palette::kRed : palette::kTextOff, Align::Center);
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

std::string skillSuffix(Skill skill) {
	return skill == Skill::Normal ? "" : std::string(" · ") + nameSkill(skill);
}

std::string describeGuards(const Blueprint& blueprint) {
	const std::vector<GuardPlan>& guards = blueprint.guards;
	const auto count = [&](GuardKind kind) { return std::count_if(guards.begin(), guards.end(), [&](const GuardPlan& guard) { return guard.kind == kind; }); };
	const auto spiders = count(GuardKind::Spider);
	const auto bosses = count(GuardKind::Boss);
	const auto wraiths = count(GuardKind::Wraith);
	const auto flyers = count(GuardKind::Flyer);
	const auto pursuers = count(GuardKind::Pursuer);
	const auto zombies = count(GuardKind::Zombie);
	const auto others = static_cast<long long>(guards.size()) - spiders - bosses - wraiths - flyers - pursuers - zombies;
	const bool areClever = std::all_of(guards.begin(), guards.end(), [&](const GuardPlan& guard) { return isInvincible(guard.kind) || blueprint.isClever(guard.traits.wits); });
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
	if (pursuers > 0) {
		text += (text.empty() ? "" : " · ") + trCount(pursuers, "1 pursuer", "{} pursuers");
	}
	if (zombies > 0) {
		text += (text.empty() ? "" : " · ") + trCount(zombies, "1 zombie", "{} zombies");
	}
	return text;
}

void drawStatus(Canvas& canvas, const Session& session, const std::string& fullTitle) {
	const float right = canvas.width() - 20;
	const float middle = canvas.width() / 2;
	const std::string title = canvas.shorten(fullTitle, 20, middle - 130); // sin llegar al reloj

	const Skill skill = session.blueprint().skill;
	std::string rules = skill == Skill::Normal ? "" : std::string(nameSkill(skill)) + " · ";
	if (session.isDescent()) {
		rules += tr("{} points", session.rules().kit->points + pointsOfFloor(session)) + " · ";
	}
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
		canvas.fillRect({0, 0, canvas.width(), canvas.height()}, {0.75f, 0.9f, 1.0f, static_cast<float>((isSoft ? 0.2 : 0.85) * left * left)});
	}
}

void drawHeat(Canvas& canvas, const Session& session) {
	constexpr int kStrips = 24;
	const auto heat = static_cast<float>(session.heat());
	const float reach = canvas.height() * (0.2f + 0.5f * heat);
	for (int strip = 0; strip < kStrips && heat > 0; ++strip) {
		const float part = static_cast<float>(strip) / kStrips;
		const Color3& gas = palette::kGases[static_cast<int>(session.now().gases[session.currentCell()])];
		Rgba color = session.isChoking() ? Rgba{0.8f * gas[0], 0.8f * gas[1], 0.8f * gas[2]} : session.isPoisoned() ? Rgba{0.3f, 0.85f, 0.05f} : Rgba{1.0f, 0.25f, 0.03f};
		color.a = 0.75f * heat * part * part;
		canvas.fillRect({0, canvas.height() - reach * (1 - part), canvas.width(), reach / kStrips + 0.5f}, color);
	}
}

void drawAir(Canvas& canvas, const Session& session) {
	const auto air = static_cast<float>(session.air());
	if (session.isInWater()) {
		const bool isGreen = isToxic(session.now().waters[session.currentCell()]);
		canvas.fillRect({0, 0, canvas.width(), canvas.height()}, {isGreen ? 0.05f : 0.0f, isGreen ? 0.2f : 0.12f, isGreen ? 0.0f : 0.2f, 0.16f + 0.5f * std::max(0.0f, 0.25f - air)});
	}
	if (!session.isInWater() && air >= 1) {
		return;
	}
	// Una bombona de burbujas en el centro, que se vacía. Con poco aire, parpadea en rojo.
	const bool isLow = air < 0.3f;
	const bool isBlinking = isLow && std::fmod(session.seconds(), 0.5) > 0.3;
	const Rgba color = isLow ? palette::kRed : Rgba{palette::kWater[0], palette::kWater[1], palette::kWater[2]};
	const Rect panel = {canvas.width() / 2 - 120, canvas.height() - 118, 240, 34};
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
		const float inner = canvas.height() - 2 * edge;
		canvas.fillRect({edge, edge, canvas.width() - 2 * edge, kStrip}, color);
		canvas.fillRect({edge, canvas.height() - edge - kStrip, canvas.width() - 2 * edge, kStrip}, color);
		canvas.fillRect({edge, edge + kStrip, kStrip, inner - 2 * kStrip}, color);
		canvas.fillRect({canvas.width() - edge - kStrip, edge + kStrip, kStrip, inner - 2 * kStrip}, color);
	}
}

// Una casilla con lo que lleva el jugador: el dibujo y una barra que se vacía o se llena. Lo que tiene guardado, apagado.
void drawGauge(Canvas& canvas, float top, ItemKind kind, double part, bool isAside = false) {
	Rgba color = palette::kItems[static_cast<int>(kind)];
	color.a = isAside ? 0.4f : 1;
	canvas.fillRect({14, top, 150, 34}, palette::kPanel, 10);
	drawItemIcon(canvas, 22, top + 17, kind, color, 0.9f);
	canvas.fillRect({58, top + 13, 94, 8}, palette::kButton, 4);
	canvas.fillRect({58, top + 13, 94 * static_cast<float>(part), 8}, color, 4);
}

// Los poderes, con lo que les queda; el amigo, con lo que lleva recargado; y las personas rescatadas.
float drawPowers(Canvas& canvas, const Session& session) {
	const Rgba veils[] = {{0.55f, 0.65f, 1.0f, 0.13f}, {0, 0, 0, 0}, {1.0f, 0.6f, 0.2f, 0.09f}, {0.8f, 0.15f, 1.0f, 0.11f}}; // en el orden de Power; las gafas ya lo ponen todo verde (kScreenFragment)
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
			canvas.fillRect({0, 0, canvas.width(), canvas.height()}, veils[i]);
		}
		drawGauge(canvas, top, kinds[i], left / kPowerSeconds[i], kinds[i] == ItemKind::NightVision && !session.seesInDark());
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
		top += 40;
	}
	if (const auto count = static_cast<int>(session.bystanders().size()); count > 0) { // cuántas inocentes quedan vivas
		canvas.fillRect({14, top, 150, 34}, palette::kPanel, 10);
		drawItemIcon(canvas, 22, top + 17, ItemKind::Bystander, palette::kItems[static_cast<int>(ItemKind::Bystander)], 0.9f);
		canvas.drawText(tr("{} of {}", session.safeCount(), count), 17, 66, top + 6, session.safeCount() < count ? palette::kRed : palette::kText);
		top += 40;
	}
	return top;
}

void drawBossBar(Canvas& canvas, const Session& session) {
	const Guard* boss = session.boss();
	const bool isMet = boss && (boss->isChasing() || boss->isFighting() || boss->health() < boss->fullHealth());
	if (!isMet) {
		return;
	}
	const Rect panel = {canvas.width() / 2 - 170, 76, 340, 40};
	const Rect track = {panel.x + 14, panel.y + 25, panel.w - 28, 8};
	canvas.fillRect(panel, palette::kPanel, 10);
	canvas.drawText(tr("The colossus"), 16, canvas.width() / 2, panel.y + 3, palette::kText, Align::Center);
	canvas.fillRect(track, palette::kButton, 4);
	canvas.fillRect({track.x, track.y, track.w * static_cast<float>(boss->health()) / static_cast<float>(boss->fullHealth()), track.h}, palette::kRed, 4);
}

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

void addChalk(std::vector<Label>& labels, const Session& session, const std::vector<std::string>& names) {
	constexpr double kFresh = 8; // segundos
	for (const ChalkMark& mark : session.chalk()) {
		if (mark.owner != session.watched() && session.age() - mark.madeAt < kFresh) {
			const Color3& own = palette::kPlayers[mark.owner];
			labels.push_back({tr("Mark by {}", names[mark.owner]), mark.position, {own[0], own[1], own[2]}});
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
	const ScreenSize screen = {canvas.width(), canvas.height()};
	std::vector<std::string> texts;
	std::vector<Mark> marks;
	for (const Label& label : labels) {
		char range[16];
		std::snprintf(range, sizeof(range), " · %.1f", length(label.body - camera.eye));
		texts.push_back(label.name + range);
		marks.push_back(placeMark(camera, screen, label.body, std::max(104.0f, canvas.textWidth(texts.back(), kSize) + 20)));
	}
	spreadMarks(marks, screen);
	for (std::size_t i = 0; i < marks.size(); ++i) {
		const Mark& mark = marks[i];
		// Rellena de su color, si no hay nada en medio; si lo tapa una pared, solo las letras.
		const bool isSeen = isPersonInSight(session.walls(), session.hasGravity(), camera.eye, labels[i].body);
		Rgba color = labels[i].color;
		Rgba paper = isSeen ? color : palette::kPanel;
		Rgba ink = isSeen ? palette::kDark : color;
		if (session.weapon() && !labels[i].isEnemy && std::hypot(mark.x - canvas.width() / 2, mark.y - canvas.height() / 2) < 70) {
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
	const float y = canvas.height() - 54;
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

std::array<std::string, 7> toolLabels(const ControlNames& names) {
	return {names.of(Action::Light), names.of(Action::Map), names.of(Action::Hint), names.of(Action::View), names.of(Action::Mask), names.of(Action::Goggles), names.of(Action::Mark)};
}

void drawTools(Canvas& canvas, const Session& session, WallView view, const std::array<std::string, 7>& labels) {
	std::vector<int> tools = {0, 1, 6, 2, 3};
	if (session.isArena()) {
		std::erase(tools, 2); // no hay a dónde señalar
	}
	if (session.hasMask() || session.blueprint().hasItem(ItemKind::Mask)) { // la careta, solo donde la hay
		tools.push_back(4);
	}
	if (session.hasPower(Power::NightVision) || session.blueprint().hasItem(ItemKind::NightVision)) { // y las gafas
		tools.push_back(5);
	}
	const auto count = static_cast<int>(tools.size());
	const float size = count > 6 ? 30.0f : count == 6 ? 36.0f : count == 5 ? 43.0f : 46.0f; // si son muchas, más estrechas: en una ventana pequeña no cabrían
	const float step = size + 5;
	const float width = static_cast<float>(count) * step + 7;
	const float left = canvas.width() - 14 - width;
	const float top = canvas.height() - 66;
	canvas.fillRect({left, top, width, 60}, palette::kPanel, 12);
	const bool isOn[] = {session.isFlashlightOn(), false, session.isHintVisible(), false, session.isMaskOn(), session.seesInDark(), false};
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
		} else if (i == 5) {
			// La cinta, los dos tubos y sus cristales. Sin batería, o hasta que las encuentre, apagadas.
			Rgba body = ink;
			body.a = session.hasPower(Power::NightVision) ? 1 : 0.22f;
			const Rgba& hole = isOn[i] ? palette::kGold : palette::kButton;
			paint(7, 9, 32, 4, body, 2);
			for (const float side : {10.0f, 24.0f}) {
				paint(side, 7, 12, 17, body, 4);
				paint(side + 2.5f, 13.5f, 7, 7, hole, 3.5f);
			}
			paint(20, 12, 6, 4, body);
		} else if (i == 6) {
			// Una cruz de tiza.
			const float x = slot.x + size / 2;
			const float y = slot.y + 16;
			canvas.fillBar({x - 7, y - 7}, {x + 7, y + 7}, 4, ink);
			canvas.fillBar({x + 7, y - 7}, {x - 7, y + 7}, 4, ink);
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
		const std::string text = session.isInWater() ? tr("Under water: hidden") : session.isInGas() ? tr("In the gas: hidden") : session.isInSmoke() ? tr("In the smoke: hidden") : session.isInFog() ? tr("In the fog: hidden") : session.isNightWatched() ? tr("In the dark: hidden, but not from the eyes that glow") : tr("In the dark: hidden");
		const float room = std::max(width, canvas.textWidth(text, 16) + 24);
		const Rect box = {left + width - room, top - 32, room, 26};
		canvas.fillRect(box, palette::kPanel, 12);
		canvas.drawTextIn(box, text, 16, palette::kGreen);
	}
}

std::array<std::string, 4> weaponLabels(const ControlNames& names) {
	return {names.of(Action::Fire), names.of(Action::Weapon), names.of(Action::Throw), names.of(Action::Pick)};
}

void drawCross(Canvas& canvas, float x, float y, const SightStyle& style, const Rgba& color) {
	SightPen pen(canvas, x, y, style, color);
	const float size = style.scale;
	pen.paint(0, 0, 3 * size, 3 * size);
	for (const float side : {-1.0f, 1.0f}) {
		pen.paint(side * kSightGap * size, 0, 10 * size, 2.5f * size);
		pen.paint(0, side * kSightGap * size, 2.5f * size, 10 * size);
	}
}

void drawWeapons(Canvas& canvas, const Session& session, const std::array<std::string, 4>& labels, const Camera& camera, const SightStyle& sight) {
	if (session.throwable()) {
		drawThrowables(canvas, session, labels[2], labels[3]);
	}
	const std::optional<Weapon> held = session.weapon();
	if (!held) {
		return;
	}
	drawSight(canvas, session, *held, camera, sight);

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
	// Si son muchas, van en dos filas detrás de la que lleva, y de cada una solo cabe el dibujo: en rojo, la que no tiene munición.
	constexpr int kMostInRow = 4;
	const auto others = static_cast<int>(weapons.size()) - 1;
	const int rows = others > kMostInRow ? 2 : 1;
	if (rows == 2) {
		std::erase(weapons, *held);
		weapons.insert(weapons.begin(), *held);
	}
	const auto columns = static_cast<float>((others + rows - 1) / rows);
	const float room = others > 0 ? std::min(kSlot, kSpare / columns - 5) : 0;
	const float top = canvas.height() - 66;
	canvas.fillRect({14, top, kSlot + columns * (room + 5) + 12, 60}, palette::kPanel, 12);
	float left = 20;
	int place = 0; // de las que no lleva en la mano
	for (const Weapon weapon : weapons) {
		const bool isHeld = weapon == *held;
		if (rows == 2 && !isHeld) {
			const Rect slot = {left, top + 6 + 26 * static_cast<float>(place % 2), room, 22};
			canvas.fillRect(slot, palette::kButton, 5);
			drawItemIcon(canvas, slot.x + (slot.w - 21) / 2, slot.y + 11, itemOf(weapon), session.isLoaded(weapon) ? palette::kText : palette::kRed, 0.7f);
			left += place % 2 == 1 ? room + 5 : 0;
			++place;
			continue;
		}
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
		if (isHeld && weapon == Weapon::Knife) { // la tecla de lanzarlo
			canvas.drawTextIn({slot.x + 40, slot.y + 6, slot.w - 42, 18}, canvas.shorten(labels[2], 14, slot.w - 44), 14, palette::kDark);
		}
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

void drawReplayBar(Canvas& canvas, const ReplayStatus& status) {
	const float width = std::min(720.0f, canvas.width() - 360); // a los lados están las armas y, enfrente, nada
	const Rect panel = {(canvas.width() - width) / 2, canvas.height() - 78, width, 72};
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
