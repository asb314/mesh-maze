// Los menús de App: qué opciones tiene cada pantalla y cómo se dibuja.
#include "app/app.h"

#include "app/hud.h"
#include "app/palette.h"
#include "app/text_file.h"
#include "app/versus_hud.h"
#include "core/language.h"

#include <algorithm>
#include <array>
#include <bit>

namespace meshmaze {

namespace {

constexpr const char* kLanguageNames[] = {"English", "Español"}; // cada uno en el suyo, para encontrarlo
static_assert(std::size(kLanguageNames) == kLanguageCount);
constexpr int kLevelColumns = 5;
constexpr int kFilesPerPage = 17; // caben veinte casillas: las otras tres son botones

std::string yesOrNo(bool value) {
	return value ? tr("Yes") : tr("No");
}

const char* nameView(WallView view) {
	const char* names[] = {tr("Mesh"), tr("Solid"), tr("DOOM")};
	static_assert(std::size(names) == kWallViewCount);
	return names[static_cast<int>(view)];
}

const char* nameStyle(MusicStyle style) {
	const char* names[] = {tr("Heavy metal"), tr("Thrash metal"), tr("Doom metal"), tr("Calm")};
	static_assert(std::size(names) == kMusicStyleCount);
	return names[static_cast<int>(style)];
}

const char* nameDifficulty(Difficulty difficulty) {
	const char* names[] = {tr("Custom"), tr("Easy"), tr("Medium"), tr("Hard"), tr("Extreme")};
	static_assert(std::size(names) == kDifficultyCount);
	return names[static_cast<int>(difficulty)];
}

const char* describeDifficulty(Difficulty difficulty) {
	const char* texts[] = {
		tr("A different one each time, with what you choose here"),
		tr("Small, for a stroll of a couple of minutes"),
		tr("Medium-sized, with a guard, a spider or a door"),
		tr("Large, with two guards or spiders, or two doors"),
		tr("Huge, with three guards or spiders, or three doors"),
	};
	static_assert(std::size(texts) == kDifficultyCount);
	return texts[static_cast<int>(difficulty)];
}

const char* describeSkill(Skill skill) {
	const char* texts[] = {
		tr("Guards are slower and see less far, and you have one more heart"),
		tr("The mazes as they were meant to be"),
		tr("Guards are faster, see further, work as a team and get up again"),
	};
	static_assert(std::size(texts) == kSkillCount);
	return texts[static_cast<int>(skill)];
}

std::string describeRecord(const LevelRecord& record) {
	if (record.bestSeconds > 0) {
		return formatTime(record.bestSeconds, true);
	}
	return record.stars != 0 ? tr("Finished with cheats") : tr("Not finished yet");
}

// Pasa al valor siguiente o al anterior, y del último vuelve al primero.
template <typename Enum>
Enum cycle(Enum value, int step, int count) {
	return static_cast<Enum>((static_cast<int>(value) + step + count) % count);
}

// Qué trae un nivel propio, en una línea.
std::string describeLevel(const Blueprint& blueprint) {
	const Cell& size = blueprint.layout.size;
	std::string text = std::to_string(size[0]) + " × " + std::to_string(size[2]);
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

std::string describeWeapons(int weapons) {
	const char* names[] = {tr("No weapons"), tr("Pistol"), tr("Pistol and shotgun"), tr("All the weapons")};
	static_assert(std::size(names) == kMostWeapons + 1);
	return names[weapons];
}

} // namespace

void App::openScreen(Screen screen) {
	const bool isFromReview = m_screen == Screen::Review;
	m_screen = screen;
	if (!isFromReview) {
		m_screenTime = 0; // al volver del recorrido no se repite la animación de victoria
	}
	if (screen == Screen::Editor) {
		m_session.reset(); // puede venir de probar el nivel
		m_isQuitting = false;
	}
	if (screen != Screen::Playing && screen != Screen::Map) {
		m_replay.reset();
	}
	const Screen withoutSession[] = {Screen::Title, Screen::OwnLevels, Screen::OwnLevel, Screen::Recordings, Screen::OneRecording, Screen::Company, Screen::Join, Screen::Address, Screen::NetworkTest, Screen::Lobby, Screen::Arenas};
	if (std::find(std::begin(withoutSession), std::end(withoutSession), screen) != std::end(withoutSession)) {
		m_session.reset();
		if (m_company) {
			m_company->stop(); // las demás esperan a que se elija otro
		}
		showBackdrop();
	}
	if (screen != Screen::Join) {
		m_finder.reset();
	} else if (!m_finder) {
		m_finder = std::make_unique<Finder>(kSearchPort, m_isLocal);
	}
	if (screen != Screen::NetworkTest) {
		m_networkTest.reset();
	} else if (!m_networkTest) {
		startNetworkTest();
	}
	m_isRemoving = false;
	m_isFirePending = false; // un clic de antes no dispara al volver
	m_removingPath.clear();
	m_menu.select(0);
	if (screen == Screen::Levels) {
		m_chapter = chapterOf(m_progress.nextLevel());
		m_menu.select(m_progress.nextLevel() % kMazesPerChapter);
	}
	buildMenu();
	m_isMouseAwake = false;
	m_restX = -1;
	captureMouse();
	if (screen == Screen::PlayerName || screen == Screen::Address) { // SDL solo manda letras escritas mientras se le pide
		startTyping();
		SDL_StartTextInput(m_window);
	} else if (screen != Screen::Editor) {
		SDL_StopTextInput(m_window);
	}
}

void App::buildMenu() {
	const auto open = [this](Screen screen) {
		return [this, screen] { openScreen(screen); };
	};
	const auto openAndReturn = [this](Screen screen) {
		return [this, screen] { openAside(screen); };
	};
	switch (m_screen) {
	case Screen::Title: {
		if (isTogether()) {
			buildTogetherTitleMenu();
			break;
		}
		const int next = m_progress.nextLevel();
		readSavedGame();
		std::vector<MenuItem> items;
		if (m_savedGame) {
			items.push_back({tr("Resume your game"), [this] { resumeGame(); }});
		}
		const std::string first = m_progress.starTotal() == 0 ? tr("Play") : tr(m_savedGame ? "Play {}" : "Continue: {}", numberOf(next));
		items.insert(items.end(), {
			{first, [this, next] { startLevel(next); }},
			{tr("Choose level"), open(Screen::Levels)},
		});
		if (!m_saves.isEmpty()) {
			items.push_back(loadItem());
		}
		items.insert(items.end(), {
			skillItem(),
			{tr("Random maze"), open(Screen::FreeMaze)},
			{tr("Maze of the day"), [this] { startDailyMaze(); }},
			{tr("Play together"), open(Screen::Company)},
			ownLevelsItem(),
			{tr("Recordings"), [this] {
				 m_recordings.refresh();
				 m_page = 0;
				 openScreen(Screen::Recordings);
			 }},
			{tr("Options"), openAndReturn(Screen::Options)},
			{tr("How to play"), openAndReturn(Screen::Help)},
			{tr("Quit"), [this] { m_isRunning = false; }},
			nameItem(),
			scoresItem(),
		});
		m_menu.setItems(items);
		break;
	}
	case Screen::Levels: {
		std::vector<MenuItem> items;
		for (const int i : listedLevels(m_chapter)) {
			MenuItem item{tr(campaignLevels()[i].name), [this, i] { startLevel(i); }};
			item.enabled = m_progress.isUnlocked(i) || areLevelsOpen();
			items.push_back(item);
		}
		for (int i = 0; i < countChapters(); ++i) { // y las pestañas, para el ratón
			items.push_back({tr("Level {}", i + 1), [this, i] { openChapter(i, 0); }});
		}
		m_menu.setItems(items, kLevelColumns);
		break;
	}
	case Screen::Paused:
		buildPausedMenu();
		break;
	case Screen::OwnLevels:
		buildOwnLevelsMenu();
		break;
	case Screen::OwnLevel:
		buildOwnLevelMenu();
		break;
	case Screen::Recordings:
		buildRecordingsMenu();
		break;
	case Screen::OneRecording:
		buildOneRecordingMenu();
		break;
	case Screen::Saves:
		buildSavesMenu();
		break;
	case Screen::PlayerName:
		buildNameMenu();
		break;
	case Screen::Scores:
		buildScoresMenu();
		break;
	case Screen::Company:
		buildCompanyMenu();
		break;
	case Screen::Join:
		buildJoinMenu();
		break;
	case Screen::Address:
		buildAddressMenu();
		break;
	case Screen::Lobby:
		buildLobbyMenu();
		break;
	case Screen::Arenas:
		buildArenasMenu();
		break;
	case Screen::Help:
	case Screen::NetworkTest:
		m_menu.setItems({{tr("Back"), [this] { goBack(); }}});
		break;
	case Screen::FreeMaze:
		buildFreeMazeMenu();
		break;
	case Screen::Options:
		buildOptionsMenu();
		break;
	case Screen::Cheats:
		buildCheatsMenu();
		break;
	case Screen::Graphics:
		buildGraphicsMenu();
		break;
	case Screen::Won:
		buildWonMenu();
		break;
	case Screen::EditorExit:
		buildEditorExitMenu();
		break;
	case Screen::Playing:
	case Screen::Map:
	case Screen::Review:
	case Screen::Editor:
		m_menu.setItems({});
		break;
	}
}

// Opciones, Ayuda, las partidas guardadas y las puntuaciones se abren desde varios sitios, y al cerrarlas se vuelve al que era.
// Las opciones del menú principal que también están cuando se juega en compañía.
MenuItem App::skillItem() {
	return {tr("Difficulty"), {}, nameSkill(m_progress.skill), [this](int step) {
				m_progress.skill = cycle(m_progress.skill, step, kSkillCount);
				save();
				buildMenu();
			}};
}

MenuItem App::ownLevelsItem() {
	return {tr("My levels"), [this] {
				m_library.refresh();
				m_page = 0;
				openScreen(Screen::OwnLevels);
			}};
}

MenuItem App::nameItem() {
	return {tr("Name: {}", m_progress.player.empty() ? "—" : m_canvas.shorten(m_progress.player, 21, 130)), [this] { openAside(Screen::PlayerName); }};
}

MenuItem App::scoresItem() {
	return {tr("Best scores"), [this] { openScores(""); }};
}

void App::openAside(Screen screen) {
	m_optionsFrom = m_screen;
	openScreen(screen);
}

void App::buildPausedMenu() {
	if (isInCompany()) {
		buildTogetherPausedMenu();
		return;
	}
	std::vector<MenuItem> items = {
		{tr("Continue"), [this] { openScreen(Screen::Playing); }},
		{tr("Restart"), [this] { restartSession(); }},
	};
	if (m_origin == Origin::Test) {
		items.push_back({tr("Back to the editor"), [this] { openScreen(Screen::Editor); }});
		m_menu.setItems(items);
		return;
	}
	items.push_back(saveItem());
	items.push_back(loadItem());
	if (m_origin == Origin::Random || m_origin == Origin::Daily) {
		items.push_back({m_isMazeSaved ? tr("Saved to My levels") : tr("Save to My levels"), [this] { saveMaze(); }});
	}
	items.push_back(recordingItem());
	items.push_back({tr("Options"), [this] { openAside(Screen::Options); }});
	items.push_back({tr("How to play"), [this] { openAside(Screen::Help); }});
	items.push_back({canKeepSession() ? tr("Save and exit") : tr("Main menu"), [this] {
						 keepSession();
						 openScreen(Screen::Title);
					 }});
	m_menu.setItems(items);
}

void App::buildOptionsMenu() {
	Settings& settings = m_progress.settings;
	// Envuelve un cambio: después de hacerlo se aplica, se guarda y se rehace el menú.
	const auto apply = [this](auto change) {
		return [this, change](int step) {
			change(m_progress.settings, step);
			applySettings();
			save();
			buildMenu();
		};
	};
	std::vector<MenuItem> items = {
		{tr("Language"), {}, kLanguageNames[static_cast<int>(settings.language)], apply([](Settings& s, int step) {
			 s.language = cycle(s.language, step, kLanguageCount);
		 })},
		{tr("Graphics"), [this] { openScreen(Screen::Graphics); }},
		{tr("Volume"), {}, std::to_string(settings.volume), apply([](Settings& s, int step) {
			 s.volume = std::clamp(s.volume + step, 0, 10);
		 })},
		{tr("Music"), {}, settings.music == 0 ? tr("Off") : std::to_string(settings.music), apply([](Settings& s, int step) {
			 s.music = std::clamp(s.music + step, 0, 10);
		 })},
		{tr("Music style"), {}, nameStyle(settings.musicStyle), apply([](Settings& s, int step) {
			 s.musicStyle = cycle(s.musicStyle, step, kMusicStyleCount);
		 })},
		{tr("Voices"), {}, yesOrNo(settings.voices), apply([](Settings& s, int) {
			 s.voices = !s.voices;
		 })},
		{tr("Look speed"), {}, std::to_string(settings.mouseSpeed), apply([](Settings& s, int step) {
			 s.mouseSpeed = std::clamp(s.mouseSpeed + step, 1, 10);
		 })},
		{tr("Invert up and down"), {}, yesOrNo(settings.invertMouse), apply([](Settings& s, int) {
			 s.invertMouse = !s.invertMouse;
		 })},
		viewItem(),
		{tr("Walls"), {}, settings.wallTextures ? tr("Textured") : tr("Solid color"), apply([this](Settings& s, int) {
			 s.wallTextures = !s.wallTextures;
			 applyGraphics();
		 })},
		{tr("Cell grid"), {}, yesOrNo(settings.cellGrid), apply([this](Settings& s, int) {
			 s.cellGrid = !s.cellGrid;
			 applyGraphics();
		 })},
		{tr("Key lights"), {}, yesOrNo(settings.keyLights), apply([](Settings& s, int) {
			 s.keyLights = !s.keyLights;
		 })},
		{tr("Exit label"), {}, yesOrNo(settings.exitLabel), apply([](Settings& s, int) {
			 s.exitLabel = !s.exitLabel;
		 })},
		{tr("Guard labels"), {}, yesOrNo(settings.guardLabels), apply([](Settings& s, int) {
			 s.guardLabels = !s.guardLabels;
		 })},
		{tr("Ghost of your best run"), {}, yesOrNo(settings.showGhost), apply([](Settings& s, int) {
			 s.showGhost = !s.showGhost;
		 })},
	};
	if (!isTogether()) { // en compañía no valen
		items.push_back({tr("Cheats"), [this] { openScreen(Screen::Cheats); }});
	}
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items);
}

void App::buildCheatsMenu() {
	const auto apply = [this] {
		if (m_session) {
			command(cheatsOrder(m_cheats));
		}
		buildMenu();
	};
	std::vector<MenuItem> items;
	for (int i = 0; i < kCheatCount; ++i) {
		const auto cheat = static_cast<Cheat>(i);
		items.push_back({nameCheat(cheat), {}, yesOrNo(m_cheats.has(cheat)), [this, cheat, apply](int) {
							 m_cheats.set(cheat, !m_cheats.has(cheat));
							 apply();
						 }});
	}
	items.push_back({tr("Game speed"), {}, std::to_string(m_cheats.speed) + " %", [this, apply](int step) {
						 m_cheats.speed = std::clamp(m_cheats.speed + step * 25, kSlowest, kFastest);
						 apply();
					 }});
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items);
}

