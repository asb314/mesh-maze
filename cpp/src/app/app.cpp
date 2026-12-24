#include "app/app.h"

#include "app/hud.h"
#include "app/palette.h"
#include "app/scene_builder.h"
#include "app/text_file.h"
#include "core/blueprint_text.h"
#include "core/hearing.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace meshmaze {

namespace {

// La partida avanza siempre a pasos de 1/120 s, vaya como vaya la pantalla. Así el juego se comporta
// igual en cualquier ordenador.
constexpr double kStepSeconds = 1.0 / 120;
constexpr double kMouseTurn = 0.0024; // radianes por punto de ratón, con la velocidad en 5
constexpr double kKeyTurn = 2;		  // radianes por segundo con las flechas
constexpr double kStickTurn = 2.8;	  // y con la palanca a tope, con la velocidad en 5
constexpr double kTipSeconds = 7;
constexpr double kCaughtSeconds = 3;

// El mando no tiene órdenes propias: cada botón hace de una tecla, distinta en los menús y en la partida.
SDL_Scancode keyOfButton(SDL_GamepadButton button, bool isMenu) {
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
		return isMenu ? SDL_SCANCODE_RETURN : SDL_SCANCODE_SPACE;
	case SDL_GAMEPAD_BUTTON_EAST:
		return isMenu ? SDL_SCANCODE_ESCAPE : SDL_SCANCODE_LSHIFT;
	case SDL_GAMEPAD_BUTTON_NORTH:
		return SDL_SCANCODE_H;
	case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
	case SDL_GAMEPAD_BUTTON_BACK:
		return SDL_SCANCODE_TAB;
	case SDL_GAMEPAD_BUTTON_START:
		return isMenu ? SDL_SCANCODE_RETURN : SDL_SCANCODE_ESCAPE;
	default:
		return SDL_SCANCODE_UNKNOWN;
	}
}

// La carpeta de un fichero, con su barra; vacía si es la actual.
std::string folderOf(const std::string& path) {
	const std::size_t slash = path.find_last_of("/\\");
	return slash == std::string::npos ? "" : path.substr(0, slash + 1);
}

int countKeys(const Session& session) {
	const std::vector<Lock>& locks = session.locks();
	return static_cast<int>(std::count_if(locks.begin(), locks.end(), [](const Lock& lock) { return lock.hasKey; }));
}

} // namespace

App::App(SDL_Window* window, const std::string& savePath)
	: m_window(window), m_savePath(savePath), m_library(savePath.empty() ? "" : folderOf(savePath) + "niveles/") {
	if (!savePath.empty()) {
		m_progress = Progress::fromText(loadText(savePath).value_or(""));
	}
	applySettings();
	openScreen(Screen::Title);
}

// Lleva los ajustes a la ventana y al sonido.
void App::applySettings() {
	m_sounds.setVolume(m_progress.settings.volume);
	m_sounds.setMusicVolume(m_progress.settings.music);
	SDL_SetWindowFullscreen(m_window, m_progress.settings.fullscreen);
}

void App::save() const {
	if (!m_savePath.empty()) {
		saveText(m_savePath, m_progress.toText());
	}
}

// ---------------------------------------------------------------------------------------------
// Partida
// ---------------------------------------------------------------------------------------------

void App::startLevel(int levelIndex) {
	m_origin = Origin::Campaign;
	m_levelIndex = levelIndex;
	startSession(createBlueprint(campaignLevels()[levelIndex]));
}

void App::startFreeMaze() {
	// Semilla de cinco letras al azar. Sale en el marcador; en la versión web, la misma semilla con el
	// mismo tamaño da el mismo laberinto, si no lleva vigilantes ni puertas.
	std::string seed;
	for (int i = 0; i < 5; ++i) {
		seed += static_cast<char>('a' + SDL_rand(26));
	}
	Level& custom = m_progress.freeMaze;
	custom.seed = seed;
	custom.crystals = custom.size;
	const Difficulty difficulty = m_progress.difficulty;
	m_origin = Origin::Random;
	m_levelIndex = -1;
	m_isMazeSaved = false;
	save();
	startSession(createBlueprint(difficulty == Difficulty::Custom ? custom : createRandomLevel(difficulty, seed)));
}

