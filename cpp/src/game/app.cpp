#include "game/app.h"

#include "base/text_file.h"
#include "base/window_size.h"
#include "core/blueprint_text.h"
#include "core/cell_height.h"
#include "core/daily.h"
#include "core/hearing.h"
#include "core/hoist.h"
#include "core/language.h"
#include "core/low_passage.h"
#include "core/outdoors.h"
#include "core/pilot.h"
#include "core/raised_floor.h"
#include "core/stair.h"
#include "game/caption_view.h"
#include "game/hud.h"
#include "game/versus_hud.h"
#include "view/palette.h"
#include "view/player_files.h"
#include "view/scene_builder.h"
#include "view/sign_board.h"
#include "view/steering.h"
#include "view/world_setup.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <utility>

namespace meshmaze {

namespace {

constexpr double kZoom = 3;			  // cuánto se acerca la vista con el botón derecho
constexpr double kScopeZoom = 6;	  // y por la mira del rifle
constexpr double kZoomSeconds = 0.15; // y lo que tarda
constexpr double kScreamRange = 14; // a los pasos a los que ya no se oye un grito
constexpr double kStickTurn = 2.8;	  // y con la palanca a tope, con la velocidad en 5

// En los menús, y al ver una grabación, cada botón del mando hace de una tecla. En la partida, lo que diga Controls.
SDL_Scancode menuKeyOf(SDL_GamepadButton button) {
	switch (button) {
	case SDL_GAMEPAD_BUTTON_DPAD_UP:
		return SDL_SCANCODE_UP;
	case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
		return SDL_SCANCODE_DOWN;
	case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
		return SDL_SCANCODE_LEFT;
	case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
		return SDL_SCANCODE_RIGHT;
	case SDL_GAMEPAD_BUTTON_SOUTH:
	case SDL_GAMEPAD_BUTTON_START:
		return SDL_SCANCODE_RETURN;
	case SDL_GAMEPAD_BUTTON_EAST:
		return SDL_SCANCODE_ESCAPE;
	default:
		return SDL_SCANCODE_UNKNOWN;
	}
}

int countKeys(const Session& session) {
	const std::vector<Lock>& locks = session.locks();
	return static_cast<int>(std::count_if(locks.begin(), locks.end(), [](const Lock& lock) { return lock.hasKey; }));
}

// Las celdas que salen en el mapa.
int countKnown(const Session& session) {
	int count = 0;
	for (int cell = 0; cell < session.maze().cellCount(); ++cell) {
		count += session.discovery().knows(cell);
	}
	return count;
}

} // namespace

App::App(SDL_Window* window, ImageLoader images, const std::string& savePath, const OutputFolders& folders, bool isLocal)
	: m_window(window), m_savePath(savePath), m_folders(folders), m_renderer(std::move(images)), m_library(levelFolderOf(savePath), extraLevelFolder()),
	  m_recordings(savePath.empty() ? "" : folderOf(savePath) + "recordings/"), m_saves(savePath.empty() ? "" : folderOf(savePath) + "saves/"), m_isLocal(isLocal) {
	if (!savePath.empty()) {
		m_progress = Progress::fromText(loadText(savePath).value_or(""));
		m_scores = ScoreTable::fromText(loadText(scoresPath()).value_or(""));
	}
	applySettings();
	if (!m_progress.settings.fullscreen) {
		resizeWindow(m_window, {m_progress.settings.windowWidth, m_progress.settings.windowHeight});
	}
	openScreen(Screen::Title);
}

// Lleva los ajustes a los textos, a la ventana y al sonido.
void App::applySettings() {
	setLanguage(m_progress.settings.language);
	applySound();
	m_menu.setTextScale(static_cast<float>(scaleOf(m_progress.settings.textSize)));
	m_gamepad.swapSticks(m_progress.settings.swapSticks);
	applyGraphics();
}

void App::save() const {
	if (m_savePath.empty()) {
		return;
	}
	if (m_origin != Origin::Test) {
		saveText(m_savePath, m_progress.toText());
		return;
	}
	// Probando un nivel, el progreso es del otro juego, que puede estar abierto: aquí solo cambian los ajustes.
	Progress progress = Progress::fromText(loadText(m_savePath).value_or(""));
	progress.settings = m_progress.settings;
	saveText(m_savePath, progress.toText());
}

void App::finish() {
	rememberWindow();
	save();
}

// ---------------------------------------------------------------------------------------------
// Partida
// ---------------------------------------------------------------------------------------------

void App::startLevel(int levelIndex) {
	m_origin = Origin::Campaign;
	m_levelIndex = levelIndex;
	Blueprint blueprint = createBlueprint(campaignLevels()[levelIndex]);
	blueprint.skill = m_progress.skill;
	if (!traitsOf(blueprint.skill).hasGuards && campaignLevels()[levelIndex].isTipOnGuards) {
		blueprint.tip = kStrollTip;
	}
	startSession(blueprint);
}

// Cinco letras al azar.
std::string App::createSeed() {
	std::string seed;
	for (int i = 0; i < 5; ++i) {
		seed += static_cast<char>('a' + SDL_rand(26));
	}
	return seed;
}

void App::startFreeMaze() {
	// La semilla sale en el marcador; en la versión web, la misma con el mismo tamaño da el mismo laberinto, si no lleva vigilantes ni
	// puertas.
	const std::string seed = createSeed();
	Level& custom = m_progress.freeMaze;
	custom.seed = seed;
	custom.crystals = custom.size;
	const Difficulty difficulty = m_progress.difficulty;
	m_origin = Origin::Random;
	m_levelIndex = -1;
	save();
	startSession(createBlueprint(difficulty == Difficulty::Custom ? custom : createRandomLevel(difficulty, seed)));
}

// La fecha y la hora de donde está el jugador.
SDL_DateTime App::now() {
	SDL_Time time = 0;
	SDL_DateTime date = {};
	SDL_GetCurrentTime(&time);
	SDL_TimeToDateTime(time, &date, true);
	return date;
}

std::string App::today() {
	const SDL_DateTime date = now();
	return nameDay(date.year, date.month, date.day);
}

void App::startDailyMaze() {
	m_day = today();
	m_origin = Origin::Daily;
	m_levelIndex = -1;
	startSession(createBlueprint(createDailyLevel(m_day)));
}

void App::startOwnLevel() {
	const LevelFile* file = m_library.find(m_ownPath);
	if (file && file->isPlayable()) {
		m_origin = Origin::Own;
		m_levelIndex = -1;
		m_packIndex = -1;
		startSession(atChosenSkill(file->blueprint));
	}
}

// Un nivel propio se juega con la dificultad del menú, salvo que en su fichero ponga otra.
Blueprint App::atChosenSkill(Blueprint level) const {
	level.skill = level.skill == Skill::Normal ? m_progress.skill : level.skill;
	return level;
}

// Lo hecho en él con esa dificultad. `id` es su levelIdOf, que ya está calculado.
LevelRecord App::ownRecordOf(const std::string& id, const Blueprint& level) const {
	return m_progress.recordOf(recordIdOf(id, level.skill == Skill::Normal ? m_progress.skill : level.skill));
}

void App::startTest(const std::string& path, bool isFlying) {
	std::string error;
	const std::optional<Blueprint> blueprint = loadLevel(path, error);
	if (!blueprint) {
		throw std::runtime_error(path + "\n" + error);
	}
	m_origin = Origin::Test;
	m_levelIndex = -1;
	const Blueprint level = atChosenSkill(*blueprint);
	m_progress.skill = level.skill; // no se guarda: es para el menú de pausa, donde se puede cambiar
	startSession(level);
	if (isFlying) {
		m_cheats.set(Cheat::Flight, true);
		command(cheatsOrder(m_cheats));
	}
}

void App::startSession(const Blueprint& blueprint) {
	PartyRules rules = m_progress.party;
	rules.mode = m_origin == Origin::Arena ? PartyMode::Versus : m_origin == Origin::Horde ? PartyMode::Horde : PartyMode::Cooperative;
	rules.kit = m_origin == Origin::Descent ? std::optional(m_progress.descent->kit) : std::nullopt;
	if (isTogether() && m_origin != Origin::Test) { // en compañía, los empieza quien ha creado la partida, y para todas
		const bool isRandom = m_origin == Origin::Random || m_origin == Origin::Daily;
		if (const auto maze = m_company->start({m_origin == Origin::Campaign ? m_levelIndex : -1, blueprint, rules, isRandom})) {
			beginTogether(*maze);
		}
		return;
	}
	rules.round = SDL_rand(1'000'000); // que no vengan siempre los mismos, ni por el mismo sitio
	prepareSession(blueprint, 1, 0, rules);
	m_track = {};
	loadGhost();
	m_recording = {};
	m_recording.rules = rules;
	m_recording.title = titleWithSkill();
	m_recording.player = m_progress.player;
	m_recording.date = today();
	m_recording.blueprint = blueprint;
	m_savedSteps = m_gameSteps = -1;
	command(cheatsOrder(m_cheats));
}

// Lo que hace falta para jugar un laberinto y también para ver una grabación. Si juegan varias personas, `me` es la que se maneja aquí.
void App::prepareSession(const Blueprint& blueprint, int players, int me, const PartyRules& rules) {
	m_session = std::make_unique<Session>(blueprint, players, rules);
	m_maze = blueprint;
	m_session->watch(me);
	m_song = blueprint.seed;
	m_tune = blueprint.tuneAt(m_session->currentCell());
	m_tuneSong = blueprint.song;
	m_tuneSince = 0;
	m_sign.reset();
	m_signShare = 0;
	applyMusic();
	for (const SoundPlan& sound : blueprint.sounds) {
		m_sounds.prepare(sound.noise);
	}
	for (const Noise noise : blueprint.ambiences) {
		m_sounds.prepare(noise);
	}
	for (const TriggerPlan& trigger : blueprint.triggers) {
		m_sounds.prepare(trigger.noise);
	}
	raiseWalls(m_renderer, *m_session);
	m_mapLook = {0.55, mapPitchFor(m_session->maze())};
	m_mapDistance = m_session->maze().longestSide() * 1.75;
	m_notices.start();
	listenAnew();
	m_turn = {};
	m_zoom = 0;
	standUp();
	m_pending = 0;
	openScreen(Screen::Playing);
}

// Los que escuchan la partida la comparan con cómo estaba: al empezar otra, o al saltar a otro momento, empiezan de cero.
void App::listenAnew() {
	m_talk = {};
	m_cries.emplace(*m_session);
	m_things.emplace(*m_session);
	m_captions.clear();
	m_downfall.stop();
	m_downfallAge = m_session->player(m_session->watched()).downfall.age;
	m_fallsSeen = 0;
	m_stridesHeard.assign(static_cast<std::size_t>(m_session->playerCount()), 0);
}

// Todo lo que hace quien juega pasa por aquí, y así queda grabado. Mientras ve una grabación no manda nada.
void App::command(const Order& order) {
	if (m_replay) {
		return;
	}
	if (order.kind != Order::Kind::Turn) {
		applyTurn(); // lo que ha girado antes, va antes
	}
	if (isInCompany()) { // se cumplirá dentro de unos pasos, a la vez en todos los ordenadores
		playSoundOf(order);
		m_company->game()->command(order);
		return;
	}
	m_recording.add(order);
	obey(order);
}

void App::playSoundOf(const Order& order) {
	if (order.kind == Order::Kind::Hint) {
		m_sounds.play(Sound::Hint);
	} else if (order.kind == Order::Kind::Flashlight) {
		m_sounds.play(Sound::Switch);
	}
}

// Cumple una orden, sea de quien juega o de una grabación. Devuelve lo mismo que giveOrder.
bool App::obey(const Order& order) {
	playSoundOf(order);
	return giveOrder(*m_session, order);
}

// El ratón avisa hasta mil veces por segundo: se junta todo y se gira una vez en cada fotograma.
void App::applyTurn() {
	if (const Order order = turnOrder(m_turn); order.a != 0 || order.b != 0) {
		command(order);
	}
}

void App::restartSession() {
	Blueprint blueprint = m_maze;
	if (m_origin == Origin::Test) {
		blueprint.skill = m_progress.skill;
	}
	startSession(blueprint);
}

// Con qué nombre se guarda lo de este nivel de la campaña. La dificultad es la de la partida: la del menú puede haber cambiado.
std::string App::campaignId() const {
	return recordIdOf(campaignLevels()[m_levelIndex].id, m_session->blueprint().skill);
}

// Dónde se guarda el recorrido de la mejor partida de este laberinto. Vacío si no se guarda: los del azar no se repiten.
std::string App::ghostPath() const {
	if (m_savePath.empty() || m_origin == Origin::Random || m_origin == Origin::Test || m_origin == Origin::Horde || m_origin == Origin::Descent) {
		return "";
	}
	const std::string name = m_origin == Origin::Campaign ? campaignId() : m_origin == Origin::Daily ? "daily" : recordIdOf(levelIdOf(m_maze), m_maze.skill);
	return folderOf(m_savePath) + "ghosts/" + name + ".txt";
}

void App::loadGhost() {
	const std::string path = ghostPath();
	m_ghost = path.empty() ? std::nullopt : GhostTrack::fromText(loadText(path).value_or(""), levelIdOf(m_maze));
}

void App::saveGhost() const {
	if (const std::string path = ghostPath(); !path.empty() && !m_track.isTooLong()) {
		SDL_CreateDirectory((folderOf(m_savePath) + "ghosts").c_str());
		saveText(path, m_track.toText(levelIdOf(m_maze)));
	}
}

void App::finishSession() {
	m_isRecord = false;
	if (isInCompany()) { // ni récords ni puntuaciones: los de siempre son de una persona sola
		openScreen(Screen::Won);
		return;
	}
	if (m_origin == Origin::Descent) {
		finishFloor();
		return;
	}
	readSavedGame();
	if (m_savedGame && m_savedGame->source == sourceOf()) {
		SDL_RemovePath(savedGamePath().c_str()); // ya no está a medias
	}
	if (m_origin == Origin::Daily && !m_session->hasCheated()) {
		m_isRecord = m_progress.addDailyResult(m_day, m_session->stars(), m_session->seconds(), m_session->medals());
		save();
	}
	if (m_origin == Origin::Campaign) { // el oculto se encuentra por la salida secreta o, con el truco de los niveles, jugándolo
		const Level& found = campaignLevels()[m_session->hasTakenSecretExit() ? levelAfter(m_levelIndex, true) : m_levelIndex];
		if (found.isHidden()) {
			m_progress.markFound(found.id);
		}
	}
	if (m_origin == Origin::Campaign || m_origin == Origin::Own) {
		const bool isOwn = m_origin == Origin::Own;
		const std::string id = isOwn ? recordIdOf(levelIdOf(m_maze), m_maze.skill) : campaignId();
		if (m_session->hasCheated()) {
			m_progress.markFinished(id);
		} else {
			m_isRecord = m_progress.addResult(id, m_session->stars(), m_session->seconds(), m_session->medals());
		}
		save();
	}
	if (!m_session->hasCheated() && (!m_ghost || m_track.seconds() < m_ghost->seconds())) {
		saveGhost();
	}
	openResult();
}

std::string App::sessionTitle() const {
	if (m_replay) {
		return m_replay->recording().title;
	}
	const Blueprint& blueprint = m_session->blueprint();
	switch (m_origin) {
	case Origin::Campaign:
		return numberOf(m_levelIndex) + " · " + tr(blueprint.name);
	case Origin::Random:
		return tr(blueprint.name) + " · " + blueprint.seed;
	case Origin::Arena:
		return tr(blueprint.name);
	case Origin::Horde:
		return tr("Horde") + std::string(" · ") + tr(blueprint.name);
	case Origin::Descent:
		return tr("Descent") + std::string(" · ") + tr("Depth {}", m_session->rules().kit->floor);
	case Origin::Daily:
		return tr("Maze of the day") + (" · " + m_day);
	case Origin::Test:
		return tr("Test · {}", blueprint.name);
	case Origin::Own:
		if (packInPlay()) {
			return std::to_string(m_packIndex + 1) + " · " + nameText(blueprint.name);
		}
		break;
	}
	return nameText(blueprint.name);
}

// ¿Son nuestros los textos del laberinto que se juega? Los que vienen con el juego están traducidos. En compañía y en una grabación
// no se sabe de dónde ha salido, y se prueba.
bool App::hasOurTexts() const {
	const PackFile* const pack = packInPlay();
	return m_origin == Origin::Campaign || m_origin == Origin::Horde || m_origin == Origin::Descent || (pack && pack->isExtra) || m_replay || isInCompany();
}

// Un texto de ese laberinto: su nombre, su consejo, un cartel... Los de los niveles propios se dejan tal como estén escritos.
std::string App::nameText(const std::string& text) const {
	return hasOurTexts() ? tr(text) : text;
}

// El marcador lleva la dificultad en otra línea; en las grabaciones y al terminar, va con el título.
std::string App::titleWithSkill() const {
	const Skill skill = m_session->blueprint().skill;
	return sessionTitle() + (m_replay ? "" : skillSuffix(skill));
}

// Convierte lo que ha pasado en la partida en sonidos.
void App::playEvents(double seconds) {
	const std::vector<GameEvent> events = m_session->takeEvents();
	playRecordings(events, seconds);
	if (std::find(events.begin(), events.end(), GameEvent::PropBroken) != events.end()) {
		showProps(m_renderer, *m_session); // una vez, aunque se hayan roto varios
	}
	for (const GameEvent event : events) {
		switch (event) {
		case GameEvent::MatchOver:
			m_sounds.play((m_session->isHorde() ? m_session->hasHeldOut() : m_session->standings().front() == m_session->watched()) ? Sound::Win : Sound::Caught);
			break;
		case GameEvent::WaveStarted:
			m_sounds.play(Sound::Ambush);
			m_notices.showNews(m_session->wave() % kBossWaves == 0 ? tr("Wave {}! A colossus is coming", m_session->wave()) : tr("Wave {}!", m_session->wave()));
			break;
		case GameEvent::WaveCleared:
			m_sounds.play(Sound::Secret);
			m_notices.showNews(tr("Wave {} is over! Everything is back in its place", m_session->wave()));
			break;
		case GameEvent::Struck:
			m_sounds.play(Sound::Bite);
			m_notices.showHurt(Harm::Guard);
			break;
		case GameEvent::Step:
			m_sounds.play(Sound::Step);
			break;
		case GameEvent::Landed:
			m_sounds.play(Sound::Landing);
			break;
		case GameEvent::CrystalTaken:
			m_sounds.play(Sound::Crystal);
			break;
		case GameEvent::ExitReached:
			m_sounds.play(Sound::Win);
			break;
		case GameEvent::FlashlightTaken:
			m_notices.showFlashlight();
			m_sounds.play(Sound::Key);
			break;
		case GameEvent::KeyTaken:
			m_sounds.play(Sound::Key);
			break;
		case GameEvent::DoorBlocked:
			m_sounds.play(Sound::Locked);
			break;
		case GameEvent::SecretFound:
			m_sounds.play(Sound::Secret);
			m_notices.showSecret();
			break;
		case GameEvent::AmbushSprung:
			m_sounds.play(Sound::Ambush);
			m_notices.showAmbush();
			break;
		case GameEvent::WallOpened:
			m_sounds.play(Sound::Secret);
			m_notices.showWall();
			break;
		case GameEvent::WallClosing:
			m_sounds.play(Sound::Ambush);
			m_notices.showShutter();
			break;
		case GameEvent::FloodStarted:
			m_sounds.play(Sound::Alarm);
			m_notices.showFlood();
			break;
		case GameEvent::DrainStarted:
			m_sounds.play(Sound::Drain);
			m_notices.showDrain();
			break;
		case GameEvent::LightsSwitched: // cambian también lo que alumbra a las paredes y las lámparas
			raiseWalls(m_renderer, *m_session);
			m_sounds.play(Sound::Lamps);
			break;
		case GameEvent::WaterMoved:
			if (m_session->blueprint().hasFires() || m_session->blueprint().hasToxicWater()) { // el resplandor del suelo está en las paredes
				raiseWalls(m_renderer, *m_session);
			} else {
				m_renderer.setFog(m_session->now(), m_session->lights(), m_session->smoke());
			}
			break;
		case GameEvent::GuardCame:
			m_sounds.play(Sound::Ambush);
			break;
		case GameEvent::WallPushed:
			m_sounds.play(Sound::Push);
			break;
		case GameEvent::WeaponTaken:
			m_sounds.play(Sound::Weapon);
			m_notices.showWeapon(*m_session->weapon());
			break;
		case GameEvent::AmmoTaken:
			m_sounds.play(Sound::Ammo);
			break;
		case GameEvent::WeaponChanged:
			m_sounds.play(Sound::Draw);
			break;
		case GameEvent::GunEmpty:
			m_sounds.play(Sound::Empty);
			m_notices.showEmpty();
			break;
		case GameEvent::CrackPushed:
			m_sounds.play(Sound::Push);
			m_notices.showCrack();
			break;
		case GameEvent::Blasted:
			m_notices.showHurt(Harm::Blast);
			break;
		case GameEvent::ArmsBack:
			m_sounds.play(Sound::Ammo);
			m_notices.showArmsBack();
			break;
		case GameEvent::LeverPulled:
			m_notices.showLever(m_session->locks()[m_session->lastLever()].color);
			break;
		case GameEvent::LightsChanged:
			m_renderer.setFog(m_session->now(), m_session->lights(), m_session->smoke()); // también brilla según la luz que haya
			if (m_session->flicker() != Light::Dim && !isSilent(hearLamps(*m_session))) {
				m_sounds.play(Sound::Lamps);
			}
			break;
		case GameEvent::Teleported:
			m_sounds.play(Sound::Teleport);
			m_notices.showTeleport();
			break;
		case GameEvent::PropBroken:
		case GameEvent::EnemyHurt:
		case GameEvent::EnemyKilled:
		case GameEvent::PistolFired:
		case GameEvent::ShotgunFired:
		case GameEvent::FriendFired:
		case GameEvent::DoorOpened:
		case GameEvent::DoorMoved:
		case GameEvent::LiftMoved:
		case GameEvent::HoistCalled:
		case GameEvent::GlassBroken:
		case GameEvent::Exploded:
		case GameEvent::FireballThrown:
		case GameEvent::FireballBurst:
		case GameEvent::NailsStuck:
		case GameEvent::GuardStruck:
		case GameEvent::AxeSwung:
		case GameEvent::AxeStuck:
		case GameEvent::PlasmaFired:
		case GameEvent::RocketFired:
		case GameEvent::DoubleShotgunFired:
		case GameEvent::RifleFired:
		case GameEvent::KnifeLanded:
		case GameEvent::KnifeStuck:
		case GameEvent::BottleThrown:
		case GameEvent::BottleBroken:
		case GameEvent::GrenadeBounced:
		case GameEvent::SmokeReleased:
			break; // esto solo suena (playRecordings) o ya está hecho
		case GameEvent::EnemyUnharmed:
			m_notices.showNews(tr("Nothing hurts it. Run, hide, or make noise somewhere else"));
			break;
		case GameEvent::GuardAlerted:
			m_sounds.play(Sound::Alert);
			break;
		case GameEvent::Bitten:
			m_sounds.play(Sound::Bite);
			m_notices.showHurt(Harm::Spider);
			break;
		case GameEvent::SpiderlingLanded:
			m_sounds.play(Sound::Skitter);
			break;
		case GameEvent::Caught:
			m_sounds.play(Sound::Caught);
			m_notices.showCaught(Harm::Guard);
			closeMap();
			break;
		case GameEvent::Crushed:
			m_sounds.play(Sound::Caught);
			m_notices.showCaught(Harm::Crusher);
			closeMap();
			break;
		case GameEvent::BlownUp:
			m_notices.showCaught(Harm::Blast);
			closeMap();
			break;
		case GameEvent::Burned:
			m_notices.showHurt(Harm::Fire);
			break;
		case GameEvent::BurnedUp:
			m_notices.showCaught(Harm::Fire);
			closeMap();
			break;
		case GameEvent::Poisoned:
			m_notices.showHurt(Harm::Toxic);
			break;
		case GameEvent::Dissolved:
			m_notices.showCaught(Harm::Toxic);
			closeMap();
			break;
		case GameEvent::Splashed:
			m_sounds.play(Sound::Splash);
			break;
		case GameEvent::Waded:
			m_sounds.play(Sound::Wade);
			break;
		case GameEvent::Surfaced:
			m_sounds.play(m_session->air() < 0.6 ? Sound::Gasp : Sound::Splash);
			break;
		case GameEvent::Drowning:
			m_sounds.play(Sound::Choke);
			m_notices.showHurt(Harm::Water);
			break;
		case GameEvent::Drowned:
			m_sounds.play(Sound::Choke);
			m_notices.showCaught(Harm::Water);
			closeMap();
			break;
		case GameEvent::Scorched:
			m_notices.showHurt(Harm::Fireball);
			break;
		case GameEvent::ShotDown:
			m_notices.showCaught(Harm::Fireball);
			closeMap();
			break;
		case GameEvent::Nailed:
			m_notices.showHurt(Harm::Nails);
			break;
		case GameEvent::NailedDown:
			m_notices.showCaught(Harm::Nails);
			closeMap();
			break;
		case GameEvent::FallHurt:
			m_notices.showHurt(Harm::Fall);
			break;
		case GameEvent::FallEnded:
			m_notices.showCaught(Harm::Fall);
			closeMap();
			break;
		case GameEvent::Shocked:
			m_notices.showHurt(Harm::Cable);
			break;
		case GameEvent::Electrocuted:
			m_notices.showCaught(Harm::Cable);
			closeMap();
			break;
		case GameEvent::Mauled:
			m_sounds.play(Sound::Bite);
			m_notices.showHurt(Harm::Boss);
			break;
		case GameEvent::Clawed:
			m_sounds.play(Sound::Bite);
			m_notices.showHurt(Harm::Wraith);
			break;
		case GameEvent::Grabbed:
			m_sounds.play(Sound::Bite);
			m_notices.showHurt(Harm::Zombie);
			break;
		case GameEvent::Gnawed:
			m_sounds.play(Sound::Bite);
			m_notices.showHurt(Harm::Flyer);
			break;
		case GameEvent::GuardsFighting:
			m_notices.showFight();
			break;
		case GameEvent::BossFallen:
			m_sounds.play(Sound::Idol);
			m_notices.showFallenBoss();
			break;
		case GameEvent::IdolTaken:
			m_sounds.play(Sound::Idol);
			m_notices.showItem(ItemKind::Idol);
			break;
		case GameEvent::ExitBlocked:
			m_sounds.play(Sound::Locked);
			m_notices.showClosedExit();
			break;
		case GameEvent::EscapeTick:
		case GameEvent::DoorTick:
			m_sounds.play(Sound::Tick);
			break;
		case GameEvent::TimeOut:
			m_sounds.play(Sound::Caught);
			m_notices.showCaught(Harm::Clock);
			closeMap();
			break;
		case GameEvent::Returned:
			m_sounds.play(Sound::Teleport);
			m_notices.showNews(tr("You are back at the start. The clock has moved forward"));
			closeMap();
			break;
		case GameEvent::Chalked:
			m_sounds.play(Sound::Chalk);
			break;
		case GameEvent::ChalkErased:
			m_sounds.play(Sound::ChalkRub);
			break;
		case GameEvent::ChalkMissed:
			m_sounds.play(Sound::MenuMove);
			m_notices.showNews(tr("There is no wall close enough to mark"));
			break;
		case GameEvent::PartnerChalked: // su etiqueta dice dónde
			m_sounds.play(Sound::Chalk);
			m_sounds.play(Sound::Friend);
			break;
		case GameEvent::InvisibilityTaken:
			m_sounds.play(Sound::Power);
			m_notices.showItem(ItemKind::Invisibility);
			break;
		case GameEvent::NightVisionTaken:
			m_sounds.play(Sound::Power);
			m_notices.showItem(ItemKind::NightVision);
			break;
		case GameEvent::PlanTaken:
			m_sounds.play(Sound::Power);
			m_notices.showItem(ItemKind::Plan);
			break;
		case GameEvent::MedikitTaken:
			m_sounds.play(Sound::Heal);
			m_notices.showItem(ItemKind::Medikit);
			break;
		case GameEvent::HeartTaken:
			m_sounds.play(Sound::Power);
			m_notices.showItem(ItemKind::Heart);
			break;
		case GameEvent::ArmorTaken:
			m_sounds.play(Sound::Armor);
			m_notices.showItem(ItemKind::Armor);
			break;
		case GameEvent::SuitTaken:
			m_sounds.play(Sound::Power);
			m_notices.showItem(ItemKind::Suit);
			break;
		case GameEvent::StrengthTaken:
			m_sounds.play(Sound::Power);
			m_notices.showItem(ItemKind::Strength);
			break;
		case GameEvent::BottlesTaken:
			m_sounds.play(Sound::Bottles);
			m_notices.showItem(ItemKind::Bottles);
			break;
		case GameEvent::GrenadesTaken:
			m_sounds.play(Sound::Weapon);
			m_notices.showItem(ItemKind::Grenades);
			break;
		case GameEvent::SmokeBombsTaken:
			m_sounds.play(Sound::Weapon);
			m_notices.showItem(ItemKind::SmokeBombs);
			break;
		case GameEvent::ThrowableChanged:
			m_sounds.play(Sound::Draw);
			break;
		case GameEvent::Drank:
			m_sounds.play(Sound::Drink);
			m_notices.showItem(ItemKind::Fountain);
			break;
		case GameEvent::MaskTaken:
			m_sounds.play(Sound::Armor);
			m_notices.showItem(ItemKind::Mask);
			break;
		case GameEvent::MaskMoved:
			m_sounds.play(Sound::Mask);
			break;
		case GameEvent::GogglesMoved:
			m_sounds.play(Sound::Goggles);
			break;
		case GameEvent::GasBreathed:
			m_sounds.play(Sound::Cough);
			break;
		case GameEvent::Gassed:
			m_notices.showHurt(Harm::Gas);
			break;
		case GameEvent::Suffocated:
			m_sounds.play(Sound::Cough);
			m_notices.showCaught(Harm::Gas);
			closeMap();
			break;
		case GameEvent::ItemLeft:
			m_notices.showLeftItem();
			break;
		case GameEvent::ArmorBroken:
			m_sounds.play(Sound::ArmorBreak);
			m_notices.showBrokenArmor();
			break;
		case GameEvent::FriendJoined:
			if (m_progress.settings.voices == 0) {
				m_sounds.play(Sound::Friend); // ya que no habla, silba
			}
			m_notices.showItem(ItemKind::Friend);
			break;
		case GameEvent::SurvivorJoined:
			if (m_progress.settings.voices == 0) {
				m_sounds.play(Sound::Friend);
			}
			m_notices.showItem(ItemKind::Survivor);
			break;
		case GameEvent::SurvivorScared:
			m_sounds.play(Sound::Locked);
			m_notices.showScared();
			break;
		case GameEvent::BystanderSeen:
			m_notices.showBystander(false);
			break;
		case GameEvent::BystanderKilled:
			m_notices.showBystander(true);
			break;
		case GameEvent::CameraSpotted:
			m_sounds.play(Sound::Beep);
			m_notices.showCamera(false);
			break;
		case GameEvent::CameraAlarm:
			m_sounds.play(Sound::Alarm);
			m_notices.showCamera(true);
			break;
		case GameEvent::PowerEnded:
			m_sounds.play(Sound::PowerEnd);
			break;
		case GameEvent::PartnerCaught:
			m_sounds.play(Sound::Locked);
			m_notices.showNews(tr(m_session->isHorde() ? "{} has fallen! Hold out until the wave is over" : "{} has been caught, and is back at the start", nameInGame(m_session->player(m_session->watched()).newsFrom)));
			break;
		case GameEvent::PartnerAtExit:
			m_sounds.play(Sound::Friend);
			m_notices.showNews(tr("{} is waiting for you at the exit", nameInGame(m_session->player(m_session->watched()).newsFrom)));
			break;
		case GameEvent::PartnerGone:
			m_sounds.play(Sound::Locked);
			m_notices.showNews(tr("{} is no longer in the game", nameInGame(m_session->player(m_session->watched()).newsFrom)));
			break;
		case GameEvent::HurtByPartner:
			m_notices.showPartner(nameInGame(m_session->player(m_session->watched()).newsFrom));
			m_notices.showHurt(Harm::Partner);
			break;
		case GameEvent::DownedByPartner:
			m_notices.showPartner(nameInGame(m_session->player(m_session->watched()).newsFrom));
			m_notices.showCaught(Harm::Partner);
			closeMap();
			break;
		case GameEvent::PartnerHurt:
			if (m_session->isVersus()) {
				break; // con el quejido basta: pasa a cada momento
			}
			m_notices.showNews(tr("You have hit {}!", nameInGame(m_session->player(m_session->watched()).newsFrom)));
			break;
		case GameEvent::PartnerDowned:
			if (m_session->isVersus()) {
				m_sounds.play(Sound::Crystal);
				m_notices.showNews(tr("You have brought {} down! One point more", nameInGame(m_session->player(m_session->watched()).newsFrom)));
				break;
			}
			m_notices.showNews(tr(m_session->isHorde() ? "You have brought {} down!" : "You have brought {} down: they go back to the start", nameInGame(m_session->player(m_session->watched()).newsFrom)));
			break;
		case GameEvent::ExitWaiting:
			m_sounds.play(Sound::Friend);
			break;
		}
	}
	if (const double age = m_session->player(m_session->watched()).downfall.age; age < std::exchange(m_downfallAge, age) && m_screen == Screen::Playing) {
		startDownfall();
	}
	if (m_session->isVersus()) {
		playVersus();
	} else if (m_session->isHorde()) {
		playHorde();
	}
}

// Lo que solo pasa todos contra todos: quién ha derribado a quien juega aquí, y los pasos de las demás.
void App::playVersus() {
	const int me = m_session->watched();
	if (const int falls = m_session->player(me).falls; falls != m_fallsSeen) {
		m_fallsSeen = falls;
		const int culprit = m_session->player(me).newsFrom;
		m_notices.showFall(culprit == me ? tr("You have fallen by yourself: one point less") : tr("{} has brought you down!", nameInGame(culprit)));
	}
	constexpr double kStride = 0.6; // celdas, como los de quien juega aquí
	constexpr double kStepsRange = 4;
	for (int number = 0; number < m_session->playerCount(); ++number) {
		const Player& player = m_session->player(number);
		const auto strides = static_cast<int>(player.walked / kStride);
		if (std::exchange(m_stridesHeard[number], strides) >= strides || number == me || player.isGone || !m_session->hasGravity()) {
			continue;
		}
		if (const Hearing hearing = hearPoint(*m_session, m_session->layout(), player.position, kStepsRange); !isSilent(hearing)) {
			m_sounds.play(Sound::Step, hearing);
			hear(tr("Steps"), hearing);
		}
	}
}

// Al volver al principio, por si estaba mirando el mapa. En compañía puede ser también en la pausa, y ahí se queda.
void App::closeMap() {
	if (m_screen == Screen::Map) {
		openScreen(Screen::Playing);
	}
}

// Las voces de las personas, los gritos de los monstruos y el ruido de las cosas.
void App::playRecordings(const std::vector<GameEvent>& events, double seconds) {
	if (const std::optional<Speech> speech = m_talk.listen(*m_session, events, seconds)) {
		m_notices.showSpeech(speech->phrase);
		if (m_progress.settings.voices > 0) { // sin ellas, tampoco se baja la música
			m_sounds.playRecording(phraseFile(speech->phrase), speech->hearing, true);
		}
		hear(tr("A voice"), speech->hearing); // lo que dice ya sale escrito; esto, por dónde
	}
	for (const HeardCry& cry : m_cries->listen(*m_session, seconds)) {
		m_sounds.playRecording(cryFile(cry.beast, cry.cry), cry.hearing);
		hear(captionOf(cry.beast, cry.cry), cry.hearing);
	}
	Rumble rumble = rumbleOf(events);
	for (const HeardThing& thing : m_things->listen(*m_session, events)) {
		m_sounds.playRecording(thingFile(thing.sound), thing.hearing);
		hear(captionOf(thing.sound), thing.hearing);
		if (const Rumble blast = rumbleOfBlast(strengthOf(thing.hearing)); thing.sound == ThingSound::Explosion && blast.strength() > rumble.strength()) {
			rumble = blast;
		}
	}
	shake(rumble);
	if (std::find(events.begin(), events.end(), GameEvent::BystanderKilled) != events.end()) {
		const std::vector<Bystander>& people = m_session->bystanders();
		const auto last = std::min_element(people.begin(), people.end(), [](const Bystander& one, const Bystander& other) { // la que acaba de caer
			return std::pair(one.isAlive(), one.secondsDead()) < std::pair(other.isAlive(), other.secondsDead());
		});
		const Hearing scream = hearPoint(*m_session, m_session->layout(), last->position(), kScreamRange);
		m_sounds.playRecording("bystander_death", scream);
		if (!isSilent(scream)) {
			hear(tr("A scream"), scream);
		}
	}
	// Lo que suena junto al jugador, y sus quejas.
	const auto has = [&](std::initializer_list<GameEvent> wanted) {
		return std::find_first_of(events.begin(), events.end(), wanted.begin(), wanted.end()) != events.end();
	};
	constexpr Hearing kOwn = {0.65, 0.65};
	if (has({GameEvent::PistolFired, GameEvent::FriendFired})) {
		m_sounds.playRecording("pistol", kOwn);
	}
	if (has({GameEvent::ShotgunFired})) {
		m_sounds.playRecording("shotgun", kOwn);
	}
	if (has({GameEvent::DoubleShotgunFired})) {
		m_sounds.playRecording("shotgun_double", kOwn); // también se oye cómo se recarga
	}
	if (has({GameEvent::RifleFired})) {
		m_sounds.playRecording("rifle", kOwn); // y cómo se carga el cerrojo
	}
	if (has({GameEvent::PlasmaFired})) {
		m_sounds.playRecording("plasma", kOwn);
	}
	if (has({GameEvent::RocketFired})) {
		m_sounds.playRecording("rocket", kOwn);
	}
	if (has({GameEvent::AxeSwung, GameEvent::BottleThrown})) { // cortan el aire igual
		m_sounds.playRecording("axe_swing", kOwn);
	}
	if (has({GameEvent::AxeStuck})) {
		m_sounds.playRecording(has({GameEvent::EnemyHurt, GameEvent::EnemyKilled}) ? "blow" : "axe_hit", kOwn);
	}
	if (has({GameEvent::LeverPulled, GameEvent::HoistCalled})) {
		m_sounds.playRecording("lever", kOwn);
	}
	if (has({GameEvent::Burned, GameEvent::BurnedUp, GameEvent::Poisoned, GameEvent::Dissolved, GameEvent::Scorched, GameEvent::ShotDown})) {
		m_sounds.playRecording("flame", kOwn);
	}
	if (std::any_of(events.begin(), events.end(), isDowning)) {
		m_sounds.playRecording("player_caught", kOwn);
	} else if (std::any_of(events.begin(), events.end(), isWound)) {
		m_sounds.playRecording("player_hurt", kOwn);
	}
	if (has({GameEvent::PartnerHurt, GameEvent::PartnerDowned})) { // el quejido de la otra persona
		m_sounds.playRecording("player_hurt", {0.35, 0.35});
	}
}

// El mando solo vibra si se está jugando con él, y al ver una grabación, no.
void App::shake(const Rumble& rumble) {
	if (m_progress.settings.rumble && m_usesGamepad && !m_replay) {
		m_gamepad.shake(rumble);
	}
}

// La música que pide el sitio en el que se está, si pide alguna y se quiere; si no, la del estilo elegido.
void App::applyMusic() {
	const Settings& settings = m_progress.settings;
	m_sounds.setTune(settings.levelMusic ? m_tune : Tune::Usual, m_tuneSong, settings.musicStyle, m_song);
}

// Al cruzar a una zona con otra música espera un momento: si se anda por el borde, no cambia a cada paso.
void App::updateMusic() {
	constexpr double kWait = 0.7;
	Tune wanted = m_session ? m_tune : Tune::Usual;
	int song = m_session ? m_tuneSong : 0;
	if (m_session && (m_screen == Screen::Playing || m_screen == Screen::Map)) {
		const Tune here = m_session->blueprint().tuneAt(m_session->currentCell());
		const double age = m_session->age();
		m_tuneSince = here == m_tune || age < m_tuneSince ? age : m_tuneSince;
		wanted = age - m_tuneSince < kWait ? m_tune : here;
		song = m_session->blueprint().song;
	}
	if (wanted != m_tune || song != m_tuneSong) {
		m_tune = wanted;
		m_tuneSong = song;
		applyMusic();
	}
}

// Lo que se oye alrededor del jugador. En los menús y en pausa, solo queda la música.
void App::updateAmbience() {
	updateMusic();
	m_sounds.setMuted(!m_hasFocus && !isInCompany()); // se estará haciendo otra cosa, o probando un nivel. En compañía la partida sigue
	if (m_screen == Screen::Playing && m_downfall.isActive()) {
		return; // sigue oyendo lo de donde ha caído
	}
	Ambience ambience;
	const bool isRunning = !(m_replay && (m_isReplayPaused || m_replay->isOver()));
	if ((m_screen == Screen::Playing || m_screen == Screen::Map) && isRunning) {
		ambience.guards = hearGuards(*m_session);
		ambience.isChased = m_session->isChased();
		ambience.exit = hearExit(*m_session);
		ambience.fire = hearFire(*m_session);
		ambience.toxic = hearToxicWater(*m_session);
		ambience.gas = hearGas(*m_session);
		ambience.isMasked = m_session->isMaskOn();
		ambience.current = hearCurrent(*m_session);
		ambience.fountain = hearFountain(*m_session);
		ambience.lamps = m_session->flicker() == Light::Dark ? Hearing{} : hearLamps(*m_session);
		ambience.areLampsStarting = m_session->flicker() == Light::Dim;
		if (const Hearing loose = hearLooseLamps(*m_session); loose.left + loose.right > ambience.lamps.left + ambience.lamps.right) {
			ambience.lamps = loose;
			ambience.areLampsStarting = false;
		}
		ambience.cables = hearCables(*m_session);
		ambience.noises = hearNoises(*m_session, m_session->age());
		ambience.isUnderwater = m_session->isInWater();
		ambience.isDizzy = m_session->dizziness() > 0.3;
		ambience.echo = ambience.isUnderwater ? 0 : measureEcho(*m_session);
		writeAmbience(ambience);
	}
	m_sounds.updateAmbience(ambience);
}

// Apunta algo que acaba de sonar, si se ha pedido que salga escrito.
void App::hear(const std::string& text, const Hearing& hearing) {
	if (m_progress.settings.soundCaptions) {
		m_captions.hear(text, hearing);
	}
}

// Lo que no para de sonar. El ambiente de toda una zona, no: ocuparía una línea todo el rato, y no viene de ningún sitio.
void App::writeAmbience(const Ambience& ambience) {
	if (!m_progress.settings.soundCaptions) {
		return;
	}
	m_captions.hearSteady(ambience.isChased ? tr("Quick hum: they are after you") : tr("Hum of guards"), ambience.guards);
	m_captions.hearSteady(tr("Song: {}", tr(nameGoal(*m_session))), ambience.exit);
	m_captions.hearSteady(tr("Fire crackles"), ambience.fire);
	m_captions.hearSteady(tr("Toxic water bubbles"), ambience.toxic);
	m_captions.hearSteady(tr("Gas hisses"), ambience.gas);
	m_captions.hearSteady(tr("A fountain"), ambience.fountain);
	m_captions.hearSteady(tr("Water runs"), ambience.current);
	m_captions.hearSteady(tr("A lamp buzzes"), ambience.lamps);
	m_captions.hearSteady(tr("A cable sparks"), ambience.cables.hearing);
	for (std::size_t noise = 0; noise < ambience.noises.size(); ++noise) {
		if (const Hearing& hearing = ambience.noises[noise]; length(hearing.way) > 0) {
			m_captions.hearSteady(nameNoise(static_cast<Noise>(noise)), hearing);
		}
	}
}

void App::updateCaptions(double seconds) {
	if (!isStill()) {
		m_captions.update(seconds);
	}
}

// Lo que se ha oído, escrito, con la primera línea en ese punto.
void App::drawHeard(float left, float top) {
	if (m_progress.settings.soundCaptions) {
		const Look& look = m_session->look();
		drawCaptions(m_canvas, m_captions, basisOf({look.yaw, m_session->hasGravity() ? 0 : look.pitch}), left, top);
	}
}

// ---------------------------------------------------------------------------------------------
// Teclado, ratón y mando
// ---------------------------------------------------------------------------------------------

bool App::isMenuScreen() const {
	return m_screen != Screen::Playing && m_screen != Screen::Map && m_screen != Screen::Review && m_screen != Screen::Photo;
}

// ¿Maneja al jugador? También con el mapa por plantas abierto, como en DOOM. El mapa en 3D, en cambio, se gira.
bool App::isInControl() const {
	return m_screen == Screen::Playing || (m_screen == Screen::Map && !m_progress.settings.is3dMap);
}

std::string App::nameControls(const std::string& text) const {
	return controlNames().fill(text);
}

// Mientras cae, una tecla nueva solo sirve para no esperar. Devuelve si era para eso.
bool App::skipDownfall(bool isRepeat) {
	if (!m_downfall.isActive() || m_screen != Screen::Playing || m_replay) {
		return false;
	}
	if (!isRepeat) {
		m_downfall.skip();
	}
	return true;
}

// Una tecla o un botón que se acaba de pulsar durante la partida.
void App::press(const std::string& control) {
	if (!control.empty()) {
		m_held.insert(control);
	}
	if (skipDownfall()) {
		return;
	}
	const std::optional<Action> action = m_progress.settings.controls.actionOf(control);
	if (m_screen == Screen::Photo) {
		if (action) {
			pressInPhotoMode(*action);
		}
	} else if (action == Action::Fire && isInControl()) {
		m_isFirePending = true;
	} else if (action) {
		start(*action);
	}
}

void App::handleEvent(const SDL_Event& event) {
	if (m_video) {
		handleVideoEvent(event);
		return;
	}
	if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
		m_usesGamepad = false;
	}
	switch (event.type) {
	case SDL_EVENT_QUIT:
		keepSession();
		if (m_newScore) {
			acceptName(); // la puntuación no se pierde
		}
		m_isRunning = false;
		break;
	case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
		if (m_screen == Screen::Graphics) {
			buildMenu(); // dice cuánto mide
		}
		break;
	case SDL_EVENT_WINDOW_FOCUS_LOST:
		// Al cambiar de ventana se pausa, y se sueltan las teclas: su «soltar» ya no llegaría.
		m_held.clear();
		m_hasFocus = false;
		if (!isInCompany()) { // ahí no se para: las demás siguen jugando
			pause();
		}
		break;
	case SDL_EVENT_WINDOW_FOCUS_GAINED:
		m_hasFocus = true;
		// Puede volver de cambiar sus ficheros con el editor.
		if (m_screen == Screen::OwnLevels || m_screen == Screen::OwnLevel) {
			m_library.refresh();
			openScreen(m_library.find(m_ownPath) ? m_screen : Screen::OwnLevels);
		} else if (m_screen == Screen::Pack) {
			m_library.refresh();
			m_library.packs().find(m_packPath) ? openPack(m_packPath) : openOwnLevels();
		} else if (m_screen == Screen::Recordings) {
			m_recordings.refresh();
			openScreen(m_screen);
		}
		break;
	case SDL_EVENT_DROP_FILE: // han soltado un fichero encima de la ventana; si son varios, llegan uno por uno
		receiveFile(event.drop.data);
		break;
	case SDL_EVENT_GAMEPAD_ADDED:
	case SDL_EVENT_GAMEPAD_REMOVED:
		if (m_gamepad.handleConnection(event)) {
			// Se ha quedado sin mando a media partida.
			m_usesGamepad = false;
			m_held.clear();
			m_rebinding.reset();
			pause();
		}
		break;
	case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
	case SDL_EVENT_GAMEPAD_BUTTON_UP:
		handleButton(static_cast<SDL_GamepadButton>(event.gbutton.button), event.gbutton.down);
		break;
	case SDL_EVENT_KEY_DOWN:
		if (m_rebinding) {
			if (!event.key.repeat) {
				finishRebinding(SDL_GetScancodeName(event.key.scancode));
			}
			break;
		}
		m_held.insert(SDL_GetScancodeName(event.key.scancode));
		if (skipDownfall(event.key.repeat)) {
			break;
		}
		handleKey(event.key.scancode, event.key.repeat);
		if ((m_screen == Screen::Playing || m_screen == Screen::Map) && !event.key.repeat) {
			typeCode(event.key.key);
		}
		break;
	case SDL_EVENT_KEY_UP:
		m_held.erase(SDL_GetScancodeName(event.key.scancode));
		break;
	case SDL_EVENT_TEXT_INPUT:
		typeName(event.text.text);
		break;
	case SDL_EVENT_MOUSE_MOTION:
		handleMouseMove(event.motion);
		break;
	case SDL_EVENT_MOUSE_BUTTON_DOWN:
		if (m_rebinding) {
			finishRebinding(controlOf(event.button.button));
		} else if (isMenuScreen() && event.button.button == SDL_BUTTON_LEFT) {
			const SDL_FPoint point = m_frame.toCanvas(m_window, event.button.x, event.button.y);
			if (((m_screen != Screen::PlayerName && m_screen != Screen::Address) || m_canType) && m_menu.click(point.x, point.y)) {
				m_sounds.play(Sound::MenuPick);
			}
		} else if (!isMenuScreen()) {
			press(controlOf(event.button.button));
		}
		break;
	case SDL_EVENT_MOUSE_BUTTON_UP:
		m_held.erase(controlOf(event.button.button));
		break;
	case SDL_EVENT_MOUSE_WHEEL:
		if (m_screen == Screen::Map && isInControl()) {
			m_floorMap.changeFloor(*m_session, (event.wheel.y > 0) - (event.wheel.y < 0)); // con 0 es que la ha movido hacia un lado
		} else if (m_screen == Screen::Photo) {
			m_photo->camera.zoomBy(event.wheel.y);
		} else if (m_screen == Screen::Map || m_screen == Screen::Review) {
			zoomMap(event.wheel.y);
		} else if (m_screen == Screen::Playing && m_session->secondsSinceDraw() > kDrawSeconds) {
			changeWeapon(event.wheel.y > 0 ? -1 : 1); // de una en una: algunas ruedas avisan muchas veces en cada vuelta
		}
		break;
	default:
		break;
	}
}

