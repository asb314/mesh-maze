// Los nombres y las puntuaciones, en App: escribir el nombre al acabar un laberinto, y ver las tablas.
#include "game/app.h"

#include "base/text_file.h"
#include "core/blueprint_text.h"
#include "core/language.h"
#include "core/letters.h"
#include "game/hud.h"
#include "view/palette.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr float kScoreRow = 40;
constexpr const char* kNoName = "AAA"; // como en las recreativas, si no se escribe nada
constexpr double kTypeSeconds = 0.4;   // antes no se puede escribir
constexpr double kLongestHold = 3;	   // ni, hasta que pase esto, con una tecla de la partida todavía pulsada

} // namespace

// ---------------------------------------------------------------------------------------------
// El nombre
// ---------------------------------------------------------------------------------------------

std::string App::scoresPath() const {
	return m_savePath.empty() ? "" : folderOf(m_savePath) + "scores.txt";
}

// En qué tabla va la partida. En ninguna si es al azar, que no se repite, o una prueba.
std::string App::scoreMaze() const {
	switch (m_origin) {
	case Origin::Campaign:
		return campaignLevels()[m_levelIndex].id;
	case Origin::Daily:
		return dailyMaze(m_day);
	case Origin::Own:
		return levelIdOf(m_maze);
	case Origin::Horde:
		return hordeTable();
	case Origin::Descent:
		return kDescentTable;
	case Origin::Random:
	case Origin::Test:
	case Origin::Arena:
		break;
	}
	return "";
}

// Al acabar: si la puntuación entra en la tabla, antes de nada se pide el nombre.
void App::openResult() {
	m_newScore.reset();
	if (const std::string maze = scoreMaze(); !maze.empty() && !m_session->hasCheated()) {
		const Score score = {m_progress.player, pointsOf(*m_session, challengesHere() & m_session->medals()), m_session->seconds() + (m_session->isDescent() ? m_session->rules().kit->seconds : 0), m_session->blueprint().skill, today()};
		if (score.points > 0 && m_scores.placeOf(maze, score) >= 0) {
			m_newScore = score;
		}
	}
	openScreen(m_newScore ? Screen::PlayerName : Screen::Won);
}

void App::startTyping() {
	m_typedName = m_progress.player.empty() ? kNoName : m_progress.player;
	m_typedAddress = m_progress.partnerAddress;
	m_isNameFresh = true;
	m_canType = false;
}

// Al llegar a la salida aún se están pulsando las teclas de andar, que son letras: hasta que se sueltan no se escribe.
void App::updateTyping() {
	m_canType = m_canType || (m_screenTime > kTypeSeconds && m_held.empty()) || m_screenTime > kLongestHold;
}

void App::typeName(const std::string& text) {
	if (m_screen == Screen::Address && m_canType) {
		typeAddress(text);
		return;
	}
	if (m_screen == Screen::PackMaking) {
		typePackTitle(text);
		return;
	}
	if (m_screen != Screen::PlayerName || !m_canType) {
		return;
	}
	const std::string typed = (m_isNameFresh ? "" : m_typedName) + text; // lo primero que se escribe sustituye al de antes
	m_typedName = cleanName(typed);
	if (typed.ends_with(' ') && !m_typedName.empty()) { // puede venir otra palabra detrás
		m_typedName += ' ';
	}
	m_isNameFresh = false;
}

// Las teclas de escribir el nombre. Devuelve false con las de aceptar y volver, que son las de cualquier menú.
bool App::handleNameKey(SDL_Scancode key) {
	if (!m_canType) {
		return true;
	}
	if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER || key == SDL_SCANCODE_ESCAPE) {
		return false;
	}
	if (key == SDL_SCANCODE_BACKSPACE) {
		if (m_isNameFresh) {
			m_typedName.clear();
		}
		removeLastLetter(m_typedName);
		m_isNameFresh = false;
	} else if (key == SDL_SCANCODE_UP || key == SDL_SCANCODE_DOWN) { // los que ya hay: también sirve con el mando
		const std::vector<std::string> names = m_scores.players();
		if (!names.empty()) {
			const auto count = static_cast<int>(names.size());
			const auto place = static_cast<int>(std::find(names.begin(), names.end(), m_typedName) - names.begin());
			const int step = key == SDL_SCANCODE_DOWN ? 1 : -1;
			m_typedName = names[place == count ? (step > 0 ? 0 : count - 1) : (place + step + count) % count];
			m_isNameFresh = true;
			m_sounds.play(Sound::MenuMove);
		}
	}
	return true;
}

