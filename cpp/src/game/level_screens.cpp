// «Mis niveles»: la lista, la ficha de cada uno, y pasárselos a otras personas. Todo esto es de App.
#include "game/app.h"

#include "base/text_file.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/language.h"
#include "core/letters.h"
#include "core/level_code.h"
#include "game/hud.h"
#include "view/palette.h"

#include <algorithm>
#include <stdexcept>

namespace meshmaze {

namespace {

// De quién es un nivel y qué trae, en una línea.
std::string describeLevel(const Blueprint& blueprint) {
	const Cell& size = blueprint.layout.size;
	std::string text = blueprint.author.empty() ? "" : tr("By {}", blueprint.author) + " · ";
	text += std::to_string(size[0]) + " × " + std::to_string(size[2]);
	text += " · " + trCount(size[1], "1 floor", "{} floors");
	text += std::string(" · ") + (blueprint.gravity ? tr("with gravity") : tr("flying"));
	if (const std::string guards = describeGuards(blueprint); !guards.empty()) {
		text += " · " + guards;
	}
	const auto doors = std::count_if(blueprint.locks.begin(), blueprint.locks.end(), [](const LockPlan& lock) { return lock.hasDoor(); });
	if (doors > 0) {
		text += " · " + trCount(doors, "1 door", "{} doors");
	}
	if (const std::size_t people = blueprint.survivorCells().size(); people > 0) {
		text += " · " + trCount(static_cast<long long>(people), "1 person to rescue", "{} people to rescue");
	}
	if (const auto cameras = std::count_if(blueprint.items.begin(), blueprint.items.end(), [](const ItemPlan& item) { return item.kind == ItemKind::Camera; }); cameras > 0) {
		text += " · " + trCount(cameras, "1 camera", "{} cameras");
	}
	if (blueprint.hasGas()) {
		text += std::string(" · ") + tr("toxic gas");
	}
	if (blueprint.hasWeapons()) {
		text += std::string(" · ") + tr("weapons");
	}
	return text;
}

} // namespace

void App::openOwnLevels() {
	m_library.refresh();
	m_page = 0;
	openScreen(Screen::OwnLevels);
}

// Primero van los paquetes.
void App::buildOwnLevelsMenu() {
	std::vector<std::string> paths;
	for (const PackFile& file : m_library.packs().files()) {
		paths.push_back(file.path);
	}
	for (const LevelFile& file : m_library.files()) {
		paths.push_back(file.path);
	}
	std::vector<MenuItem> items = {
		{tr("New level"), [this] { createLevel(); }},
		{tr("Paste a level"), [this] { pasteLevel(); }},
		{tr("New pack"), [this] { openPackMaking(""); }},
	};
	addFileCards(items, paths, m_library.folder(), [this](const std::string& path) { m_library.packs().find(path) ? openPack(path) : openOwnLevel(path); });
	// Sin hacer: está a la vista, pero apagada, para no olvidarla. La idea está en el README, en «My levels».
	// Va la última porque las flechas no pasan por encima de una casilla apagada.
	items.push_back({.label = tr("Web gallery"), .value = tr("Later on"), .enabled = false});
	m_menu.setItems(items, kFileColumns);
}

void App::openOwnLevel(const std::string& path) {
	m_ownPath = path;
	openScreen(Screen::OwnLevel);
}

void App::buildOwnLevelMenu() {
	const LevelFile* file = m_library.find(m_ownPath);
	std::vector<MenuItem> items;
	if (file && file->isPlayable()) {
		items.push_back({tr("Play"), [this] { startOwnLevel(); }});
	}
	if (file && file->isReadable) {
		items.push_back({tr("Edit"), [this] { openEditor(m_library.find(m_ownPath)->blueprint, m_ownPath); }});
		items.push_back({tr("Duplicate"), [this] {
							 Blueprint copy = m_library.find(m_ownPath)->blueprint;
							 copy.name = tr("{} (copy)", copy.name);
							 const std::string path = m_library.save(copy);
							 openOwnLevel(path.empty() ? m_ownPath : path);
						 }});
		items.push_back({m_isCopied ? tr("Copied: paste it in a message") : tr("Copy as text"), [this] { copyLevel(); }});
	}
	items.push_back(removeItem([this] {
		m_library.remove(m_ownPath);
		openScreen(Screen::OwnLevels);
	}));
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items);
}

namespace {

Blueprint createNewLevel() {
	Blueprint blueprint = createEmptyBlueprint({6, 3, 6});
	blueprint.name = tr("New level");
	blueprint.seed = std::to_string(SDL_rand(1'000'000)); // cada nivel, con sus grietas y lámparas
	return blueprint;
}

} // namespace

