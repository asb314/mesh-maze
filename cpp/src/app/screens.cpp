// Los menús de App: qué opciones tiene cada pantalla y cómo se dibuja.
#include "app/app.h"

#include "app/hud.h"
#include "app/palette.h"
#include "core/blueprint_text.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr const char* kMaterialNames[] = {"Lisa", "Ladrillo", "Piedra", "Metal", "Madera", "Azulejo", "Por zonas"};
static_assert(std::size(kMaterialNames) == kMaterialCount);
constexpr const char* kViewNames[] = {"Malla", "Sólida", "DOOM"};
// Nombre de cada dificultad y qué trae.
constexpr std::pair<const char*, const char*> kDifficulties[] = {
	{"A mi gusto", "Cada vez sale uno distinto, con lo que elijas aquí"},
	{"Fácil", "Pequeño, para dar un paseo de un par de minutos"},
	{"Media", "Mediano, con un vigilante o una puerta"},
	{"Difícil", "Grande, con dos vigilantes o dos puertas"},
	{"Extrema", "Enorme, con tres vigilantes o tres puertas"},
};
static_assert(std::size(kDifficulties) == kDifficultyCount);
constexpr int kLevelColumns = 5;
constexpr int kOwnPerPage = 17; // además, tres casillas para crear uno, abrir la carpeta y pasar de página

