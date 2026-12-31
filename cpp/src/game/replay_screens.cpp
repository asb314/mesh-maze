// Las grabaciones, en App: guardar una partida, la lista de las guardadas y verlas.
#include "game/app.h"

#include "base/text_file.h"
#include "core/language.h"
#include "game/hud.h"
#include "view/palette.h"
#include "view/world_setup.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace meshmaze {

namespace {

constexpr double kSpeeds[] = {0.25, 0.5, 1, 2, 4, 8};
constexpr const char* kSpeedNames[] = {"× ¼", "× ½", "× 1", "× 2", "× 4", "× 8"};
constexpr int kNormalSpeed = 2;
constexpr double kLeapSeconds = 10;
// El ratón se apuntó a tirones, los de los fotogramas de entonces: la vista los suaviza en este tiempo.
constexpr double kLookSeconds = 0.03;

} // namespace

// ---------------------------------------------------------------------------------------------
// Guardar
// ---------------------------------------------------------------------------------------------

// Toda partida se va grabando; esto la guarda en un fichero, hasta donde haya llegado.
MenuItem App::recordingItem() {
	if (m_recording.isTooLong()) {
		return {.label = tr("Too long to save the recording"), .enabled = false};
	}
	const bool isSaved = m_savedSteps == m_recording.steps;
	return {isSaved ? tr("Recording saved") : tr("Save the recording"), [this] { saveRecording(); }};
}

void App::saveRecording() {
	if (m_savedSteps == m_recording.steps) {
		return;
	}
	m_recording.seconds = m_session->seconds();
	m_recording.stars = m_session->stars();
	if (!m_recordings.save(m_recording).empty()) {
		m_savedSteps = m_recording.steps;
	}
	buildMenu();
}

// ---------------------------------------------------------------------------------------------
// Ver
// ---------------------------------------------------------------------------------------------

void App::watch(const Recording& recording) {
	m_kept = std::move(m_session); // la que se acaba de jugar, si viene de ahí
	m_replay.emplace(recording);
	m_replaySpeed = kNormalSpeed;
	m_isReplayPaused = false;
	m_isReplayBroken = false;
	prepareSession(recording.blueprint, 1, 0, recording.rules);
	m_replayLook = m_session->look();
}

// Vuelve a donde estaba: a la ficha de la grabación o a la partida que acababa de terminar.
void App::leaveReplay() {
	m_replay.reset();
	if (!m_kept) {
		openScreen(Screen::OneRecording);
		return;
	}
	m_session = std::move(m_kept);
	raiseWalls(m_renderer, *m_session);
	openScreen(Screen::Won);
	m_screenTime = 10; // la animación de victoria ya se ha visto
}

void App::updateReplay(double seconds) {
	const double played = m_isReplayPaused ? 0 : seconds * kSpeeds[m_replaySpeed];
	if (updateDownfall(played)) {
		return;
	}
	m_notices.update(played, *m_session);
	m_pending += played;
	while (m_pending >= kStepSeconds && !m_isReplayBroken) {
		const Order* order = m_replay->next();
		if (!order) {
			break;
		}
		m_isReplayBroken = !obey(*order);
		m_pending -= order->kind == Order::Kind::Step ? kStepSeconds : 0;
	}
	if (m_replay->isOver() || m_isReplayBroken) {
		m_pending = 0;
	}
	playEvents(played);
	const double part = 1 - std::exp(-played / kLookSeconds);
	m_replayLook.yaw += (m_session->look().yaw - m_replayLook.yaw) * part;
	m_replayLook.pitch += (m_session->look().pitch - m_replayLook.pitch) * part;
}

// Salta a ese segundo. Para ir hacia atrás se juega otra vez desde el principio: un cuarto de hora se repite en un momento.
void App::seekReplay(double seconds) {
	if (seconds < m_replay->seconds()) {
		m_replay->restart();
		m_session = std::make_unique<Session>(m_replay->recording().blueprint, 1, m_replay->recording().rules);
		m_isReplayBroken = false;
	}
	while (m_replay->seconds() < seconds && !m_isReplayBroken) {
		const Order* order = m_replay->next();
		if (!order) {
			break;
		}
		m_isReplayBroken = !giveOrder(*m_session, *order);
	}
	m_session->takeEvents(); // lo de en medio no suena
	m_pending = 0;
	m_replayLook = m_session->look();
	m_notices = {};
	listenAnew();
	raiseWalls(m_renderer, *m_session);
}

// Las teclas de ver una grabación. Devuelve false con las demás: el mapa y la vista van como en la partida.
bool App::handleReplayKey(SDL_Scancode key) {
	switch (key) {
	case SDL_SCANCODE_ESCAPE:
	case SDL_SCANCODE_F5:
		leaveReplay();
		return true;
	case kPhotoKey:
		if (canTakePhotos()) {
			m_isReplayPaused = true;
			openPhotoMode();
		}
		return true;
	case SDL_SCANCODE_SPACE:
		if (m_replay->isOver()) {
			seekReplay(0); // otra vez
			m_isReplayPaused = false;
		} else {
			m_isReplayPaused = !m_isReplayPaused;
		}
		return true;
	case SDL_SCANCODE_LEFT:
		seekReplay(std::max(0.0, m_replay->seconds() - kLeapSeconds));
		return true;
	case SDL_SCANCODE_RIGHT:
		seekReplay(m_replay->seconds() + kLeapSeconds);
		return true;
	case SDL_SCANCODE_UP:
	case SDL_SCANCODE_DOWN:
		m_replaySpeed = std::clamp(m_replaySpeed + (key == SDL_SCANCODE_UP ? 1 : -1), 0, static_cast<int>(std::size(kSpeeds)) - 1);
		return true;
	default:
		return false;
	}
}