namespace {

// Entre todos los vigilantes, no más de kMaxGuards. El número que se acaba de cambiar se respeta, y los demás le hacen sitio.
void makeRoom(Level& level, int Level::*kept) {
	int left = kMaxGuards - level.*kept;
	for (int Level::*count : {&Level::guards, &Level::spiders, &Level::ambushes}) {
		if (count != kept) {
			level.*count = std::min(level.*count, left);
			left -= level.*count;
		}
	}
	level.shooters = std::min(level.shooters, level.guards);
	level.hunters = std::min(level.hunters, level.guards - level.shooters);
	level.flyers = std::min(level.flyers, level.guards - level.shooters - level.hunters);
}

} // namespace

void App::buildFreeMazeMenu() {
	const Level& level = m_progress.freeMaze;
	const auto apply = [this](auto change) {
		return [this, change](int step) {
			change(m_progress.freeMaze, step);
			buildMenu();
		};
	};
	std::vector<MenuItem> items = {
		{tr("Begin"), [this] { startFreeMaze(); }},
		{tr("Difficulty"), {}, nameDifficulty(m_progress.difficulty), [this](int step) {
			 m_progress.difficulty = cycle(m_progress.difficulty, step, kDifficultyCount);
			 buildMenu();
		 }},
	};
	const std::vector<MenuItem> details = {
		{tr("Size"), {}, std::to_string(level.size), apply([](Level& l, int step) {
			 l.size = std::clamp(l.size + step, 3, 12);
		 })},
		{tr("Gravity"), {}, yesOrNo(level.gravity), apply([](Level& l, int) {
			 l.gravity = !l.gravity;
			 if (!l.gravity) { // sin ella no hay ascensores, montacargas, plataformas, estanques ni pasadizos bajos, ni nadie se cae
				 l.lifts = l.hoists = l.rafts = l.ponds = l.toxicPonds = l.lows = 0;
				 l.hardFalls = false;
			 }
		 })},
		{tr("Dangerous falls"), {}, yesOrNo(level.hardFalls), apply([](Level& l, int) {
			 l.hardFalls = l.gravity && !l.hardFalls;
		 })},
		{tr("Lifts"), {}, std::to_string(level.lifts), apply([](Level& l, int step) {
			 l.lifts = std::clamp(l.lifts + step, 0, kMaxLifts);
			 l.gravity = l.gravity || l.lifts > 0;
		 })},
		{tr("Freight lifts"), {}, std::to_string(level.hoists), apply([](Level& l, int step) {
			 l.hoists = std::clamp(l.hoists + step, 0, kMaxHoists);
			 l.gravity = l.gravity || l.hoists > 0;
		 })},
		{tr("Moving platforms"), {}, std::to_string(level.rafts), apply([](Level& l, int step) {
			 l.rafts = std::clamp(l.rafts + step, 0, kMaxRafts);
			 l.gravity = l.gravity || l.rafts > 0;
		 })},
		{tr("Low passages"), {}, std::to_string(level.lows), apply([](Level& l, int step) {
			 l.lows = std::clamp(l.lows + step, 0, kMaxLows);
			 l.gravity = l.gravity || l.lows > 0;
		 })},
		{tr("Long corridors"), {}, yesOrNo(level.longCorridors), apply([](Level& l, int) {
			 l.longCorridors = !l.longCorridors;
		 })},
		{tr("Wall"), {}, nameMaterial(level.material), apply([](Level& l, int step) {
			 l.material = cycle(l.material, step, kWallChoiceCount);
		 })},
		{tr("Guards"), {}, std::to_string(level.guards), apply([](Level& l, int step) {
			 l.guards = std::clamp(l.guards + step, 0, kMaxGuards);
			 makeRoom(l, &Level::guards);
		 })},
		{tr("Of them, shooters"), {}, std::to_string(level.shooters), apply([](Level& l, int step) {
			 l.shooters = std::clamp(l.shooters + step, 0, l.guards);
			 l.hunters = std::min(l.hunters, l.guards - l.shooters);
			 l.flyers = std::min(l.flyers, l.guards - l.shooters - l.hunters);
		 })},
		{tr("Of them, hunters"), {}, std::to_string(level.hunters), apply([](Level& l, int step) {
			 l.hunters = std::clamp(l.hunters + step, 0, l.guards);
			 l.shooters = std::min(l.shooters, l.guards - l.hunters);
			 l.flyers = std::min(l.flyers, l.guards - l.shooters - l.hunters);
		 })},
		{tr("Of them, flyers"), {}, std::to_string(level.flyers), apply([](Level& l, int step) {
			 l.flyers = std::clamp(l.flyers + step, 0, l.guards);
			 l.shooters = std::min(l.shooters, l.guards - l.flyers);
			 l.hunters = std::min(l.hunters, l.guards - l.flyers - l.shooters);
		 })},
		{tr("Clever guards"), {}, yesOrNo(level.cleverGuards), apply([](Level& l, int) {
			 l.cleverGuards = !l.cleverGuards;
		 })},
		{tr("Spiders"), {}, std::to_string(level.spiders), apply([](Level& l, int step) {
			 l.spiders = std::clamp(l.spiders + step, 0, kMaxGuards);
			 makeRoom(l, &Level::spiders);
		 })},
		{tr("Guards in ambush"), {}, std::to_string(level.ambushes), apply([](Level& l, int step) {
			 l.ambushes = std::clamp(l.ambushes + step, 0, kMaxGuards);
			 makeRoom(l, &Level::ambushes);
		 })},
		{tr("Doors"), {}, std::to_string(level.doors), apply([](Level& l, int step) {
			 l.doors = std::clamp(l.doors + step, 0, kMaxDoors);
			 l.targets = std::min(l.targets, l.doors);
			 l.levers = std::min(l.levers, l.doors - l.targets);
			 l.timedLevers = std::min(l.timedLevers, l.levers);
		 })},
		{tr("Doors with a lever"), {}, std::to_string(level.levers), apply([](Level& l, int step) {
			 l.levers = std::clamp(l.levers + step, 0, kMaxDoors);
			 l.targets = std::min(l.targets, kMaxDoors - l.levers);
			 l.doors = std::max(l.doors, l.levers + l.targets); // son algunas de las de antes
			 l.timedLevers = std::min(l.timedLevers, l.levers);
		 })},
		{tr("Of them, timed"), {}, std::to_string(level.timedLevers), apply([](Level& l, int step) {
			 l.timedLevers = std::clamp(l.timedLevers + step, 0, kMaxDoors);
			 l.levers = std::max(l.levers, l.timedLevers);
			 l.targets = std::min(l.targets, kMaxDoors - l.levers);
			 l.doors = std::max(l.doors, l.levers + l.targets);
		 })},
		{tr("Doors with a target"), {}, std::to_string(level.targets), apply([](Level& l, int step) {
			 l.targets = std::clamp(l.targets + step, 0, kMaxDoors);
			 l.levers = std::min(l.levers, kMaxDoors - l.targets);
			 l.timedLevers = std::min(l.timedLevers, l.levers);
			 l.doors = std::max(l.doors, l.levers + l.targets);
		 })},
		{tr("Doors without a key"), {}, std::to_string(level.plainDoors), apply([](Level& l, int step) {
			 l.plainDoors = std::clamp(l.plainDoors + step, 0, kMaxPlainDoors);
		 })},
		{tr("Secret doors"), {}, std::to_string(level.secrets), apply([](Level& l, int step) {
			 l.secrets = std::clamp(l.secrets + step, 0, kMaxSecrets);
		 })},
		{tr("Windows"), {}, yesOrNo(level.hasWindows), apply([](Level& l, int) { l.hasWindows = !l.hasWindows; })},
		{tr("Light"), {}, nameLighting(level.lighting), apply([](Level& l, int step) {
			 l.lighting = cycle(l.lighting, step, kLightingCount);
		 })},
		{tr("Fog banks"), {}, std::to_string(level.fogs), apply([](Level& l, int step) {
			 l.fogs = std::clamp(l.fogs + step, 0, kMaxFogs);
		 })},
		{tr("Clouds of toxic gas"), {}, std::to_string(level.gases), apply([](Level& l, int step) {
			 l.gases = std::clamp(l.gases + step, 0, kMaxGases);
		 })},
		{tr("Weapons"), {}, describeWeapons(level.weapons), apply([](Level& l, int step) {
			 l.weapons = cycle(l.weapons, step, kMostWeapons + 1);
		 })},
		{tr("Teleporters"), {}, std::to_string(level.teleports), apply([](Level& l, int step) {
			 l.teleports = std::clamp(l.teleports + step, 0, kMaxTeleports);
		 })},
		{tr("Burning floor"), {}, std::to_string(level.fires), apply([](Level& l, int step) {
			 l.fires = std::clamp(l.fires + step, 0, kMaxFires);
		 })},
		{tr("Flooded corners"), {}, std::to_string(level.pools), apply([](Level& l, int step) {
			 l.pools = std::clamp(l.pools + step, 0, kMaxPools);
			 l.currents = std::min(l.currents, l.pools);
		 })},
		{tr("Of them, with a current"), {}, std::to_string(level.currents), apply([](Level& l, int step) {
			 l.currents = std::clamp(l.currents + step, 0, kMaxPools);
			 l.pools = std::max(l.pools, l.currents);
		 })},
		{tr("Ponds"), {}, std::to_string(level.ponds), apply([](Level& l, int step) {
			 l.ponds = std::clamp(l.ponds + step, 0, kMaxPonds);
			 l.gravity = l.gravity || l.ponds > 0;
		 })},
		{tr("Toxic ponds"), {}, std::to_string(level.toxicPonds), apply([](Level& l, int step) {
			 l.toxicPonds = std::clamp(l.toxicPonds + step, 0, kMaxPonds);
			 l.gravity = l.gravity || l.toxicPonds > 0;
		 })},
		{tr("Nail traps"), {}, std::to_string(level.traps), apply([](Level& l, int step) {
			 l.traps = std::clamp(l.traps + step, 0, kMaxTraps);
		 })},
		{tr("Crushers"), {}, std::to_string(level.crushers), apply([](Level& l, int step) {
			 l.crushers = std::clamp(l.crushers + step, 0, kMaxCrushers);
		 })},
		{tr("Security cameras"), {}, std::to_string(level.cameras), apply([](Level& l, int step) {
			 l.cameras = std::clamp(l.cameras + step, 0, kMaxCameras);
		 })},
		{tr("Broken cables"), {}, std::to_string(level.cables), apply([](Level& l, int step) {
			 l.cables = std::clamp(l.cables + step, 0, kMaxCables);
		 })},
		{tr("Powers"), {}, std::to_string(level.powers), apply([](Level& l, int step) {
			 l.powers = std::clamp(l.powers + step, 0, kMaxPowers);
		 })},
		{tr("Medikits and more"), {}, std::to_string(level.supplies), apply([](Level& l, int step) {
			 l.supplies = std::clamp(l.supplies + step, 0, kMaxSupplies);
		 })},
		{tr("Fountains"), {}, std::to_string(level.fountains), apply([](Level& l, int step) {
			 l.fountains = std::clamp(l.fountains + step, 0, kMaxFountains);
		 })},
		{tr("Bottles to throw"), {}, std::to_string(level.bottles), apply([](Level& l, int step) {
			 l.bottles = std::clamp(l.bottles + step, 0, kMaxBottles);
		 })},
		{tr("Friend"), {}, yesOrNo(level.hasFriend), apply([](Level& l, int) { l.hasFriend = !l.hasFriend; })},
		{tr("People to rescue"), {}, std::to_string(level.survivors), apply([](Level& l, int step) {
			 l.survivors = std::clamp(l.survivors + step, 0, kMaxSurvivors);
		 })},
		{tr("Idol and escape"), {}, yesOrNo(level.hasIdol), apply([](Level& l, int) { l.hasIdol = !l.hasIdol; })},
	};
	if (m_progress.difficulty == Difficulty::Custom) {
		items.insert(items.end(), details.begin(), details.end());
	}
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items);
}

