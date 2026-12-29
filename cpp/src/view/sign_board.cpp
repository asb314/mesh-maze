#include "view/sign_board.h"

#include "view/palette.h"

#include <algorithm>
#include <sstream>
#include <vector>

namespace meshmaze {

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

} // namespace meshmaze
