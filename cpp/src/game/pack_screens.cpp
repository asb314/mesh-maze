// Los paquetes de «Mis niveles»: la lista de laberintos de cada uno, jugarlos en orden y hacerlos. Todo esto es de App.
#include "game/app.h"

#include "core/blueprint_text.h"
#include "core/language.h"
#include "core/letters.h"
#include "game/hud.h"
#include "view/palette.h"

#include <algorithm>
#include <bit>
#include <cmath>

namespace meshmaze {

namespace {

// En las casillas, cada laberinto del paquete va por su número: «0», «1»...
int indexOf(const std::string& key) {
	return key.empty() || !std::all_of(key.begin(), key.end(), [](char letter) { return letter >= '0' && letter <= '9'; }) ? -1 : std::stoi(key);
}

} // namespace

// ---------------------------------------------------------------------------------------------
// Jugar
// ---------------------------------------------------------------------------------------------

std::string App::describePack(const LevelPack& pack) const {
	int stars = 0;
	const std::vector<std::string> ids = mazeIdsOf(pack);
	for (std::size_t i = 0; i < ids.size(); ++i) {
		stars += std::popcount(ownRecordOf(ids[i], pack.mazes[i]).stars);
	}
	const auto count = static_cast<int>(pack.mazes.size());
	return (pack.author.empty() ? "" : tr("By {}", pack.author) + " · ") + trCount(count, "1 maze", "{} mazes") + " · ★ " + std::to_string(stars) + " / " + std::to_string(3 * count);
}

// Con el primero sin terminar elegido.
void App::openPack(const std::string& path) {
	m_packPath = path;
	const PackFile* file = m_library.packs().find(path);
	const int next = file && file->pack ? m_progress.lastOpenOf(file->mazeIds) : 0;
	m_page = next / kFilesPerPage;
	openScreen(Screen::Pack);
	if (file && file->pack) {
		m_menu.select(next % kFilesPerPage);
		buildMenu();
	}
}

void App::buildPackMenu() {
	const PackFile* file = m_library.packs().find(m_packPath);
	std::vector<MenuItem> items;
	if (file && file->pack) {
		std::vector<std::string> keys;
		for (std::size_t i = 0; i < file->pack->mazes.size(); ++i) {
			keys.push_back(std::to_string(i));
		}
		addFileCards(items, keys, m_library.folder(), [this](const std::string& key) { startPackMaze(indexOf(key)); });
		items.push_back({tr("Change the pack"), [this] { openPackMaking(m_packPath); }});
	}
	items.push_back(removeItem([this] {
		m_library.removePack(m_packPath);
		openOwnLevels();
	}));
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items, kFileColumns);
}

bool App::isPackMazeOpen(int index) const {
	const PackFile* file = m_library.packs().find(m_packPath);
	return file && (areLevelsOpen() || index <= m_progress.lastOpenOf(file->mazeIds));
}

void App::startPackMaze(int index) {
	const PackFile* file = m_library.packs().find(m_packPath);
	if (!file || !file->pack || index >= static_cast<int>(file->pack->mazes.size()) || !isPackMazeOpen(index)) {
		return;
	}
	m_origin = Origin::Own;
	m_levelIndex = -1;
	m_packIndex = index;
	startSession(atChosenSkill(file->pack->mazes[index]));
}

// El paquete del laberinto que se está jugando, o nullptr si va suelto.
const PackFile* App::packInPlay() const {
	const PackFile* file = m_origin == Origin::Own && m_packIndex >= 0 ? m_library.packs().find(m_packPath) : nullptr;
	return file && file->pack && m_packIndex < static_cast<int>(file->pack->mazes.size()) ? file : nullptr;
}

// Lo que hay que añadir al menú al terminar uno: pasar al siguiente. En el último, nada.
void App::addNextInPack(std::vector<MenuItem>& items) {
	if (const PackFile* file = packInPlay(); file && m_packIndex + 1 < static_cast<int>(file->pack->mazes.size())) {
		items.push_back({tr("Next maze"), [this] { startPackMaze(m_packIndex + 1); }});
	}
}

