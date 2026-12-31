// Las partidas guardadas, en App: guardarlas, la lista y seguirlas. Y la que se queda a medias al salir, que se guarda sola.
// Una partida guardada es una grabación: para seguirla se juega sola, de un tirón, hasta donde se dejó.
#include "game/app.h"

#include "base/text_file.h"
#include "core/blueprint_text.h"
#include "core/daily.h"
#include "core/language.h"
#include "game/hud.h"
#include "view/palette.h"
#include "view/world_setup.h"

#include <algorithm>
#include <map>
#include <tuple>

namespace meshmaze {

namespace {

constexpr int kMostSaves = 10; // en DOOM eran seis
constexpr double kLeastKeptSeconds = 10; // al salir, las más cortas no se quedan a medias

// De qué nivel de la campaña es la partida, según su Recording::source; o -1.
int levelIndexOf(const std::string& source) {
	const std::string kCampaign = "campaign ";
	if (!source.starts_with(kCampaign)) {
		return -1;
	}
	const std::string id = source.substr(kCampaign.size(), source.find('-') - kCampaign.size()); // detrás del guion va la dificultad
	const std::vector<Level>& levels = campaignLevels();
	const auto level = std::find_if(levels.begin(), levels.end(), [&](const Level& other) { return other.id == id; });
	return level == levels.end() ? -1 : static_cast<int>(level - levels.begin());
}

// Los de la campaña, con el nombre de ahora: puede haber cambiado el idioma, o el orden de los laberintos.
std::string titleOf(const Recording& header) {
	const int level = levelIndexOf(header.source);
	if (level < 0) {
		return header.title;
	}
	const std::string title = numberOf(level) + " · " + tr(campaignLevels()[level].name);
	for (const Skill skill : {Skill::Stroll, Skill::Calm, Skill::Nightmare}) {
		if (header.source == "campaign " + recordIdOf(campaignLevels()[level].id, skill)) {
			return title + " · " + nameSkill(skill);
		}
	}
	return title;
}

// La fecha se guarda como en la norma ISO 8601, con una T: 2026-12-26T15:30:12. En la lista, sin ella.
std::string showDate(std::string date) {
	std::replace(date.begin(), date.end(), 'T', ' ');
	return date;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// Guardar
// ---------------------------------------------------------------------------------------------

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
		return (packInPlay() ? "pack " : "own ") + levelIdOf(m_maze);
	case Origin::Test:
	case Origin::Arena:
	case Origin::Horde:
	case Origin::Descent:
		break;
	}
	return "";
}

bool App::canSaveGame() const {
	return m_session && !m_replay && !isInCompany() && !m_session->isFinished() && m_origin != Origin::Test && m_origin != Origin::Horde && m_origin != Origin::Descent && !m_recording.isTooLong() && !m_savePath.empty();
}

// La partida, como está ahora mismo.
Recording App::sealGame() const {
	Recording game = m_recording;
	const SDL_DateTime date = now();
	char time[16];
	SDL_snprintf(time, sizeof(time), "T%02d:%02d:%02d", date.hour, date.minute, date.second);
	game.date = nameDay(date.year, date.month, date.day) + time;
	game.seconds = m_session->seconds();
	game.stars = 0;
	game.source = sourceOf();
	game.player = m_progress.player;
	game.seal(*m_session);
	return game;
}

MenuItem App::saveItem() {
	return {.label = m_gameSteps == m_recording.steps ? tr("Game saved") : tr("Save game"), .pick = [this] { saveGame(); }, .enabled = canSaveGame()};
}

MenuItem App::loadItem() {
	return {.label = tr("Load game"), .pick = [this] { openSaves(false); }, .enabled = !m_saves.isEmpty()};
}

// Se guarda sin preguntar nada: el nombre lo pone el juego. Si ya hay diez, hay que elegir cuál se sustituye.
void App::saveGame() {
	if (m_screen != Screen::Paused && !m_replay && m_recording.isTooLong()) {
		m_notices.showNews(tr("This game is too long to save it"));
	}
	if (!canSaveGame() || m_gameSteps == m_recording.steps) {
		return;
	}
	m_saves.refresh();
	if (static_cast<int>(m_saves.files().size()) >= kMostSaves) {
		openSaves(true);
		return;
	}
	storeGame();
}

// El fichero se llama como el laberinto y la fecha: «N3L06_2026-12-26T15-30-12.txt». Windows no deja poner dos puntos.
void App::storeGame() {
	const Recording game = sealGame();
	std::string name = (m_origin == Origin::Campaign ? numberOf(m_levelIndex) : makeFileName(game.title)) + "_" + game.date;
	std::replace(name.begin(), name.end(), ':', '-');
	const bool isStored = !m_saves.save(game, name).empty();
	if (isStored) {
		m_gameSteps = m_recording.steps;
	}
	if (isMenuScreen()) {
		buildMenu();
	} else {
		m_notices.showNews(isStored ? tr("Game saved · {}", showDate(game.date)) : tr("The game can't be saved"));
	}
}

// ---------------------------------------------------------------------------------------------
// La que se queda a medias
// ---------------------------------------------------------------------------------------------

// Al salir se guarda aparte de las otras diez, y solo hay una: «Seguir tu partida», en el menú.
std::string App::savedGamePath() const {
	return m_savePath.empty() ? "" : folderOf(m_savePath) + "saved-game.txt";
}

void App::readSavedGame() {
	m_savedGame = Recording::readHeader(loadText(savedGamePath(), kMaxSavedBytes).value_or(""));
}

// Las muy cortas no: mirar un nivel un momento no borra la que había a medias.
bool App::canKeepSession() const {
	return canSaveGame() && m_session->seconds() >= kLeastKeptSeconds;
}

void App::keepSession() {
	if (canKeepSession()) {
		saveText(savedGamePath(), sealGame().toText());
	}
}

void App::resumeGame() {
	if (!resumeFrom(Recording::fromText(loadText(savedGamePath(), kMaxSavedBytes).value_or("")))) {
		SDL_RemovePath(savedGamePath().c_str());
		openScreen(Screen::Title);
	}
}

// ---------------------------------------------------------------------------------------------
// Seguir una partida
// ---------------------------------------------------------------------------------------------

// Deja la partida apuntada al nivel de donde salió. Si no se entiende, o si ese nivel ya no está, devuelve false y no toca nada.
bool App::readSource(const std::string& source) {
	const std::map<std::string, Origin> kOrigins = {
		{"campaign", Origin::Campaign}, {"random", Origin::Random}, {"daily", Origin::Daily}, {"own", Origin::Own}, {"pack", Origin::Own}
	};
	const std::size_t space = source.find(' ');
	const auto origin = kOrigins.find(source.substr(0, space));
	const int level = levelIndexOf(source);
	if (origin == kOrigins.end() || space == std::string::npos || (origin->second == Origin::Campaign && level < 0)) {
		return false;
	}
	m_origin = origin->second;
	m_levelIndex = level;
	if (m_origin == Origin::Daily) {
		m_day = source.substr(space + 1);
	}
	return true;
}

// Devuelve false, sin haber empezado nada, si no se entiende.
bool App::resumeFrom(const std::optional<Recording>& saved) {
	if (!saved || !readSource(saved->source)) {
		return false;
	}
	if (!saved->player.empty()) { // sigue quien la guardó
		m_progress.player = saved->player;
		save();
	}
	m_library.refresh(); // al acabar uno propio se vuelve a la lista
	m_packIndex = -1;
	if (saved->source.starts_with("pack ")) { // para poder seguir con los siguientes; si el paquete ya no está, vale como uno suelto
		const std::string id = saved->source.substr(5);
		const PackFile* now = m_library.packs().find(m_packPath);
		const auto placeIn = [&](const PackFile& file) { return std::find(file.mazeIds.begin(), file.mazeIds.end(), id); };
		if (const PackFile* file = now && placeIn(*now) != now->mazeIds.end() ? now : m_library.packs().findWith(id)) {
			m_packPath = file->path;
			m_packIndex = static_cast<int>(placeIn(*file) - file->mazeIds.begin());
		}
	}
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
		m_notices.showNews(tr("The game has changed since you left this maze: it starts again"));
		return true;
	}
	m_recording.orders = saved->orders;
	m_recording.steps = saved->steps;
	command(cheatsOrder(m_cheats)); // los de ahora, no los de entonces
	m_session->takeEvents();		// lo de en medio no suena
	listenAnew();
	raiseWalls(m_renderer, *m_session);
	openScreen(Screen::Paused); // para situarse antes de que se mueva nadie
	return true;
}

