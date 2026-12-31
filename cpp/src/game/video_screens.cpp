// Guardar una grabación como vídeo, en App. La partida se juega otra vez sola, como al verla, pero sin mirar el reloj: cada fotograma se dibuja
// en la imagen del vídeo, tarde lo que tarde. Por eso sale fluido en cualquier ordenador.
#include "game/app.h"

#include "base/text_file.h"
#include "core/language.h"
#include "game/hud.h"
#include "view/palette.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr double kFrameSeconds = 1.0 / kVideoRate;
constexpr double kShareSeconds = 0.05; // cada cuánto se enseña en la ventana por dónde va

double clockSeconds() {
	return static_cast<double>(SDL_GetTicksNS()) / 1e9;
}

// «partidas/L1M01.txt» → «L1M01»
std::string nameOf(const std::string& path) {
	const std::string name = path.substr(folderOf(path).size());
	return name.substr(0, name.rfind('.'));
}

} // namespace

void App::makeVideo() {
	SDL_CreateDirectory(m_folders.videos.c_str());
	const std::string path = findFreePath(m_folders.videos, nameOf(m_tapePath), ".mp4");
	std::unique_ptr<VideoFile> file = VideoFile::create(path, kAudioRate);
	if (!file) {
		m_videoNews = tr("The video could not be made");
		buildMenu();
		return;
	}
	watch(*m_tape);
	m_video = std::make_unique<VideoMaking>();
	m_video->path = path;
	m_video->file = std::move(file);
	// Aquí no hay prisa: con los mejores gráficos, y sin esperar a la pantalla.
	Settings& settings = m_progress.settings;
	m_video->settings = settings;
	setQuality(settings, Quality::High);
	settings.vsync = false;
	settings.frameLimit = 0;
	applyGraphics();
	m_sounds.detach();
	m_held.clear();
	captureMouse(); // se suelta: se puede seguir con otra cosa
}

// Deja de hacerlo y vuelve a la ficha de la grabación, con lo que haya que decir. Si no ha llegado al final, el fichero no vale.
void App::stopVideo(bool isFinished, const std::string& news) {
	const std::string path = m_video->path;
	m_progress.settings = m_video->settings;
	applyGraphics();
	m_sounds.attach();
	m_video.reset(); // cierra el fichero
	if (!isFinished) {
		SDL_RemovePath(path.c_str());
	}
	m_videoNews = news;
	leaveReplay();
}

// Todos los fotogramas que dé tiempo hasta que toque enseñar por dónde va.
void App::advanceVideo() {
	const double start = clockSeconds();
	bool isFine = true;
	while (isFine && m_video->tail > 0 && clockSeconds() - start < kShareSeconds) {
		isFine = addVideoFrame();
	}
	m_video->spent += clockSeconds() - start;
	if (isFine && m_video->tail > 0) {
		return; // aún queda
	}
	if (!isFine || !m_video->file->finish()) {
		stopVideo(false, tr("The video could not be saved: maybe the disk is full"));
	} else if (m_isReplayBroken) {
		stopVideo(true, tr("This recording is from another version of the game: the video stops where it can't go on"));
	} else {
		stopVideo(true, tr("Video saved: {}", nameOf(m_video->path) + ".mp4"));
	}
}

// Un fotograma: lo mismo que hace el juego en cada uno, con el tiempo que dura en el vídeo.
bool App::addVideoFrame() {
	m_time += kFrameSeconds;
	m_screenTime += kFrameSeconds;
	updateCaptions(kFrameSeconds);
	updateAmbience();
	updateSign(kFrameSeconds);
	updateWound(kFrameSeconds);
	updateReplay(kFrameSeconds);
	m_frame.band = 0;
	m_video->picture.start();
	drawGame(kVideoWidth, kVideoHeight);
	const unsigned char* picture = m_video->picture.finish();

	std::vector<float> sound(2 * kAudioRate / kVideoRate);
	m_sounds.render(sound.data(), kAudioRate / kVideoRate);
	const auto loudness = static_cast<float>(std::min(1.0, m_video->tail)); // el último segundo se va apagando
	for (float& value : sound) {
		value *= loudness;
	}
	if (m_isReplayBroken) {
		m_video->tail = 0;
	} else if (m_replay->isOver() && !m_downfall.isActive()) {
		m_video->tail -= kFrameSeconds;
	}
	return m_video->file->add(picture, sound.data());
}

// Mientras se hace, solo se puede cancelar. Al perder la ventana no se para: así se puede dejar haciéndose.
void App::handleVideoEvent(const SDL_Event& event) {
	m_gamepad.handleConnection(event);
	const bool isKey = event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_ESCAPE;
	const bool isButton = event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && (event.gbutton.button == SDL_GAMEPAD_BUTTON_EAST || event.gbutton.button == SDL_GAMEPAD_BUTTON_START);
	if (event.type == SDL_EVENT_QUIT) {
		stopVideo(false, "");
		m_isRunning = false;
	} else if (isKey || isButton) {
		stopVideo(false, "");
	}
}

// En la ventana, el último fotograma y por dónde va.
void App::drawVideo(int width, int height) {
	glViewport(0, m_frame.band, width, height);
	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT);
	const double scale = std::min(static_cast<double>(width) / kVideoWidth, static_cast<double>(height) / kVideoHeight);
	const int shownWidth = static_cast<int>(std::lround(kVideoWidth * scale));
	const int shownHeight = static_cast<int>(std::lround(kVideoHeight * scale));
	m_video->picture.show({(width - shownWidth) / 2, m_frame.band + (height - shownHeight) / 2, shownWidth, shownHeight});

	const double total = m_replay->length() + kVideoTail;
	const double done = m_replay->seconds() + kVideoTail - m_video->tail;
	const double part = std::clamp(done / total, 0.0, 1.0);
	Canvas& canvas = m_video->canvas;
	canvas.begin(width, height);
	const Rect panel = {canvas.width() / 2 - 260, Canvas::kHeight - 118, 520, 100};
	canvas.fillRect(panel, palette::kPanel, 12);
	canvas.drawText(tr("Making the video"), 20, panel.x + 24, panel.y + 14, palette::kText);
	std::string progress = std::to_string(static_cast<int>(part * 100)) + " %";
	if (part > 0 && m_video->spent > 1) { // antes no se sabe
		progress += " · " + tr("{} left", formatTime(m_video->spent * (1 / part - 1)));
	}
	canvas.drawText(progress, 18, panel.x + panel.w - 24, panel.y + 15, palette::kTextDim, Align::Right);
	const Rect track = {panel.x + 24, panel.y + 50, panel.w - 48, 8};
	canvas.fillRect(track, palette::kButton, 4);
	canvas.fillRect({track.x, track.y, track.w * static_cast<float>(part), track.h}, palette::kGold, 4);
	canvas.drawTextIn({panel.x, panel.y + 66, panel.w, 26}, nameControls(tr("{back}: cancel · You can use the computer meanwhile")), 14, palette::kTextDim);
}

} // namespace meshmaze