void App::handleKey(SDL_Scancode key, bool isRepeat) {
	if (key == SDL_SCANCODE_F11 && !isRepeat) {
		m_progress.settings.fullscreen = !m_progress.settings.fullscreen;
		applySettings();
		save();
		buildMenu();
		return;
	}
	// Al dejar la tecla pulsada se repite: borrar o deshacer, sí; entrar y salir de una prueba, no.
	const bool isSwitch = key == SDL_SCANCODE_F2 || key == SDL_SCANCODE_F3 || key == SDL_SCANCODE_F5 || key == SDL_SCANCODE_F6 || key == SDL_SCANCODE_F7 || key == SDL_SCANCODE_F8 || key == SDL_SCANCODE_ESCAPE || key == SDL_SCANCODE_TAB;
	if (isRepeat && isSwitch) {
		return;
	}
	if (m_replay && m_screen != Screen::Photo && !isRepeat && handleReplayKey(key)) {
		return;
	}
	if (key == SDL_SCANCODE_F5 && m_origin == Origin::Test && m_session && !m_replay) {
		m_isRunning = false; // la misma tecla prueba el nivel y vuelve al editor
		return;
	}
	if ((m_screen == Screen::PlayerName && handleNameKey(key)) || (m_screen == Screen::Address && handleAddressKey(key))) {
		return;
	}
	if (key == SDL_SCANCODE_ESCAPE) {
		goBack();
		return;
	}
	if (m_screen == Screen::PackMaking && key == SDL_SCANCODE_BACKSPACE) {
		erasePackTitle();
		return;
	}
	// Copiar y pegar niveles, con las de siempre.
	if (!isRepeat && isCtrlHeld()) {
		if (key == SDL_SCANCODE_C && m_screen == Screen::OwnLevel) {
			copyLevel();
			return;
		}
		if (key == SDL_SCANCODE_V && canReceiveLevels()) {
			pasteLevel();
			return;
		}
	}
	// Guardar y cargar, con las teclas de DOOM.
	const bool isInGame = m_screen == Screen::Playing || m_screen == Screen::Map || m_screen == Screen::Paused;
	if (key == SDL_SCANCODE_F2 && isInGame) {
		saveGame();
		return;
	}
	if (key == SDL_SCANCODE_F3 && !isTogether() && (m_screen == Screen::Title || (isInGame && !m_replay && m_origin != Origin::Test))) {
		openSaves(false);
		return;
	}

	if (isMenuScreen()) {
		bool isMove = false;
		const auto move = [this](int columns, int rows) { return m_screen == Screen::Levels ? moveInLevels(columns, rows) : m_menu.move(columns, rows); };
		if (key == SDL_SCANCODE_UP) {
			isMove = move(0, -1);
		} else if (key == SDL_SCANCODE_DOWN) {
			isMove = move(0, 1);
		} else if (key == SDL_SCANCODE_LEFT) {
			isMove = move(-1, 0);
		} else if (key == SDL_SCANCODE_RIGHT) {
			isMove = move(1, 0);
		} else if (m_screen == Screen::Levels && (key == SDL_SCANCODE_PAGEUP || key == SDL_SCANCODE_PAGEDOWN)) {
			openChapter(m_chapter + (key == SDL_SCANCODE_PAGEUP ? -1 : 1), 0);
			isMove = true;
		} else if (m_screen == Screen::Saves && key == SDL_SCANCODE_DELETE && !isRepeat) {
			removeSave();
			isMove = true;
		} else if ((key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER) && !isRepeat && m_menu.pick()) {
			m_sounds.play(Sound::MenuPick);
		}
		if (isMove) {
			m_sounds.play(Sound::MenuMove);
		}
		return;
	}

	if (isRepeat) {
		return;
	}
	if (m_screen == Screen::Photo && (key == SDL_SCANCODE_PAGEUP || key == SDL_SCANCODE_PAGEDOWN)) {
		m_photo->camera.zoomBy(key == SDL_SCANCODE_PAGEUP ? 1 : -1);
		return;
	}
	if (m_screen == Screen::Review) {
		if (key == SDL_SCANCODE_TAB || key == SDL_SCANCODE_RETURN) {
			openScreen(Screen::Won);
		}
		return;
	}
	const std::string control = SDL_GetScancodeName(key);
	if (m_progress.settings.controls.actionOf(control)) {
		press(control);
	} else if (key >= SDL_SCANCODE_5 && key <= SDL_SCANCODE_9 && isInControl()) { // las armas, detrás de las herramientas
		command({Order::Kind::Weapon, static_cast<int>(m_session->weaponOfKey(key - SDL_SCANCODE_5)) + 1});
	} else if ((key == SDL_SCANCODE_PAGEUP || key == SDL_SCANCODE_PAGEDOWN) && m_screen == Screen::Map && isInControl()) {
		m_floorMap.changeFloor(*m_session, key == SDL_SCANCODE_PAGEUP ? 1 : -1);
	}
}

