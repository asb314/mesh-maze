// Jugar todos contra todos, en App: elegir la arena, también para aguantar oleadas (horde_screens.cpp), y lo que cambia en los menús. Las reglas
// están en core/versus.h, y las arenas, en core/arena.h.
#include "game/app.h"

#include "core/arena.h"
#include "core/language.h"
#include "game/hud.h"
#include "game/versus_hud.h"
#include "view/palette.h"

#include <algorithm>
#include <iterator>
#include <span>

namespace meshmaze {

namespace {

// Un nivel propio se recuerda por el nombre de su fichero, que acaba en .txt: no se confunde con las demás.
std::string fileNameOf(const LevelFile& file) {
	return file.path.substr(file.path.find_last_of("/\\") + 1);
}

const char* nameArenaSize(ArenaSize size) {
	const char* names[] = {tr("Small"), tr("Medium"), tr("Large")};
	static_assert(std::size(names) == kArenaSizeCount);
	return names[static_cast<int>(size)];
}

} // namespace

// A qué se va a jugar en la que se elija. A solas, no hay más que las oleadas.
PartyMode App::arenaMode() const {
	return isTogether() ? m_progress.party.mode : PartyMode::Horde;
}

// Entre cuáles se puede elegir: las hechas a mano, una al azar y los niveles propios.
std::vector<std::string> App::listArenaIds() const {
	std::vector<std::string> ids;
	for (const Arena& arena : listArenas()) {
		ids.emplace_back(arena.id);
	}
	ids.emplace_back(kRandomArena);
	for (const LevelFile& file : m_library.files()) {
		if (file.isPlayable()) {
			ids.push_back(fileNameOf(file));
		}
	}
	return ids;
}

// La elegida. Si era de un nivel que ya no está, la primera.
Blueprint App::createChosenArena() const {
	if (m_progress.arena == kRandomArena) {
		return createRandomArena(m_progress.arenaSize, m_arenaSeed);
	}
	for (const LevelFile& file : m_library.files()) {
		if (file.isPlayable() && fileNameOf(file) == m_progress.arena) {
			return arenaOf(file.blueprint);
		}
	}
	const std::vector<Arena>& arenas = listArenas();
	const auto chosen = std::find_if(arenas.begin(), arenas.end(), [&](const Arena& arena) { return arena.id == m_progress.arena; });
	return createArena(chosen == arenas.end() ? arenas.front() : *chosen);
}

void App::openArenas() {
	m_library.refresh();
	m_arenaSeed = createSeed();
	openScreen(Screen::Arenas);
}

void App::startArena() {
	save();
	const bool isHorde = arenaMode() == PartyMode::Horde;
	m_origin = isHorde ? Origin::Horde : Origin::Arena;
	m_levelIndex = -1;
	Blueprint arena = createChosenArena();
	if (isHorde) {
		arena.skill = hordeSkill();
		arena.tip = kHordeTip;
	}
	startSession(arena);
}

void App::buildArenasMenu() {
	const auto turn = [this](std::span<const int> choices, int PartyRules::* rule) {
		return [this, choices, rule](int step) {
			m_progress.party.*rule = stepIn(choices, m_progress.party.*rule, step);
			buildMenu();
		};
	};
	std::vector<MenuItem> items = {
		{tr("Begin"), [this] { startArena(); }},
		{tr("Arena"), {}, m_canvas.shorten(tr(m_backdrop->blueprint().name), 18, 160), [this](int step) {
			 const std::vector<std::string> ids = listArenaIds();
			 const auto place = std::find(ids.begin(), ids.end(), m_progress.arena) - ids.begin();
			 const auto count = std::ssize(ids);
			 m_progress.arena = ids[static_cast<std::size_t>(place == count ? 0 : (place + step + count) % count)];
			 showBackdrop();
			 buildMenu();
		 }},
	};
	if (m_progress.arena == kRandomArena) {
		items.push_back({tr("Size"), {}, nameArenaSize(m_progress.arenaSize), [this](int step) {
							 m_progress.arenaSize = static_cast<ArenaSize>((static_cast<int>(m_progress.arenaSize) + step + kArenaSizeCount) % kArenaSizeCount);
							 showBackdrop();
							 buildMenu();
						 }});
	}
	const PartyRules& rules = m_progress.party;
	if (arenaMode() == PartyMode::Horde) {
		items.push_back({tr("Waves"), {}, rules.waves > 0 ? std::to_string(rules.waves) : tr("Endless"), turn(kWaveChoices, &PartyRules::waves)});
		items.push_back(hordeSkillItem());
	} else {
		items.push_back({tr("Points to win"), {}, std::to_string(rules.goal), turn(kGoals, &PartyRules::goal)});
		items.push_back({tr("Time"), {}, rules.minutes > 0 ? tr("{} minutes", rules.minutes) : tr("No limit"), turn(kMinutes, &PartyRules::minutes)});
	}
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items);
}

