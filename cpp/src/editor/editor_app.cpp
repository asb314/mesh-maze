#include "editor/editor_app.h"

#include "base/text_file.h"
#include "base/theme.h"
#include "core/blueprint_text.h"
#include "core/language.h"
#include "view/player_files.h"
#include "view/steering.h"
#include "view/world_setup.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <utility>

namespace meshmaze {

namespace {

constexpr double kCopySeconds = 10; // cada cuánto se guarda la copia, si ha cambiado algo

constexpr SDL_DialogFileFilter kLevelFiles[] = {{"Mesh Maze (*.txt)", "txt"}};

Blueprint createNewLevel() {
	Blueprint blueprint = createEmptyBlueprint({6, 3, 6});
	blueprint.name = tr("New level");
	blueprint.seed = std::to_string(SDL_rand(1'000'000)); // cada nivel, con sus grietas y lámparas
	return blueprint;
}

std::string nameOf(const std::string& path) {
	return path.substr(folderOf(path).size());
}

} // namespace

EditorApp::EditorApp(SDL_Window* window, ImageLoader images, const std::string& progressPath, const std::string& levelPath)
	: m_window(window), m_progressPath(progressPath), m_levelFolder(levelFolderOf(progressPath)), m_renderer(std::move(images)), m_autosave(folderOf(progressPath)) {
	readSettings();
	readHabits();
	if (m_habits.isFullscreen) {
		SDL_SetWindowFullscreen(m_window, true);
	} else {
		resizeWindow(m_window, m_habits.size);
	}
	openNew();
	if (!levelPath.empty()) {
		openFile(levelPath);
	}
	if (m_autosave.hasLost()) {
		offerLost();
	}
}

// ---------------------------------------------------------------------------------------------
// Ajustes
// ---------------------------------------------------------------------------------------------

// Los del juego: el idioma, los gráficos, el sonido y las teclas.
void EditorApp::readSettings() {
	const Progress progress = Progress::fromText(loadText(m_progressPath).value_or(""));
	m_settings = progress.settings;
	m_player = progress.player;
	setLanguage(m_settings.language);
	m_renderer.setQuality(drawQualityOf(m_settings));
	m_sounds.setVolume(m_settings.volume);
	m_sounds.setMusicVolume(m_settings.music);
	m_sounds.setEffectsVolume(m_settings.effects);
	SDL_GL_SetSwapInterval(m_settings.vsync ? 1 : 0);
}

namespace {

std::string habitsPathOf(const std::string& progressPath) {
	return folderOf(progressPath) + "editor.txt";
}

} // namespace

// Una por línea, como «window 1280 720». La primera vez, las del juego.
void EditorApp::readHabits() {
	m_habits = {{m_settings.windowWidth, m_settings.windowHeight}, false, m_settings.view, {}};
	if (m_progressPath.empty()) {
		return;
	}
	std::istringstream words(loadText(habitsPathOf(m_progressPath)).value_or(""));
	std::string word;
	while (words >> word) {
		int value = 0;
		if (word == "window") {
			words >> m_habits.size.width >> m_habits.size.height;
		} else if (word == "fullscreen" && words >> value) {
			m_habits.isFullscreen = value != 0;
		} else if (word == "view" && words >> value) {
			m_habits.view = static_cast<WallView>(std::clamp(value, 0, kWallViewCount - 1));
		} else if (word == "model" && words >> value) {
			m_habits.outside.hasModel = value != 0;
		} else if (word == "clickzoom" && words >> value) {
			m_habits.outside.zoomsOnClick = value != 0;
		}
	}
	m_habits.size = {std::max(m_habits.size.width, 960), std::max(m_habits.size.height, 540)};
}

void EditorApp::toggleFullscreen() {
	m_habits.size = readWindowSize(m_window).value_or(m_habits.size);
	m_habits.isFullscreen = !m_habits.isFullscreen;
	SDL_SetWindowFullscreen(m_window, m_habits.isFullscreen);
}

void EditorApp::finish() {
	m_test.close();
	m_autosave.clear(); // se ha cerrado bien: lo que no se ha guardado es porque no se quería
	m_habits.size = readWindowSize(m_window).value_or(m_habits.size);
	if (!m_progressPath.empty()) {
		std::ostringstream text;
		text << "window " << m_habits.size.width << ' ' << m_habits.size.height << "\nfullscreen " << m_habits.isFullscreen << "\nview " << static_cast<int>(m_habits.view)
			 << "\nmodel " << m_screen->viewHabits().hasModel << "\nclickzoom " << m_screen->viewHabits().zoomsOnClick << '\n';
		saveText(habitsPathOf(m_progressPath), text.str());
	}
}

// ---------------------------------------------------------------------------------------------
// Abrir, guardar y probar
// ---------------------------------------------------------------------------------------------

void EditorApp::open(const Blueprint& blueprint, const std::string& path) {
	const std::optional<Blueprint> copied = m_screen ? m_screen->copiedBlock() : std::nullopt; // se puede pegar en otro nivel
	const EditorScreen::ViewHabits outside = m_screen ? m_screen->viewHabits() : m_habits.outside;
	m_screen = std::make_unique<EditorScreen>(blueprint, path, copied);
	m_screen->setViewHabits(outside);
	m_raisedRevision = -1;
	m_autosave.clear();
	m_copiedRevision = m_screen->revision();
	captureInput();
}

void EditorApp::openNew() {
	open(createNewLevel(), "");
}

void EditorApp::openFile(const std::string& path) {
	std::string error;
	if (std::optional<Blueprint> blueprint = loadLevel(path, error)) {
		if (blueprint->name.empty()) {
			blueprint->name = nameOf(path).substr(0, nameOf(path).rfind('.'));
		}
		open(*blueprint, isBundledLevel(path) ? "" : path); // de los que vienen con el juego se guarda una copia
	} else {
		ask(tr("{} can't be opened", nameOf(path)), error, {{tr("Back"), [this] { m_question.setItems({}); }}});
	}
}

// En ese fichero o, sin él, en uno nuevo de «Mis niveles», que se llama como el nivel.
bool EditorApp::save(const std::string& path) {
	Blueprint blueprint = m_screen->blueprint();
	if (blueprint.author.empty()) { // el de otra persona sigue siendo suyo, aunque se cambie
		blueprint.author = m_player;
	}
	const std::string saved = !path.empty() ? (saveLevel(blueprint, path) ? path : "") : saveNewLevel(blueprint, m_levelFolder);
	m_screen->finishSave(saved, folderOf(saved) == m_levelFolder ? tr("Saved to My levels") : tr("Saved"));
	saveCopy(true); // si se ha guardado, ya no hace falta y la borra
	return !saved.empty();
}

// En el fichero que se ha elegido en la ventana de Windows. Ahí ya se pregunta si se quiere cambiar uno que existe, salvo si es otro: el que
// sale de ponerle el «.txt» que falta.
void EditorApp::saveAs(std::string path) {
	if (SDL_strcasecmp(path.c_str() + std::max<std::size_t>(path.size(), 4) - 4, ".txt") == 0) {
		save(path);
		return;
	}
	path += ".txt";
	if (!SDL_GetPathInfo(path.c_str(), nullptr)) {
		save(path);
		return;
	}
	ask(tr("{} already exists", nameOf(path)), "", {
		{tr("Replace it"), [this, path] {
			 m_question.setItems({});
			 save(path);
		 }},
		{tr("Keep editing"), [this] { m_question.setItems({}); }},
	});
}

// Abre el juego con el nivel tal como está, guardado o no. Si ya estaba abierto con una prueba, lo cierra.
void EditorApp::test(bool isFlying) {
	const std::string path = folderOf(m_progressPath) + "test.txt";
	if (m_progressPath.empty() || !saveLevel(m_screen->testBlueprint(), path)) {
		m_screen->notify(tr("It could not be saved"), palette::kRed);
		return;
	}
	std::vector<std::string> arguments = {"--test", path, "--data", m_progressPath};
	if (isFlying) {
		arguments.push_back("--fly");
	}
	m_test.close();
	if (m_test.open("mesh_maze", arguments)) {
		m_screen->notify(tr("Opening the game…"), palette::kText);
	} else {
		m_screen->notify(tr("The game can't be opened"), palette::kRed);
	}
}

// La copia por si el editor se cierra de golpe. Con `isNow`, sin esperar a que toque.
void EditorApp::saveCopy(bool isNow) {
	const bool isTime = isNow || (m_time > m_copiedTime + kCopySeconds && m_screen->revision() != m_copiedRevision && !m_screen->isDrawing());
	if (!isTime) {
		return;
	}
	m_copiedTime = m_time;
	m_copiedRevision = m_screen->revision();
	if (m_screen->hasChanges()) {
		m_autosave.write(writeBlueprint(m_screen->blueprint()), m_screen->path());
	} else {
		m_autosave.clear();
	}
}

// La última vez, el editor se cerró de golpe.
void EditorApp::offerLost() {
	std::string error;
	const std::optional<Blueprint> level = loadLevel(m_autosave.path(), error);
	if (!level) { // no se entiende: no hay nada que recuperar
		m_autosave.leaveLost();
		return;
	}
	ask(tr("The editor closed without saving this level"), level->name + " · " + m_autosave.time(), {
		{tr("Recover it"), [this] {
			 m_question.setItems({});
			 recoverLost();
		 }},
		{tr("Delete the copy"), [this] {
			 m_question.setItems({});
			 m_autosave.takeLost();
			 m_autosave.clear();
		 }},
		{tr("Decide another day"), [this] {
			 m_question.setItems({});
			 m_autosave.leaveLost();
		 }},
	});
}

// Se abre como estaba, sin guardar: quien lo hizo decide si lo guarda.
void EditorApp::recoverLost() {
	std::string error;
	const std::optional<Blueprint> level = loadLevel(m_autosave.path(), error);
	const std::string original = m_autosave.originalPath();
	if (level) {
		m_autosave.takeLost();
		open(*level, original);
		m_screen->markUnsaved();
		saveCopy(true);
		m_screen->notify(tr("Recovered. Save it when you like it"), palette::kGreen);
	}
}

// Antes de dejar el nivel para hacer otra cosa: si hay cambios sin guardar, pregunta.
void EditorApp::leave(const std::function<void()>& next) {
	m_screen->finishInput();
	saveCopy(true); // si se apaga el ordenador, nadie contestará
	if (!m_screen->hasChanges()) {
		m_question.setItems({});
		next();
		return;
	}
	ask(tr("There are unsaved changes"), "", {
		{tr("Save"), [this, next] {
			 m_question.setItems({});
			 if (save(m_screen->path())) {
				 next();
			 }
		 }},
		{tr("Don't save"), [this, next] {
			 m_question.setItems({});
			 next();
		 }},
		{tr("Keep editing"), [this] { m_question.setItems({}); }},
	});
}

void EditorApp::ask(const std::string& title, const std::string& detail, const std::vector<MenuItem>& answers) {
	m_questionTitle = title;
	m_questionDetail = detail;
	m_question.setItems(answers);
	m_question.select(0);
	captureInput();
}

// Abre la ventana de Windows para elegir un fichero. No se espera a que se cierre: al elegirlo, o al cancelar, llama a receiveFile.
void EditorApp::showFileDialog(bool isSaving) {
	if (m_choosing != Choosing::Nothing) {
		return;
	}
	m_choosing = isSaving ? Choosing::ToSave : Choosing::ToOpen;
	const std::string& path = m_screen->path();
	if (isSaving) {
		const std::string proposed = !path.empty() ? path : m_levelFolder + makeFileName(m_screen->blueprint().name) + ".txt";
		SDL_ShowSaveFileDialog(receiveFile, this, m_window, kLevelFiles, 1, proposed.c_str());
	} else {
		const std::string folder = !path.empty() ? folderOf(path) : m_levelFolder;
		SDL_ShowOpenFileDialog(receiveFile, this, m_window, kLevelFiles, 1, folder.c_str(), false);
	}
}

void SDLCALL EditorApp::receiveFile(void* app, const char* const* files, int) {
	auto* const self = static_cast<EditorApp*>(app);
	const std::lock_guard lock(self->m_chosenLock);
	self->m_chosen = files && files[0] ? files[0] : "";
}

void EditorApp::takeChosenFile() {
	std::optional<std::string> path;
	{
		const std::lock_guard lock(m_chosenLock);
		path.swap(m_chosen);
	}
	if (!path) {
		return;
	}
	const bool isSaving = m_choosing == Choosing::ToSave;
	m_choosing = Choosing::Nothing;
	if (!path->empty()) {
		isSaving ? saveAs(*path) : openFile(*path);
	}
}

// ---------------------------------------------------------------------------------------------
// Teclado y ratón
// ---------------------------------------------------------------------------------------------

void EditorApp::handleEvent(const SDL_Event& event) {
	switch (event.type) {
	case SDL_EVENT_QUIT:
		leave([this] { m_isRunning = false; });
		break;
	case SDL_EVENT_WINDOW_FOCUS_LOST:
		m_held.clear(); // su «soltar» ya no llegaría
		m_screen->releaseMouse();
		saveCopy(true);
		m_sounds.setMuted(true); // se estará probando el nivel, o en otra cosa
		break;
	case SDL_EVENT_WINDOW_FOCUS_GAINED:
		m_sounds.setMuted(false);
		readSettings(); // han podido cambiar en el juego
		break;
	case SDL_EVENT_DROP_FILE: // han soltado un fichero encima de la ventana
		leave([this, path = std::string(event.drop.data)] { openFile(path); });
		break;
	case SDL_EVENT_KEY_DOWN:
		m_held.insert(SDL_GetScancodeName(event.key.scancode));
		isAsking() ? answerQuestion(event) : handleKey(event.key);
		break;
	case SDL_EVENT_KEY_UP:
		m_held.erase(SDL_GetScancodeName(event.key.scancode));
		break;
	case SDL_EVENT_TEXT_INPUT:
		if (!isAsking()) {
			m_screen->handleText(event.text.text);
		}
		break;
	default:
		isAsking() ? answerQuestion(event) : handleMouse(event);
		break;
	}
	answer();
}

void EditorApp::handleKey(const SDL_KeyboardEvent& event) {
	const SDL_Scancode key = event.scancode;
	// Al dejar la tecla pulsada se repite: escribir, borrar o deshacer, sí; abrir un fichero o empezar una prueba, no.
	if (event.repeat && !m_screen->isTyping() && key != SDL_SCANCODE_Z && key != SDL_SCANCODE_Y) {
		return;
	}
	if (key == SDL_SCANCODE_F11 && !event.repeat) {
		toggleFullscreen();
	} else if (key == SDL_SCANCODE_V && isMoving() && !isCtrlHeld()) {
		m_habits.view = static_cast<WallView>((static_cast<int>(m_habits.view) + 1) % kWallViewCount);
	} else {
		m_screen->handleKey(key, isCtrlHeld(), isShiftHeld());
	}
}

void EditorApp::handleMouse(const SDL_Event& event) {
	if (event.type == SDL_EVENT_MOUSE_MOTION && m_screen->isInside()) {
		const Look turn = readMouseTurn(event.motion, m_settings);
		m_screen->turnInside(turn.yaw, turn.pitch);
	} else if (event.type == SDL_EVENT_MOUSE_MOTION) {
		const auto [x, y] = m_frame.toCanvas(m_window, event.motion.x, event.motion.y);
		m_screen->moveMouse(x, y);
	} else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_MIDDLE) {
		const auto [x, y] = m_frame.toCanvas(m_window, event.button.x, event.button.y);
		m_screen->grabView(x, y, isShiftHeld());
	} else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
		const auto [x, y] = m_frame.toCanvas(m_window, event.button.x, event.button.y);
		m_screen->pressMouse(x, y, event.button.button == SDL_BUTTON_RIGHT);
	} else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
		m_screen->releaseMouse();
	} else if (event.type == SDL_EVENT_MOUSE_WHEEL) {
		m_screen->turnWheel(event.wheel.y);
	}
}