void App::startOwnLevel() {
	const LevelFile* file = m_library.find(m_ownPath);
	if (file && file->isPlayable()) {
		m_origin = Origin::Own;
		m_levelIndex = -1;
		startSession(file->blueprint);
	}
}

void App::startSession(const Blueprint& blueprint) {
	m_session = std::make_unique<Session>(blueprint);
	std::vector<Panel> panels = listWalls(m_session->layout()); // sin las puertas: se dibujan aparte
	if (m_session->hasGravity()) {
		const std::vector<Panel> floors = listHatchPanels(m_session->layout());
		panels.insert(panels.end(), floors.begin(), floors.end());
	}
	m_renderer.setPanels(panels, dressPanels(m_session->layout(), panels, blueprint.materials, blueprint.seed));
	m_mapLook = {0.55, mapPitchFor(m_session->maze())};
	m_mapDistance = m_session->maze().longestSide() * 1.75;
	m_sessionTime = 0;
	m_caughtLeft = 0;
	m_pending = 0;
	openScreen(Screen::Playing);
}

void App::restartSession() {
	const Blueprint blueprint = m_session->blueprint(); // copia: startSession borra la partida actual
	startSession(blueprint);
}

void App::finishSession() {
	m_isRecord = false;
	if (m_origin != Origin::Random) {
		const bool isOwn = m_origin == Origin::Own;
		const std::string id = isOwn ? levelIdOf(m_session->blueprint()) : campaignLevels()[m_levelIndex].id;
		m_isRecord = m_progress.addResult(id, m_session->stars(), m_session->seconds());
		save();
	}
	openScreen(Screen::Won);
}

std::string App::sessionTitle() const {
	const Blueprint& blueprint = m_session->blueprint();
	switch (m_origin) {
	case Origin::Campaign:
		return std::to_string(m_levelIndex + 1) + " · " + blueprint.name;
	case Origin::Random:
		return blueprint.name + " · " + blueprint.seed;
	case Origin::Own:
		break;
	}
	return blueprint.name;
}

// Convierte lo que ha pasado en la partida en sonidos.
void App::playEvents() {
	for (const GameEvent event : m_session->takeEvents()) {
		switch (event) {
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
		case GameEvent::KeyTaken:
			m_sounds.play(Sound::Key);
			break;
		case GameEvent::DoorOpened:
			m_sounds.play(Sound::Door);
			break;
		case GameEvent::DoorBlocked:
			m_sounds.play(Sound::Locked);
			break;
		case GameEvent::GuardAlerted:
			m_sounds.play(Sound::Alert);
			break;
		case GameEvent::Caught:
			m_sounds.play(Sound::Caught);
			m_caughtLeft = kCaughtSeconds;
			openScreen(Screen::Playing); // por si estaba mirando el mapa
			break;
		}
	}
}

// Lo que se oye alrededor del jugador. En los menús y en pausa, solo queda la música.
void App::updateAmbience() {
	Ambience ambience;
	if (m_screen == Screen::Playing || m_screen == Screen::Map) {
		ambience.guards = hearGuards(*m_session);
		ambience.isChased = m_session->isChased();
		ambience.exit = hearExit(*m_session);
		ambience.echo = measureEcho(*m_session);
	}
	m_sounds.updateAmbience(ambience);
}

// ---------------------------------------------------------------------------------------------
// Teclado, ratón y mando
// ---------------------------------------------------------------------------------------------

bool App::isMenuScreen() const {
	return m_screen != Screen::Playing && m_screen != Screen::Map && m_screen != Screen::Review;
}