void App::acceptName() {
	const std::string name = cleanName(m_typedName);
	m_progress.player = name.empty() ? kNoName : name;
	save();
	if (!m_newScore) {
		openScreen(m_optionsFrom);
		return;
	}
	m_newScore->player = m_progress.player;
	m_scores.add(scoreMaze(), *m_newScore);
	m_newScore.reset();
	if (!m_savePath.empty()) {
		saveText(scoresPath(), m_scores.toText());
	}
	openScreen(Screen::Won);
}

void App::buildNameMenu() {
	m_menu.setItems({
		{tr("Save"), [this] { acceptName(); }},
		{m_newScore ? tr("Don't save") : tr("Back"), [this] { goBack(); }},
	});
}

void App::drawName() {
	const float middle = m_canvas.width() / 2;
	const std::string caret = std::fmod(m_time, 1.0) < 0.6 ? "|" : " ";
	if (m_newScore) {
		// La tabla tal como quedaría, con el nombre que se está escribiendo en su sitio.
		const std::string maze = scoreMaze();
		ScoreTable table = m_scores;
		const int place = table.placeOf(maze, *m_newScore);
		table.add(maze, *m_newScore);
		std::vector<Score> scores = table.scoresOf(maze);
		scores[place].player = m_typedName + caret;
		m_canvas.drawText(place == 0 ? tr("The best score!") : tr("You are number {}!", place + 1), 38, middle, 26, palette::kGold, Align::Center);
		m_canvas.drawText(titleWithSkill() + " · " + tr("{} points", m_newScore->points), 19, middle, 80, palette::kText, Align::Center);
		drawScoreRows(scores, place, 122);
	} else {
		m_canvas.drawText(tr("Who is playing?"), 44, middle, 120, palette::kText, Align::Center);
		m_canvas.drawText(tr("Your name goes with your saved games and your scores"), 19, middle, 184, palette::kTextDim, Align::Center);
		const Rect box = {middle - 180, 280, 360, 64};
		m_canvas.fillRect(box, palette::kButtonSelected, 9);
		m_canvas.drawTextIn(box, m_typedName + caret, 28, palette::kText);
	}
	const Rect left = {middle - 245, 570, 240, 46};
	m_menu.place(0, left);
	m_menu.place(1, {middle + 5, left.y, left.w, left.h});
	m_menu.drawRows(m_canvas);
	const char* keys = m_scores.players().empty() ? tr("Type your name · {select}: save · {back}: back") : tr("Type your name · ↑ ↓: the ones already there · {select}: save · {back}: back");
	m_canvas.drawText(nameControls(keys), 17, middle, 650, palette::kTextDim, Align::Center);
}

// ---------------------------------------------------------------------------------------------
// Las tablas
// ---------------------------------------------------------------------------------------------

// Las que se pueden ver: la de todos juntos, vacía, y las de los laberintos que tienen alguna puntuación.
std::vector<std::string> App::listScoreMazes() const {
	std::vector<std::string> mazes = {""};
	const auto add = [&](const std::string& maze) {
		if (!m_scores.scoresOf(maze).empty() && std::find(mazes.begin(), mazes.end(), maze) == mazes.end()) {
			mazes.push_back(maze);
		}
	};
	for (const Level& level : campaignLevels()) {
		add(level.id);
	}
	for (const PackFile& file : m_library.packs().files()) {
		if (file.isExtra) {
			std::for_each(file.mazeIds.begin(), file.mazeIds.end(), add);
		}
	}
	add(dailyMaze(today()));
	add(kDescentTable);
	for (const auto& [table, name] : listHordeTables()) {
		add(table);
	}
	if (m_session) {
		add(scoreMaze()); // la de uno propio, si se viene de acabarlo
	}
	return mazes;
}