void App::buildWonMenu() {
	if (isInCompany()) {
		buildTogetherWonMenu();
		return;
	}
	std::vector<MenuItem> items;
	if (m_origin == Origin::Test) {
		items.push_back({tr("Back to the editor"), [this] { openScreen(Screen::Editor); }});
	} else if (m_origin == Origin::Random) {
		items.push_back({tr("Another maze"), [this] { startFreeMaze(); }});
	} else if (const int next = m_origin == Origin::Campaign ? levelAfter(m_levelIndex, m_session->hasTakenSecretExit()) : -1; next >= 0) {
		items.push_back({campaignLevels()[next].isHidden() ? tr("Go to the hidden maze") : tr("Next maze"), [this, next] { startLevel(next); }});
	}
	items.push_back({tr("Play again"), [this] { restartSession(); }});
	if (const std::string maze = scoreMaze(); !m_scores.scoresOf(maze).empty()) {
		items.push_back({tr("Best scores"), [this, maze] { openScores(maze); }});
	}
	items.push_back({tr("See your route"), [this] { openScreen(Screen::Review); }});
	if (!m_recording.isTooLong()) {
		items.push_back({tr("Watch the replay"), [this] { watch(m_recording); }});
	}
	items.push_back(recordingItem());
	if (m_origin == Origin::Random || m_origin == Origin::Daily) {
		items.push_back({m_isMazeSaved ? tr("Saved to My levels") : tr("Save to My levels"), [this] { saveMaze(); }});
	} else if (m_origin == Origin::Own) {
		items.push_back({tr("My levels"), [this] { openScreen(Screen::OwnLevels); }});
	}
	if (m_origin != Origin::Test) {
		items.push_back({tr("Main menu"), [this] { openScreen(Screen::Title); }});
	}
	m_menu.setItems(items);
}