std::string App::nameControls(const std::string& text) const {
	return meshmaze::nameControls(text, m_gamepad, m_usesGamepad);
}

void App::handleEvent(const SDL_Event& event) {
	if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
		m_usesGamepad = false;
	}
	switch (event.type) {
	case SDL_EVENT_QUIT:
		m_isRunning = false;
		break;
	case SDL_EVENT_WINDOW_FOCUS_LOST:
		// Al cambiar de ventana se pausa, y se sueltan las teclas: su «soltar» ya no llegaría.
		m_heldKeys.clear();
		if (m_screen == Screen::Playing || m_screen == Screen::Map) {
			openScreen(Screen::Paused);
		}
		break;
	case SDL_EVENT_WINDOW_FOCUS_GAINED:
		// Puede volver de cambiar sus ficheros con otro programa.
		if (m_screen == Screen::OwnLevels || m_screen == Screen::OwnLevel) {
			m_library.refresh();
			openScreen(m_library.find(m_ownPath) ? m_screen : Screen::OwnLevels);
		}
		break;
	case SDL_EVENT_GAMEPAD_ADDED:
	case SDL_EVENT_GAMEPAD_REMOVED:
		if (m_gamepad.handleConnection(event)) {
			// Se ha quedado sin mando a media partida.
			m_usesGamepad = false;
			m_heldKeys.clear();
			if (m_screen == Screen::Playing || m_screen == Screen::Map) {
				openScreen(Screen::Paused);
			}
		}
		break;
	case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
	case SDL_EVENT_GAMEPAD_BUTTON_UP:
		handleButton(static_cast<SDL_GamepadButton>(event.gbutton.button), event.gbutton.down);
		break;
	case SDL_EVENT_KEY_DOWN:
		m_heldKeys.insert(event.key.scancode);
		handleKey(event.key.scancode, event.key.repeat);
		break;
	case SDL_EVENT_KEY_UP:
		m_heldKeys.erase(event.key.scancode);
		break;
	case SDL_EVENT_MOUSE_MOTION:
		handleMouseMove(event.motion);
		break;
	case SDL_EVENT_MOUSE_BUTTON_DOWN:
		if (isMenuScreen() && event.button.button == SDL_BUTTON_LEFT) {
			const SDL_FPoint point = toCanvas(event.button.x, event.button.y);
			if (m_menu.click(point.x, point.y)) {
				m_sounds.play(Sound::MenuPick);
			}
		}
		break;
	case SDL_EVENT_MOUSE_WHEEL:
		if (m_screen == Screen::Map || m_screen == Screen::Review) {
			zoomMap(event.wheel.y);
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
	if (key == SDL_SCANCODE_ESCAPE && !isRepeat) {
		goBack();
		return;
	}

	if (isMenuScreen()) {
		bool isMove = false;
		if (key == SDL_SCANCODE_UP) {
			isMove = m_menu.move(0, -1);
		} else if (key == SDL_SCANCODE_DOWN) {
			isMove = m_menu.move(0, 1);
		} else if (key == SDL_SCANCODE_LEFT) {
			isMove = m_menu.move(-1, 0);
		} else if (key == SDL_SCANCODE_RIGHT) {
			isMove = m_menu.move(1, 0);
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
	if (m_screen == Screen::Review) {
		if (key == SDL_SCANCODE_TAB || key == SDL_SCANCODE_RETURN) {
			openScreen(Screen::Won);
		}
		return;
	}
	switch (key) {
	case SDL_SCANCODE_TAB:
		openScreen(m_screen == Screen::Map ? Screen::Playing : Screen::Map);
		break;
	case SDL_SCANCODE_H:
		if (!m_session->isHintVisible()) {
			m_session->showHint();
			m_sounds.play(Sound::Hint);
		}
		break;
	case SDL_SCANCODE_1:
	case SDL_SCANCODE_2:
	case SDL_SCANCODE_3:
		m_progress.settings.view = static_cast<WallView>(key - SDL_SCANCODE_1);
		save();
		break;
	default:
		break;
	}
}

// Esc: pausa la partida o vuelve a la pantalla anterior.
void App::goBack() {
	switch (m_screen) {
	case Screen::Title:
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
	case Screen::Options:
	case Screen::Help:
		openScreen(m_optionsFrom);
		break;
	case Screen::OwnLevel:
		openScreen(Screen::OwnLevels);
		break;
	case Screen::Won:
	case Screen::Levels:
	case Screen::FreeMaze:
	case Screen::OwnLevels:
		openScreen(Screen::Title);
		break;
	}
}

// De un punto de la ventana a las unidades de los menús.
SDL_FPoint App::toCanvas(float x, float y) const {
	const float density = SDL_GetWindowPixelDensity(m_window);
	return {x * density / m_canvas.scale(), (y * density - static_cast<float>(m_band)) / m_canvas.scale()};
}

void App::handleMouseMove(const SDL_MouseMotionEvent& motion) {
	if (isMenuScreen()) {
		const auto [x, y] = toCanvas(motion.x, motion.y);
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
	const double speed = kMouseTurn * m_progress.settings.mouseSpeed / 5;
	const double yaw = motion.xrel * speed;
	const double pitch = motion.yrel * speed * (m_progress.settings.invertMouse ? 1 : -1);
	const double boost = m_screen == Screen::Playing ? 1 : 2; // el mapa se gira más deprisa
	look(yaw * boost, pitch * boost);
}

// Gira la cabeza o, en el mapa, el laberinto entero.
void App::look(double yaw, double pitch) {
	if (m_screen == Screen::Playing) {
		m_session->turn(yaw, pitch);
	} else {
		m_mapLook.yaw += yaw;
		m_mapLook.pitch = std::clamp(m_mapLook.pitch + pitch, -1.55, 1.55);
	}
}

// Cada paso positivo acerca el mapa un 12 %.
void App::zoomMap(double steps) {
	const double farthest = m_session->maze().longestSide() * 4.0;
	m_mapDistance = std::clamp(m_mapDistance * std::exp(-0.12 * steps), 1.0, farthest);
}

void App::handleButton(SDL_GamepadButton button, bool isDown) {
	const bool isMenu = isMenuScreen() || m_screen == Screen::Review;
	if (!isDown) {
		// Puede haberse pulsado en otra pantalla, donde hacía de otra tecla: se sueltan las dos.
		m_heldKeys.erase(keyOfButton(button, true));
		m_heldKeys.erase(keyOfButton(button, false));
		return;
	}
	m_usesGamepad = true;
	if (button == SDL_GAMEPAD_BUTTON_WEST && !isMenu) {
		const int next = (static_cast<int>(m_progress.settings.view) + 1) % kWallViewCount;
		handleKey(static_cast<SDL_Scancode>(SDL_SCANCODE_1 + next), false);
		return;
	}
	const SDL_Scancode key = keyOfButton(button, isMenu);
	m_heldKeys.insert(key);
	handleKey(key, false);
}

// Palancas: se miran en cada fotograma, porque no son «pulsar y soltar».
void App::readSticks(double seconds) {
	const Stick left = m_gamepad.leftStick();
	const Stick right = m_gamepad.rightStick();
	if (left.x != 0 || left.y != 0 || right.x != 0 || right.y != 0) {
		m_usesGamepad = true;
	}

	// La izquierda, en los menús, hace de flechas. Cada empujón cuenta una vez, y uno que venga de antes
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
		if (isMenuScreen() && key != SDL_SCANCODE_UNKNOWN) {
			handleKey(key, false);
		}
	}
	if (isMenuScreen()) {
		return;
	}

	// La derecha mira. Al cuadrado: cerca del centro es más precisa y a tope sigue siendo rápida.
	const Settings& settings = m_progress.settings;
	const double speed = kStickTurn * settings.mouseSpeed / 5 * seconds;
	const double pitch = right.y * std::abs(right.y) * (settings.invertMouse ? 1 : -1);
	look(right.x * std::abs(right.x) * speed, pitch * speed);
	if (m_screen != Screen::Playing) {
		zoomMap(-left.y * 10 * seconds);
	}
}

PlayerInput App::readInput() const {
	const auto isHeld = [&](SDL_Scancode key) { return m_heldKeys.contains(key); };
	PlayerInput input;
	input.forward = isHeld(SDL_SCANCODE_W) - isHeld(SDL_SCANCODE_S);
	input.right = isHeld(SDL_SCANCODE_D) - isHeld(SDL_SCANCODE_A);
	input.up = isHeld(SDL_SCANCODE_SPACE);
	input.down = isHeld(SDL_SCANCODE_LSHIFT) || isHeld(SDL_SCANCODE_RSHIFT);
	// El mando se suma al teclado. La y de la palanca crece hacia abajo, y por eso se resta.
	const Stick stick = m_gamepad.leftStick();
	input.forward = std::clamp(input.forward - stick.y, -1.0, 1.0);
	input.right = std::clamp(input.right + stick.x, -1.0, 1.0);
	input.up = input.up || m_gamepad.isTriggerHeld(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
	input.down = input.down || m_gamepad.isTriggerHeld(SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
	return input;
}

// ---------------------------------------------------------------------------------------------
// Avanzar y dibujar
// ---------------------------------------------------------------------------------------------

void App::update(double seconds) {
	m_time += seconds;
	m_screenTime += seconds;
	updateAmbience();
	readSticks(seconds);
	if (isMenuScreen()) {
		return;
	}

	// Las flechas también giran, para quien no quiera usar el ratón.
	const auto isHeld = [&](SDL_Scancode key) { return m_heldKeys.contains(key); };
	const double yaw = (isHeld(SDL_SCANCODE_RIGHT) - isHeld(SDL_SCANCODE_LEFT)) * kKeyTurn * seconds;
	const double pitch = (isHeld(SDL_SCANCODE_UP) - isHeld(SDL_SCANCODE_DOWN)) * kKeyTurn * seconds;
	look(yaw, pitch);
	if (m_screen == Screen::Review) {
		return; // la partida ya ha terminado
	}
	m_sessionTime += seconds;
	m_caughtLeft = std::max(0.0, m_caughtLeft - seconds);

	// Se dan todos los pasos de 1/120 s que caben en el tiempo pasado; el resto queda para luego.
	const PlayerInput input = m_screen == Screen::Playing ? readInput() : PlayerInput{};
	m_pending += seconds;
	while (m_pending >= kStepSeconds) {
		m_session->step(input, kStepSeconds);
		m_pending -= kStepSeconds;
	}
	playEvents();
	if (m_session->isFinished()) {
		finishSession();
	}
}

void App::draw() {
	int width = 0;
	int height = 0;
	SDL_GetWindowSizeInPixels(m_window, &width, &height);
	if (width == 0 || height == 0) {
		return; // minimizada
	}
	// En una ventana más estrecha que 4:3 (media pantalla, por ejemplo) los menús no caben a lo ancho:
	// se dibuja en 4:3 y quedan dos bandas, arriba y abajo.
	const int fullHeight = height;
	height = std::min(height, width * 3 / 4);
	m_band = (fullHeight - height) / 2;

	// 1. El mundo en 3D.
	const bool isMap = m_screen == Screen::Map || m_screen == Screen::Review;
	Scene scene;
	if (!m_session) {
		const Maze& maze = m_backdrop->maze();
		const Look view = {m_time * 0.12, mapPitchFor(maze) + 0.05};
		scene = buildMapScene(*m_backdrop, view, maze.longestSide() * 1.17, true, m_time);
	} else if (isMap) {
		scene = buildMapScene(*m_session, m_mapLook, m_mapDistance, m_screen == Screen::Review, m_time);
	} else {
		scene = buildPlayScene(*m_session, m_progress.settings.view, m_pending / kStepSeconds, m_time);
	}
	if (isMap) {
		// Dónde está el jugador.
		scene.addCube(m_session->position(), 0.26, 0, palette::kPlayer, 2);
		scene.addPoint(m_session->position(), palette::kPlayer, 0.3);
	}
	m_renderer.draw(scene, m_band, width, height, static_cast<float>(height) / Canvas::kHeight);

	// 2. Encima, el marcador y los menús.
	m_canvas.begin(width, height);
	if (m_screen == Screen::Playing || m_screen == Screen::Map) {
		drawStatus(m_canvas, *m_session, sessionTitle());
	}
	if (m_screen == Screen::Playing) {
		drawExitMarker(m_canvas, *m_session, scene.camera);
		drawGuardMarkers(m_canvas, *m_session, scene.camera);
		if (m_progress.settings.keyLights) {
			drawKeyLights(m_canvas, *m_session, moveLabels(m_gamepad, m_usesGamepad));
		}
		const double left = kTipSeconds - m_sessionTime;
		if (m_caughtLeft > 0) {
			// La pantalla se tiñe de rojo, se aclara en menos de un segundo y queda el aviso.
			const auto flash = static_cast<float>(std::max(0.0, m_caughtLeft - kCaughtSeconds + 0.8) * 0.6);
			m_canvas.fillRect({0, 0, m_canvas.width(), Canvas::kHeight}, {0.8f, 0.05f, 0.03f, flash});
			const char* notice = "¡Te han atrapado! Vuelves al principio, con tus cristales";
			drawNotice(m_canvas, notice, 556, static_cast<float>(std::min(1.0, m_caughtLeft)));
		} else if (const int lock = m_session->blockingLock(); lock >= 0) {
			drawNotice(m_canvas, std::string("Cerrada: busca la llave ") + palette::kLocks[m_session->locks()[lock].color].name, 556);
		} else if (left > 0 && !m_session->blueprint().tip.empty()) {
			drawNotice(m_canvas, nameControls(m_session->blueprint().tip), 556, static_cast<float>(std::min(1.0, left)));
		}
	} else if (m_screen == Screen::Map) {
		const bool hasZones = m_session->blueprint().hasZones();
		const std::string legend = std::string("Dorado: salida · Verde: recorrido · ") +
								   (hasZones ? "Puntos: zonas · " : "") +
								   "Cabos sueltos: pasos sin cruzar · {mapa}: volver";
		drawNotice(m_canvas, nameControls(legend), 660);
	} else if (m_screen == Screen::Review) {
		const char* legend = "El laberinto entero; en verde, tu recorrido · {mirar}: girar · {elegir}: volver";
		drawNotice(m_canvas, nameControls(legend), 660);
	} else {
		drawScreen();
	}
}

std::string App::describe() const {
	std::string text = "pantalla=" + std::to_string(static_cast<int>(m_screen));
	text += " opcion=" + std::to_string(m_menu.selected());
	if (m_session) {
		text += " nivel=" + std::to_string(m_levelIndex + 1) + " celda=" + std::to_string(m_session->currentCell()) +
				" cristales=" + std::to_string(m_session->takenCount()) + " tiempo=" + formatTime(m_session->seconds(), true) +
				" llaves=" + std::to_string(countKeys(*m_session)) + " atrapado=" + std::to_string(m_session->timesCaught()) + " estrellas=" + std::to_string(m_session->stars()) +
				" giro=" + std::to_string(std::lround(m_session->look().yaw * 180 / std::numbers::pi));
	}
	return text;
}

} // namespace meshmaze