std::string yesOrNo(bool value) {
	return value ? "Sí" : "No";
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
	text += size[1] == 1 ? " · 1 planta" : " · " + std::to_string(size[1]) + " plantas";
	text += blueprint.gravity ? " · con gravedad" : " · volando";
	if (const std::size_t guards = blueprint.guards.size(); guards > 0) {
		text += guards == 1 ? " · 1 vigilante" : " · " + std::to_string(guards) + " vigilantes";
	}
	const auto doors = std::count_if(blueprint.locks.begin(), blueprint.locks.end(), [](const LockPlan& lock) { return lock.hasDoor(); });
	if (doors > 0) {
		text += doors == 1 ? " · 1 puerta" : " · " + std::to_string(doors) + " puertas";
	}
	return text;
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
	if (screen == Screen::Title || screen == Screen::OwnLevels || screen == Screen::OwnLevel) {
		m_session.reset();
		showBackdrop();
	}
	m_isRemoving = false;
	m_menu.select(screen == Screen::Levels ? m_progress.nextLevel() : 0);
	buildMenu();
	m_isMouseAwake = false;
	m_restX = -1;
	// En la partida el ratón gira la cámara: se oculta y no se sale de la ventana.
	SDL_SetWindowRelativeMouseMode(m_window, !isMenuScreen());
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
		const int next = m_progress.nextLevel();
		const std::string first = m_progress.starTotal() == 0 ? "Jugar" : "Continuar: nivel " + std::to_string(next + 1);
		m_menu.setItems({
			{first, [this, next] { startLevel(next); }},
			{"Elegir nivel", open(Screen::Levels)},
			{"Laberinto al azar", open(Screen::FreeMaze)},
			{"Mis niveles", [this] {
				 m_library.refresh();
				 m_ownPage = 0;
				 openScreen(Screen::OwnLevels);
			 }},
			{"Opciones", openAndReturn(Screen::Options)},
			{"Cómo se juega", openAndReturn(Screen::Help)},
			{"Salir", [this] { m_isRunning = false; }},
		});
		break;
	}
	case Screen::Levels: {
		std::vector<MenuItem> items;
		for (int i = 0; i < static_cast<int>(campaignLevels().size()); ++i) {
			MenuItem item{campaignLevels()[i].name, [this, i] { startLevel(i); }};
			item.enabled = m_progress.isUnlocked(i);
			items.push_back(item);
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
	case Screen::Help:
		m_menu.setItems({{"Volver", [this] { goBack(); }}});
		break;
	case Screen::FreeMaze:
		buildFreeMazeMenu();
		break;
	case Screen::Options:
		buildOptionsMenu();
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

// Opciones y Ayuda se abren desde dos sitios, y al cerrarlas se vuelve al que era.
void App::openAside(Screen screen) {
	m_optionsFrom = m_screen;
	openScreen(screen);
}

void App::buildPausedMenu() {
	std::vector<MenuItem> items = {
		{"Seguir", [this] { openScreen(Screen::Playing); }},
		{"Empezar de nuevo", [this] { restartSession(); }},
	};
	if (m_origin == Origin::Test) {
		items.push_back({"Volver al editor", [this] { openScreen(Screen::Editor); }});
		m_menu.setItems(items);
		return;
	}
	if (m_origin == Origin::Random) {
		items.push_back({m_isMazeSaved ? "Guardado en «Mis niveles»" : "Guardar en «Mis niveles»", [this] { saveMaze(); }});
	}
	items.push_back({"Opciones", [this] { openAside(Screen::Options); }});
	items.push_back({"Cómo se juega", [this] { openAside(Screen::Help); }});
	items.push_back({"Menú principal", [this] { openScreen(Screen::Title); }});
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
	m_menu.setItems({
		{"Volumen", {}, std::to_string(settings.volume), apply([](Settings& s, int step) {
			 s.volume = std::clamp(s.volume + step, 0, 10);
		 })},
		{"Música", {}, settings.music == 0 ? "No" : std::to_string(settings.music), apply([](Settings& s, int step) {
			 s.music = std::clamp(s.music + step, 0, 10);
		 })},
		{"Velocidad al mirar", {}, std::to_string(settings.mouseSpeed), apply([](Settings& s, int step) {
			 s.mouseSpeed = std::clamp(s.mouseSpeed + step, 1, 10);
		 })},
		{"Arriba y abajo al revés", {}, yesOrNo(settings.invertMouse), apply([](Settings& s, int) {
			 s.invertMouse = !s.invertMouse;
		 })},
		{"Vista", {}, kViewNames[static_cast<int>(settings.view)], apply([](Settings& s, int step) {
			 s.view = cycle(s.view, step, kWallViewCount);
		 })},
		{"Teclas encendidas", {}, yesOrNo(settings.keyLights), apply([](Settings& s, int) {
			 s.keyLights = !s.keyLights;
		 })},
		{"Pantalla completa", {}, yesOrNo(settings.fullscreen), apply([](Settings& s, int) {
			 s.fullscreen = !s.fullscreen;
		 })},
		{"Volver", [this] { goBack(); }},
	});
}

void App::buildFreeMazeMenu() {
	const Level& level = m_progress.freeMaze;
	const auto apply = [this](auto change) {
		return [this, change](int step) {
			change(m_progress.freeMaze, step);
			buildMenu();
		};
	};
	std::vector<MenuItem> items = {
		{"Empezar", [this] { startFreeMaze(); }},
		{"Dificultad", {}, kDifficulties[static_cast<int>(m_progress.difficulty)].first, [this](int step) {
			 m_progress.difficulty = cycle(m_progress.difficulty, step, kDifficultyCount);
			 buildMenu();
		 }},
	};
	const std::vector<MenuItem> details = {
		{"Tamaño", {}, std::to_string(level.size), apply([](Level& l, int step) {
			 l.size = std::clamp(l.size + step, 3, 12);
		 })},
		{"Gravedad", {}, yesOrNo(level.gravity), apply([](Level& l, int) { l.gravity = !l.gravity; })},
		{"Pasillos largos", {}, yesOrNo(level.longCorridors), apply([](Level& l, int) {
			 l.longCorridors = !l.longCorridors;
		 })},
		{"Pared", {}, kMaterialNames[static_cast<int>(level.material)], apply([](Level& l, int step) {
			 l.material = cycle(l.material, step, kMaterialCount);
		 })},
		{"Vigilantes", {}, std::to_string(level.guards), apply([](Level& l, int step) {
			 l.guards = std::clamp(l.guards + step, 0, kMaxGuards);
		 })},
		{"Puertas", {}, std::to_string(level.doors), apply([](Level& l, int step) {
			 l.doors = std::clamp(l.doors + step, 0, kMaxDoors);
		 })},
	};
	if (m_progress.difficulty == Difficulty::Custom) {
		items.insert(items.end(), details.begin(), details.end());
	}
	items.push_back({"Volver", [this] { goBack(); }});
	m_menu.setItems(items);
}

void App::buildWonMenu() {
	std::vector<MenuItem> items;
	if (m_origin == Origin::Test) {
		items.push_back({"Volver al editor", [this] { openScreen(Screen::Editor); }});
	} else if (m_origin == Origin::Random) {
		items.push_back({"Otro laberinto", [this] { startFreeMaze(); }});
	} else if (m_origin == Origin::Campaign && m_levelIndex + 1 < static_cast<int>(campaignLevels().size())) {
		items.push_back({"Siguiente nivel", [this] { startLevel(m_levelIndex + 1); }});
	}
	items.push_back({"Repetir", [this] { restartSession(); }});
	items.push_back({"Ver el recorrido", [this] { openScreen(Screen::Review); }});
	if (m_origin == Origin::Random) {
		items.push_back({m_isMazeSaved ? "Guardado en «Mis niveles»" : "Guardar en «Mis niveles»", [this] { saveMaze(); }});
	} else if (m_origin == Origin::Own) {
		items.push_back({"Mis niveles", [this] { openScreen(Screen::OwnLevels); }});
	}
	if (m_origin != Origin::Test) {
		items.push_back({"Menú principal", [this] { openScreen(Screen::Title); }});
	}
	m_menu.setItems(items);
}

// ---------------------------------------------------------------------------------------------
// Mis niveles
// ---------------------------------------------------------------------------------------------

void App::buildOwnLevelsMenu() {
	const int count = static_cast<int>(m_library.files().size());
	const int pages = std::max(1, (count + kOwnPerPage - 1) / kOwnPerPage);
	m_ownPage %= pages; // de la última se vuelve a la primera
	std::vector<MenuItem> items = {{"Nuevo nivel", [this] { createLevel(); }}};
	for (int i = m_ownPage * kOwnPerPage; i < std::min(count, (m_ownPage + 1) * kOwnPerPage); ++i) {
		const std::string path = m_library.files()[i].path;
		items.push_back({path, [this, path] { openOwnLevel(path); }});
	}
	items.push_back({"Abrir la carpeta", [this] { m_library.openFolder(); }});
	if (pages > 1) {
		items.push_back({"Más niveles", [this] {
							 ++m_ownPage;
							 openScreen(Screen::OwnLevels);
						 }});
	}
	m_menu.setItems(items, kLevelColumns);
}

void App::openOwnLevel(const std::string& path) {
	m_ownPath = path;
	openScreen(Screen::OwnLevel);
}

void App::buildOwnLevelMenu() {
	const LevelFile* file = m_library.find(m_ownPath);
	std::vector<MenuItem> items;
	if (file && file->isPlayable()) {
		items.push_back({"Jugar", [this] { startOwnLevel(); }});
	}
	if (file && file->isReadable) {
		items.push_back({"Editar", [this] { openEditor(m_library.find(m_ownPath)->blueprint, m_ownPath); }});
		items.push_back({"Duplicar", [this] {
							 Blueprint copy = m_library.find(m_ownPath)->blueprint;
							 copy.name += " (copia)";
							 const std::string path = m_library.save(copy);
							 openOwnLevel(path.empty() ? m_ownPath : path);
						 }});
	}
	items.push_back({m_isRemoving ? "Pulsa otra vez para borrarlo" : "Borrar", [this] {
						 if (!m_isRemoving) {
							 m_isRemoving = true;
							 buildMenu();
							 return;
						 }
						 m_library.remove(m_ownPath);
						 openScreen(Screen::OwnLevels);
					 }});
	items.push_back({"Volver", [this] { goBack(); }});
	m_menu.setItems(items);
}

void App::createLevel() {
	Blueprint blueprint = createEmptyBlueprint({8, 1, 8});
	blueprint.name = "Nivel nuevo";
	blueprint.seed = std::to_string(SDL_rand(1'000'000)); // cada nivel, con sus grietas y lámparas
	openEditor(blueprint, "");
}

void App::buildEditorExitMenu() {
	m_menu.setItems({
		{"Guardar y salir", [this] {
			 if (saveEditor()) {
				 closeEditor();
			 } else {
				 goBack();
			 }
		 }},
		{"Salir sin guardar", [this] { closeEditor(); }},
		{"Seguir editando", [this] { goBack(); }},
	});
}

// Guarda como nivel propio el laberinto al azar que se está jugando.
void App::saveMaze() {
	if (m_isMazeSaved) {
		return;
	}
	Blueprint blueprint = m_session->blueprint();
	blueprint.name = "Laberinto " + blueprint.seed;
	m_isMazeSaved = !m_library.save(blueprint).empty();
	buildMenu();
}

// Detrás de los menús gira un laberinto: el del nivel propio que se mira o, si no, uno cualquiera.
void App::showBackdrop() {
	const LevelFile* file = m_screen == Screen::OwnLevel ? m_library.find(m_ownPath) : nullptr;
	if (file && file->isReadable) {
		m_backdrop = std::make_unique<Session>(file->blueprint);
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
	const float shade = m_screen == Screen::OwnLevel ? 0 : m_screen == Screen::Title ? 0.5f : 0.75f;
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
		drawWon();
		break;
	case Screen::OwnLevels:
		drawOwnLevels();
		break;
	case Screen::OwnLevel:
		drawOwnLevel();
		break;
	case Screen::EditorExit:
		m_canvas.drawText("Hay cambios sin guardar", 40, middle, 170, palette::kText, Align::Center);
		m_menu.placeRows(middle, 270, 360);
		m_menu.drawRows(m_canvas);
		break;
	case Screen::Paused:
		m_canvas.drawText("Pausa", 48, middle, 120, palette::kText, Align::Center);
		m_menu.placeRows(middle, 210, 360);
		m_menu.drawRows(m_canvas);
		break;
	case Screen::Options:
		m_canvas.drawText("Opciones", 44, middle, 80, palette::kText, Align::Center);
		m_menu.placeRows(middle, 170, 560);
		m_menu.drawRows(m_canvas);
		break;
	case Screen::FreeMaze:
		m_canvas.drawText("Laberinto al azar", 44, middle, 70, palette::kText, Align::Center);
		m_canvas.drawText(kDifficulties[static_cast<int>(m_progress.difficulty)].second, 19, middle, 130, palette::kTextDim, Align::Center);
		m_menu.placeRows(middle, 176, 560);
		m_menu.drawRows(m_canvas);
		break;
	default:
		break;
	}
}

void App::drawTitle() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText("MESH MAZE", 84, middle, 44, palette::kText, Align::Center);
	m_canvas.drawText("Un laberinto en las tres dimensiones", 22, middle, 152, palette::kTextDim, Align::Center);
	m_menu.placeRows(middle, 214, 360);
	m_menu.drawRows(m_canvas);
	const int total = static_cast<int>(campaignLevels().size()) * 3;
	const std::string stars = "★ " + std::to_string(m_progress.starTotal()) + " / " + std::to_string(total);
	m_canvas.drawText(stars, 24, middle, 622, palette::kGold, Align::Center);
}

void App::drawLevels() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText("Elegir nivel", 44, middle, 40, palette::kText, Align::Center);
	m_menu.placeCards(middle, 122, 178, 112);
	for (int i = 0; i < static_cast<int>(m_menu.items().size()); ++i) {
		const MenuItem& item = m_menu.items()[i];
		const Rect& rect = item.rect;
		const LevelRecord record = m_progress.recordOf(campaignLevels()[i].id);
		const float cardMiddle = rect.x + rect.w / 2;
		m_canvas.fillRect(rect, i == m_menu.selected() ? palette::kButtonSelected : palette::kButton, 12);
		const Rgba& color = item.enabled ? palette::kText : palette::kTextOff;
		m_canvas.drawText(std::to_string(i + 1), 24, cardMiddle, rect.y + 3, color, Align::Center);
		m_canvas.drawText(item.label, 18, cardMiddle, rect.y + 34, color, Align::Center);
		if (!item.enabled) {
			m_canvas.drawText("Cerrado", 15, cardMiddle, rect.y + 70, palette::kTextOff, Align::Center);
			continue;
		}
		drawStars(m_canvas, record.stars, 20, cardMiddle, rect.y + 56);
		const std::string best = record.bestSeconds > 0 ? formatTime(record.bestSeconds, true) : "Sin terminar";
		m_canvas.drawText(best, 14, cardMiddle, rect.y + 86, palette::kTextDim, Align::Center);
	}
	const char* footer = m_usesGamepad ? "{elegir}: jugar · {volver}: volver" : "Flechas e Intro, o ratón · {volver}: volver";
	m_canvas.drawText(nameControls(footer), 17, middle, 630, palette::kTextDim, Align::Center);
}