void EditorApp::answerQuestion(const SDL_Event& event) {
	if (event.type == SDL_EVENT_MOUSE_MOTION) {
		const auto [x, y] = m_frame.toCanvas(m_window, event.motion.x, event.motion.y);
		m_question.hover(x, y);
	} else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT) {
		const auto [x, y] = m_frame.toCanvas(m_window, event.button.x, event.button.y);
		m_question.click(x, y);
	} else if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_ESCAPE) {
		m_question.select(static_cast<int>(m_question.items().size()) - 1); // la última es siempre la de dejarlo como está
		m_question.pick();
	} else if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat && (event.key.scancode == SDL_SCANCODE_RETURN || event.key.scancode == SDL_SCANCODE_KP_ENTER)) {
		m_question.pick();
	} else if (event.type == SDL_EVENT_KEY_DOWN) {
		m_question.move(0, (event.key.scancode == SDL_SCANCODE_DOWN) - (event.key.scancode == SDL_SCANCODE_UP));
	}
}

// Hace lo que haya pedido la pantalla con la última tecla o el último clic.
void EditorApp::answer() {
	const EditorScreen::Request request = m_screen->takeRequest();
	if (request != EditorScreen::Request::None) {
		m_screen->finishInput();
	}
	switch (request) {
	case EditorScreen::Request::None:
		break;
	case EditorScreen::Request::New:
		leave([this] { openNew(); });
		break;
	case EditorScreen::Request::Open:
		leave([this] { showFileDialog(false); });
		break;
	case EditorScreen::Request::Save:
		save(m_screen->path());
		break;
	case EditorScreen::Request::SaveAs:
		showFileDialog(true);
		break;
	case EditorScreen::Request::Test:
	case EditorScreen::Request::Fly:
		test(request == EditorScreen::Request::Fly);
		break;
	}
	captureInput();
}