// ---------------------------------------------------------------------------------------------
// La lista
// ---------------------------------------------------------------------------------------------

// Por laberinto y, las de uno mismo, por fecha. Detrás, las que no son de la campaña y, al final, las que no se entienden.
std::vector<const RecordingFile*> App::listSaves() const {
	std::vector<const RecordingFile*> saves;
	for (const RecordingFile& file : m_saves.files()) {
		saves.push_back(&file);
	}
	const auto placeOf = [](const RecordingFile* file) {
		const int level = file->header ? levelIndexOf(file->header->source) : -1;
		return std::tuple(!file->header, level < 0, level, file->header ? file->header->date : "", file->path);
	};
	std::sort(saves.begin(), saves.end(), [&](const RecordingFile* a, const RecordingFile* b) { return placeOf(a) < placeOf(b); });
	return saves;
}

// Para cargar una o, si ya hay diez, para elegir la que se sustituye. Empieza en la última que se guardó o en la más antigua.
void App::openSaves(bool isReplacing) {
	m_isReplacingSave = isReplacing;
	m_saves.refresh();
	openAside(Screen::Saves);
	const std::vector<const RecordingFile*> saves = listSaves();
	const auto isOlder = [](const RecordingFile* a, const RecordingFile* b) { return (a->header ? a->header->date : "") < (b->header ? b->header->date : ""); };
	const auto chosen = isReplacing ? std::min_element(saves.begin(), saves.end(), isOlder) : std::max_element(saves.begin(), saves.end(), isOlder);
	m_menu.select(static_cast<int>(chosen - saves.begin()));
}

