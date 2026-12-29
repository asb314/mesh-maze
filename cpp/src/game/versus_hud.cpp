#include "game/versus_hud.h"

#include "core/language.h"
#include "game/hud.h"
#include "view/icons.h"
#include "view/palette.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr float kTop = 78; // debajo del marcador de siempre

Rgba colorOf(int number, float opacity = 1) {
	const Color3& color = palette::kPlayers[number];
	return {color[0], color[1], color[2], opacity};
}

// Cada caída: el nombre de quien derriba, el arma y el de quien cae. Se van borrando solas.
void drawFalls(Canvas& canvas, const Session& session, const std::vector<std::string>& names, float top) {
	constexpr float kSize = 16;
	constexpr float kRow = 28;
	constexpr float kIcon = 24;
	constexpr double kFadeSeconds = 0.8;
	const float right = canvas.width() - 14;
	for (const Fall& fall : session.falls()) {
		const auto opacity = static_cast<float>(std::clamp((kFallSeconds - fall.age) / kFadeSeconds, 0.0, 1.0));
		const std::string victim = canvas.shorten(names[fall.victim], kSize, 120);
		Rgba panel = palette::kPanel;
		panel.a *= opacity;
		if (fall.culprit == fall.victim) {
			const std::string text = tr("{} has fallen alone", victim);
			const float width = canvas.textWidth(text, kSize) + 20;
			canvas.fillRect({right - width, top, width, kRow - 4}, panel, 8);
			canvas.drawText(text, kSize, right - 10, top + 1, colorOf(fall.victim, opacity), Align::Right);
		} else {
			const std::string culprit = canvas.shorten(names[fall.culprit], kSize, 120);
			const float victimWidth = canvas.textWidth(victim, kSize);
			const float width = canvas.textWidth(culprit, kSize) + kIcon + victimWidth + 40;
			canvas.fillRect({right - width, top, width, kRow - 4}, panel, 8);
			canvas.drawText(victim, kSize, right - 10, top + 1, colorOf(fall.victim, opacity), Align::Right);
			Rgba ink = palette::kText;
			ink.a = opacity;
			drawItemIcon(canvas, right - victimWidth - kIcon - 20, top + kRow / 2 - 2, fall.weapon, ink, kIcon / 30);
			canvas.drawText(culprit, kSize, right - width + 10, top + 1, colorOf(fall.culprit, opacity));
		}
		top += kRow;
	}
}

} // namespace

void drawScoreboard(Canvas& canvas, const Session& session, const std::vector<std::string>& names) {
	constexpr float kWidth = 200;
	constexpr float kRow = 25;
	constexpr float kSize = 17;
	constexpr float kDot = 11;
	const std::vector<int> order = session.standings();
	const Rect box = {canvas.width() - 14 - kWidth, kTop, kWidth, kRow * static_cast<float>(order.size()) + 12};
	canvas.fillRect(box, palette::kPanel, 10);
	float y = box.y + 6;
	for (const int number : order) {
		const Player& player = session.player(number);
		const float opacity = player.isAway() ? 0.35f : 1;
		if (number == session.watched()) {
			canvas.fillRect({box.x + 4, y, kWidth - 8, kRow}, palette::kButton, 6);
		}
		Rgba ink = palette::kText;
		ink.a = opacity;
		canvas.fillRect({box.x + 12, y + 7, kDot, kDot}, colorOf(number, opacity), kDot / 2);
		canvas.drawText(canvas.shorten(names[number], kSize, kWidth - 84), kSize, box.x + 32, y + 1, ink);
		canvas.drawText(std::to_string(player.points), kSize, box.x + kWidth - 14, y + 1, ink, Align::Right);
		y += kRow;
	}
	drawFalls(canvas, session, names, box.y + box.h + 8);
}

float drawStandings(Canvas& canvas, const Session& session, const std::vector<std::string>& names, float top) {
	constexpr float kWidth = 520;
	constexpr float kRow = 40;
	constexpr float kSize = 22;
	constexpr float kSmall = 16;
	constexpr float kDot = 15;
	const float left = canvas.width() / 2 - kWidth / 2;
	const float points = left + 370;
	const float falls = left + 480;
	canvas.drawText(tr("points"), kSmall, points, top, palette::kTextDim, Align::Center);
	canvas.drawText(tr("falls"), kSmall, falls, top, palette::kTextDim, Align::Center);
	float y = top + 26;
	int place = 0;
	for (const int number : session.standings()) {
		const Player& player = session.player(number);
		const float opacity = player.isGone ? 0.35f : 1;
		canvas.fillRect({left, y, kWidth, kRow - 4}, number == session.watched() ? palette::kButtonSelected : palette::kButton, 8);
		Rgba ink = palette::kText;
		ink.a = opacity;
		canvas.drawText(std::to_string(++place), kSize, left + 24, y + 3, ink, Align::Center);
		canvas.fillRect({left + 48, y + 11, kDot, kDot}, colorOf(number, opacity), kDot / 2);
		canvas.drawText(canvas.shorten(names[number], kSize, 230), kSize, left + 76, y + 3, ink);
		canvas.drawText(std::to_string(player.points), kSize, points, y + 3, ink, Align::Center);
		canvas.drawText(std::to_string(player.falls), kSize, falls, y + 3, ink, Align::Center);
		y += kRow;
	}
	return y;
}

} // namespace meshmaze