// Lo que se hace una vez, al pulsar. Andar, disparar y mirar de cerca duran lo que se tenga pulsado: ver isDoing.
void App::start(Action action) {
	switch (action) {
	case Action::Light:
		toggleFlashlight();
		break;
	case Action::Map:
		if (m_screen == Screen::Playing) {
			command({Order::Kind::Map});
		}
		m_floorMap.open(*m_session);
		openScreen(m_screen == Screen::Map ? Screen::Playing : Screen::Map);
		break;
	case Action::Hint:
		if (!m_session->isHintVisible() && !m_session->isArena()) {
			command({Order::Kind::Hint});
		}
		break;
	case Action::View:
		changeView(1);
		break;
	case Action::Push:
		if (isInControl()) {
			command({Order::Kind::Push});
		}
		break;
	case Action::Throw:
		if (isInControl()) {
			command({Order::Kind::Throw});
		}
		break;
	case Action::Pick:
		pickThrowable();
		break;
	case Action::Mask:
		if (isInControl()) {
			command({Order::Kind::Mask});
		}
		break;
	case Action::Goggles:
		if (isInControl()) {
			command({Order::Kind::Goggles});
		}
		break;
	case Action::Weapon:
		changeWeapon();
		break;
	case Action::Mark:
		if (isInControl()) {
			command({Order::Kind::Mark});
		}
		break;
	case Action::Down:
		m_staysCrouched = m_progress.settings.crouchToggle && isInControl() && m_session->canCrouch() && !m_staysCrouched;
		break;
	case Action::Zoom:
		m_staysAiming = m_progress.settings.aimToggle && isInControl() && !m_staysAiming;
		break;
	default:
		break;
	}
}

