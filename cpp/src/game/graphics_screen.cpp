// Opciones, Gráficos, en App: la ventana, a cuántos píxeles se dibuja, los fotogramas por segundo...
#include "game/app.h"

#include "base/window_size.h"
#include "core/language.h"
#include "view/palette.h"
#include "view/world_setup.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace meshmaze {

namespace {

constexpr WindowSize kWindowSizes[] = {{960, 540}, {1280, 720}, {1366, 768}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160}};

std::string nameSize(int width, int height) {
	return std::to_string(width) + " × " + std::to_string(height);
}

} // namespace

// Lleva los ajustes al dibujo y a la espera de la pantalla.
void App::applyGraphics() {
	const Settings& settings = m_progress.settings;
	m_renderer.setQuality(drawQualityOf(settings));
	SDL_GL_SetSwapInterval(settings.vsync ? 1 : 0);
	if (settings.fullscreen != isFullscreen(m_window)) {
		rememberWindow();
		SDL_SetWindowFullscreen(m_window, settings.fullscreen);
	}
}

// Apunta cuánto mide, que ha podido cambiar con el ratón, para abrirla igual la próxima vez.
void App::rememberWindow() {
	if (const std::optional<WindowSize> size = readWindowSize(m_window)) {
		m_progress.settings.windowWidth = size->width;
		m_progress.settings.windowHeight = size->height;
	}
}

// Pasa a la medida siguiente de la lista, o a la anterior, de las que caben.
void App::changeWindowSize(int step) {
	rememberWindow();
	Settings& settings = m_progress.settings;
	const WindowSize room = roomFor(m_window);
	const WindowSize* next = nullptr;
	for (const WindowSize& size : kWindowSizes) {
		const bool isBeyond = step > 0 ? size.width > settings.windowWidth : size.width < settings.windowWidth;
		if (isBeyond && size.width <= room.width && size.height <= room.height && (step < 0 || !next)) {
			next = &size; // hacia abajo, la última que valga es la más cercana
		}
	}
	if (next) {
		settings.windowWidth = next->width;
		settings.windowHeight = next->height;
		resizeWindow(m_window, *next);
	}
}

// Los fotogramas por segundo que salen de verdad, contados cada medio segundo.
void App::countFrame() {
	++m_frames;
	const Uint64 now = SDL_GetTicksNS();
	const double seconds = static_cast<double>(now - m_framesSince) / 1e9;
	if (seconds >= 0.5) {
		m_framesPerSecond = m_framesSince == 0 ? 0 : static_cast<int>(std::lround(m_frames / seconds));
		m_framesSince = now;
		m_frames = 0;
	}
}

