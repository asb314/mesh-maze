// El modo foto, en App: la partida se queda parada, la cámara sale de los ojos de quien juega y lo que se ve se guarda en un PNG, sin nada de lo
// que se escribe encima. Se abre desde la pausa o desde una grabación.
#include "base/gl.h"
#include "base/text_file.h"
#include "core/blueprint_text.h"
#include "core/language.h"
#include "game/app.h"
#include "game/hud.h"
#include "render/picture.h"
#include "view/steering.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr double kPhotoNewsSeconds = 3;
constexpr double kShutterSeconds = 0.25;

} // namespace

// En compañía la partida no se para. Y mientras alguien cae, lo que se ve es otra cosa (DownfallView).
bool App::canTakePhotos() const {
	return m_session && !isInCompany() && !m_downfall.isActive();
}

MenuItem App::photoItem() {
	MenuItem item{tr("Photo mode"), [this] { openPhotoMode(); }};
	item.enabled = canTakePhotos();
	return item;
}

void App::openPhotoMode() {
	constexpr double kReach = 1.5;
	const double reach = m_replay ? m_session->maze().longestSide() * 4.0 : kReach; // en una grabación ya se sabe cómo acaba: por donde se quiera
	m_photo.emplace(PhotoMode{.camera = {m_session->positionAt(m_pending / kStepSeconds), shownLook(), reach}});
	m_zoom = 0;
	openScreen(Screen::Photo);
}

// Vuelve a la pausa o a la grabación, que sigue parada.
void App::leavePhotoMode() {
	openScreen(m_replay ? Screen::Playing : Screen::Paused);
}

void App::updatePhotoMode(double seconds) {
	const Look turn = readKeyTurn(m_held, m_progress.settings.controls, seconds);
	look(turn.yaw, turn.pitch);
	PlayerInput input = readInput();
	input.down = isDoing(m_held, m_progress.settings.controls, Action::Down); // aquí siempre baja, aunque agacharse vaya con una pulsación
	m_photo->camera.fly(m_session->walls(), input, seconds);
	m_photo->newsLeft = std::max(0.0, m_photo->newsLeft - seconds);
	m_photo->flashLeft = std::max(0.0, m_photo->flashLeft - seconds);
}

// Con las teclas de la partida. Moverse, subir y bajar duran lo que se tenga pulsado: ver readInput.
void App::pressInPhotoMode(Action action) {
	if (action == Action::Fire) {
		m_photo->isAsked = true;
	} else if (action == Action::Hint) {
		m_photo->hasHelp = !m_photo->hasHelp;
	} else if (action == Action::Map) {
		openFolder(m_folders.photos);
	}
}

// Justo después de dibujar el laberinto, y antes que lo de encima.
void App::savePhoto(int width, int height) {
	Picture picture{width, height, {}};
	picture.pixels.resize(4 * static_cast<std::size_t>(width) * height);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, m_frame.band, width, height, GL_RGBA, GL_UNSIGNED_BYTE, picture.pixels.data());
	for (int y = 0; y < height / 2; ++y) { // OpenGL da las filas de abajo arriba
		std::swap_ranges(picture.at(0, y), picture.at(0, y) + 4 * static_cast<std::size_t>(width), picture.at(0, height - 1 - y));
	}
	SDL_CreateDirectory(m_folders.photos.c_str());
	const std::string path = findFreePath(m_folders.photos, makeFileName(sessionTitle()) + "-" + today(), ".png");
	const bool isSaved = saveBytes(path, writePng(picture));
	m_photo->isAsked = false;
	m_photo->news = isSaved ? tr("Photo saved: {}", path.substr(m_folders.photos.size())) : std::string(tr("The photo could not be saved"));
	m_photo->newsLeft = kPhotoNewsSeconds;
	m_photo->flashLeft = isSaved ? kShutterSeconds : 0;
	m_sounds.play(isSaved ? Sound::MenuPick : Sound::Locked);
}

void App::drawPhotoMode() {
	const auto flash = static_cast<float>(m_photo->flashLeft / kShutterSeconds) * (m_progress.settings.softFlashes ? 0.15f : 0.7f);
	m_canvas.fillRect({0, 0, m_canvas.width(), m_canvas.height()}, {1, 1, 1, flash});
	if (m_photo->hasHelp) {
		const char* zoom = m_usesGamepad ? tr("D-pad: closer or further") : tr("Wheel: closer or further");
		drawNotice(m_canvas, nameControls(tr("{fire}: take the photo · {hint}: hide this · {map}: open the folder · {pause}: back")), m_canvas.height() - 100);
		drawNotice(m_canvas, nameControls(tr("{move}: move · {up} / {down}: up and down")) + " · " + zoom, m_canvas.height() - 56);
	}
	if (m_photo->newsLeft > 0) {
		drawNotice(m_canvas, m_photo->news, 40, static_cast<float>(std::min(1.0, m_photo->newsLeft / 0.3)));
	}
}

} // namespace meshmaze