void App::toggleFlashlight() {
	if (m_session->hasFlashlight()) {
		command({Order::Kind::Flashlight});
	}
}

// A la siguiente o, con -1, a la anterior.
void App::changeWeapon(int step) {
	if (isInControl()) {
		command({Order::Kind::Weapon, step < 0 ? -1 : 0});
	}
}

void App::pickThrowable(int step) {
	if (isInControl()) {
		command({Order::Kind::Pick, step});
	}
}

// Una grabación se para donde está, sin salir de ella.
void App::pause() {
	if (m_replay) {
		m_isReplayPaused = true;
	} else if (m_screen == Screen::Playing || m_screen == Screen::Map) {
		openScreen(Screen::Paused);
	}
}

// Cómo se ven las paredes o, con el mapa abierto, el mapa.
void App::changeView(int step) {
	if (m_screen == Screen::Map) {
		m_progress.settings.is3dMap = !m_progress.settings.is3dMap;
		save();
		return;
	}
	WallView& view = m_progress.settings.view;
	view = static_cast<WallView>((static_cast<int>(view) + step + kWallViewCount) % kWallViewCount);
	save();
}

// Los códigos se escriben durante la partida, sin abrir nada, como en DOOM.
void App::typeCode(SDL_Keycode key) {
	if (key < SDLK_A || key > SDLK_Z || m_replay || isInCompany()) { // en compañía no valen
		return;
	}
	const std::optional<Cheat> cheat = m_codeReader.type(static_cast<char>(key));
	if (!cheat) {
		return;
	}
	// Algunos códigos llevan la letra de una herramienta: se deshace lo que ha hecho al escribirla. Una botella rota o una pista, no.
	for (const char letter : std::string_view(codeOf(*cheat))) {
		const SDL_Scancode typed = SDL_GetScancodeFromKey(static_cast<SDL_Keycode>(letter), nullptr);
		const std::optional<Action> action = m_progress.settings.controls.actionOf(SDL_GetScancodeName(typed));
		if (action == Action::View) {
			changeView(-1);
		} else if (action == Action::Weapon) {
			changeWeapon(-1);
		} else if (action == Action::Pick) {
			pickThrowable(-1);
		} else if (action == Action::Light || action == Action::Mask || action == Action::Goggles || action == Action::Map) {
			start(*action); // otra vez, y queda como estaba
		}
	}
	m_sounds.play(Sound::Hint);
	if (*cheat == Cheat::Levels && m_origin != Origin::Test) {
		m_cheats.set(Cheat::Levels, true);
		openScreen(Screen::Levels);
		return;
	}
	m_cheats.set(*cheat, !m_cheats.has(*cheat));
	command(cheatsOrder(m_cheats));
	m_notices.showNews(m_cheats.has(*cheat) ? tr("{}: on", nameCheat(*cheat)) : tr("{}: off", nameCheat(*cheat)));
}