void App::drawPack() {
	const float middle = m_canvas.width() / 2;
	const PackFile* file = m_library.packs().find(m_packPath);
	if (!file) {
		return;
	}
	const float width = m_canvas.width() - 60;
	const std::string title = file->pack ? file->pack->title : file->path.substr(m_library.folder().size());
	m_canvas.drawText(m_canvas.shorten(title + skillSuffix(m_progress.skill), 40, width), 40, middle, 30, palette::kText, Align::Center);
	if (file->pack) {
		m_canvas.drawText(m_canvas.shorten(describePack(*file->pack), 18, width), 18, middle, 86, palette::kTextDim, Align::Center);
	} else {
		m_canvas.drawText(m_canvas.shorten(file->error, 19, width), 19, middle, 86, palette::kRed, Align::Center);
	}
	drawFileCards([&](const std::string& key, const Rect& rect) {
		const int index = indexOf(key);
		if (!file->pack || index < 0 || index >= static_cast<int>(file->pack->mazes.size())) {
			return false;
		}
		const float cardMiddle = rect.x + rect.w / 2;
		const bool isOpen = isPackMazeOpen(index);
		m_canvas.drawText(std::to_string(index + 1), 15, cardMiddle, rect.y + 8, isOpen ? palette::kGold : palette::kTextOff, Align::Center);
		const std::string name = m_canvas.shorten(file->pack->mazes[index].name, 18, rect.w - 20);
		m_canvas.drawText(name, 18, cardMiddle, rect.y + 26, isOpen ? palette::kText : palette::kTextOff, Align::Center);
		if (!isOpen) {
			m_canvas.drawText(tr("Locked"), 15, cardMiddle, rect.y + 66, palette::kTextOff, Align::Center);
			return true;
		}
		const LevelRecord record = ownRecordOf(file->mazeIds[index], file->pack->mazes[index]);
		drawStars(m_canvas, record.stars, 20, cardMiddle, rect.y + 54);
		drawMedals(m_canvas, record.medals, 8, rect.x + rect.w - 14, rect.y + 54);
		m_canvas.drawText(describeRecord(record), 14, cardMiddle, rect.y + 88, palette::kTextDim, Align::Center);
		return true;
	});
}

// ---------------------------------------------------------------------------------------------
// Hacerlos
// ---------------------------------------------------------------------------------------------

// Con la ruta vacía, uno nuevo. Se elige entre los que ya lleva y los de «Mis niveles». Si uno de los que lleva se ha cambiado después ahí, vale el de ahora.
void App::openPackMaking(const std::string& path) {
	const PackFile* file = m_library.packs().find(path);
	m_draft = {};
	m_draft.path = path;
	if (file && file->pack) {
		m_draft.title = file->pack->title;
		m_draft.author = file->pack->author;
		for (std::size_t i = 0; i < file->pack->mazes.size(); ++i) {
			const Blueprint& maze = file->pack->mazes[i];
			const auto& levels = m_library.files();
			const auto changed = std::find_if(levels.begin(), levels.end(), [&](const LevelFile& level) {
				return level.isPlayable() && level.blueprint.name == maze.name && level.blueprint.author == maze.author;
			});
			const bool isChanged = !m_library.findSame(maze) && changed != levels.end();
			const std::string id = isChanged ? changed->id : file->mazeIds[i];
			if (std::find(m_draft.chosen.begin(), m_draft.chosen.end(), id) != m_draft.chosen.end()) {
				continue; // uno repetido, en un ZIP hecho a mano: con las casillas no se puede, y se queda en uno
			}
			m_draft.choices.push_back({id, isChanged ? changed->blueprint : maze, isChanged});
			m_draft.chosen.push_back(id);
			m_draft.hasChanges = m_draft.hasChanges || isChanged;
		}
	} else {
		m_draft.title = m_progress.player.empty() ? tr("My pack") : tr("{}'s pack", m_progress.player);
		m_draft.author = m_progress.player;
		m_draft.isTitleFresh = true;
	}
	for (const LevelFile& level : m_library.files()) {
		const bool isThere = std::any_of(m_draft.choices.begin(), m_draft.choices.end(), [&](const PackDraft::Choice& choice) { return choice.id == level.id; });
		if (level.isPlayable() && !isThere) {
			m_draft.choices.push_back({level.id, level.blueprint, false});
		}
	}
	m_page = 0;
	openScreen(Screen::PackMaking);
}

void App::buildPackMakingMenu() {
	std::vector<std::string> ids;
	for (const PackDraft::Choice& choice : m_draft.choices) {
		ids.push_back(choice.id);
	}
	std::vector<MenuItem> items;
	addFileCards(items, ids, "", [this](const std::string& id) { pickForPack(id); });
	items.push_back({.label = tr("Save the pack"), .pick = [this] { savePack(); }, .enabled = !m_draft.chosen.empty()});
	items.push_back({m_isRemoving ? tr("Leave without saving") : tr("Cancel"), [this] { goBack(); }});
	m_menu.setItems(items, kFileColumns);
}