void App::buildVersusPausedMenu() {
	std::vector<MenuItem> items = {{tr("Continue"), [this] { openScreen(Screen::Playing); }}};
	if (m_company->isHost()) {
		items.push_back({tr("Restart"), [this] { restartSession(); }});
		items.push_back({tr("Choose another arena"), [this] { openArenas(); }});
	}
	items.push_back({tr("Options"), [this] { openAside(Screen::Options); }});
	items.push_back({tr("How to play"), [this] { openAside(Screen::Help); }});
	items.push_back(partItem());
	m_menu.setItems(items);
}

void App::buildVersusWonMenu() {
	std::vector<MenuItem> items;
	if (m_company->isHost()) {
		items.push_back({tr("Play again"), [this] { restartSession(); }});
		if (m_progress.arena == kRandomArena) {
			items.push_back({tr("Another one at random"), [this] {
								 m_arenaSeed = createSeed();
								 startArena();
							 }});
		}
		items.push_back({tr("Choose another arena"), [this] { openArenas(); }});
	}
	items.push_back(partItem());
	m_menu.setItems(items);
}

void App::drawArenas() {
	const float middle = m_canvas.width() / 2;
	const bool isHorde = arenaMode() == PartyMode::Horde;
	m_canvas.drawText(isHorde ? tr("Horde") : tr("Deathmatch"), 44, middle, 54, palette::kText, Align::Center);
	const char* rule = isHorde ? tr("Wave after wave of guards, and a colossus every third one. How long can you hold out?") : tr("Bring someone down: one point. Fall by yourself: one point less.");
	m_canvas.drawText(rule, 19, middle, 118, palette::kTextDim, Align::Center);
	const float column = m_canvas.width() * 0.27f;
	m_menu.placeRows(column, 190, 440);
	m_menu.drawRows(m_canvas);
	// Encima del laberinto que gira, cómo es.
	const Blueprint& arena = m_backdrop->blueprint();
	const float right = m_canvas.width() * 0.75f;
	const float room = m_canvas.width() / 2 - 40;
	const std::string facts = std::string(arena.gravity ? tr("With gravity") : tr("Flying")) + " · " + trCount(arena.layout.size[1], "1 floor", "{} floors");
	m_canvas.drawText(tr(arena.name), 26, right, 180, palette::kGold, Align::Center);
	m_canvas.drawText(facts, 17, right, 220, palette::kText, Align::Center);
	const std::string tip = tr(isHorde ? kHordeTip : arena.tip); // los de las arenas son para jugar todos contra todos
	const float size = 17 * std::min(1.0f, room / m_canvas.textWidth(tip, 17)); // en una ventana estrecha, letra más pequeña
	m_canvas.drawText(tip, size, right, 248, palette::kTextDim, Align::Center);
}

// El final: quién ha ganado y cómo han quedado las demás.
void App::drawVersusResult() {
	const float middle = m_canvas.width() / 2;
	const int winner = m_session->standings().front();
	const bool isMe = winner == m_session->watched();
	m_canvas.drawText(isMe ? tr("You have won!") : tr("{} has won!", nameInGame(winner)), 48, middle, 100, isMe ? palette::kGold : palette::kText, Align::Center);
	m_canvas.drawText(m_canvas.shorten(sessionTitle(), 19, m_canvas.width() - 40) + " · " + formatTime(m_session->seconds()), 19, middle, 168, palette::kTextDim, Align::Center);
	const float bottom = drawStandings(m_canvas, *m_session, namesInGame(), 212);
	m_menu.placeRows(middle, bottom + 24, 360);
	m_menu.drawRows(m_canvas);
}

} // namespace meshmaze