// Esc: pausa la partida o vuelve a la pantalla anterior.
void App::goBack() {
	switch (m_screen) {
	case Screen::Title:
		if (isTogether()) {
			openScreen(Screen::Lobby);
		}
		break; // se sale con «Salir», no por pulsar Esc de más
	case Screen::Playing:
	case Screen::Map:
		openScreen(Screen::Paused);
		break;
	case Screen::Paused:
		openScreen(Screen::Playing);
		break;
	case Screen::Review:
		openScreen(Screen::Won);
		break;
	case Screen::Photo:
		leavePhotoMode();
		break;
	case Screen::Options:
	case Screen::Help:
	case Screen::Saves:
	case Screen::Scores:
		openScreen(m_optionsFrom);
		if (m_screen == Screen::Won) {
			m_screenTime = 10; // la animación de victoria ya se ha visto
		}
		break;
	case Screen::PlayerName:
		openScreen(m_newScore ? Screen::Won : m_optionsFrom);
		m_newScore.reset();
		break;
	case Screen::Cheats:
	case Screen::Graphics:
	case Screen::Sound:
	case Screen::Controls:
	case Screen::Hud:
		openScreen(Screen::Options);
		break;
	case Screen::OwnLevel:
		openScreen(Screen::OwnLevels);
		break;
	case Screen::Pack:
		m_packFrom == Screen::Title ? openScreen(Screen::Title) : openOwnLevels();
		break;
	case Screen::PackMaking:
		leavePackMaking();
		break;
	case Screen::Received:
		leaveReceived("");
		break;
	case Screen::Won:
		if (isTogether() && !m_company->isHost()) {
			break; // espera al próximo
		}
		if (m_origin == Origin::Arena || m_origin == Origin::Horde) {
			openArenas();
			break;
		}
		if (packInPlay()) {
			openPack(m_packPath);
			break;
		}
		if (m_origin == Origin::Test) {
			m_isRunning = false;
		} else {
			openScreen(Screen::Title);
		}
		break;
	case Screen::Descent:
	case Screen::Boons:
		openScreen(Screen::Title);
		break;
	case Screen::Arenas:
		save(); // lo elegido vale para la próxima vez
		openScreen(isTogether() ? Screen::Lobby : Screen::Title);
		break;
	case Screen::Company:
		openScreen(Screen::Title);
		break;
	case Screen::Join:
	case Screen::NetworkTest:
		openScreen(Screen::Company);
		break;
	case Screen::Address:
		openScreen(Screen::Join);
		break;
	case Screen::Exchange:
		openScreen(Screen::Lobby);
		break;
	case Screen::Offering:
		m_page = 0;
		openScreen(Screen::Exchange);
		break;
	case Screen::Lobby:
		if (!isTogether()) { // si hay alguien más, para irse hay que elegirlo
			leaveCompany();
		}
		break;
	case Screen::OneRecording:
		openScreen(Screen::Recordings);
		break;
	case Screen::Levels:
	case Screen::FreeMaze:
	case Screen::OwnLevels:
	case Screen::Recordings:
		openScreen(Screen::Title);
		break;
	}
}