std::string App::nameScoreMaze(const std::string& maze) const {
	const std::vector<Level>& levels = campaignLevels();
	const auto level = std::find_if(levels.begin(), levels.end(), [&](const Level& other) { return other.id == maze; });
	if (level != levels.end()) {
		return numberOf(static_cast<int>(level - levels.begin())) + " · " + tr(level->name);
	}
	if (maze.empty()) {
		return tr("All");
	}
	if (maze == kDescentTable) {
		return tr("Descent");
	}
	for (const auto& [table, name] : listHordeTables()) {
		if (table == maze) {
			return name;
		}
	}
	if (const PackFile* file = m_library.packs().findWith(maze); file && file->isExtra) {
		return file->nameMaze(std::find(file->mazeIds.begin(), file->mazeIds.end(), maze) - file->mazeIds.begin());
	}
	const bool isOwn = m_session && (m_origin == Origin::Own || m_origin == Origin::Horde) && maze == scoreMaze();
	return isOwn ? m_session->blueprint().name : tr("Maze of the day");
}

void App::openScores(const std::string& maze) {
	m_scoreMaze = maze;
	openAside(Screen::Scores);
}

void App::buildScoresMenu() {
	m_menu.setItems({
		{tr("Maze"), {}, m_canvas.shorten(nameScoreMaze(m_scoreMaze), 20, 280), [this](int step) {
			 const std::vector<std::string> mazes = listScoreMazes();
			 const auto count = static_cast<int>(mazes.size());
			 const auto place = static_cast<int>(std::find(mazes.begin(), mazes.end(), m_scoreMaze) - mazes.begin());
			 m_scoreMaze = mazes[(place + step + count) % count];
			 buildMenu();
		 }},
		{tr("Back"), [this] { goBack(); }},
	});
}

void App::drawScores() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText(tr("Best scores"), 44, middle, 30, palette::kText, Align::Center);
	m_menu.place(0, {middle - 380, 100, 760, 46});
	m_menu.place(1, {middle - 120, 596, 240, 46});
	m_menu.drawRows(m_canvas);
	constexpr float kTop = 164;
	if (!m_scoreMaze.empty()) {
		drawScoreRows(m_scores.scoresOf(m_scoreMaze), -1, kTop);
	} else {
		const std::vector<ScoreTable::Total> totals = m_scores.totals();
		for (int i = 0; i < std::min<int>(kMostScores, static_cast<int>(totals.size())); ++i) {
			const Rect rect = {middle - 380, kTop + kScoreRow * static_cast<float>(i), 760, kScoreRow - 5};
			m_canvas.fillRect(rect, palette::kPanel, 7);
			m_canvas.drawText(std::to_string(i + 1), 19, rect.x + 38, rect.y + 5, palette::kTextDim, Align::Right);
			m_canvas.drawText(totals[i].player, 19, rect.x + 62, rect.y + 5, palette::kText);
			m_canvas.drawText(std::to_string(totals[i].points), 19, rect.x + 480, rect.y + 5, palette::kGold, Align::Right);
			m_canvas.drawText(trCount(totals[i].mazes, "1 maze", "{} mazes"), 17, rect.x + rect.w - 18, rect.y + 6, palette::kTextDim, Align::Right);
		}
		const char* note = totals.empty() ? tr("There are none yet: finish a maze of the game") : tr("The best score of each maze, added up");
		m_canvas.drawText(note, 17, middle, 664, palette::kTextDim, Align::Center);
	}
}

// Una tabla, con esa fila marcada; -1, ninguna.
void App::drawScoreRows(const std::vector<Score>& scores, int marked, float top) {
	for (int i = 0; i < static_cast<int>(scores.size()); ++i) {
		const Score& score = scores[i];
		const Rect rect = {m_canvas.width() / 2 - 380, top + kScoreRow * static_cast<float>(i), 760, kScoreRow - 5};
		const float line = rect.y + 5;
		m_canvas.fillRect(rect, i == marked ? palette::kButtonSelected : palette::kPanel, 7);
		m_canvas.drawText(std::to_string(i + 1), 19, rect.x + 38, line, palette::kTextDim, Align::Right);
		m_canvas.drawText(score.player, 19, rect.x + 62, line, palette::kText);
		if (score.skill != Skill::Normal) {
			m_canvas.drawText(nameSkill(score.skill), 16, rect.x + 290, line + 2, palette::kTextDim);
		}
		m_canvas.drawText(std::to_string(score.points), 19, rect.x + 480, line, palette::kGold, Align::Right);
		m_canvas.drawText(formatTime(score.seconds, true), 17, rect.x + 600, line + 1, palette::kText, Align::Right);
		m_canvas.drawText(score.date, 17, rect.x + rect.w - 18, line + 1, palette::kTextDim, Align::Right);
	}
}

} // namespace meshmaze
