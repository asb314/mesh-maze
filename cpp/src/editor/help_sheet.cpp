#include "editor/help_sheet.h"

#include "core/language.h"
#include "view/icons.h"
#include "view/palette.h"

#include <algorithm>
#include <array>
#include <iterator>

namespace meshmaze {

namespace {

using palette::rgbaOf;

constexpr float kCardHeight = 226;
constexpr float kCardGap = 14;
constexpr float kDrawingHeight = 92;
constexpr float kSquare = 44; // una celda de los dibujos

// Cada dibujo va en medio de su sitio: (x, y) es su centro.
using Drawing = void (*)(Canvas&, float x, float y);

// Un pasillo de tres celdas, como en el plano: el suelo claro y las paredes a los lados.
void drawCorridor(Canvas& canvas, float x, float y) {
	canvas.fillRect({x - 1.5f * kSquare, y - kSquare / 2, 3 * kSquare, kSquare}, rgbaOf(palette::kPassage));
	for (const float side : {-1.0f, 1.0f}) {
		canvas.fillRect({x - 1.5f * kSquare - 2, y + side * kSquare / 2 - 2, 3 * kSquare + 4, 4}, palette::kText);
	}
}

// El cursor del ratón: una flecha.
void drawPointer(Canvas& canvas, float x, float y) {
	canvas.fillQuad({{{x, y}, {x + 14, y + 13}, {x + 6, y + 14}, {x, y + 19}}}, palette::kText);
}

void drawDigging(Canvas& canvas, float x, float y) {
	drawCorridor(canvas, x, y);
	canvas.fillBar({x - 1.2f * kSquare, y}, {x + 0.7f * kSquare, y}, 4, palette::kGold);
	canvas.fillArrow(x + 0.85f * kSquare, y, 9, 1, 0, palette::kGold);
	drawPointer(canvas, x + 1.15f * kSquare, y + 4);
}

void drawEnds(Canvas& canvas, float x, float y) {
	drawCorridor(canvas, x, y);
	canvas.fillRect({x - kSquare - 9, y - 9, 18, 18}, rgbaOf(palette::kPlayer), 9);
	canvas.fillRect({x + kSquare - 9, y - 9, 18, 18}, rgbaOf(palette::kExit), 3);
}

void drawThings(Canvas& canvas, float x, float y) {
	drawCorridor(canvas, x, y);
	drawLockIcon(canvas, x - kSquare - 15, y, 0, rgbaOf(palette::kLocks[0]), false, false, false);
	canvas.fillRect({x - 8, y - 8, 16, 16}, rgbaOf(palette::kGuard), 8);
	canvas.fillQuad({{{x + kSquare, y - 11}, {x + kSquare + 8, y}, {x + kSquare, y + 11}, {x + kSquare - 8, y}}}, rgbaOf(palette::kCrystal));
}

void drawChecks(Canvas& canvas, float x, float y) {
	const std::array<Rgba, 3> colors = {palette::kGreen, palette::kGold, palette::kRed};
	for (std::size_t i = 0; i < colors.size(); ++i) {
		const float top = y - 32 + 24 * static_cast<float>(i);
		canvas.fillRect({x - 54, top, 14, 14}, colors[i], 7);
		canvas.fillRect({x - 30, top + 5, 84 - 16 * static_cast<float>(i), 4}, palette::kTextOff, 2);
	}
}

void drawPlay(Canvas& canvas, float x, float y) {
	canvas.fillRect({x - 48, y - 34, 96, 68}, rgbaOf(palette::kPassage), 7);
	canvas.drawTextIn({x - 30, y - 30, 60, 60}, "▶", 34, palette::kText);
}

// Una hoja escrita, con la esquina doblada.
void drawSaving(Canvas& canvas, float x, float y) {
	canvas.fillRect({x - 26, y - 36, 52, 72}, palette::kText, 4);
	for (int line = 0; line < 4; ++line) {
		canvas.fillRect({x - 17, y - 22 + 13 * static_cast<float>(line), line == 3 ? 20.0f : 34.0f, 5}, rgbaOf(palette::kPassage), 2);
	}
}

struct Card {
	const char* title;
	const char* first; // dos líneas
	const char* second;
	Drawing draw;
};

} // namespace

void drawHelpSheet(Canvas& canvas, float width) {
	const Card cards[] = {
		{tr("Open the way"), tr("Key 1. Drag: it opens a corridor."), tr("Key 1 again: a whole room."), drawDigging},
		{tr("Start and exit"), tr("Keys 3 and 4, and a click."), tr("Green: start. Gold: exit."), drawEnds},
		{tr("Fill it"), tr("Choose on the left, and click."), tr("Right button: it removes it."), drawThings},
		{tr("Look at the bottom line"), tr("Green: it can be finished."), tr("If not, F3: all of them, and where."), drawChecks},
		{tr("Test it"), tr("F5: from the start. F6: from the mouse."), tr("Esc: difficulty. F5: back."), drawPlay},
		{tr("Save it"), tr("Ctrl+S. It is then in the game,"), tr("in “My levels”."), drawSaving},
	};
	constexpr int kColumns = 3;

	canvas.fillRect({0, 0, width, Canvas::kHeight}, {0.02f, 0.03f, 0.06f, 0.96f});
	canvas.drawText(tr("How to make a level"), 30, width / 2, 24, palette::kText, Align::Center);
	const float room = std::min(width - 60, 1080.0f);
	const float left = (width - room) / 2;
	const float cardWidth = (room - (kColumns - 1) * kCardGap) / kColumns;
	const auto write = [&](const std::string& text, float size, const Rect& card, float y, const Rgba& color) {
		const float fit = std::min(size, size * (card.w - 20) / canvas.textWidth(text, size)); // si no cabe, más pequeña
		canvas.drawText(text, fit, card.x + card.w / 2, card.y + y, color, Align::Center);
	};
	for (int i = 0; i < static_cast<int>(std::size(cards)); ++i) {
		const Rect card = {left + static_cast<float>(i % kColumns) * (cardWidth + kCardGap), 80 + static_cast<float>(i / kColumns) * (kCardHeight + kCardGap), cardWidth, kCardHeight};
		canvas.fillRect(card, palette::kPanel, 10);
		write(std::to_string(i + 1) + " · " + cards[i].title, 21, card, 12, palette::kGold);
		cards[i].draw(canvas, card.x + card.w / 2, card.y + 52 + kDrawingHeight / 2);
		write(cards[i].first, 17, card, 162, palette::kText);
		write(cards[i].second, 17, card, 188, palette::kTextDim);
	}

	const char* rows[] = {
		tr("Wheel: change floor · Same key again: next option · Ctrl+Z: undo"),
		tr("Tab: the 3D, large · Middle button: turn it · With Shift: move it · A click with it, or F: center it there"),
		tr("F7: watch it being solved · F8: go inside · Ctrl+C, Ctrl+V: copy and paste, with key B"),
	};
	const float top = 80 + 2 * (kCardHeight + kCardGap) + 6;
	for (int i = 0; i < static_cast<int>(std::size(rows)); ++i) {
		canvas.drawText(canvas.shorten(rows[i], 17, room), 17, width / 2, top + 28 * static_cast<float>(i), palette::kText, Align::Center);
	}
	canvas.drawText(tr("F1 or a click: close"), 16, width / 2, Canvas::kHeight - 48, palette::kTextDim, Align::Center);
}

} // namespace meshmaze