// ---------------------------------------------------------------------------------------------
// Mis niveles
// ---------------------------------------------------------------------------------------------

void App::buildOwnLevelsMenu() {
	std::vector<std::string> paths;
	for (const LevelFile& file : m_library.files()) {
		paths.push_back(file.path);
	}
	std::vector<MenuItem> items = {{tr("New level"), [this] { createLevel(); }}};
	addFileCards(items, paths, m_library.folder(), [this](const std::string& path) { openOwnLevel(path); });
	m_menu.setItems(items, kFileColumns);
}

// Una casilla por cada fichero de esta página y, al final, los botones de abrir la carpeta y de pasar de página.
void App::addFileCards(
	std::vector<MenuItem>& items, const std::vector<std::string>& paths, const std::string& folder, const std::function<void(const std::string&)>& open
) {
	const int count = static_cast<int>(paths.size());
	const int pages = std::max(1, (count + kFilesPerPage - 1) / kFilesPerPage);
	m_page %= pages; // de la última se vuelve a la primera
	for (int i = m_page * kFilesPerPage; i < std::min(count, (m_page + 1) * kFilesPerPage); ++i) {
		items.push_back({paths[i], [path = paths[i], open] { open(path); }});
	}
	items.push_back({tr("Open the folder"), [folder] { openFolder(folder); }});
	if (pages > 1) {
		items.push_back({tr("Next page"), [this] {
							 ++m_page;
							 openScreen(m_screen);
						 }});
	}
}