void App::drawOwnLevels() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText("Mis niveles", 44, middle, 40, palette::kText, Align::Center);
	m_menu.placeCards(middle, 122, 178, 112);
	for (int i = 0; i < static_cast<int>(m_menu.items().size()); ++i) {
		const MenuItem& item = m_menu.items()[i];
		const Rect& rect = item.rect;
		const float cardMiddle = rect.x + rect.w / 2;
		m_canvas.fillRect(rect, i == m_menu.selected() ? palette::kButtonSelected : palette::kButton, 12);
		const LevelFile* file = m_library.find(item.label);
		if (!file) {
			m_canvas.drawTextIn(rect, item.label, 18, palette::kTextDim); // no es un nivel: es un botón
			continue;
		}
		const std::string name = m_canvas.shorten(file->blueprint.name, 18, rect.w - 20);
		m_canvas.drawText(name, 18, cardMiddle, rect.y + 10, palette::kText, Align::Center);
		if (!file->isPlayable()) {
			m_canvas.drawText(file->isReadable ? "Sin acabar" : "No se entiende", 15, cardMiddle, rect.y + 56, palette::kRed, Align::Center);
			continue;
		}
		const LevelRecord record = m_progress.recordOf(file->id);
		drawStars(m_canvas, record.stars, 20, cardMiddle, rect.y + 44);
		const std::string best = record.bestSeconds > 0 ? formatTime(record.bestSeconds, true) : "Sin terminar";
		m_canvas.drawText(best, 14, cardMiddle, rect.y + 82, palette::kTextDim, Align::Center);
	}
	const char* text = "Cada nivel es un fichero de texto: para compartir uno, copia su fichero a esta carpeta";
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
		const std::string best = record.bestSeconds > 0 ? "Mejor tiempo: " + formatTime(record.bestSeconds, true) : "Sin terminar";
		m_canvas.drawText(best, 17, middle, 226, palette::kTextDim, Align::Center);
	} else {
		m_canvas.drawText(m_canvas.shorten(file->error, 19, width), 19, middle, 192, palette::kRed, Align::Center);
	}
	m_menu.placeRows(m_canvas.width() * 0.27f, 290, 360);
	m_menu.drawRows(m_canvas);
}

