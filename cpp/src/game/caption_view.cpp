#include "game/caption_view.h"

#include "core/language.h"
#include "view/palette.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

void drawCaptions(Canvas& canvas, const CaptionBoard& board, const Basis& basis, float left, float top) {
	constexpr float kSize = 17;
	constexpr float kRow = 30;
	constexpr float kHeight = 27;
	constexpr float kArrow = 9;
	constexpr float kTextLeft = 34; // la flecha va delante
	constexpr double kFadeSeconds = 0.3;
	for (const Caption& caption : board.captions()) {
		const Bearing bearing = bearingOf(caption.way, basis);
		std::string text = caption.text;
		if (bearing.level != 0) {
			text += std::string(" · ") + (bearing.level > 0 ? tr("above") : tr("below"));
		}
		const auto opacity = static_cast<float>(std::min(1.0, caption.left / kFadeSeconds));
		Rgba paper = palette::kPanel;
		Rgba ink = palette::kText;
		Rgba mark = palette::kGold;
		paper.a *= opacity;
		ink.a *= opacity * static_cast<float>(0.6 + 0.4 * std::sqrt(caption.strength)); // más apagado, cuanto más lejos
		mark.a *= opacity;
		const Rect box = {left, top, kTextLeft + canvas.textWidth(text, kSize) + 12, kHeight};
		canvas.fillRect(box, paper, 8);
		if (bearing.hasArrow()) {
			canvas.fillArrow(box.x + kTextLeft / 2, box.y + kHeight / 2, kArrow, static_cast<float>(bearing.right), static_cast<float>(-bearing.ahead), mark);
		} else {
			canvas.fillRect({box.x + kTextLeft / 2 - 3, box.y + kHeight / 2 - 3, 6, 6}, mark, 3);
		}
		canvas.drawText(text, kSize, box.x + kTextLeft, box.y + 2, ink);
		top += kRow;
	}
}

} // namespace meshmaze