void App::drawReplayBar() {
	if (m_isReplayBroken) {
		drawNotice(m_canvas, tr("This recording is from another version of the game: it can't go on from here"), m_canvas.height() - 160);
	}
	const char* keys = m_replay->isOver() ? tr("{stop}: again · ← →: 10 seconds · ↑ ↓: speed · {photo}: photo · {map}: map · {pause}: exit")
										  : tr("{stop}: pause · ← →: 10 seconds · ↑ ↓: speed · {photo}: photo · {map}: map · {pause}: exit");
	const bool isStopped = m_isReplayPaused || m_isReplayBroken || m_replay->isOver();
	meshmaze::drawReplayBar(m_canvas, {m_replay->seconds(), m_replay->length(), isStopped, kSpeedNames[m_replaySpeed], nameControls(keys)});
}

// ---------------------------------------------------------------------------------------------
// La lista
// ---------------------------------------------------------------------------------------------

void App::buildRecordingsMenu() {
	std::vector<std::string> paths;
	for (const RecordingFile& file : m_recordings.files()) {
		paths.push_back(file.path);
	}
	std::vector<MenuItem> items;
	addFileCards(items, paths, m_recordings.folder(), [this](const std::string& path) {
		m_tapePath = path;
		m_tape = m_recordings.load(path);
		m_videoNews.clear();
		openScreen(Screen::OneRecording);
	});
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items, kFileColumns);
}

void App::buildOneRecordingMenu() {
	std::vector<MenuItem> items;
	if (m_tape) {
		items.push_back({tr("Watch"), [this] { watch(*m_tape); }});
		items.push_back(viewItem()); // al verla se puede cambiar, pero en el vídeo se queda la que haya
		if (VideoFile::isSupported()) {
			items.push_back({tr("Save as video"), [this] { makeVideo(); }});
		}
	}
	if (!m_videoNews.empty()) {
		items.push_back({tr("Open the folder"), [this] { openFolder(m_folders.videos); }});
	}
	items.push_back(removeItem([this] {
		m_recordings.remove(m_tapePath);
		openScreen(Screen::Recordings);
	}));
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items);
}

void App::drawRecordings() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText(tr("Recordings"), 44, middle, 40, palette::kText, Align::Center);
	drawFileCards([this](const std::string& path, const Rect& rect) {
		const RecordingFile* file = m_recordings.find(path);
		if (!file) {
			return false;
		}
		const float cardMiddle = rect.x + rect.w / 2;
		if (!file->header) {
			m_canvas.drawTextIn(rect, tr("Can't be read"), 15, palette::kRed);
			return true;
		}
		const Recording& header = *file->header;
		m_canvas.drawText(m_canvas.shorten(header.title, 18, rect.w - 20), 18, cardMiddle, rect.y + 10, palette::kText, Align::Center);
		if (header.rules.mode != PartyMode::Horde) { // en una arena no hay estrellas
			drawStars(m_canvas, header.stars, 20, cardMiddle, rect.y + 44);
		}
		m_canvas.drawText(formatTime(header.seconds, true) + " · " + header.date, 14, cardMiddle, rect.y + 82, palette::kTextDim, Align::Center);
		return true;
	});
	const char* text = m_recordings.files().empty() ? tr("There are none yet: when you finish a maze, or pause it, choose «Save the recording»")
													: tr("Each recording is a text file: to share one, copy its file into this folder");
	m_canvas.drawText(text, 17, middle, 630, palette::kTextDim, Align::Center);
}

void App::drawOneRecording() {
	const float middle = m_canvas.width() / 2;
	const RecordingFile* file = m_recordings.find(m_tapePath);
	if (m_tape) {
		m_canvas.drawText(m_canvas.shorten(m_tape->title, 44, m_canvas.width() - 60), 44, middle, 80, palette::kText, Align::Center);
		m_canvas.drawText(formatTime(m_tape->seconds, true) + " · " + m_tape->date, 19, middle, 146, palette::kTextDim, Align::Center);
		if (m_tape->rules.mode != PartyMode::Horde) {
			drawStars(m_canvas, m_tape->stars, 30, middle, 178);
		}
	} else {
		const std::string name = file && file->header ? file->header->title : m_tapePath;
		m_canvas.drawText(m_canvas.shorten(name, 30, m_canvas.width() - 60), 30, middle, 90, palette::kText, Align::Center);
		m_canvas.drawText(tr("Can't be read"), 19, middle, 192, palette::kRed, Align::Center);
	}
	m_menu.placeRows(m_canvas.width() * 0.27f, 290, 360);
	m_menu.drawRows(m_canvas);
	m_canvas.drawText(m_canvas.shorten(m_videoNews, 17, m_canvas.width() - 60), 17, middle, 670, palette::kGold, Align::Center);
}

} // namespace meshmaze