void App::drawHelp() {
	const float middle = m_canvas.width() / 2;
	m_canvas.drawText("Cómo se juega", 40, middle, 34, palette::kText, Align::Center);
	m_canvas.drawText("Encuentra la celda dorada. Los cristales y el tiempo dan más estrellas.", 19, middle, 92, palette::kTextDim, Align::Center);
	const std::pair<const char*, const char*> lines[] = {
		{m_usesGamepad ? "Palanca izquierda" : "W A S D", "Moverse hacia donde miras"},
		{"{subir} · {bajar}", "Subir y bajar. Con gravedad: escalera, o saltar"},
		{m_usesGamepad ? "Palanca derecha" : "Ratón o flechas", "Mirar"},
		{"{vista}", "Ver las paredes en malla, sólidas o al estilo DOOM"},
		{"{mapa}", "Mapa de lo que has explorado. El tiempo sigue corriendo"},
		{"{pista}", "Pista: enseña por dónde seguir 8 segundos y suma 15 al reloj"},
		{"{pausa}", "Pausa"},
		{"F11", "Pantalla completa"},
	};
	float y = 142;
	for (const auto& [key, meaning] : lines) {
		m_canvas.drawText(nameControls(key), 20, middle - 190, y, palette::kGold, Align::Right);
		m_canvas.drawText(meaning, 20, middle - 160, y, palette::kText);
		y += 38;
	}
	m_canvas.drawText("Abajo se enciende por dónde hay paso: en blanco si no lo has cruzado y en verde si sí.", 18, middle, y + 14, palette::kTextDim, Align::Center);
	m_canvas.drawText("Con gravedad, si pisas una trampilla te caes a la planta de abajo. No duele.", 18, middle, y + 44, palette::kTextDim, Align::Center);
	m_canvas.drawText("Los vigilantes te siguen si te ven en línea recta. Si te tocan, vuelves al principio.", 18, middle, y + 74, palette::kTextDim, Align::Center);
	m_canvas.drawText("Cada puerta se abre con la llave de su color, que está siempre antes de ella.", 18, middle, y + 104, palette::kTextDim, Align::Center);
	m_menu.placeRows(middle, 620, 240);
	m_menu.drawRows(m_canvas);
}

