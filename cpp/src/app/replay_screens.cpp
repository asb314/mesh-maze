// Las grabaciones, en App: guardar una partida, la lista de las guardadas y verlas.
#include "app/app.h"

#include "app/hud.h"
#include "app/palette.h"
#include "app/text_file.h"
#include "core/blueprint_text.h"
#include "core/language.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace meshmaze {

namespace {

constexpr double kSpeeds[] = {0.25, 0.5, 1, 2, 4, 8};
constexpr const char* kSpeedNames[] = {"× ¼", "× ½", "× 1", "× 2", "× 4", "× 8"};
constexpr int kNormalSpeed = 2;
constexpr double kLeapSeconds = 10;
constexpr double kLeastKeptSeconds = 10; // las más cortas no se quedan a medias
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
// Dejarla a medias y seguir otro día
// ---------------------------------------------------------------------------------------------

// Una partida a medias es una grabación: para seguirla se juega sola, de un tirón, hasta donde se dejó. Solo hay una.
std::string App::savedGamePath() const {
	return m_savePath.empty() ? "" : folderOf(m_savePath) + "saved-game.txt";
}

void App::readSavedGame() {
	m_savedGame = Recording::readHeader(loadText(savedGamePath(), kMaxSavedBytes).value_or(""));
}

// De qué laberinto es la partida: «campaign h41-nightmare», «daily 2026-12-26»... Lo lee readSource.
std::string App::sourceOf() const {
	switch (m_origin) {
	case Origin::Campaign:
		return "campaign " + campaignId();
	case Origin::Random:
		return "random " + m_session->blueprint().seed;
	case Origin::Daily:
		return "daily " + m_day;
	case Origin::Own:
		return "own " + levelIdOf(m_session->blueprint());
	case Origin::Test:
		break;
	}
	return "";
}

// Las muy cortas no: mirar un nivel un momento no borra la que había a medias.
bool App::canKeepSession() const {
	return m_session && !m_replay && !m_session->isFinished() && m_origin != Origin::Test && m_session->seconds() >= kLeastKeptSeconds && !m_recording.isTooLong() &&
		   !m_savePath.empty();
}

void App::keepSession() {
	if (!canKeepSession()) {
		return;
	}
	Recording kept = m_recording;
	kept.seconds = m_session->seconds();
	kept.stars = 0;
	kept.source = sourceOf();
	kept.seal(*m_session);
	saveText(savedGamePath(), kept.toText());
}

// Deja la partida apuntada al nivel de donde salió. False si no se entiende, o si ese nivel ya no está.
bool App::readSource(const std::string& source) {
	const std::size_t space = source.find(' ');
	const std::string kind = source.substr(0, space);
	const std::string name = space == std::string::npos ? "" : source.substr(space + 1);
	m_levelIndex = -1;
	if (kind == "campaign") {
		const std::vector<Level>& levels = campaignLevels();
		const auto level = std::find_if(levels.begin(), levels.end(), [&](const Level& other) { return other.id == name.substr(0, name.find('-')); });
		m_origin = Origin::Campaign;
		m_levelIndex = level == levels.end() ? -1 : static_cast<int>(level - levels.begin());
		return m_levelIndex >= 0;
	}
	if (kind == "daily") {
		m_origin = Origin::Daily;
		m_day = name;
		return true;
	}
	m_origin = kind == "own" ? Origin::Own : Origin::Random;
	return kind == "own" || kind == "random";
}

void App::resumeGame() {
	const std::optional<Recording> saved = Recording::fromText(loadText(savedGamePath(), kMaxSavedBytes).value_or(""));
	if (!saved || !readSource(saved->source)) {
		SDL_RemovePath(savedGamePath().c_str());
		openScreen(Screen::Title);
		return;
	}
	m_isMazeSaved = false;
	m_library.refresh(); // al acabar uno propio se vuelve a la lista
	startSession(saved->blueprint);
	m_session = std::make_unique<Session>(saved->blueprint); // sin los trucos de ahora, que startSession ya ha puesto
	Playback playback(*saved);
	bool isSame = true;
	while (const Order* order = isSame ? playback.next() : nullptr) {
		isSame = giveOrder(*m_session, *order);
		if (order->kind == Order::Kind::Step) {
			m_track.record(*m_session);
		}
	}
	if (!isSame) { // el juego ha cambiado desde entonces, y esas órdenes ya no llevan al mismo sitio
		startSession(saved->blueprint);
		m_notices.showCode(tr("The game has changed since you left this maze: it starts again"));
		return;
	}
	m_recording.orders = saved->orders;
	m_recording.steps = saved->steps;
	command(cheatsOrder(m_cheats)); // los de ahora, no los de entonces
	m_session->takeEvents();		// lo de en medio no suena
	listenAnew();
	showBrokenProps();
	openScreen(Screen::Paused); // para situarse antes de que se mueva nadie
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
	prepareSession(recording.blueprint);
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
	showBrokenProps();
	openScreen(Screen::Won);
	m_screenTime = 10; // la animación de victoria ya se ha visto
}

void App::updateReplay(double seconds) {
	const double played = m_isReplayPaused ? 0 : seconds * kSpeeds[m_replaySpeed];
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
		m_session = std::make_unique<Session>(m_replay->recording().blueprint);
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
	showBrokenProps();
}

// Las teclas de ver una grabación. Devuelve false con las demás: el mapa y la vista van como en la partida.
bool App::handleReplayKey(SDL_Scancode key) {
	switch (key) {
	case SDL_SCANCODE_ESCAPE:
	case SDL_SCANCODE_F5:
		leaveReplay();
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
		drawNotice(m_canvas, tr("This recording is from another version of the game: it can't go on from here"), 560);
	}
	const char* keys = m_replay->isOver() ? tr("{up}: again · ← →: 10 seconds · ↑ ↓: speed · {map}: map · {pause}: exit")
										  : tr("{up}: pause · ← →: 10 seconds · ↑ ↓: speed · {map}: map · {pause}: exit");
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
		openScreen(Screen::OneRecording);
	});
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items, kFileColumns);
}

void App::buildOneRecordingMenu() {
	std::vector<MenuItem> items;
	if (m_tape) {
		items.push_back({tr("Watch"), [this] { watch(*m_tape); }});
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
		drawStars(m_canvas, header.stars, 20, cardMiddle, rect.y + 44);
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
		drawStars(m_canvas, m_tape->stars, 30, middle, 178);
	} else {
		const std::string name = file && file->header ? file->header->title : m_tapePath;
		m_canvas.drawText(m_canvas.shorten(name, 30, m_canvas.width() - 60), 30, middle, 90, palette::kText, Align::Center);
		m_canvas.drawText(tr("Can't be read"), 19, middle, 192, palette::kRed, Align::Center);
	}
	m_menu.placeRows(m_canvas.width() * 0.27f, 290, 360);
	m_menu.drawRows(m_canvas);
}

} // namespace meshmaze
