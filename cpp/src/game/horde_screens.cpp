// Aguantar oleadas, en App: lo que se oye y se dice, los menús, y cómo ha quedado. Las reglas están en core/horde.h, y la arena se elige en
// versus_screens.cpp.
#include "game/app.h"

#include "core/arena.h"
#include "core/blueprint_text.h"
#include "core/language.h"
#include "game/hud.h"
#include "game/versus_hud.h"
#include "view/palette.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr const char* kTablePrefix = "horde-"; // las tablas de puntos de aquí, para no confundirlas con las de los laberintos

} // namespace

// En qué tabla van los puntos: la de esa arena o ese nivel propio. Las del azar no se repiten.
std::string App::hordeTable() const {
	const std::string& seed = m_session->blueprint().seed;
	const std::vector<Arena>& arenas = listArenas();
	if (std::any_of(arenas.begin(), arenas.end(), [&](const Arena& arena) { return arena.id == seed; })) {
		return kTablePrefix + seed;
	}
	return m_progress.arena == kRandomArena ? "" : kTablePrefix + levelIdOf(m_session->blueprint());
}

// Las de las arenas hechas a mano, con su nombre.
std::vector<std::pair<std::string, std::string>> App::listHordeTables() {
	std::vector<std::pair<std::string, std::string>> tables;
	for (const Arena& arena : listArenas()) {
		tables.emplace_back(std::string(kTablePrefix) + arena.id, tr("Horde") + std::string(" · ") + tr(arena.name));
	}
	return tables;
}

// La dificultad es la misma del menú principal, pero de paseo no vendría nadie.
Skill App::hordeSkill() const {
	return traitsOf(m_progress.skill).hasGuards ? m_progress.skill : Skill::Calm;
}

MenuItem App::hordeSkillItem() {
	return {tr("Difficulty"), {}, nameSkill(hordeSkill()), [this](int step) {
				const int count = static_cast<int>(Skill::Nightmare) + 1;
				m_progress.skill = static_cast<Skill>((static_cast<int>(hordeSkill()) + step + count) % count);
				buildMenu();
			}};
}

// Lo que solo pasa aguantando oleadas. Los sonidos y los avisos de cada una están en playEvents.
void App::playHorde() {
	const int me = m_session->watched();
	if (const int falls = m_session->player(me).falls; falls != m_fallsSeen) {
		m_fallsSeen = falls;
		m_notices.showFall(tr("You have fallen! You will be back when this wave is over"));
	}
}

// Quien ha caído ve lo que ve otra persona, hasta que vuelva.
void App::watchPartner() {
	for (int number = 0; number < m_session->playerCount() && m_session->isDown(); ++number) {
		if (!m_session->player(number).isAway()) {
			m_session->watch(number);
		}
	}
}

// Jugando en solitario. En compañía es el mismo que todos contra todos.
void App::buildHordePausedMenu() {
	m_menu.setItems({
		{tr("Continue"), [this] { openScreen(Screen::Playing); }},
		{tr("Restart"), [this] { restartSession(); }},
		{tr("Finish here"), [this] { finishSession(); }},
		recordingItem(),
		photoItem(),
		{tr("Options"), [this] { openAside(Screen::Options); }},
		{tr("How to play"), [this] { openAside(Screen::Help); }},
		{tr("Main menu"), [this] { openScreen(Screen::Title); }},
	});
}

void App::buildHordeWonMenu() {
	std::vector<MenuItem> items = {
		{tr("Play again"), [this] { restartSession(); }},
		{tr("Choose another arena"), [this] { openArenas(); }},
	};
	if (const std::string table = hordeTable(); !m_scores.scoresOf(table).empty()) {
		items.push_back({tr("Best scores"), [this, table] { openScores(table); }});
	}
	if (!m_recording.isTooLong()) {
		items.push_back({tr("Watch the replay"), [this] { watch(m_recording); }});
	}
	items.push_back(recordingItem());
	items.push_back({tr("Main menu"), [this] { openScreen(Screen::Title); }});
	m_menu.setItems(items);
}

// El final: hasta dónde se ha llegado y, en compañía, los puntos de cada persona.
void App::drawHordeResult() {
	const float middle = m_canvas.width() / 2;
	const Session& session = *m_session;
	const std::string title = session.hasHeldOut() ? tr("You have held out!") : !session.isFinished() ? tr("Wave {}", session.wave()) : trCount(session.wave(), "Wave 1 was too much", "Wave {} was too much");
	m_canvas.drawText(title, 48, middle, 74, session.hasHeldOut() ? palette::kGold : palette::kText, Align::Center);
	m_canvas.drawText(m_canvas.shorten(titleWithSkill(), 19, m_canvas.width() - 120) + " · " + formatTime(session.seconds()), 19, middle, 142, palette::kTextDim, Align::Center);
	const int held = session.hasHeldOut() ? session.wave() : std::max(0, session.wave() - 1);
	const std::string facts = tr("Waves held: {}", held) + " · " + tr("Enemies down: {}", session.killCount());
	float bottom = 0;
	if (session.playerCount() > 1) {
		m_canvas.drawText(facts, 21, middle, 176, palette::kText, Align::Center);
		bottom = drawStandings(m_canvas, session, namesInGame(), 218);
	} else {
		m_canvas.drawText(std::to_string(session.player(session.watched()).points), 64, middle, 176, palette::kGold, Align::Center);
		m_canvas.drawText(tr("points"), 17, middle, 262, palette::kTextDim, Align::Center);
		m_canvas.drawText(facts, 21, middle, 298, palette::kText, Align::Center);
		bottom = 330;
	}
	m_menu.placeRows(middle, bottom + 24, 360);
	m_menu.drawRows(m_canvas);
}

} // namespace meshmaze