void App::drawWon() {
	const float middle = m_canvas.width() / 2;
	const auto elapsed = static_cast<float>(m_screenTime);
	const Session& session = *m_session;

	const Rect card = {middle - 290, 60, 580, 600};
	m_canvas.fillRect({card.x - 3, card.y - 3, card.w + 6, card.h + 6}, palette::kGold, 19);
	m_canvas.fillRect(card, palette::kDark, 16);
	m_canvas.drawText("¡Has llegado a la salida!", 38, middle, 78, palette::kGold, Align::Center);
	std::string title = sessionTitle();
	if (const int times = session.timesCaught(); times > 0) {
		title += times == 1 ? " · te han atrapado 1 vez" : " · te han atrapado " + std::to_string(times) + " veces";
	}
	m_canvas.drawText(m_canvas.shorten(title, 18, card.w - 40), 18, middle, 132, palette::kTextDim, Align::Center);

	// Las tres estrellas, una debajo de otra con su motivo. Aparecen de una en una.
	struct Goal {
		Star star;
		std::string text;
	};
	const std::string crystals = std::to_string(session.takenCount()) + " de " + std::to_string(session.crystals().size());
	const Goal goals[] = {
		{StarExit, "Llegar a la salida"},
		{StarCrystals, "Todos los cristales: " + crystals},
		{StarTime, "Antes de " + formatTime(session.targetSeconds()) + " · " + formatTime(session.seconds(), true)},
	};
	float y = 172;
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
		y += 50;
		delay += 0.25f;
	}
	if (m_isRecord) {
		m_canvas.drawText("¡Tu mejor tiempo!", 21, middle, y + 4, palette::kGreen, Align::Center);
	}

	m_menu.placeRows(middle, 384, 360);
	m_menu.drawRows(m_canvas);

	// Destello dorado al llegar, que se apaga en un segundo.
	const float flash = std::max(0.0f, 1 - elapsed / 0.9f);
	if (flash > 0) {
		m_canvas.fillRect({0, 0, m_canvas.width(), Canvas::kHeight}, {1.0f, 0.84f, 0.43f, 0.9f * flash * flash});
	}
}

} // namespace meshmaze