// `drawFile` dibuja lo que va dentro de la casilla de ese fichero. Si devuelve false es que no lo es: es un botón.
void App::drawFileCards(const std::function<bool(const std::string&, const Rect&)>& drawFile) {
	m_menu.placeCards(m_canvas.width() / 2, 122, 178, 112);
	for (int i = 0; i < static_cast<int>(m_menu.items().size()); ++i) {
		const MenuItem& item = m_menu.items()[i];
		m_canvas.fillRect(item.rect, i == m_menu.selected() ? palette::kButtonSelected : palette::kButton, 12);
		if (!drawFile(item.label, item.rect)) {
			m_canvas.drawTextIn(item.rect, item.label, 18, palette::kTextDim);
		}
	}
}

// Cómo se ven las paredes.
MenuItem App::viewItem() {
	return {tr("View"), {}, nameView(m_progress.settings.view), [this](int step) {
				changeView(step);
				buildMenu();
			}};
}

// El botón de borrar un fichero: hay que pulsarlo dos veces.
MenuItem App::removeItem(const std::function<void()>& remove) {
	return {m_isRemoving ? tr("Press again to delete it") : tr("Delete"), [this, remove] {
				if (m_isRemoving) {
					remove();
				} else {
					m_isRemoving = true;
					buildMenu();
				}
			}};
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
	}
	items.push_back(removeItem([this] {
		m_library.remove(m_ownPath);
		openScreen(Screen::OwnLevels);
	}));
	items.push_back({tr("Back"), [this] { goBack(); }});
	m_menu.setItems(items);
}

void App::createLevel() {
	Blueprint blueprint = createEmptyBlueprint({6, 3, 6});
	blueprint.name = tr("New level");
	blueprint.seed = std::to_string(SDL_rand(1'000'000)); // cada nivel, con sus grietas y lámparas
	openEditor(blueprint, "");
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

// Guarda como nivel propio el laberinto al azar que se está jugando.
void App::saveMaze() {
	if (m_isMazeSaved) {
		return;
	}
	Blueprint blueprint = m_session->blueprint();
	blueprint.name = tr("Maze {}", blueprint.seed);
	m_isMazeSaved = !m_library.save(blueprint).empty();
	buildMenu();
}

// ¿Se enseña el laberinto al lado del menú, y no detrás?
bool App::showsMazeAside() const {
	return m_screen == Screen::OwnLevel || m_screen == Screen::OneRecording || m_screen == Screen::Arenas;
}

// Detrás de los menús gira un laberinto: el del nivel propio, la grabación o la arena que se mira o, si no, uno cualquiera.
void App::showBackdrop() {
	if (m_screen == Screen::Arenas) {
		m_backdrop = std::make_unique<Session>(createChosenArena(), 1, PartyRules{.isVersus = true});
		return;
	}
	const LevelFile* file = m_screen == Screen::OwnLevel ? m_library.find(m_ownPath) : nullptr;
	if (file && file->isReadable) {
		m_backdrop = std::make_unique<Session>(file->blueprint);
		return;
	}
	if (m_screen == Screen::OneRecording && m_tape) {
		m_backdrop = std::make_unique<Session>(m_tape->blueprint);
		return;
	}
	Level level;
	level.size = 6;
	level.seed = "portada";
	m_backdrop = std::make_unique<Session>(level);
}

// ---------------------------------------------------------------------------------------------
// Dibujo
// ---------------------------------------------------------------------------------------------

void App::drawScreen() {
	const float middle = m_canvas.width() / 2;
	// Se oscurece el fondo para que se lea el menú, salvo si el laberinto va aparte.
	const float shade = showsMazeAside() ? 0 : m_screen == Screen::Title ? 0.5f : 0.75f;
	m_canvas.fillRect({0, 0, m_canvas.width(), Canvas::kHeight}, {0.02f, 0.025f, 0.045f, shade});

	switch (m_screen) {
	case Screen::Title:
		drawTitle();
		break;
	case Screen::Levels:
		drawLevels();
		break;
	case Screen::Help:
		drawHelp();
		break;
	case Screen::Won:
		m_session->isVersus() ? drawVersusResult() : drawWon();
		break;
	case Screen::OwnLevels:
		drawOwnLevels();
		break;
	case Screen::OwnLevel:
		drawOwnLevel();
		break;
	case Screen::Recordings:
		drawRecordings();
		break;
	case Screen::OneRecording:
		drawOneRecording();
		break;
	case Screen::Saves:
		drawSaves();
		break;
	case Screen::PlayerName:
		drawName();
		break;
	case Screen::Scores:
		drawScores();
		break;
	case Screen::Company:
		drawCompany();
		break;
	case Screen::Join:
		drawJoin();
		break;
	case Screen::Address:
		drawAddress();
		break;
	case Screen::NetworkTest:
		drawNetworkTest();
		break;
	case Screen::Lobby:
		drawLobby();
		break;
	case Screen::Arenas:
		drawArenas();
		break;
	case Screen::EditorExit:
		m_canvas.drawText(tr("There are unsaved changes"), 40, middle, 170, palette::kText, Align::Center);
		m_menu.placeRows(middle, 270, 360);
		m_menu.drawRows(m_canvas);
		break;
	case Screen::Paused:
		m_canvas.drawText(tr("Paused"), 48, middle, 120, palette::kText, Align::Center);
		if (isInCompany() && !isLeftAlone()) {
			m_canvas.drawText(tr("The game goes on. Still playing: {}", listOthers()), 19, middle, 178, palette::kTextDim, Align::Center);
		}
		if (m_session->isVersus()) {
			m_menu.placeRows(middle, drawStandings(m_canvas, *m_session, namesInGame(), 214) + 14, 360);
			m_menu.drawRows(m_canvas);
			break;
		}
		m_menu.placeRows(middle, 206, 360, 616);
		m_menu.drawRows(m_canvas);
		drawChallenges(620);
		break;
	case Screen::Options:
		m_canvas.drawText(tr("Options"), 44, middle, 44, palette::kText, Align::Center);
		m_menu.placeRows(middle, 124, 560);
		m_menu.drawRows(m_canvas);
		break;
	case Screen::Cheats:
		drawCheats();
		break;
	case Screen::Graphics:
		drawGraphics();
		break;
	case Screen::FreeMaze:
		m_canvas.drawText(tr("Random maze"), 44, middle, 34, palette::kText, Align::Center);
		m_canvas.drawText(describeDifficulty(m_progress.difficulty), 19, middle, 94, palette::kTextDim, Align::Center);
		if (m_progress.difficulty == Difficulty::Custom) {
			m_menu.placeTwoColumns(middle, 136, std::min(500.0f, m_canvas.width() / 2 - 20));
		} else {
			m_menu.placeRows(middle, 136, 560);
		}
		m_menu.drawRows(m_canvas);
		break;
	default:
		break;
	}
}

void App::drawTitle() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText("MESH MAZE", 84, middle, 44, palette::kText, Align::Center);
	const bool isOnSkill = static_cast<bool>(m_menu.items()[m_menu.selected()].change); // el único ajuste que hay aquí
	std::string subtitle = isOnSkill ? describeSkill(m_progress.skill) : tr("A maze in all three dimensions");
	if (m_savedGame && m_menu.selected() == 0) {
		subtitle = m_savedGame->title + " · " + formatTime(m_savedGame->seconds);
	}
	if (isTogether() && !isOnSkill) {
		subtitle = tr("You are playing with {}: choose a maze for everybody", listOthers());
	}
	m_canvas.drawText(subtitle, 22, middle, 152, palette::kTextDim, Align::Center);
	m_menu.placeRows(middle, 206, 360, 626, 2);
	const int last = static_cast<int>(m_menu.items().size()) - 1; // el nombre y las puntuaciones van abajo, uno al lado del otro
	m_menu.place(last - 1, {middle - 245, 666, 240, 36});
	m_menu.place(last, {middle + 5, 666, 240, 36});
	m_menu.drawRows(m_canvas);
	const std::string stars = "★ " + std::to_string(m_progress.starTotal()) + " / " + std::to_string(m_progress.mostStars());
	const int medals = m_progress.medalTotal();
	m_canvas.drawText(stars, 24, medals > 0 ? middle - 34 : middle, 622, palette::kGold, Align::Center);
	if (medals > 0) {
		m_canvas.fillRect({middle + 48, 631, 15, 15}, palette::kMedal, 7.5f);
		m_canvas.drawText(std::to_string(medals), 24, middle + 70, 622, palette::kMedal);
	}
}