void App::createLevel() {
	openEditor(createNewLevel(), "");
}

void App::startInEditor(const std::string& path) {
	if (path.empty()) {
		createLevel();
		return;
	}
	std::string error;
	std::optional<Blueprint> blueprint;
	if (!SDL_GetPathInfo(path.c_str(), nullptr)) {
		blueprint = createNewLevel();
		if (m_library.save(*blueprint, path).empty()) {
			throw std::runtime_error(path + "\n" + tr("It could not be saved"));
		}
	} else if (const std::optional<std::string> text = loadText(path, kLongestLevelText)) {
		blueprint = readBlueprint(*text, error);
	} else {
		error = tr("This file can't be read, or is too big");
	}
	if (!blueprint) {
		throw std::runtime_error(path + "\n" + error);
	}
	m_isFileEdited = true;
	openEditor(*blueprint, path);
}

void App::buildEditorExitMenu() {
	m_menu.setItems({
		{tr("Save and close"), [this] {
			 if (saveEditor()) {
				 closeEditor();
			 } else {
				 goBack();
			 }
		 }},
		{tr("Close without saving"), [this] { closeEditor(); }},
		{tr("Keep editing"), [this] { goBack(); }},
	});
}

// ¿Se puede guardar en «Mis niveles» el laberinto que se está jugando? Los del azar, los de un paquete y, en compañía, los que ha puesto otra persona.
bool App::canKeepMaze() const {
	const bool isFromAnother = m_origin == Origin::Own && isInCompany() && !m_company->isHost();
	return m_origin == Origin::Random || m_origin == Origin::Daily || isFromAnother || packInPlay();
}

MenuItem App::keepItem() {
	return {m_library.findSame(m_session->blueprint()) ? tr("Saved to My levels") : tr("Save to My levels"), [this] { keepMaze(); }};
}

void App::keepMaze() {
	Blueprint blueprint = m_session->blueprint();
	if (m_library.findSame(blueprint)) {
		return;
	}
	if (m_origin != Origin::Own) { // los del azar no tienen nombre: solo lo difíciles que son
		blueprint.name = m_origin == Origin::Daily ? std::string(tr("Maze of the day")) + " " + m_day : tr("Maze {}", blueprint.seed);
	}
	m_library.save(blueprint);
	buildMenu();
}

// ---------------------------------------------------------------------------------------------
// Pasárselos a otras personas
// ---------------------------------------------------------------------------------------------

// Un guion no toca el portapapeles de quien esté usando el ordenador: tiene el suyo. Su ventana no se ve.
bool App::hasOwnClipboard() const {
	return (SDL_GetWindowFlags(m_window) & SDL_WINDOW_HIDDEN) != 0;
}

void App::copyLevel() {
	const LevelFile* file = m_library.find(m_ownPath);
	if (!file || !file->isReadable) {
		return;
	}
	const std::string code = writeLevelCode(file->blueprint);
	if (hasOwnClipboard()) {
		m_clipboard = code;
	} else if (!SDL_SetClipboardText(code.c_str())) {
		SDL_Log("Cannot copy the level: %s", SDL_GetError());
		return;
	}
	m_isCopied = true;
	buildMenu();
}

void App::pasteLevel() {
	if (hasOwnClipboard()) {
		receiveLevel(m_clipboard);
		return;
	}
	char* text = SDL_GetClipboardText();
	receiveLevel(text ? std::string(text) : "");
	SDL_free(text);
}

// ¿Se puede dejar ahora lo que se esté haciendo para mirar un nivel que llega? A media partida, con el editor abierto o haciendo un paquete, no.
bool App::canReceiveLevels() const {
	return !m_session && !m_editor && isMenuScreen() && m_screen != Screen::PackMaking && (!m_company || (isTogether() && m_company->isHost()));
}

void App::receiveFile(const std::string& path) {
	if (canReceiveLevels()) {
		const std::string file = path.substr(folderOf(path).size());
		const std::optional<std::string> bytes = loadText(path, kLargestPack);
		bytes && isPack(*bytes) ? receivePack(*bytes, file) : receiveLevel(loadText(path, kLongestLevelText), file);
	}
}