// La primera vez entra el último, y la segunda sale: para cambiar el orden se sacan y se vuelven a poner.
void App::pickForPack(const std::string& id) {
	std::vector<std::string>& chosen = m_draft.chosen;
	if (const auto place = std::find(chosen.begin(), chosen.end(), id); place != chosen.end()) {
		chosen.erase(place);
	} else if (chosen.size() < kMostPackMazes) {
		chosen.push_back(id);
	}
	m_draft.hasChanges = true;
	m_isRemoving = false;
	buildMenu();
}

// En esa pantalla, lo que se escribe es siempre el título.
void App::typePackTitle(const std::string& text) {
	const std::string typed = (m_draft.isTitleFresh ? "" : m_draft.title) + text;
	m_draft.title = cleanName(typed, kLongestPackTitle);
	if (typed.ends_with(' ') && !m_draft.title.empty() && !m_draft.title.ends_with(' ')) { // puede venir otra palabra detrás
		m_draft.title += ' ';
	}
	m_draft.isTitleFresh = false;
	m_draft.hasChanges = true;
}

void App::erasePackTitle() {
	if (m_draft.isTitleFresh) {
		m_draft.title.clear();
	}
	removeLastLetter(m_draft.title);
	m_draft.isTitleFresh = false;
	m_draft.hasChanges = true;
}

void App::savePack() {
	LevelPack pack{cleanName(m_draft.title, kLongestPackTitle), m_draft.author, {}};
	if (pack.title.empty()) {
		pack.title = tr("My pack");
	}
	for (const std::string& id : m_draft.chosen) {
		const auto choice = std::find_if(m_draft.choices.begin(), m_draft.choices.end(), [&](const PackDraft::Choice& other) { return other.id == id; });
		pack.mazes.push_back(choice->maze);
	}
	const std::string path = m_library.savePack(pack, m_draft.path);
	if (path.empty()) {
		m_draft.error = tr("The pack could not be saved: maybe the disk is full");
		return;
	}
	openPack(path);
}

void App::leavePackMaking() {
	if (m_draft.hasChanges && !m_isRemoving) {
		m_isRemoving = true; // hay que pulsarlo dos veces
		buildMenu();
		m_menu.select(static_cast<int>(m_menu.items().size()) - 1);
		return;
	}
	m_draft.path.empty() ? openOwnLevels() : openPack(m_draft.path);
}

void App::drawPackMaking() {
	const float middle = m_canvas.width() / 2;
	const Rect box = {middle - 300, 36, 600, 60};
	m_canvas.fillRect(box, palette::kButtonSelected, 9);
	m_canvas.drawTextIn(box, m_canvas.shorten(m_draft.title, 28, box.w - 40) + (std::fmod(m_time, 1.0) < 0.6 ? "|" : " "), 28, palette::kText);
	drawFileCards([this](const std::string& id, const Rect& rect) {
		const auto choice = std::find_if(m_draft.choices.begin(), m_draft.choices.end(), [&](const PackDraft::Choice& other) { return other.id == id; });
		if (choice == m_draft.choices.end()) {
			return false;
		}
		const float cardMiddle = rect.x + rect.w / 2;
		const auto place = std::find(m_draft.chosen.begin(), m_draft.chosen.end(), id);
		m_canvas.drawText(m_canvas.shorten(choice->maze.name, 18, rect.w - 20), 18, cardMiddle, rect.y + 10, palette::kText, Align::Center);
		if (choice->isChanged) {
			m_canvas.drawText(tr("With your changes"), 14, cardMiddle, rect.y + 36, palette::kGold, Align::Center);
		} else if (!choice->maze.author.empty()) {
			m_canvas.drawText(m_canvas.shorten(tr("By {}", choice->maze.author), 14, rect.w - 20), 14, cardMiddle, rect.y + 36, palette::kTextDim, Align::Center);
		}
		if (place != m_draft.chosen.end()) {
			m_canvas.drawText(std::to_string(place - m_draft.chosen.begin() + 1), 30, cardMiddle, rect.y + 62, palette::kGreen, Align::Center);
		} else {
			m_canvas.drawText(tr("Not in the pack"), 15, cardMiddle, rect.y + 72, palette::kTextOff, Align::Center);
		}
		return true;
	});
	const std::string text = !m_draft.error.empty()	  ? m_draft.error
							 : m_draft.choices.empty() ? tr("There are no finished mazes in My levels yet: make one first")
													   : tr("Type the title, and choose the mazes in the order in which they are played");
	m_canvas.drawText(text, 17, middle, 630, m_draft.error.empty() ? palette::kTextDim : palette::kRed, Align::Center);
}

} // namespace meshmaze