// De un punto de la ventana a las unidades de los menús.
void App::handleMouseMove(const SDL_MouseMotionEvent& motion) {
	if (isMenuScreen()) {
		const auto [x, y] = m_frame.toCanvas(m_window, motion.x, motion.y);
		// Al acabar la partida el cursor reaparece, y eso llega como un movimiento más. Si contara, se
		// cambiaría sola la opción elegida.
		if (m_restX < 0) {
			m_restX = x;
			m_restY = y;
		}
		m_isMouseAwake = m_isMouseAwake || std::hypot(x - m_restX, y - m_restY) > 8;
		if (m_isMouseAwake && m_menu.hover(x, y)) {
			m_sounds.play(Sound::MenuMove);
		}
		return;
	}
	const Look turn = readMouseTurn(motion, m_progress.settings);
	const double boost = isInControl() || m_screen == Screen::Photo ? 1 : 2; // el mapa se gira más deprisa
	look(turn.yaw * boost, turn.pitch * boost);
}

// Cuando el ratón gira la cámara, se oculta y no se sale de la ventana.
void App::captureMouse() {
	SDL_SetWindowRelativeMouseMode(m_window, !isMenuScreen() && !m_video);
}

// Gira la cabeza o, en el mapa en 3D, el laberinto entero.
void App::look(double yaw, double pitch) {
	if (m_downfall.isActive() && m_screen == Screen::Playing) {
		return; // desde el suelo no se mira a ningún lado
	}
	if (m_screen == Screen::Photo) {
		m_photo->camera.turn(yaw / m_photo->camera.zoom(), pitch / m_photo->camera.zoom());
	} else if (isInControl()) {
		m_turn.yaw += yaw / zoomFactor(); // de cerca se apunta más despacio
		m_turn.pitch += pitch / zoomFactor();
	} else {
		m_mapLook.yaw += yaw;
		m_mapLook.pitch = std::clamp(m_mapLook.pitch + pitch, -1.55, 1.55);
	}
}

double App::zoomFactor() const {
	return 1 + ((holdsScope() ? kScopeZoom : kZoom) - 1) * m_zoom * m_zoom * (3 - 2 * m_zoom); // arranca y para con suavidad
}

bool App::holdsScope() const {
	return m_session && m_session->weapon() && traitsOf(*m_session->weapon()).hasScope;
}

// Cada paso positivo acerca el mapa un 12 %.
void App::zoomMap(double steps) {
	const double farthest = m_session->maze().longestSide() * 4.0;
	m_mapDistance = std::clamp(m_mapDistance * std::exp(-0.12 * steps), 1.0, farthest);
}