// Un nivel que llega de fuera. Se enseña, y quien juega decide si se lo queda. Si llegan varios, van de uno en uno.
void App::receiveLevel(const std::optional<std::string>& text, const std::string& file) {
	ReceivedLevel level;
	level.file = file;
	if (!text) {
		level.error = tr("This file can't be read, or is too big");
	} else if ((level.blueprint = readLevelCode(*text, level.error))) {
		level.error = findProblem(*level.blueprint);
		if (level.blueprint->name.empty()) {
			level.blueprint->name = tr("New level");
		}
	}
	showReceived(level);
}

// Lo mismo, con un paquete entero.
void App::receivePack(const std::string& bytes, const std::string& file) {
	ReceivedLevel level;
	level.file = file;
	level.pack = readPack(bytes, level.error);
	if (level.pack && level.pack->title.empty()) {
		level.pack->title = cleanName(file.substr(0, file.rfind('.')), kLongestPackTitle);
	}
	showReceived(level);
}

void App::showReceived(const ReceivedLevel& level) {
	if (m_screen != Screen::Received) {
		m_received.clear();
		m_receivedFrom = m_screen;
		m_receivedOption = m_menu.selected();
	}
	m_received.push_back(level);
	if (m_received.size() == 1) {
		openScreen(Screen::Received);
	}
}

void App::buildReceivedMenu() {
	ReceivedLevel& level = m_received.front();
	level.isSaved = level.pack ? m_library.packs().findSame(*level.pack) != nullptr : level.blueprint && m_library.findSame(*level.blueprint);
	if (!level.blueprint && !level.pack) {
		m_menu.setItems({{tr("Back"), [this] { goBack(); }}});
		return;
	}
	if (level.isSaved && m_receivedFrom == Screen::Exchange) { // con la partida esperando no se va a mirar otra cosa
		m_menu.setItems({{tr("Back"), [this] { goBack(); }}});
		return;
	}
	m_menu.setItems({
		{level.isSaved ? tr("Open it in My levels") : tr("Save to My levels"), [this] { keepReceived(); }},
		{tr("Cancel"), [this] { goBack(); }},
	});
}

void App::keepReceived() {
	ReceivedLevel& level = m_received.front();
	std::string path;
	if (level.pack) {
		const PackFile* same = m_library.packs().findSame(*level.pack);
		path = same ? same->path : m_library.savePack(*level.pack);
	} else {
		const LevelFile* same = m_library.findSame(*level.blueprint);
		path = same ? same->path : m_library.save(*level.blueprint);
	}
	if (path.empty()) {
		level.error = tr("The level could not be saved: maybe the disk is full");
		return;
	}
	leaveReceived(path);
}

// Pasa al siguiente o, si era el último, abre la ficha del que se ha guardado. Si no se ha guardado, o se están intercambiando, vuelve a
// donde se estaba.
void App::leaveReceived(const std::string& savedPath) {
	m_received.erase(m_received.begin());
	if (!m_received.empty()) {
		openScreen(Screen::Received);
	} else if (savedPath.empty() || m_receivedFrom == Screen::Exchange) {
		openScreen(m_receivedFrom);
		m_menu.select(std::min(m_receivedOption, static_cast<int>(m_menu.items().size()) - 1));
	} else {
		m_library.packs().find(savedPath) ? openPack(savedPath) : openOwnLevel(savedPath);
	}
}

// ---------------------------------------------------------------------------------------------
// Dibujo
// ---------------------------------------------------------------------------------------------

void App::drawOwnLevels() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText(tr("My levels"), 44, middle, 40, palette::kText, Align::Center);
	drawFileCards([this](const std::string& path, const Rect& rect) {
		if (const PackFile* file = m_library.packs().find(path)) {
			drawPackCard(*file, rect);
			return true;
		}
		const LevelFile* file = m_library.find(path);
		if (!file) {
			return false;
		}
		const float cardMiddle = rect.x + rect.w / 2;
		const std::string name = m_canvas.shorten(file->blueprint.name, 18, rect.w - 20);
		m_canvas.drawText(name, 18, cardMiddle, rect.y + 10, palette::kText, Align::Center);
		if (!file->isPlayable()) {
			m_canvas.drawText(file->isReadable ? tr("Incomplete") : tr("Can't be read"), 15, cardMiddle, rect.y + 56, palette::kRed, Align::Center);
			return true;
		}
		const LevelRecord record = m_progress.recordOf(file->id);
		drawStars(m_canvas, record.stars, 20, cardMiddle, rect.y + 44);
		drawMedals(m_canvas, record.medals, 8, rect.x + rect.w - 14, rect.y + 44);
		m_canvas.drawText(describeRecord(record), 14, cardMiddle, rect.y + 82, palette::kTextDim, Align::Center);
		return true;
	});
	const char* text = tr("To add a level that someone has sent you, paste its text or drop its file here");
	m_canvas.drawText(text, 17, middle, 630, palette::kTextDim, Align::Center);
}