// En compañía se puede elegir cualquiera: cada persona irá por un nivel distinto.
bool App::areLevelsOpen() const {
	return m_cheats.has(Cheat::Levels) || isTogether();
}

// Los diez laberintos de ese nivel que salen en la lista. Los ocultos, cuando se han encontrado, o con el truco que los abre todos.
std::vector<int> App::listedLevels(int chapter) const {
	std::vector<int> levels;
	const int count = static_cast<int>(campaignLevels().size());
	for (int i = chapter * kMazesPerChapter; i < std::min(count, (chapter + 1) * kMazesPerChapter); ++i) {
		if (m_progress.isListed(i) || m_cheats.has(Cheat::Levels)) {
			levels.push_back(i);
		}
	}
	return levels;
}

// Cuántos niveles salen. El último, donde solo hay un laberinto oculto, cuando se ha encontrado.
int App::countChapters() const {
	int count = chapterOf(static_cast<int>(campaignLevels().size()) - 1) + 1;
	while (count > 1 && listedLevels(count - 1).empty()) {
		--count;
	}
	return count;
}

// Pasa a otro nivel y elige uno de sus laberintos. Del último se vuelve al primero.
void App::openChapter(int chapter, int maze) {
	m_chapter = (chapter + countChapters()) % countChapters();
	m_menu.select(maze);
	buildMenu();
}

// Las flechas, en «Elegir nivel»: al pasarse por delante o por detrás se cambia de nivel.
bool App::moveInLevels(int columns, int rows) {
	const int count = static_cast<int>(listedLevels(m_chapter).size());
	if (m_menu.selected() >= count) { // el ratón estaba en una pestaña
		m_menu.select(0);
		return true;
	}
	const int target = m_menu.selected() + columns + rows * kLevelColumns;
	if (target < 0) {
		const int previous = (m_chapter + countChapters() - 1) % countChapters();
		openChapter(previous, static_cast<int>(listedLevels(previous).size()) - 1);
	} else if (target >= count) {
		openChapter(m_chapter + 1, 0);
	} else {
		m_menu.select(target); // también los cerrados: así se ve cómo se llaman
	}
	return true;
}