void App::handleButton(SDL_GamepadButton button, bool isDown) {
	const std::string control = controlOf(button);
	if (!isDown) {
		m_held.erase(control);
		return;
	}
	m_usesGamepad = true;
	if (m_rebinding) {
		finishRebinding(control);
		return;
	}
	if (m_screen == Screen::Map && isInControl() && (button == SDL_GAMEPAD_BUTTON_DPAD_UP || button == SDL_GAMEPAD_BUTTON_DPAD_DOWN)) {
		m_floorMap.changeFloor(*m_session, button == SDL_GAMEPAD_BUTTON_DPAD_UP ? 1 : -1);
		return;
	}
	if (m_screen == Screen::Photo && (button == SDL_GAMEPAD_BUTTON_DPAD_UP || button == SDL_GAMEPAD_BUTTON_DPAD_DOWN)) {
		m_photo->camera.zoomBy(button == SDL_GAMEPAD_BUTTON_DPAD_UP ? 1 : -1);
		return;
	}
	const bool isWatching = m_replay && m_screen != Screen::Photo;
	const bool isPad = button >= SDL_GAMEPAD_BUTTON_DPAD_UP && button <= SDL_GAMEPAD_BUTTON_DPAD_RIGHT;
	if (m_screen == Screen::Levels && (button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER || button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) {
		handleKey(button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER ? SDL_SCANCODE_PAGEUP : SDL_SCANCODE_PAGEDOWN, false);
		return;
	}
	if (m_screen == Screen::Saves && button == SDL_GAMEPAD_BUTTON_WEST) {
		handleKey(SDL_SCANCODE_DELETE, false);
		return;
	}
	if (isMenuScreen() || m_screen == Screen::Review || (isWatching && isPad)) { // al ver una grabación, la cruceta cambia la velocidad
		handleKey(menuKeyOf(button), false);
	} else if (button == SDL_GAMEPAD_BUTTON_START && !skipDownfall()) {
		handleKey(SDL_SCANCODE_ESCAPE, false);
	} else if (isWatching && button == SDL_GAMEPAD_BUTTON_SOUTH) {
		handleKey(SDL_SCANCODE_SPACE, false);
	} else if (isWatching && button == SDL_GAMEPAD_BUTTON_NORTH) {
		handleKey(kPhotoKey, false);
	} else {
		press(control);
	}
}

// Los gatillos, como si fueran botones: aquí se ve cuándo se aprietan y cuándo se sueltan.
void App::readTriggers() {
	for (const SDL_GamepadAxis trigger : {SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER}) {
		const std::string control = controlOf(trigger);
		const bool isDown = m_gamepad.isTriggerHeld(trigger);
		const bool wasDown = m_triggers.contains(control);
		if (isDown && !wasDown) {
			m_triggers.insert(control);
			m_usesGamepad = true;
			if (m_rebinding) {
				finishRebinding(control);
			} else if (!isMenuScreen()) {
				press(control);
			}
		} else if (!isDown && wasDown) {
			m_triggers.erase(control);
			m_held.erase(control);
		}
	}
}

// Palancas: se miran en cada fotograma, porque no son «pulsar y soltar».
void App::readSticks(double seconds) {
	readTriggers();
	const Stick left = m_gamepad.moveStick();
	const Stick right = m_gamepad.lookStick();
	if (left.x != 0 || left.y != 0 || right.x != 0 || right.y != 0) {
		m_usesGamepad = true;
	}

	// La de andar, en los menús, hace de flechas. Cada empujón cuenta una vez, y uno que venga de antes
	// (se llega a la salida andando) no mueve nada.
	SDL_Scancode key = SDL_SCANCODE_UNKNOWN;
	if (std::max(std::abs(left.x), std::abs(left.y)) > 0.5) {
		if (std::abs(left.x) > std::abs(left.y)) {
			key = left.x > 0 ? SDL_SCANCODE_RIGHT : SDL_SCANCODE_LEFT;
		} else {
			key = left.y > 0 ? SDL_SCANCODE_DOWN : SDL_SCANCODE_UP;
		}
	}
	if (key != m_stickKey) {
		m_stickKey = key;
		if (isMenuScreen() && key != SDL_SCANCODE_UNKNOWN && !m_rebinding) {
			handleKey(key, false);
		}
	}
	if (isMenuScreen()) {
		return;
	}

	// La otra mira. Al cuadrado: cerca del centro es más precisa y a tope sigue siendo rápida.
	const Settings& settings = m_progress.settings;
	const double speed = kStickTurn * settings.mouseSpeed / 5 * seconds;
	const double pitch = right.y * std::abs(right.y) * (settings.invertMouse ? 1 : -1);
	look(right.x * std::abs(right.x) * speed, pitch * speed);
	if (!isInControl() && m_screen != Screen::Photo) {
		zoomMap(-left.y * 10 * seconds);
	}
}

PlayerInput App::readInput() const {
	PlayerInput input = readMove(m_held, m_progress.settings.controls);
	// El mando se suma al teclado. La y de la palanca crece hacia abajo, y por eso se resta.
	const Stick stick = m_gamepad.moveStick();
	input.forward = std::clamp(input.forward - stick.y, -1.0, 1.0);
	input.right = std::clamp(input.right + stick.x, -1.0, 1.0);
	input.fire = m_isFirePending || isDoing(m_held, m_progress.settings.controls, Action::Fire);
	input.aim = wantsToAim();
	if (m_progress.settings.crouchToggle && m_session->canCrouch()) {
		input.down = m_staysCrouched;
	}
	return input;
}

// Mirar de cerca o por la mira: mientras se tenga la tecla apretada o, si se ha elegido así, de una pulsación a la siguiente.
bool App::wantsToAim() const {
	const Settings& settings = m_progress.settings;
	return settings.aimToggle ? m_staysAiming : isDoing(m_held, settings.controls, Action::Zoom);
}

// Deja lo que se hubiera quedado puesto con una sola pulsación.
void App::standUp() {
	m_staysCrouched = false;
	m_staysAiming = false;
}

// ---------------------------------------------------------------------------------------------
// Avanzar y dibujar
// ---------------------------------------------------------------------------------------------

void App::update(double seconds) {
	if (m_video) {
		advanceVideo(); // con su propio reloj
		return;
	}
	m_time += seconds;
	m_screenTime += seconds;
	updateCompany(seconds);
	updateCaptions(seconds);
	updateAmbience();
	updateSign(seconds);
	updateWound(seconds);
	readSticks(seconds);
	play(seconds);
	// Una vez por paso como mucho: a más fotogramas por segundo no hay nada nuevo que contar.
	m_sendWait = std::max(m_sendWait - seconds, -kStepSeconds);
	if (m_company && m_sendWait <= 0) {
		m_company->send();
		m_sendWait += kStepSeconds;
	}
}

// Lo que toque según la pantalla: escribir, seguir con la partida, con la grabación...
void App::play(double seconds) {
	if (m_screen == Screen::PlayerName || m_screen == Screen::Address) {
		updateTyping();
	}
	if (isMenuScreen() && (!isInCompany() || isLeftAlone())) { // en compañía no se para nunca, salvo que ya se hayan ido todas
		return;
	}
	if (m_screen == Screen::Photo) {
		updatePhotoMode(seconds);
		return;
	}
	// En una grabación, también cuando miraba de cerca quien jugaba.
	const bool isClosing = m_screen == Screen::Playing && (wantsToAim() || (m_replay && m_session->isAiming()));
	m_zoom = std::clamp(m_zoom + (isClosing ? 1 : -1) * seconds / kZoomSeconds, 0.0, 1.0);

	if (m_replay) {
		updateReplay(seconds);
		return;
	}
	if (!isMenuScreen()) {
		const Look turn = readKeyTurn(m_held, m_progress.settings.controls, seconds);
		look(turn.yaw, turn.pitch);
	}
	if (m_screen == Screen::Review && !isInCompany()) {
		return; // la partida ya ha terminado
	}
	const bool wasOver = isOver();
	const bool isFalling = updateDownfall(seconds);
	if (isFalling && !isInCompany()) {
		return; // la partida espera a que acabe
	}
	if (!isFalling) {
		m_notices.update(seconds, *m_session);
	}

	// Agachado con una sola pulsación, se levanta al saltar, y también donde esa tecla sirve para bajar.
	if (!m_session->canCrouch() || isDoing(m_held, m_progress.settings.controls, Action::Up)) {
		m_staysCrouched = false;
	}

	// Se dan todos los pasos de 1/120 s que caben en el tiempo pasado; el resto queda para luego.
	applyTurn();
	if (isInCompany()) {
		playTogether(seconds, wasOver);
		return;
	}
	const Order step = stepOrder(isInControl() ? readInput() : PlayerInput{});
	m_pending += seconds * m_cheats.speed / 100;
	while (m_pending >= kStepSeconds) {
		command(step);
		m_recording.check(*m_session);
		m_track.record(*m_session);
		m_pending -= kStepSeconds;
		m_isFirePending = false;
	}
	playEvents(seconds);
	if (isOver()) {
		finishSession();
	}
}

// La partida ha acabado y, si ha sido con una caída, ya se ha visto.
bool App::isOver() const {
	return m_session->isFinished() && !m_downfall.isActive();
}

void App::draw() {
	m_frame = frameOf(m_window);
	if (m_frame.isEmpty()) {
		return;
	}
	const int width = m_frame.width;
	const int height = m_frame.height;
	if (m_video) {
		drawVideo(width, height);
		return;
	}

	countFrame();
	drawGame(width, height);
	if (m_progress.settings.showFps && m_framesPerSecond > 0) {
		drawFps();
	}
}

void App::drawGame(int width, int height) {
	// El camino lo enseñan la pista, en el suelo y en las teclas encendidas, y la flecha del truco. Buscarlo cuesta: se hace una
	// vez para todos.
	const bool hasHint = isInControl() && m_session->isHintVisible();
	const bool hasArrow = m_screen == Screen::Playing && m_session->hasArrow();
	const std::vector<int> way = hasHint || hasArrow ? m_session->hintPath() : std::vector<int>{};
	const std::vector<int> hint = hasHint ? way : std::vector<int>{};
	turnArrow(hasArrow ? way : std::vector<int>{});

	// El humo se llena y se va poco a poco: mientras cambia, hay que volver a mandarlo a la tarjeta gráfica.
	if (m_session && m_smoke != m_session->smoke()) {
		m_smoke = m_session->smoke();
		m_renderer.setFog(m_session->now(), m_session->lights(), m_smoke);
	}

	// Primero el mundo en 3D y, encima, el marcador y los menús.
	const Camera camera = drawWorld(width, height, hint);
	if (m_photo && m_photo->isAsked) {
		savePhoto(width, height);
	}
	glViewport(0, m_frame.band, width, height);
	m_canvas.begin(width, height);
	if (!isMenuScreen()) {
		// Con la letra grande crece el marcador entero, hasta donde quepa: en menos ancho que ese, lo de abajo se taparía.
		constexpr float kNarrowest = 960;
		m_canvas.setZoom(std::clamp(m_canvas.width() / kNarrowest, 1.0f, static_cast<float>(scaleOf(m_progress.settings.textSize))));
	}
	if (m_screen == Screen::Playing) {
		if (m_downfall.isActive()) {
			m_canvas.fillRect({0, 0, m_canvas.width(), m_canvas.height()}, {0.8f, 0.05f, 0.03f, static_cast<float>(0.4 * m_downfall.flash())});
			if (m_replay && !m_video) {
				drawReplayBar();
			}
			return;
		}
		drawPlaying(camera, hint);
		if (hasArrow) {
			drawArrowLabel(m_canvas, *m_session, way, m_arrow);
		}
	} else if (m_screen == Screen::Photo) {
		drawPhotoMode();
	} else if (m_screen == Screen::Map) {
		drawMap(hint);
	} else if (m_screen == Screen::Review) {
		const char* legend = tr("The whole maze; your route, in green · {look}: turn · {select}: back");
		drawNotice(m_canvas, nameControls(legend), m_canvas.height() - 60);
	} else {
		drawScreen();
	}
}

// El laberinto: por dentro, como mapa o, sin partida, el que gira detrás de los menús. Devuelve desde dónde se ve.
Camera App::drawWorld(int width, int height, const std::vector<int>& hint) {
	const bool isMap = m_session && !isInControl() && (m_screen == Screen::Map || m_screen == Screen::Review);
	Scene scene;
	Viewport view = {0, m_frame.band, width, height};
	const float lineScale = static_cast<float>(height) / Canvas::kHeight;
	if (m_session && !isMap && m_downfall.isActive()) {
		m_renderer.draw(m_downfall.scene(), view, lineScale);
		return m_downfall.scene().camera;
	}
	if (!m_session) {
		const Maze& maze = m_backdrop->maze();
		const Look look = {m_time * 0.12, mapPitchFor(maze) + 0.05};
		const bool isAside = showsMazeAside();
		scene = buildMapScene(*m_backdrop, look, maze.longestSide() * (isAside ? 1.5 : 1.17), MapScope::Everything, m_time);
		if (isAside) {
			view.left = width / 2; // al lado del menú, para que se vea bien
			view.width = width / 2;
			view.height = height * 2 / 3;
		}
	} else if (isMap) {
		const bool showAll = m_screen == Screen::Review || seesWholeMap();
		scene = buildMapScene(*m_session, m_mapLook, m_mapDistance, showAll ? MapScope::WithRest : MapScope::Discovered, m_time);
	} else {
		const double clock = m_session->seconds() > 0 ? m_session->seconds() + m_pending : 0; // el fantasma sale a la vez que el jugador
		const std::optional<Stance> ghost = m_ghost && m_progress.settings.showGhost && !m_replay ? m_ghost->stanceAt(clock) : std::nullopt;
		const double widening = std::tan(kFieldOfView / 2) / std::tan(m_progress.settings.fieldOfView * std::numbers::pi / 360);
		const std::optional<Camera> outside = m_photo ? std::optional(Camera{m_photo->camera.eye(), m_photo->camera.look(), m_photo->camera.zoom() * widening}) : std::nullopt;
		scene = buildPlayScene(*m_session, hint, m_progress.settings.view, m_progress.settings.reflections, m_pending / kStepSeconds, m_time, ghost, outside);
		if (m_progress.settings.softFlashes) {
			softenFlashes(scene, *m_session);
		}
		if (!outside) {
			scene.camera.look = shownLook();
			scene.camera.zoom = zoomFactor() * widening;
		}
		scene.scope = holdsScope() ? m_zoom : 0;
		for (Figure& figure : scene.figures) {
			figure.stance.position[1] -= figure.kind == FigureKind::Held ? 0.8 * m_zoom : 0; // el arma se baja, para que no tape
		}
		if (length(m_arrow) > 0) {
			scene.addArrow(m_arrow, m_arrowColor);
		}
		scene.wound = outside ? 0 : m_wound.strength(m_progress.settings.softFlashes);
	}
	if (isMap) {
		// Dónde está cada persona. Todos contra todos, solo quien mira.
		for (int number = 0; number < m_session->playerCount(); ++number) {
			if (const Player& player = m_session->player(number); !player.isAway() && (!m_session->isVersus() || number == m_session->watched())) {
				const Color3& color = m_session->playerCount() > 1 ? palette::kPlayers[number] : palette::kPlayer;
				scene.addCube(player.position, 0.26, 0, color, 2);
				scene.addPoint(player.position, color, 0.3);
			}
		}
	}
	m_renderer.draw(scene, view, lineScale);
	const Camera camera = scene.camera;
	if (m_session && !isMap) {
		m_lastScene = std::move(scene);
	}
	return camera;
}

// Hacia dónde se mira. En compañía, contando lo que ya se ha girado aunque aún no haya llegado a la partida: si no, el ratón iría con
// retraso.
Look App::shownLook() const {
	if (m_replay) {
		return m_replayLook;
	}
	Look look = m_session->look();
	if (isInCompany() && m_session->watched() == m_company->game()->me()) { // quien ha caído mira por los ojos de otra persona
		const Look turn = m_company->game()->pendingTurn();
		look.yaw += turn.yaw;
		look.pitch = std::clamp(look.pitch + turn.pitch, -kPitchLimit, kPitchLimit);
	}
	return look;
}

bool App::seesWholeMap() const {
	return m_cheats.has(Cheat::Map) && !isInCompany();
}

// La flecha gira poco a poco hacia donde tiene que señalar. Sin camino, no se ve.
void App::turnArrow(const std::vector<int>& way) {
	const double elapsed = m_time - std::exchange(m_arrowTime, m_time);
	if (way.empty()) {
		m_arrow = {0, 0, 0};
		return;
	}
	const Vec3 aim = pointAlong(*m_session, way);
	const Rgba color = arrowColor(*m_session, way);
	m_arrowColor = {color.r, color.g, color.b};
	if (length(aim) == 0) {
		return; // ya ha llegado: se queda como estaba
	}
	const Vec3 turned = m_arrow + (aim - m_arrow) * std::min(1.0, elapsed * 9);
	const double size = length(turned);
	m_arrow = length(m_arrow) == 0 || size < 0.1 ? aim : turned * (1 / size);
}

// La mira del rifle, si está mirando por ella: roja cuando el tiro va a dar, y apagada sin balas.
void App::drawScope() {
	if (!holdsScope()) {
		return;
	}
	const Rgba color = !m_session->isLoaded(*m_session->weapon()) ? palette::kTextOff : m_session->isOnTarget() ? palette::kRed : palette::kText;
	const double kick = std::max(0.0, 1 - m_session->secondsSinceShot() / 0.35);
	m_scope.draw(m_canvas, static_cast<float>(m_zoom), static_cast<float>(kick * kick), color);
}

// Lo que se escribe de lo que suena empieza a esta distancia de abajo: así, por muchas líneas que haya, no llega a los avisos.
constexpr float kHeardRoom = 430;

// Lo que se ve encima del laberinto mientras se juega.
SightStyle App::sightStyle() const {
	constexpr Rgba kColors[] = {palette::kText, {0.35f, 1.0f, 0.45f}, {0.3f, 0.85f, 1.0f}, {1.0f, 0.92f, 0.25f}, {1.0f, 0.45f, 0.95f}};
	static_assert(std::size(kColors) == kSightColorCount);
	const Settings& settings = m_progress.settings;
	return {static_cast<float>(scaleOf(settings.sightSize)), static_cast<float>(settings.sightOpacity) / 100, kColors[static_cast<int>(settings.sightColor)]};
}

void App::drawPlaying(const Camera& camera, const std::vector<int>& hint) {
	drawScope();
	m_mask.draw(m_canvas, static_cast<float>(m_session->maskShare()), m_time);
	drawJumpFlash(m_canvas, *m_session, m_progress.settings.softFlashes);
	drawHeat(m_canvas, *m_session);
	drawAir(m_canvas, *m_session);
	const float underPowers = drawPowers(m_canvas, *m_session);
	drawBossBar(m_canvas, *m_session);
	drawEscapeAlarm(m_canvas, *m_session);
	drawStatus(m_canvas, *m_session, sessionTitle());
	std::vector<Label> labels;
	if (m_progress.settings.exitLabel && !m_session->isArena() && !m_session->hasArrow()) { // con la flecha del truco sobra, y la taparía
		addGoal(labels, *m_session);
	}
	if (isInCompany() && !m_session->isVersus()) {
		addPartners(labels, *m_session, namesInGame(), m_pending / kStepSeconds);
		addChalk(labels, *m_session, namesInGame());
	}
	if (m_progress.settings.guardLabels) {
		addGuards(labels, *m_session);
	}
	drawLabels(m_canvas, *m_session, camera, labels);
	if (isInCompany() && m_session->isArena()) {
		drawScoreboard(m_canvas, *m_session, namesInGame());
	}
	if (m_replay) {
		if (!m_video) {
			drawReplayBar();
		}
	} else if (m_progress.settings.keyLights) {
		drawKeyLights(m_canvas, *m_session, hint, moveLabels(controlNames()));
		drawTools(m_canvas, *m_session, m_progress.settings.view, toolLabels(controlNames()));
	}
	drawWeapons(m_canvas, *m_session, weaponLabels(controlNames()), camera, sightStyle());
	drawHeard(14, std::max(underPowers + 4, m_canvas.height() - kHeardRoom));
	drawNotices();
}

// El mapa: por plantas, encima de lo que se ve, o en 3D, que ya está dibujado.
void App::drawMap(const std::vector<int>& hint) {
	std::string legend = tr("Green: your route · Blue: ways not taken · {view}: floor by floor · {map}: back");
	if (isInControl()) {
		m_mask.draw(m_canvas, static_cast<float>(m_session->maskShare()), m_time);
		m_floorMap.draw(m_canvas, *m_session, hint, seesWholeMap());
		legend = m_session->maze().size[1] == 1 ? tr("Green: your route · {view}: in 3D · {map}: back")
				 : m_usesGamepad				? tr("Green: your route · D-pad: floor · {view}: in 3D · {map}: back")
												: tr("Green: your route · Wheel: floor · {view}: in 3D · {map}: back");
	}
	drawStatus(m_canvas, *m_session, sessionTitle());
	if (isInCompany() && m_session->isArena()) {
		drawScoreboard(m_canvas, *m_session, namesInGame());
	}
	if (m_session->isArena()) { // sin camino recorrido
		legend = isInControl() ? tr("{view}: in 3D · {map}: back") : tr("{view}: floor by floor · {map}: back");
	}
	if (m_replay) {
		drawReplayBar();
	} else {
		drawNotice(m_canvas, nameControls(legend), m_canvas.height() - 60);
	}
	drawHeard(isInControl() ? FloorMap::marginOf(m_session->maze()) : 14, m_canvas.height() - kHeardRoom);
	if (isInControl()) {
		drawNotices();
	} else {
		m_notices.drawNews(m_canvas);
	}
}

// Los carteles se leen al ponerse delante. Al apartar la vista, lo escrito se va en un momento.
void App::updateSign(double seconds) {
	constexpr double kFade = 0.2;
	const SignPlan* const ahead = m_session && isInControl() ? findSignAhead(m_session->blueprint(), m_session->maze(), m_session->position(), basisOf(m_session->look()).forward) : nullptr;
	const bool isSame = ahead && m_sign && *ahead == *m_sign;
	if (ahead && (isSame || m_signShare <= 0)) {
		m_sign = *ahead;
	}
	m_signShare = std::clamp(m_signShare + (ahead && *ahead == *m_sign ? 1 : -1) * seconds / kFade, 0.0, 1.0);
}

// ¿Está la partida en pausa, o la grabación parada?
bool App::isStill() const {
	return m_screen == Screen::Photo || (isMenuScreen() && !isInCompany()) || (m_replay && (m_isReplayPaused || m_replay->isOver()));
}

// Con un solo corazón: la sangre de los bordes, y su latido.
void App::updateWound(double seconds) {
	if (!m_session || isStill()) {
		return;
	}
	if (m_wound.update(m_progress.settings.lowHealthBlood && m_session->isBadlyWounded(), seconds)) {
		m_sounds.play(Sound::Heartbeat, {m_wound.loudness(), m_wound.loudness()});
	}
}

// Quien juega acaba de caer. Contra otras personas dura menos: ya está otra vez en la arena, y a la vista.
void App::startDownfall() {
	constexpr double kSeconds = 1.1;
	constexpr double kVersusSeconds = 0.6;
	const Downfall& downfall = m_session->player(m_session->watched()).downfall;
	m_downfall.start(m_lastScene, downfall, m_session->isVersus() ? kVersusSeconds : kSeconds, m_progress.settings.lowHealthBlood);
	m_isFirePending = false;
	standUp();
}

// Avanza la caída. Devuelve si aún dura.
bool App::updateDownfall(double seconds) {
	if (m_downfall.isActive() && m_downfall.update(seconds)) {
		m_sounds.play(Sound::Landing);
	}
	return m_downfall.isActive();
}

void App::drawNotices() {
	const std::string& tip = m_session->blueprint().tip;
	float bottom = m_canvas.height() - 80; // hasta dónde pueden llegar los avisos: van encima de lo que se esté leyendo
	if (const Trigger* const message = m_session->message()) { // tapa el cartel que se estuviera leyendo
		constexpr double kFade = 0.3;
		const std::string& text = message->plan.text;
		const double share = std::min(message->age, messageSeconds(text) - message->age) / kFade;
		bottom = drawMessage(m_canvas, nameText(text), bottom, static_cast<float>(std::clamp(share, 0.0, 1.0)));
	} else if (m_sign && m_signShare > 0) {
		bottom = drawSign(m_canvas, m_sign->kind, nameText(m_sign->text), bottom, static_cast<float>(m_signShare));
	}
	m_notices.draw(m_canvas, *m_session, nameText(tip), controlNames(), bottom);
	m_notices.drawNews(m_canvas);
	if (isInCompany() && !m_session->isFinished() && m_session->watched() != m_company->game()->me()) {
		drawNotice(m_canvas, tr("You are out until the next wave. This is what {} sees", nameInGame(m_session->watched())), 120);
	}
	constexpr double kPatience = 0.6; // segundos: un tropiezo de la red no merece un aviso
	if (isInCompany() && m_company->game()->waited() > kPatience) {
		drawNotice(m_canvas, tr("Waiting for {}...", nameInGame(std::max(0, m_company->game()->missing()))), 0.44f * m_canvas.height());
	}
}

std::string App::describe() const {
	std::string text = "pantalla=" + std::to_string(static_cast<int>(m_screen));
	text += " opcion=" + std::to_string(m_menu.selected());
	if (m_replay) {
		text += " grabacion=" + formatTime(m_replay->seconds(), true) + "/" + formatTime(m_replay->length(), true) + (m_isReplayPaused ? " parada" : "") + (m_isReplayBroken ? " rota" : "");
	}
	if (m_video) {
		text += " vídeo=" + m_video->path;
	}
	if (m_company) {
		text += " compañía=" + std::to_string(static_cast<int>(m_company->state())) + " fin=" + std::to_string(static_cast<int>(m_company->end())) + " con=" + listOthers();
	}
	if (isInCompany()) {
		const Lockstep& game = *m_company->game();
		text += " paso=" + std::to_string(game.steps()) + " paradas=" + std::to_string(game.stalls()) + " adelanto=" + std::to_string(game.lead()) + " ping=" + std::to_string(m_company->ping());
		for (int number = 0; number < m_session->playerCount(); ++number) {
			text += " celda" + std::to_string(number) + "=" + std::to_string(m_session->player(number).cell);
			text += m_session->isArena() ? " puntos" + std::to_string(number) + "=" + std::to_string(m_session->player(number).points) : "";
		}
	}
	if (m_session && m_session->isHorde()) {
		text += " oleada=" + std::to_string(m_session->wave()) + " quedan=" + std::to_string(m_session->enemiesLeft()) + " puntos=" + std::to_string(m_session->player(m_session->watched()).points);
	}
	if (m_session) {
		text += " nivel=" + std::to_string(m_levelIndex + 1) + " celda=" + std::to_string(m_session->currentCell()) +
				" cristales=" + std::to_string(m_session->takenCount()) + " tiempo=" + formatTime(m_session->seconds(), true) +
				" llaves=" + std::to_string(countKeys(*m_session)) + " atrapado=" + std::to_string(m_session->timesCaught()) + " estrellas=" + std::to_string(m_session->stars()) + " medallas=" + std::to_string(m_session->medals()) +
				(m_session->hasCheated() ? " trucos" : "") + (m_session->isFlashlightOn() ? " linterna" : "") + (m_session->hasMask() ? m_session->isMaskOn() ? " careta-puesta" : " careta" : "") + (m_session->isHidden() ? " escondido" : "") + (m_session->isCrouched() ? " agachado" : "") + (m_session->isAiming() ? " apuntando" : "") +
				(m_session->hasHearts() ? " corazones=" + std::to_string(m_session->hearts()) + " encima=" + std::to_string(m_session->clingingCount()) : "") +
				(m_session->weapon() ? " arma=" + std::to_string(static_cast<int>(*m_session->weapon()) + 1) + " balas=" + std::to_string(m_session->ammoOf(Weapon::Pistol)) + "/" + std::to_string(m_session->ammoOf(Weapon::Shotgun)) + " caidos=" + std::to_string(m_session->killCount()) : "") +
				" giro=" + std::to_string(std::lround(m_session->look().yaw * 180 / std::numbers::pi)) + " visto=" + std::to_string(countKnown(*m_session)) + "/" + std::to_string(m_session->maze().cellCount());
	}
	return text;
}

} // namespace meshmaze
