// Opciones, En pantalla, en App: lo que se dibuja encima de la partida y cómo es el punto de mira.
#include "core/language.h"
#include "game/app.h"
#include "game/hud.h"
#include "game/menu_values.h"
#include "view/palette.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

void App::buildHudMenu() {
	const Settings& settings = m_progress.settings;
	const char* texts[] = {tr("Normal"), tr("Large"), tr("Very large")};
	static_assert(std::size(texts) == kTextSizeCount);
	const char* sizes[] = {tr("Small"), tr("Normal"), tr("Large"), tr("Very large")};
	static_assert(std::size(sizes) == kSightSizeCount);
	const char* colors[] = {tr("White"), tr("Green"), tr("Blue"), tr("Yellow"), tr("Pink")};
	static_assert(std::size(colors) == kSightColorCount);
	m_menu.setItems({
		{tr("Text size"), {}, texts[static_cast<int>(settings.textSize)], changeSetting([](Settings& s, int step) {
			 s.textSize = cycle(s.textSize, step, kTextSizeCount);
		 })},
		{tr("Key lights"), {}, yesOrNo(settings.keyLights), changeSetting([](Settings& s, int) { s.keyLights = !s.keyLights; })},
		{tr("Exit label"), {}, yesOrNo(settings.exitLabel), changeSetting([](Settings& s, int) { s.exitLabel = !s.exitLabel; })},
		{tr("Guard labels"), {}, yesOrNo(settings.guardLabels), changeSetting([](Settings& s, int) { s.guardLabels = !s.guardLabels; })},
		{tr("Crosshair size"), {}, sizes[static_cast<int>(settings.sightSize)], changeSetting([](Settings& s, int step) {
			 s.sightSize = cycle(s.sightSize, step, kSightSizeCount);
		 })},
		{tr("Crosshair color"), {}, colors[static_cast<int>(settings.sightColor)], changeSetting([](Settings& s, int step) {
			 s.sightColor = cycle(s.sightColor, step, kSightColorCount);
		 })},
		{tr("Crosshair opacity"), {}, std::to_string(settings.sightOpacity) + " %", changeSetting([](Settings& s, int step) {
			 s.sightOpacity = std::clamp(s.sightOpacity + step * kFaintestSight, kFaintestSight, 100);
		 })},
		{tr("Back"), [this] { goBack(); }},
	});
}

// Debajo, cómo queda el punto de mira: sobre algo oscuro, sobre algo claro y cuando el tiro va a dar.
void App::drawHudOptions() {
	constexpr float kWidth = 150;
	constexpr float kHeight = 88;
	constexpr float kGap = 12;
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText(tr("On screen"), 44, middle, 44, palette::kText, Align::Center);
	placeSettings(112, 560);
	m_menu.drawRows(m_canvas);

	const SightStyle style = sightStyle();
	const struct {
		Rgba wall;
		const char* name;
		bool isOnTarget;
	} samples[] = {
		{{0.12f, 0.12f, 0.14f}, tr("In the dark"), false},
		{{0.72f, 0.7f, 0.66f}, tr("In the light"), false},
		{{0.35f, 0.3f, 0.28f}, tr("On target"), true},
	};
	float left = middle - 1.5f * kWidth - kGap;
	const Rect& last = m_menu.items().back().rect;
	const float top = last.y + last.h + 16;
	for (const auto& sample : samples) {
		m_canvas.fillRect({left, top, kWidth, kHeight}, sample.wall, 10);
		drawCross(m_canvas, left + kWidth / 2, top + kHeight / 2, style, sample.isOnTarget ? palette::kRed : style.color);
		m_canvas.drawText(sample.name, 16, left + kWidth / 2, top + kHeight + 4, palette::kTextDim, Align::Center);
		left += kWidth + kGap;
	}
}

} // namespace meshmaze