void App::drawLevels() {
	const float middle = m_canvas.width() / 2;
	const std::string skill = m_progress.skill == Skill::Normal ? "" : std::string(" · ") + nameSkill(m_progress.skill);
	m_canvas.drawText(tr("Choose level") + skill, 44, middle, 40, palette::kText, Align::Center);
	constexpr float kCardWidth = 178;
	constexpr float kCardHeight = 184;
	constexpr float kTabGap = 8;
	const float width = kLevelColumns * kCardWidth + (kLevelColumns - 1) * 10;
	m_menu.placeCards(middle, 188, kCardWidth, kCardHeight);
	const std::vector<int> levels = listedLevels(m_chapter);
	const int count = static_cast<int>(levels.size());

	const int chapters = countChapters();
	const float tabWidth = (width - static_cast<float>(chapters - 1) * kTabGap) / static_cast<float>(chapters);
	for (int i = 0; i < chapters; ++i) {
		const Rect rect = {middle - width / 2 + static_cast<float>(i) * (tabWidth + kTabGap), 122, tabWidth, 40};
		m_menu.place(count + i, rect);
		const bool isHere = i == m_chapter;
		m_canvas.fillRect(rect, isHere || count + i == m_menu.selected() ? palette::kButtonSelected : palette::kButton, 9);
		const bool isOpen = m_progress.isUnlocked(i * kMazesPerChapter) || areLevelsOpen();
		m_canvas.drawTextIn(rect, m_menu.items()[count + i].label, 19, isHere ? palette::kGold : isOpen ? palette::kText : palette::kTextOff);
	}

	int stars = 0;
	for (int i = 0; i < count; ++i) {
		const MenuItem& item = m_menu.items()[i];
		const Rect& rect = item.rect;
		const LevelRecord record = m_progress.campaignRecordOf(levels[i]);
		stars += std::popcount(record.stars);
		const float cardMiddle = rect.x + rect.w / 2;
		m_canvas.fillRect(rect, i == m_menu.selected() ? palette::kButtonSelected : palette::kButton, 12);
		m_canvas.drawText(numberOf(levels[i]), 15, cardMiddle, rect.y + 20, item.enabled ? palette::kGold : palette::kTextOff, Align::Center);
		m_canvas.drawText(m_canvas.shorten(item.label, 18, rect.w - 16), 18, cardMiddle, rect.y + 46, item.enabled ? palette::kText : palette::kTextOff, Align::Center);
		if (!item.enabled) {
			m_canvas.drawText(tr("Locked"), 15, cardMiddle, rect.y + 104, palette::kTextOff, Align::Center);
			continue;
		}
		drawStars(m_canvas, record.stars, 24, cardMiddle, rect.y + 90);
		m_canvas.drawText(describeRecord(record), 14, cardMiddle, rect.y + 144, palette::kTextDim, Align::Center);
		drawMedals(m_canvas, record.medals, 8, rect.x + rect.w - 14, rect.y + 96);
	}
	m_canvas.drawText("★ " + std::to_string(stars) + " / " + std::to_string(3 * count), 24, middle, 590, palette::kGold, Align::Center);
	const char* footer = m_usesGamepad ? tr("{select}: play · {map} {light}: another level · {back}: back") : tr("Arrows and Enter, or mouse · Page Up, Page Down: another level · {back}: back");
	m_canvas.drawText(nameControls(footer), 17, middle, 662, palette::kTextDim, Align::Center);
}

void App::drawOwnLevels() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText(tr("My levels"), 44, middle, 40, palette::kText, Align::Center);
	drawFileCards([this](const std::string& path, const Rect& rect) {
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
	const char* text = tr("Each level is a text file: to share one, copy its file into this folder");
	m_canvas.drawText(text, 17, middle, 630, palette::kTextDim, Align::Center);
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
		m_canvas.drawText(describeLevel(file->blueprint), 19, middle, 146, palette::kTextDim, Align::Center);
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

void App::drawHelp() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText(tr("How to play"), 40, middle, 34, palette::kText, Align::Center);
	m_canvas.drawText(tr("Find the golden cell. Crystals and time give more stars."), 19, middle, 92, palette::kTextDim, Align::Center);
	const std::pair<const char*, const char*> lines[] = {
		{m_usesGamepad ? tr("Left stick") : "W A S D", tr("Move towards where you look")},
		{"{up} · {down}", tr("Up and down. With gravity: ladder, jump or crouch")},
		{m_usesGamepad ? tr("Right stick") : tr("Mouse or arrows"), tr("Look around")},
		{"{light}", tr("Flashlight. In the dark, with it off, guards only see you up close")},
		{"{push}", tr("Pull a lever, or push the wall in front of you: some are secret doors")},
		{"{fire} · {weapon}", tr("With a weapon: shoot, and change it (or 5 to 9). The noise attracts guards")},
		{"{throw}", tr("Throw a bottle, if you have any: the guards go to see what broke")},
		{"{mask}", tr("Put the gas mask on, or take it off: you can breathe in the gas, but you see worse")},
		{"{map}", tr("Map of what you have seen. You can walk with it open")},
		{"{hint}", tr("Hint: shows the way for 8 seconds and adds 15 to the clock")},
		{"{view}", tr("See the walls as a mesh, solid or DOOM style")},
		{"F2 · F3", tr("Save the game, and load one")},
		{"{pause} · F11", tr("Pause, and full screen")},
	};
	float y = 142;
	for (const auto& [key, meaning] : lines) {
		m_canvas.drawText(nameControls(key), 20, middle - 305, y, palette::kGold, Align::Right);
		m_canvas.drawText(meaning, 20, middle - 278, y, palette::kText);
		y += 25;
	}
	m_canvas.drawText(tr("The keys below light up where there is a way: white if you have not crossed it, green if you have."), 18, middle, y + 6, palette::kTextDim, Align::Center);
	m_canvas.drawText(tr("With gravity, stepping on a hatch drops you to the floor below. It only hurts in some mazes, from three floors up."), 18, middle, y + 33, palette::kTextDim, Align::Center);
	m_canvas.drawText(tr("Guards follow you if they see you in a straight line. If they touch you, you go back to the start."), 18, middle, y + 60, palette::kTextDim, Align::Center);
	m_canvas.drawText(tr("A big spider's bite takes one of your three hearts. The little ones slow you down, and fear the flashlight."), 18, middle, y + 87, palette::kTextDim, Align::Center);
	m_canvas.drawText(tr("Each door opens with the key or the lever of its color, which is always before it."), 18, middle, y + 114, palette::kTextDim, Align::Center);
	m_canvas.drawText(tr("Explorers, robots and critters do no harm, and explorers point to where you have to go next."), 18, middle, y + 141, palette::kTextDim, Align::Center);
	m_menu.placeRows(middle, 644, 240);
	m_menu.drawRows(m_canvas);
}

void App::drawCheats() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText(tr("Cheats"), 44, middle, 54, palette::kText, Align::Center);
	// Una tabla: el nombre y si está puesto, que son el menú; su código y qué hace.
	constexpr float kRowWidth = 400;
	constexpr float kCodeWidth = 112;
	constexpr float kTextSize = 17;
	std::array<std::string, kCheatCount + 1> texts; // el último, el de la velocidad
	float widest = 0;
	for (int i = 0; i <= kCheatCount; ++i) {
		texts[i] = i < kCheatCount ? describeCheat(static_cast<Cheat>(i)) : tr("Slower gives you more time to react");
		widest = std::max(widest, m_canvas.textWidth(texts[i], kTextSize));
	}
	const float room = m_canvas.width() - 60 - kRowWidth - 24 - kCodeWidth;
	const float size = kTextSize * std::min(1.0f, room / widest); // en una ventana estrecha, letra más pequeña
	const float left = middle - (kRowWidth + 24 + kCodeWidth + std::min(widest, room)) / 2;
	m_menu.placeRows(left + kRowWidth / 2, 124, kRowWidth, 610);
	m_menu.drawRows(m_canvas);
	for (int i = 0; i <= kCheatCount; ++i) {
		const Rect& row = m_menu.items()[i].rect;
		const Rgba& color = i == m_menu.selected() ? palette::kText : palette::kTextDim;
		const auto draw = [&](const std::string& text, float letter, float x, const Rgba& tint) {
			m_canvas.drawText(text, letter, x, row.y + (row.h - 1.35f * letter) / 2, tint);
		};
		if (i < kCheatCount) {
			std::string code = codeOf(static_cast<Cheat>(i));
			std::transform(code.begin(), code.end(), code.begin(), [](char letter) { return static_cast<char>(letter - 'a' + 'A'); });
			draw(code, kTextSize, left + kRowWidth + 24, palette::kGold);
		}
		draw(texts[i], size, left + kRowWidth + 24 + kCodeWidth, color);
	}
	m_canvas.drawText(tr("You can also type the codes while you play, as in DOOM."), 17, middle, 628, palette::kTextDim, Align::Center);
	m_canvas.drawText(tr("With cheats the level counts as finished, but crystals and time don't."), 17, middle, 654, palette::kTextDim, Align::Center);
}