void App::buildGraphicsMenu() {
	const Settings& settings = m_progress.settings;
	const auto apply = [this](auto change) {
		return [this, change](int step) {
			change(m_progress.settings, step);
			applyGraphics();
			save();
			buildMenu();
		};
	};
	const auto yesOrNo = [](bool value) { return value ? tr("Yes") : tr("No"); };
	int width = 0;
	int height = 0;
	SDL_GetWindowSizeInPixels(m_window, &width, &height);
	const auto scaled = [&](int size) { return static_cast<int>(std::lround(size * settings.resolution / 100.0)); };
	std::vector<MenuItem> items = {
		// La calidad cambia de una vez los cinco de debajo.
		{tr("Quality"), {}, tr(nameQuality(qualityOf(settings))), apply([](Settings& s, int step) {
			 const Quality now = qualityOf(s);
			 const int next = now == Quality::Custom ? (step > 0 ? kQualityCount - 1 : 0) : static_cast<int>(now) + step;
			 setQuality(s, static_cast<Quality>(std::clamp(next, 0, kQualityCount - 1)));
		 })},
		{tr("Resolution"), {}, std::to_string(settings.resolution) + " %  ·  " + nameSize(scaled(width), scaled(height)), apply([](Settings& s, int step) {
			 s.resolution = stepIn(kResolutions, s.resolution, step);
		 })},
		{tr("Smooth edges"), {}, settings.smoothing == 0 ? tr("No") : std::to_string(settings.smoothing) + "×", apply([](Settings& s, int step) {
			 s.smoothing = stepIn(kSmoothings, s.smoothing, step);
		 })},
		{tr("Reflections"), {}, yesOrNo(settings.reflections), apply([](Settings& s, int) {
			 s.reflections = !s.reflections;
		 })},
		{tr("Fog"), {}, settings.fullFog ? tr("Full") : tr("Simple"), apply([](Settings& s, int) {
			 s.fullFog = !s.fullFog;
		 })},
		{tr("Glow"), {}, yesOrNo(settings.glow), apply([](Settings& s, int) {
			 s.glow = !s.glow;
		 })},
		{tr("Brightness"), {}, std::to_string(settings.brightness), apply([](Settings& s, int step) {
			 s.brightness = std::clamp(s.brightness + step, 0, 10);
		 })},
		{tr("Soft flashes"), {}, yesOrNo(settings.softFlashes), apply([](Settings& s, int) {
			 s.softFlashes = !s.softFlashes;
		 })},
		{tr("Sway when dizzy"), {}, yesOrNo(settings.dizzySway), apply([](Settings& s, int) {
			 s.dizzySway = !s.dizzySway;
		 })},
		{tr("Blood at low health"), {}, yesOrNo(settings.lowHealthBlood), apply([](Settings& s, int) {
			 s.lowHealthBlood = !s.lowHealthBlood;
		 })},
		{tr("Field of view"), {}, std::to_string(settings.fieldOfView) + "°", apply([](Settings& s, int step) {
			 s.fieldOfView = std::clamp(s.fieldOfView + 5 * step, kNarrowestView, kWidestView);
		 })},
		{tr("Screen"), {}, settings.fullscreen ? tr("Full screen") : tr("Window"), apply([](Settings& s, int) {
			 s.fullscreen = !s.fullscreen;
		 })},
	};
	if (!settings.fullscreen) {
		SDL_GetWindowSize(m_window, &width, &height);
		items.push_back({tr("Window size"), {}, nameSize(width, height), [this](int step) {
							 changeWindowSize(step);
							 save();
							 buildMenu();
						 }});
	}
	const std::vector<MenuItem> others = {
		{tr("V-Sync"), {}, yesOrNo(settings.vsync), apply([](Settings& s, int) {
			 s.vsync = !s.vsync;
		 })},
		{tr("Frame limit"), {}, settings.frameLimit == 0 ? tr("No") : std::to_string(settings.frameLimit) + " fps", apply([](Settings& s, int step) {
			 s.frameLimit = stepIn(kFrameLimits, s.frameLimit, step);
		 })},
		{tr("Show the fps"), {}, yesOrNo(settings.showFps), apply([](Settings& s, int) {
			 s.showFps = !s.showFps;
		 })},
		{tr("Back"), [this] { goBack(); }},
	};
	items.insert(items.end(), others.begin(), others.end());
	m_menu.setItems(items);
}

void App::drawGraphics() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText(tr("Graphics"), 44, middle, 28, palette::kText, Align::Center);
	const std::string advice = tr("If the game does not run smoothly, lower the quality. If it still does not, lower the resolution.");
	constexpr float kSize = 17;
	const float width = std::min(m_canvas.textWidth(advice, kSize) + 32, m_canvas.width() - 16);
	const Rect box = {middle - width / 2, 94, width, 34};
	m_canvas.fillRect(box, palette::kPanel, 10);
	m_canvas.drawTextIn(box, m_canvas.shorten(advice, kSize, width - 20), kSize, palette::kTextDim);
	m_menu.placeRows(middle, 142, 620);
	m_menu.drawRows(m_canvas);
}

void App::drawFps() {
	const std::string text = std::to_string(m_framesPerSecond) + " fps";
	const float width = m_canvas.textWidth(text, 15) + 14;
	const Rect box = {172, 78, width, 22}; // bajo el nombre del nivel, a la derecha de los poderes y las personas rescatadas
	m_canvas.fillRect(box, palette::kPanel, 6);
	m_canvas.drawTextIn(box, text, 15, palette::kText);
}

} // namespace meshmaze