// Con otra detrás, como un montón, para que no parezca un nivel.
void App::drawPackCard(const PackFile& file, const Rect& rect) {
	const float middle = rect.x + rect.w / 2;
	m_canvas.fillRect({rect.x + 14, rect.y + 4, rect.w - 28, 3}, palette::kGold, 1.5f);
	const std::string title = file.pack ? file.pack->title : file.path.substr(m_library.folder().size());
	m_canvas.drawText(m_canvas.shorten(title, 18, rect.w - 20), 18, middle, rect.y + 12, palette::kText, Align::Center);
	if (!file.pack) {
		m_canvas.drawText(tr("Can't be read"), 15, middle, rect.y + 56, palette::kRed, Align::Center);
		return;
	}
	const auto count = static_cast<int>(file.pack->mazes.size());
	m_canvas.drawText(tr("Pack"), 14, middle, rect.y + 38, palette::kGold, Align::Center);
	m_canvas.drawText(trCount(count, "1 maze", "{} mazes"), 15, middle, rect.y + 60, palette::kTextDim, Align::Center);
	const auto done = std::count_if(file.mazeIds.begin(), file.mazeIds.end(), [&](const std::string& id) { return m_progress.recordOf(id).stars != 0; });
	m_canvas.drawText(tr("{} finished", done), 14, middle, rect.y + 82, palette::kTextDim, Align::Center);
}

void App::drawOwnLevel() {
	const float middle = m_canvas.width() / 2;
	const LevelFile* file = m_library.find(m_ownPath);
	if (!file) {
		return;
	}
	const float width = m_canvas.width() - 60;
	m_canvas.drawText(m_canvas.shorten(file->blueprint.name, 44, width), 44, middle, 80, palette::kText, Align::Center);
	if (file->isReadable) {
		m_canvas.drawText(m_canvas.shorten(describeLevel(file->blueprint), 19, width), 19, middle, 146, palette::kTextDim, Align::Center);
	}
	if (file->isPlayable()) {
		const LevelRecord record = m_progress.recordOf(file->id);
		drawStars(m_canvas, record.stars, 30, middle, 178);
		const std::string best = record.bestSeconds > 0 ? tr("Best time: {}", describeRecord(record)) : describeRecord(record);
		m_canvas.drawText(best, 17, middle, 226, palette::kTextDim, Align::Center);
	} else {
		m_canvas.drawText(m_canvas.shorten(file->error, 19, width), 19, middle, 192, palette::kRed, Align::Center);
	}
	m_menu.placeRows(m_canvas.width() * 0.27f, 290, 360);
	m_menu.drawRows(m_canvas);
}

void App::drawReceived() {
	const float middle = m_canvas.width() / 2;
	const float width = m_canvas.width() - 60;
	const auto& [blueprint, pack, error, file, isSaved] = m_received.front();
	const std::string name = blueprint ? blueprint->name : pack ? pack->title : file.empty() ? tr("The level can't be opened") : tr("{} can't be opened", file);
	m_canvas.drawText(m_canvas.shorten(name, 44, width), 44, middle, 80, palette::kText, Align::Center);
	if (blueprint) {
		m_canvas.drawText(m_canvas.shorten(describeLevel(*blueprint), 19, width), 19, middle, 146, palette::kTextDim, Align::Center);
	} else if (pack) {
		m_canvas.drawText(m_canvas.shorten(describePack(*pack), 19, width), 19, middle, 146, palette::kTextDim, Align::Center);
	}
	const std::string news = !error.empty() ? error
							 : pack			? isSaved ? tr("You already have this pack") : tr("It is fine: all its mazes can be played from start to finish")
							 : isSaved		? tr("You already have this level")
											: tr("It is fine: it can be played from start to finish");
	m_canvas.drawText(m_canvas.shorten(news, 19, width), 19, middle, 184, !error.empty() ? palette::kRed : palette::kGreen, Align::Center);
	if (const std::size_t others = m_received.size() - 1; others > 0) {
		m_canvas.drawText(trCount(static_cast<long long>(others), "And 1 more level", "And {} more levels"), 17, middle, 222, palette::kTextDim, Align::Center);
	}
	m_menu.placeRows(blueprint || pack ? m_canvas.width() * 0.27f : middle, 290, 360);
	m_menu.drawRows(m_canvas);
}

} // namespace meshmaze