// Dentro del nivel, el ratón gira la vista: se oculta y no se sale de la ventana. Y SDL solo manda letras escritas mientras se le pide.
void EditorApp::captureInput() {
	const bool isTurning = m_screen->isInside() && !isAsking();
	if (isTurning != SDL_GetWindowRelativeMouseMode(m_window)) {
		SDL_SetWindowRelativeMouseMode(m_window, isTurning);
	}
	const bool isTyping = m_screen->isTyping() && !isAsking();
	if (isTyping != SDL_TextInputActive(m_window)) {
		isTyping ? SDL_StartTextInput(m_window) : SDL_StopTextInput(m_window);
	}
}

// ---------------------------------------------------------------------------------------------
// Avanzar y dibujar
// ---------------------------------------------------------------------------------------------

void EditorApp::update(double seconds) {
	m_time += seconds;
	takeChosenFile();
	if (isMoving()) {
		const Look turn = readKeyTurn(m_held, m_settings.controls, seconds);
		m_screen->turnInside(turn.yaw, turn.pitch);
		m_screen->moveInside(isCtrlHeld() ? PlayerInput{} : readMove(m_held, m_settings.controls), seconds); // con Control, las letras son órdenes
	} else if (!m_screen->isInside() && !m_screen->isTyping() && !isAsking() && !isCtrlHeld()) {
		const auto between = [&](const char* less, const char* more) { return static_cast<double>(m_held.contains(more)) - static_cast<double>(m_held.contains(less)); };
		m_screen->handleView({between("Left", "Right"), between("Up", "Down")}, between("A", "D"), between("S", "W"), seconds);
	}
	saveCopy(false);
	updateSounds();
	updateTitle();
}