// Los que se pueden ganar en esta partida, o que ya ha ganado.
unsigned App::challengesHere() const {
	const bool canHide = m_origin != Origin::Campaign || campaignLevels()[m_levelIndex].canHide(m_session->blueprint().skill);
	return (m_session->challenges() & ~(canHide ? 0U : MedalUnseen)) | m_session->medals();
}

// Los retos, en una fila: con la medalla puesta, los que no ha perdido.
void App::drawChallenges(float y) {
	if (m_session->hasCheated()) {
		return;
	}
	constexpr float kCoin = 20;
	constexpr float kSize = 17;
	const std::pair<Medal, const char*> all[] = {
		{MedalUnseen, tr("Nobody saw you")},
		{MedalUnhurt, tr("Not a scratch")},
		{MedalByHeart, tr("No map or hints")},
	};
	const unsigned here = challengesHere();
	const auto widthOf = [&](const char* text) { return kCoin + 6 + m_canvas.textWidth(text, kSize) + 22; };
	float width = -22;
	for (const auto& [medal, text] : all) {
		width += (here & medal) != 0 ? widthOf(text) : 0;
	}
	float x = (m_canvas.width() - width) / 2;
	for (const auto& [medal, text] : all) {
		if ((here & medal) == 0) {
			continue;
		}
		const bool isWon = (m_session->medals() & medal) != 0;
		const Rect coin = {x, y, kCoin, kCoin};
		m_canvas.fillRect(coin, isWon ? palette::kMedal : palette::kButton, kCoin / 2);
		m_canvas.drawTextIn(coin, isWon ? "✓" : "✗", 13, isWon ? palette::kDark : palette::kTextOff);
		m_canvas.drawText(text, kSize, x + kCoin + 6, y - 2, isWon ? palette::kText : palette::kTextOff);
		x += widthOf(text);
	}
}

void App::drawWon() {
	const float middle = m_canvas.width() / 2;
	const auto elapsed = static_cast<float>(m_screenTime);
	const Session& session = *m_session;

	const Rect card = {middle - 290, 60, 580, 640};
	m_canvas.fillRect({card.x - 3, card.y - 3, card.w + 6, card.h + 6}, palette::kGold, 19);
	m_canvas.fillRect(card, palette::kDark, 16);
	m_canvas.drawText(session.hasTakenSecretExit() ? tr("You found the secret exit!") : tr("You reached the exit!"), 38, middle, 78, palette::kGold, Align::Center);
	std::string title = titleWithSkill();
	if (const int times = session.timesCaught(); times > 0) {
		title += " · " + trCount(times, "caught once", "caught {} times");
	}
	m_canvas.drawText(m_canvas.shorten(title, 18, card.w - 40), 18, middle, 132, palette::kTextDim, Align::Center);

	// Las tres estrellas, una debajo de otra con su motivo. Aparecen de una en una.
	struct Goal {
		Star star;
		std::string text;
	};
	const Goal goals[] = {
		{StarExit, tr("Reach the exit")},
		{StarCrystals, tr("All the crystals: {} of {}", session.takenCount(), session.crystals().size())},
		{StarTime, tr("Under {} · {}", formatTime(session.targetSeconds()), formatTime(session.seconds(), true))},
	};
	float y = 168;
	float delay = 0.3f;
	for (const Goal& goal : goals) {
		const bool isWon = (session.stars() & goal.star) != 0;
		const float grow = std::clamp((elapsed - delay) / 0.25f, 0.0f, 1.0f);
		if (grow > 0) {
			const float size = 34 * (1.6f - 0.6f * grow); // entra grande y encoge hasta su tamaño
			const Rgba& color = isWon ? palette::kGold : palette::kTextOff;
			m_canvas.drawTextIn({middle - 215, y, 50, 46}, isWon ? "★" : "☆", size, color);
			m_canvas.drawText(goal.text, 21, middle - 150, y + 8, isWon ? palette::kText : palette::kTextDim);
		}
		y += 44;
		delay += 0.25f;
	}
	if (!session.hasCheated()) {
		m_canvas.drawText(std::to_string(pointsOf(session, challengesHere() & session.medals())), 34, middle + 216, 206, palette::kGold, Align::Center);
		m_canvas.drawText(tr("points"), 16, middle + 216, 250, palette::kTextDim, Align::Center);
	}
	drawChallenges(y + 6);
	y += 38;
	// Los secretos y los vigilantes caídos no dan estrella: se cuentan, como al acabar un nivel de DOOM.
	std::string count;
	bool isAll = true;
	const auto addCount = [&](const std::string& text, int done, std::size_t total) {
		count += (count.empty() ? "" : " · ") + text;
		isAll = isAll && done == static_cast<int>(total);
	};
	if (const int secrets = session.secretCount(); secrets > 0) {
		addCount(tr("Secrets: {} of {}", session.foundSecrets(), secrets), session.foundSecrets(), secrets);
	}
	if (const std::size_t guards = session.guards().size(); guards > 0 && (session.blueprint().hasWeapons() || session.killCount() > 0)) {
		addCount(tr("Guards down: {} of {}", session.killCount(), guards), session.killCount(), guards);
	}
	if (session.blueprint().secretExit >= 0 && !session.hasTakenSecretExit()) { // si nadie lo dijera, casi nadie la buscaría
		count += (count.empty() ? "" : " · ") + std::string(tr("There is another exit"));
		isAll = false;
	}
	if (!count.empty()) {
		m_canvas.drawText(count, 19, middle, y - 4, isAll ? palette::kGold : palette::kTextDim, Align::Center);
		y += 24;
	}
	const int streak = m_origin == Origin::Daily && !isInCompany() ? m_progress.streakOn(m_day) : 0;
	if (streak > 1) {
		m_canvas.drawText(tr("{} days in a row · Your longest streak: {}", streak, m_progress.daily.bestStreak), 19, middle, y + 6, palette::kGreen, Align::Center);
	} else if (m_isRecord) {
		m_canvas.drawText(tr("Your best time!"), 21, middle, y + 4, palette::kGreen, Align::Center);
	} else if (session.hasCheated()) {
		m_canvas.drawText(tr("With cheats, only the exit star counts"), 19, middle, y + 6, palette::kTextDim, Align::Center);
	}

	m_menu.placeRows(middle, 398, 360, 694);
	m_menu.drawRows(m_canvas);
	if (isTogether() && !m_company->isHost()) {
		m_canvas.drawText(tr("{} is choosing the next maze", nameInGame(0)), 19, middle, 650, palette::kTextDim, Align::Center);
	}

	// Destello dorado al llegar, que se apaga en un segundo.
	const float flash = std::max(0.0f, 1 - elapsed / 0.9f);
	if (flash > 0) {
		m_canvas.fillRect({0, 0, m_canvas.width(), Canvas::kHeight}, {1.0f, 0.84f, 0.43f, 0.9f * flash * flash});
	}
}

} // namespace meshmaze