void App::buildSavesMenu() {
	std::vector<MenuItem> items;
	for (const RecordingFile* file : listSaves()) {
		items.push_back({file->path, [this, path = file->path] { pickSave(path); }});
	}
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items);
}

void App::pickSave(const std::string& path) {
	if (m_isReplacingSave) {
		goBack(); // a la partida o a la pausa
		storeGame();
		if (m_gameSteps == m_recording.steps) { // hasta que la nueva no está guardada no se borra la otra
			m_saves.remove(path);
		}
		return;
	}
	keepSession(); // la que se deja, por si acaso
	if (resumeFrom(m_saves.load(path))) {
		m_gameSteps = m_recording.steps;
	} else {
		m_saves.markUnreadable(path);
	}
	buildMenu();
}

// Con la tecla de borrar, dos veces.
void App::removeSave() {
	const std::vector<const RecordingFile*> saves = listSaves();
	const int chosen = m_menu.selected();
	if (m_isReplacingSave || chosen >= static_cast<int>(saves.size())) {
		return;
	}
	if (const std::string path = saves[chosen]->path; m_removingPath == path) {
		m_saves.remove(path);
		m_removingPath.clear();
		buildMenu();
	} else {
		m_removingPath = path;
	}
}

void App::drawSaves() {
	const float middle = m_canvas.width() / 2;
	const std::vector<const RecordingFile*> saves = listSaves();
	const int count = static_cast<int>(saves.size());
	m_canvas.drawText(m_isReplacingSave ? tr("Save game") : tr("Load game"), 44, middle, 34, palette::kText, Align::Center);
	const std::string subtitle = m_isReplacingSave ? tr("There are {} already: choose which one to replace", count)
								 : count == 0	   ? tr("There are none yet: when you pause a maze, choose «Save game», or press F2")
												   : tr("{} of {}", count, kMostSaves);
	m_canvas.drawText(subtitle, 19, middle, 94, palette::kTextDim, Align::Center);
	m_menu.placeRows(middle, 136, std::min(900.0f, m_canvas.width() - 40), 660);
	for (int i = 0; i <= count; ++i) {
		const MenuItem& item = m_menu.items()[i];
		const Rect& rect = item.rect;
		m_canvas.fillRect(rect, i == m_menu.selected() ? palette::kButtonSelected : palette::kButton, 9);
		if (i == count) {
			m_canvas.drawTextIn(rect, item.label, 19, palette::kText);
			continue;
		}
		const std::optional<Recording>& header = saves[i]->header;
		const bool isRemoving = i == m_menu.selected() && m_removingPath == saves[i]->path;
		const float top = rect.y + rect.h / 2 - 13;
		if (isRemoving || !header) {
			const std::string text = isRemoving ? tr("Press again to delete it") : tr("Can't be read") + (" · " + saves[i]->path.substr(m_saves.folder().size()));
			m_canvas.drawTextIn(rect, m_canvas.shorten(text, 19, rect.w - 36), 19, palette::kRed);
			continue;
		}
		m_canvas.drawText(m_canvas.shorten(titleOf(*header), 19, rect.w - 500), 19, rect.x + 18, top, palette::kText);
		m_canvas.drawText(m_canvas.shorten(header->player, 17, 150), 17, rect.x + rect.w - 460, top + 1, palette::kText);
		m_canvas.drawText(formatTime(header->seconds), 17, rect.x + rect.w - 236, top + 1, palette::kGold, Align::Right);
		m_canvas.drawText(showDate(header->date), 17, rect.x + rect.w - 18, top + 1, palette::kTextDim, Align::Right);
	}
	const char* footer = m_isReplacingSave ? tr("{select}: replace · {back}: back") : tr("{select}: load · {delete}: delete · {back}: back");
	m_canvas.drawText(nameControls(footer), 17, middle, 676, palette::kTextDim, Align::Center);
}

} // namespace meshmaze