void EditorApp::updateSounds() {
	const Blueprint& blueprint = m_screen->blueprint();
	m_sounds.setTune(m_screen->tune(), blueprint.song, m_settings.musicStyle, blueprint.seed);
	Ambience ambience;
	ambience.noises = m_screen->noises();
	m_sounds.updateAmbience(ambience);
}

void EditorApp::updateTitle() {
	const std::string title = m_screen->blueprint().name + (m_screen->hasChanges() ? " *" : "") + " — " + kTitle;
	if (title != m_title) {
		m_title = title;
		SDL_SetWindowTitle(m_window, title.c_str());
	}
}

void EditorApp::draw() {
	m_frame = frameOf(m_window);
	if (m_frame.isEmpty()) {
		return;
	}
	const float scale = m_frame.scale();
	m_screen->place(static_cast<float>(m_frame.width) / scale);
	const Rect& rect = m_screen->viewRect();
	const auto toPixels = [&](float units) { return static_cast<int>(std::lround(units * scale)); };
	const Viewport view = {toPixels(rect.x), m_frame.band + m_frame.height - toPixels(rect.y + rect.h), toPixels(rect.w), toPixels(rect.h)};
	if (const Session* const walls = m_screen->shownWalls(); walls && (m_raisedRevision != m_screen->revision() || m_raisedWalls != walls)) {
		raiseWalls(m_renderer, *walls);
		m_raisedRevision = m_screen->revision();
		m_raisedWalls = walls;
	}
	Settings settings = m_settings;
	settings.view = m_habits.view;
	m_renderer.draw(m_screen->buildScene(m_time, settings), view, scale);

	glViewport(0, m_frame.band, m_frame.width, m_frame.height);
	m_canvas.begin(m_frame.width, m_frame.height);
	m_screen->draw(m_canvas, m_time);
	if (isAsking()) {
		const float middle = m_canvas.width() / 2;
		m_canvas.fillRect({0, 0, m_canvas.width(), Canvas::kHeight}, {0.02f, 0.025f, 0.045f, 0.75f});
		m_canvas.drawText(m_questionTitle, 40, middle, 170, palette::kText, Align::Center);
		m_canvas.drawTextIn({20, 226, m_canvas.width() - 40, 30}, m_questionDetail, 20, palette::kTextDim); // si no cabe, más pequeño
		m_question.placeRows(middle, 270, 360);
		m_question.drawRows(m_canvas);
	}
}

std::string EditorApp::describe() const {
	std::string text = "archivo=" + nameOf(m_screen->path()) + " dentro=" + std::to_string(m_screen->isInside());
	if (isAsking()) {
		text += " pregunta=" + m_questionTitle + "|" + m_questionDetail + "|" + m_question.items()[m_question.selected()].label;
	}
	return text + m_screen->describe();
}

} // namespace meshmaze
