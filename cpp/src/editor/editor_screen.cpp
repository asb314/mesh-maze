#include "editor/editor_screen.h"

#include "core/language.h"
#include "core/letters.h"
#include "core/lock.h"
#include "core/teleport.h"
#include "editor/help_sheet.h"
#include "editor/tool_options.h"
#include "view/icons.h"
#include "view/palette.h"
#include "view/scene_builder.h"
#include "view/sign_board.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr float kMargin = 12;
constexpr float kGap = 4;
constexpr float kRow = 30;
constexpr float kToolWidth = 172; // las herramientas
constexpr float kToolRow = 18;
constexpr float kToolGap = 2;
constexpr float kSmallRow = 23; // en las listas más largas
constexpr float kTriggerRow = 19; // los disparadores, con sus dos listas
constexpr float kSmallGap = 2;
constexpr float kLineRow = 18; // un texto de varias líneas
constexpr float kLineSize = 15;
constexpr float kTop = 54;		// donde acaba la barra de arriba
constexpr float kBottom = 664; // y donde empieza la de abajo
constexpr double kNoticeSeconds = 4;
constexpr double kNoiseSeconds = 5; // lo que se oye un sonido al elegirlo
constexpr double kInsidePace = 2; // dentro del nivel se vuela más deprisa que jugando
constexpr double kTurnSpeed = 0.008; // radianes por unidad arrastrada
constexpr float kPickReach = 18;	 // lo lejos que se puede pinchar del punto de una celda, en 3D
constexpr double kEdgeReach = 0.28; // más cerca del borde que esto, se señala el lado y no la celda, como en el plano
constexpr double kClickZoom = 0.6;	 // lo que se acerca el 3D con cada clic
constexpr std::size_t kNameLimit = 60; // en bytes
constexpr std::size_t kTipLimit = 110;

// El dibujo de una opción que va en fila: su color o, si no basta con él, lo que es.
void drawOption(Canvas& canvas, const Rect& rect, Tool tool, const ToolOption& option) {
	const auto isLight = [&](LightOption light) { return tool == Tool::Light && option.value == static_cast<int>(light); };
	if (tool == Tool::Material) {
		drawCeilingMark(canvas, rect, static_cast<CeilingShape>(option.value - kFirstCeiling), East, option.color);
	} else if (isLight(LightOption::LooseLamp) || isLight(LightOption::LooseSconce)) {
		for (int part = 0; part < 3; ++part) { // una floja, a trozos
			canvas.fillRect({rect.x + static_cast<float>(part) * rect.w * 0.37f, rect.y, rect.w * 0.26f, rect.h}, option.color, 1);
		}
	} else {
		canvas.fillRect(rect, option.color, tool == Tool::Light ? 5 : 4);
	}
}

} // namespace

EditorScreen::EditorScreen(const Blueprint& blueprint, const std::string& path, const std::optional<Blueprint>& copiedBlock) : m_editor(blueprint), m_path(path) {
	m_editor.setCopiedBlock(copiedBlock);
	m_floor = blueprint.layout.cellOf(blueprint.layout.start)[1];
	m_camera.place(blueprint.layout.size, 0, 1);
	m_camera.reset();
	refresh();
}

// Sin los techos que bajan ni los que tienen forma: desde arriba taparían lo que hay debajo.
Blueprint withoutCeilings(const Blueprint& plan) {
	Blueprint open = plan;
	open.props = propsOf(plan); // lo que se coloca solo, donde iba a estar
	open.characters = charactersOf(plan);
	std::fill(open.lows.begin(), open.lows.end(), false);
	std::fill(open.ceilings.begin(), open.ceilings.end(), CeilingShape::Flat);
	open.layout.drops.clear();
	return open;
}

// Lo que se dibuja de un plano además de lo que lleva escrito: su luz, lo que se pone solo y adónde se llega.
void EditorScreen::fillMarks(PlanView::Marks& marks, const Blueprint& plan) const {
	Maze open = plan.layout; // contando con los secretos
	openTeleports(open, plan);
	const std::vector<int> steps = stepsFrom(open, open.start);
	marks.props = propsOf(plan);
	marks.lights = lightsOf(plan);
	marks.characters = charactersOf(plan);
	marks.reachable.resize(steps.size());
	std::transform(steps.begin(), steps.end(), marks.reachable.begin(), [](int count) { return count < kUnreachable; });
}

// Rehace lo que depende del plano, si ha cambiado.
void EditorScreen::refresh() {
	const Blueprint& plan = blueprint();
	if (m_revision != m_editor.revision()) {
		m_revision = m_editor.revision();
		m_preview = std::make_unique<Session>(plan);
		m_preview->gatherGuards();
		m_problems = checkBlueprint(plan);
		m_problem = 0;
		m_found = -1;
		m_contents = listContents(plan);
		const bool isPlayable = m_problems.empty() || !m_problems[0].isSerious;
		m_wayOut = isPlayable ? m_preview->wayOut() : std::vector<int>{};
		m_floor = std::clamp(m_floor, 0, plan.layout.size[1] - 1);
		for (int axis = 0; axis < 3; ++axis) { // al deshacer pueden cambiar las medidas
			m_eye[axis] = std::clamp(m_eye[axis], 0.1, plan.layout.size[axis] - 0.1);
		}
		if (m_marks.hover.cell >= plan.layout.cellCount()) {
			m_marks.hover = {};
		}
		fillMarks(m_marks, plan);
		m_model.reset();
	}
	if (m_camera.isModel() && !m_model) {
		m_model = std::make_unique<Session>(withoutCeilings(plan));
		m_model->gatherGuards();
	}

	m_marks.wayOut = m_isWayShown ? m_wayOut : std::vector<int>{};
	m_marks.hoverColor = m_editor.tool == Tool::Lock ? palette::lockRgba(m_editor.lock) : palette::kText;
	m_marks.selection = isPlacingBlock() ? m_editor.pasteArea(m_marks.hover.cell) : m_editor.isPasting() ? std::nullopt : m_editor.tool == Tool::Corner ? m_editor.roundArea() : m_editor.tool == Tool::Passage ? m_editor.roomArea() : m_editor.selection();
	if (!m_marks.selection && m_found >= 0) {
		m_marks.selection = areaBetween(plan.layout.cellOf(m_found), plan.layout.cellOf(m_found));
	}
	m_marks.areCornersShown = m_editor.tool == Tool::Corner;
	m_marks.corner = m_marks.areCornersShown && m_marks.hover.cell >= 0 && m_editor.corner == CornerOption::Move ? std::optional(m_editor.cornerNear(m_marks.hover.point)) : std::nullopt;
	m_marks.guide = m_editor.guide();
	m_marks.arePropsBright = m_editor.tool == Tool::Prop;
	m_marks.areLampsBright = m_editor.tool == Tool::Light;
	m_marks.areCharactersBright = m_editor.tool == Tool::Guard;
	m_marks.areSignsBright = m_editor.tool == Tool::Sign;
	m_marks.areTriggersBright = m_editor.tool == Tool::Trigger;
	m_marks.triggerCell = m_editor.tool == Tool::Trigger ? m_editor.triggerCell : -1;
	m_marks.triggerColor = palette::kEffects[static_cast<int>(m_editor.effect)];
	m_marks.reached = m_editor.tool == Tool::Trigger ? listReached() : std::vector<int>{};
	m_marks.sounds = m_editor.tool == Tool::Sound ? std::optional(m_editor.sound) : std::nullopt;
	m_marks.heard.clear();
	if (m_marks.sounds == SoundOption::Source && m_marks.hover.cell >= 0) { // hasta dónde se oye el que hay ahí o, si no hay, el que se pondría
		const SoundPlan* const found = findSound(m_marks.hover.cell);
		const int range = found ? found->range : m_editor.reach;
		const std::vector<int> steps = stepsFrom(m_preview->layout(), m_marks.hover.cell);
		m_marks.heard.resize(steps.size());
		std::transform(steps.begin(), steps.end(), m_marks.heard.begin(), [&](int count) { return count < range; });
	}

	// Por dónde anda el vigilante elegido, solo con su herramienta.
	const bool isGuardShown = m_editor.tool == Tool::Guard && !m_editor.character && m_editor.guard() < static_cast<int>(plan.guards.size());
	m_marks.guard = isGuardShown ? m_editor.guard() : -1;
	m_marks.route.clear();
	m_marks.zone.clear();
	if (!isGuardShown) {
		return;
	}
	const GuardPlan& guard = plan.guards[m_marks.guard];
	if (guard.patrol == Patrol::Random) {
		m_marks.zone = patrolZone(plan, guard);
	} else if (guard.patrol == Patrol::Route) {
		std::vector<int> stops = guard.route;
		stops.push_back(guard.cell); // y vuelta a empezar
		m_marks.route = {guard.cell};
		for (const int stop : stops) {
			const std::vector<int> path = findPath(m_preview->layout(), m_marks.route.back(), stop);
			if (!path.empty()) {
				m_marks.route.insert(m_marks.route.end(), path.begin() + 1, path.end());
			}
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Colocar las piezas
// ---------------------------------------------------------------------------------------------

void EditorScreen::addButton(const Rect& rect, const std::string& label, std::function<void()> press, bool isOn, bool isEnabled) {
	m_buttons.push_back({rect, label, std::move(press), isOn, isEnabled});
}

void EditorScreen::place(float width) {
	refresh();
	m_width = width;
	m_buttons.clear();
	m_labels.clear();
	m_iconName = {};
	const Maze& maze = blueprint().layout;
	if (m_isInside) {
		m_preview->placeAt(m_eye, m_insideLook, m_hasLight); // se rehace con cada cambio, y empieza en el inicio
		m_marks.hover = spotInside(false);
		m_floor = maze.cellOf(cellInside())[1];
		m_view = {0, 0, width, Canvas::kHeight};
		placeTools();
		return;
	}

	// Arriba: las órdenes de los ficheros, el nombre y las demás.
	float right = width - kMargin;
	const auto addCommand = [&](const char* label, float size, bool isEnabled, std::function<void()> press) {
		right -= size;
		addButton({right, 10, size, 34}, label, std::move(press), false, isEnabled);
		right -= kGap;
	};
	addCommand("?", 34, true, [this] { m_isHelpOpen = true; });
	m_buttons.back().help = tr("Help: how to make a level, step by step · F1");
	addCommand(tr("Test · F5"), 112, true, [this] { requestTest(false); });
	addCommand(tr("Fly · F7"), 104, true, [this] { requestFlight(); });
	addCommand(tr("Inside · F8"), 118, true, [this] { toggleInside(); });
	addCommand(tr("Redo"), 84, m_editor.canRedo(), [this] { showCell(m_editor.redo()); });
	addCommand(tr("Undo"), 92, m_editor.canUndo(), [this] { showCell(m_editor.undo()); });
	float left = kMargin;
	const auto addFileCommand = [&](const char* label, float size, bool isEnabled, Request request) {
		addButton({left, 10, size, 34}, label, [this, request] { m_request = request; }, false, isEnabled);
		left += size + kGap;
	};
	addFileCommand(tr("New"), 62, true, Request::New);
	addFileCommand(tr("Open"), 62, true, Request::Open);
	addFileCommand(hasChanges() || m_path.empty() ? tr("Save") : tr("Saved"), 84, hasChanges() || m_path.empty(), Request::Save);
	m_nameRect = {left + 4, 10, std::min(right - left - 8, 460.0f), 34};

	placeTools();

	// En medio y a la derecha: el plano y el 3D, uno grande y otro pequeño.
	const float sideWidth = std::clamp(width * 0.24f, 232.0f, 340.0f);
	const float sideLeft = width - kMargin - sideWidth;
	const float floorsLeft = kMargin + kToolWidth + 14;
	const float viewHeight = blueprint().gravity ? 212.0f : 240.0f; // con gravedad hay un ajuste más, y el consejo no tiene que llegar a la línea de abajo
	const Rect small = {sideLeft, kTop, sideWidth, std::min(sideWidth * 0.8f, viewHeight)};
	const Rect large = {floorsLeft + 38, kTop, sideLeft - 14 - floorsLeft - 38, kBottom - kTop - 4};
	m_plan.place(m_isViewLarge ? small : large, maze);
	m_view = m_isViewLarge ? large : small;

	m_camera.place(maze.size, m_floor, m_view.w / m_view.h);
	placeViewButtons();

	// Las plantas, como los botones de un ascensor: la más alta, arriba.
	const float floorHeight = std::min(34.0f, (large.h - 24) / static_cast<float>(maze.size[1]) - kGap);
	float floorTop = large.y + large.h - static_cast<float>(maze.size[1]) * (floorHeight + kGap) + kGap;
	if (maze.size[1] > 1) {
		m_labels.push_back({{floorsLeft - 8, floorTop - 28, 60, 24}, tr("Floor")});
	}
	for (int floor = maze.size[1] - 1; floor >= 0 && maze.size[1] > 1; --floor) {
		addButton({floorsLeft, floorTop, 32, floorHeight}, std::to_string(floor + 1), [this, floor] { selectFloor(floor); }, floor == m_floor);
		floorTop += floorHeight + kGap;
	}
	m_listRect = {};
	m_listBar = {};
	m_tipRect = {};
	m_isListOpen ? placeList(sideLeft, small.y + small.h + 8, sideWidth) : placeSettings(sideLeft, small.y + small.h + 8, sideWidth);

	m_problemRect = {kMargin, kBottom + 26, width - 2 * kMargin, 26};
}

// Encima del 3D: desde dónde se mira y, abajo, cómo se dibuja y qué hace un clic.
void EditorScreen::placeViewButtons() {
	const float left = m_view.x + 4;
	float x = left;
	float y = m_view.y + 4;
	const float width = std::min(76.0f, (m_view.w - 8 - 4 * kToolGap) / 5);
	const auto addViewButton = [&](const char* label, LevelView view, const char* help) {
		addButton({x, y, width, kSmallRow}, label, [this, view] { m_camera.setView(view); }, m_camera.view() == view);
		m_buttons.back().help = help;
		x += width + kToolGap;
	};
	addViewButton("3D", LevelView::Free, tr("The whole level, from one side. The middle button turns it · Home"));
	addViewButton(tr("Top"), LevelView::Top, tr("From above, like a floor plan but with everything in it"));
	addViewButton(tr("Front"), LevelView::Front, tr("Cut along a row and seen from the south: all the floors at once, with their ladders and heights"));
	addViewButton(tr("Side"), LevelView::Side, tr("The same, cut along a column and seen from the east"));
	addButton({x, y, width, kSmallRow}, tr("First person"), [this] { toggleInside(); });
	m_buttons.back().help = tr("Walk inside the level, as when you play, and edit from there. F8 comes back");
	if (m_camera.isSection()) { // por dónde se corta
		y += kSmallRow + kToolGap;
		const int slice = m_camera.slice();
		const int count = blueprint().layout.size[m_camera.view() == LevelView::Front ? 2 : 0];
		addButton({left, y, 24, kSmallRow}, "−", [this] { m_camera.moveSlice(-1); }, false, slice > 0);
		addButton({left + 24 + kToolGap, y, 104, kSmallRow}, m_camera.view() == LevelView::Front ? tr("Row {}", slice + 1) : tr("Column {}", slice + 1), [] {});
		m_buttons.back().help = tr("Where the level is cut: the band on the plan. F on a cell of the plan takes it there");
		addButton({left + 128 + 2 * kToolGap, y, 24, kSmallRow}, "+", [this] { m_camera.moveSlice(1); }, false, slice < count - 1);
	}
	const float bottom = m_view.y + m_view.h - kSmallRow - 4;
	addButton({left, bottom, 118, kSmallRow}, tr("Click: zoom in"), [this] { m_zoomsOnClick = !m_zoomsOnClick; }, m_zoomsOnClick);
	m_buttons.back().isCheck = true;
	m_buttons.back().help = tr("In the 3D, a click gets closer to that point, the right button moves away and dragging turns. Nothing is edited");
	addButton({m_view.x + m_view.w - 104, bottom, 100, kSmallRow}, m_camera.isModel() ? tr("Lines · V") : tr("Model · V"), [this] { m_camera.setModel(!m_camera.isModel()); });
	m_buttons.back().help = tr("A model of the level, cut to see what is inside, or just its lines, with all its floors");
}

// A la izquierda: las herramientas y, debajo, las opciones de la elegida.
void EditorScreen::placeTools() {
	float y = kTop;
	for (int tool = 0; tool < kToolCount; ++tool) {
		if (m_isInside && (static_cast<Tool>(tool) == Tool::Block || static_cast<Tool>(tool) == Tool::Corner)) {
			continue; // dentro no se copia ni se pega, ni se mueven las esquinas: hace falta ver el plano
		}
		constexpr const char* kLetters[] = {"B", "N", "T", "E", "C"}; // las que van detrás de las del número
		static_assert(kNumberedToolCount + std::size(kLetters) == kToolCount);
		const std::string key = tool < kNumberedToolCount ? std::to_string((tool + 1) % 10) : kLetters[tool - kNumberedToolCount];
		addButton({kMargin, y, kToolWidth, kToolRow}, key + "  " + textOf(static_cast<Tool>(tool)).name, [this, tool] { selectTool(tool); }, static_cast<int>(m_editor.tool) == tool);
		y += kToolRow + kToolGap;
	}
	placeToolOptions(kMargin, y + 8, kToolWidth);
}

void EditorScreen::placeToolOptions(float x, float y, float width) {
	switch (m_editor.tool) {
	case Tool::Crystal:
		placeItemOptions(x, y, width);
		break;
	case Tool::Guard:
		placeGuardOptions(x, y, width);
		break;
	case Tool::Prop:
		placePropOptions(x, y, width);
		break;
	case Tool::Block:
		placeBlockOptions(x, y, width);
		break;
	case Tool::Sound:
		placeSoundOptions(x, y, width);
		break;
	case Tool::Trigger:
		placeTriggerOptions(x, y, width);
		break;
	case Tool::Passage:
		if (!m_isInside) { // dentro no se arrastra: cada clic abre una pared
			placeOptionList(x, y, width);
		}
		break;
	default:
		placeOptionList(x, y, width); // vacía si la herramienta no tiene opciones
		break;
	}
}

// Las opciones de la herramienta, en una lista. Las que se llaman igual van en una fila: el nombre y un botón pequeño por cada una.
void EditorScreen::placeOptionList(float x, float y, float width) {
	struct Look {
		float height = kRow;
		float gap = kGap;
		float name = 76;	 // en las filas, lo que ocupa el nombre
		float rise = 1;		 // lo que sube para quedar a la altura de los botones
		float rowGap = kGap; // y lo que se separan estos
		float inset = 2;	 // lo que se mete el dibujo hacia dentro
	};
	const Tool tool = m_editor.tool;
	Look look;
	if (tool == Tool::Hatch) { // las listas largas van más apretadas, para que quepan
		look = {kSmallRow - 6, kSmallGap, 112, 5, kSmallGap, 4};
	} else if (tool == Tool::Light) {
		look = {kSmallRow - 1, kSmallGap, 76, 2, kGap, 6};
	} else if (tool == Tool::Lock || tool == Tool::Material) {
		look = {kSmallRow, kSmallGap};
	}
	constexpr int kMostInRow = 3;
	const float size = (width - look.name - (kMostInRow - 1) * look.rowGap) / kMostInRow;
	const std::vector<ToolOption> options = optionsOf(tool);
	const int chosen = chosenOption(m_editor);
	std::size_t start = 0;
	if (tool == Tool::Material) { // las paredes son muchas: de dos en dos. Los techos, detrás
		start = std::size(kCellMaterials);
		const float half = (width - look.gap) / 2;
		for (std::size_t i = 0; i < start; ++i) {
			const Rect rect = {x + static_cast<float>(i % 2) * (half + look.gap), y + static_cast<float>(i / 2) * (look.height + look.gap), half, look.height};
			addButton(rect, options[i].name, [this, value = options[i].value] { chooseOption(m_editor, value); }, options[i].value == chosen);
			m_buttons.back().color = options[i].color;
		}
		y += static_cast<float>((start + 1) / 2) * (look.height + look.gap);
	}
	for (std::size_t first = start, next = start; first < options.size(); first = next) {
		while (next < options.size() && std::string_view(options[next].name) == options[first].name) {
			++next;
		}
		if (next - first > 1) {
			m_labels.push_back({{x + 6, y - look.rise, look.name, look.height}, options[first].name});
		}
		for (std::size_t i = first; i < next; ++i) {
			const ToolOption& option = options[i];
			const bool isAlone = next - first == 1;
			const float left = x + width - static_cast<float>(next - i) * (size + look.rowGap) + look.rowGap;
			const Rect rect = isAlone ? Rect{x, y, width, look.height} : Rect{left, y, size, look.height};
			addButton(rect, isAlone ? option.name : "", [this, value = option.value] { chooseOption(m_editor, value); }, option.value == chosen);
			m_buttons.back().keepsText = tool == Tool::Sign;
			if (isAlone) {
				m_buttons.back().color = option.color;
			} else {
				m_buttons.back().icon = [tool, option, inset = look.inset](Canvas& canvas, const Rect& place) {
					drawOption(canvas, {place.x + inset, place.y + inset, place.w - 2 * inset, place.h - 2 * inset}, tool, option);
				};
			}
		}
		y += look.height + look.gap;
	}
}

// Las cosas y las armas son muchas para una lista: van en una rejilla, con su dibujo.
void EditorScreen::placeItemOptions(float x, float y, float width) {
	constexpr int kColumns = 5;
	constexpr float kIconRow = 32;
	const float size = (width - (kColumns - 1) * kGap) / kColumns;
	const std::vector<ToolOption> options = optionsOf(Tool::Crystal);
	const int chosen = chosenOption(m_editor);
	for (int i = 0; i < static_cast<int>(options.size()); ++i) {
		const ToolOption& option = options[i];
		const Rect rect = {x + static_cast<float>(i % kColumns) * (size + kGap), y + static_cast<float>(i / kColumns) * (kIconRow + kGap), size, kIconRow};
		addButton(rect, option.name, [this, value = option.value] { chooseOption(m_editor, value); }, option.value == chosen);
		m_buttons.back().icon = [option](Canvas& canvas, const Rect& place) {
			if (option.value == kNoItem) {
				canvas.drawTextIn(place, "◆", 26, option.color);
			} else {
				drawItemIcon(canvas, place.x + (place.w - 30) / 2, place.y + place.h / 2, static_cast<ItemKind>(option.value), option.color);
			}
		};
	}
	y += static_cast<float>((static_cast<int>(options.size()) + kColumns - 1) / kColumns) * (kIconRow + kGap);
	m_iconName = {x, y, width, 24};
	y += 26;
	if (blueprint().idolCell() >= 0) {
		const std::string time = blueprint().escapeSeconds == 0 ? tr("automatic") : tr("{} s", blueprint().escapeSeconds);
		addButton({x, y + 4, width, kSmallRow}, tr("Escape") + (": " + time), [this] { m_editor.changeEscape(); }, false);
	}
}

void EditorScreen::placePropOptions(float x, float y, float width) {
	const bool isAutomatic = !blueprint().props;
	addButton({x, y, width, kSmallRow}, tr("Automatic"), [this, isAutomatic] { m_editor.setOwnProps(isAutomatic); }, isAutomatic);
	y += kSmallRow + 2 * kSmallGap;
	// Son muchos: van en tres grupos, y se ve el del que está elegido.
	const std::pair<const char*, PropKind> groups[] = {{tr("Basic"), PropKind::Barrel}, {tr("Outdoors"), PropKind::Tree}, {tr("Rooms"), PropKind::Bed}}; // y el primero de cada uno
	constexpr int kGroups = static_cast<int>(std::size(groups));
	const float third = (width - (kGroups - 1) * kSmallGap) / kGroups;
	int first = 0;
	int last = kPropKindCount - kLampKindCount;
	for (int i = 0; i < kGroups; ++i) {
		const PropKind start = groups[i].second;
		const PropKind end = i + 1 < kGroups ? groups[i + 1].second : PropKind::Lamp;
		const bool isMine = m_editor.prop >= start && m_editor.prop < end;
		if (isMine) {
			first = static_cast<int>(start);
			last = static_cast<int>(end);
		}
		addButton({x + static_cast<float>(i) * (third + kSmallGap), y, third, kSmallRow}, groups[i].first, [this, start, isMine] { m_editor.prop = isMine ? m_editor.prop : start; }, isMine);
	}
	y += kSmallRow + 2 * kSmallGap;
	const float half = (width - kSmallGap) / 2;
	for (int i = first; i < last; ++i) {
		const auto kind = static_cast<PropKind>(i);
		const int place = i - first;
		const Rect rect = {x + static_cast<float>(place % 2) * (half + kSmallGap), y + static_cast<float>(place / 2) * (kSmallRow + kSmallGap), half, kSmallRow};
		addButton(rect, nameProp(kind), [this, kind] { m_editor.prop = kind; }, m_editor.prop == kind);
		m_buttons.back().color = palette::kProps[i];
	}
}

void EditorScreen::placeBlockOptions(float x, float y, float width) {
	const auto addOrder = [&](const char* label, bool isEnabled, std::function<void()> press, bool isOn = false) {
		addButton({x, y, width, kRow}, label, std::move(press), isOn, isEnabled);
		y += kRow + kGap;
	};
	const bool hasSelection = m_editor.selection().has_value();
	const bool hasCopy = m_editor.copiedBlock().has_value();
	addOrder(tr("Copy · Ctrl+C"), hasSelection, [this] { copySelection(false); });
	addOrder(tr("Cut · Ctrl+X"), hasSelection, [this] { copySelection(true); });
	addOrder(tr("Empty the piece · Del"), hasSelection, [this] { m_editor.wipeSelection(); });
	y += 10;
	addOrder(tr("Paste · Ctrl+V"), hasCopy, [this] { m_editor.isPasting() ? m_editor.stopPasting() : m_editor.startPasting(); }, m_editor.isPasting());
	addOrder(tr("Turn · R"), m_editor.isPasting(), [this] { m_editor.turnCopy(); });
	addOrder(tr("Mirror · M"), m_editor.isPasting(), [this] { m_editor.mirrorCopy(); });
}

// Cómo se llama cada cosa de un vigilante, tal como es: lo suyo o lo que se le ha cambiado.
std::string EditorScreen::nameWits(const GuardPlan& guard) const {
	return blueprint().isClever(guard.traits.wits) ? tr("Clever") : tr("Not clever");
}

std::string EditorScreen::nameEyes(const GuardPlan& guard) const {
	const char* names[] = {"", tr("Normal eyes"), tr("Flashlight"), tr("Night vision")};
	static_assert(std::size(names) == kEyesCount);
	return names[static_cast<int>(eyesOf(guard.kind, guard.traits.eyes))];
}

std::string EditorScreen::nameToughness(const GuardPlan& guard) const {
	return tr("{} hits", healthOf(guard.kind, guard.traits.toughness));
}

std::string EditorScreen::namePace(const GuardPlan& guard) const {
	const char* names[] = {tr("Normal speed"), tr("Slow"), tr("Fast")};
	static_assert(std::size(names) == kPaceCount);
	return names[static_cast<int>(guard.traits.pace)];
}

const char* EditorScreen::namePresence(const GuardPlan& guard) {
	const char* names[] = {tr("In every difficulty"), tr("From Normal up"), tr("Only in Nightmare")};
	static_assert(std::size(names) == kPresenceCount);
	return names[static_cast<int>(guard.presence)];
}

// Cuatro botones, de dos en dos, y otro debajo: cada clic pasa a lo siguiente. Encendidos, los que no son como los de su clase.
void EditorScreen::placeGuardTraits(const GuardPlan& guard, float x, float y, float width) {
	const float half = (width - kSmallGap) / 2;
	int count = 0;
	const auto addTrait = [&](const std::string& label, const char* help, bool isOwn, const GuardTraits& next) {
		const Rect rect = {x + static_cast<float>(count % 2) * (half + kSmallGap), y + static_cast<float>(count / 2) * (kSmallRow + kSmallGap), half, kSmallRow};
		addButton(rect, label, [this, next] { m_editor.setGuardTraits(next); }, isOwn);
		m_buttons.back().help = help;
		++count;
	};
	const auto nextOf = [](auto value, int kinds) { return static_cast<decltype(value)>((static_cast<int>(value) + 1) % kinds); };
	const GuardTraits& traits = guard.traits;

	GuardTraits next = traits;
	next.wits = traits.wits != Wits::Usual ? Wits::Usual : blueprint().cleverGuards ? Wits::Simple : Wits::Clever;
	addTrait(nameWits(guard), tr("A clever guard calls the others when it finds you, and looks around if it loses you. Unless you change it, as the level says"), traits.wits != Wits::Usual, next);
	next = traits;
	next.eyes = nextOf(eyesOf(guard.kind, traits.eyes), kEyesCount);
	next.eyes = next.eyes == Eyes::Usual ? Eyes::Plain : next.eyes;
	next.eyes = next.eyes == eyesOf(guard.kind) ? Eyes::Usual : next.eyes;
	addTrait(nameEyes(guard), tr("In the dark: with normal eyes it gropes its way and only sees you up close; with a flashlight, it sees what it lights up; with night vision, everything"), traits.eyes != Eyes::Usual, next);
	next = traits;
	next.toughness = nextOf(traits.toughness, kToughnessCount);
	addTrait(nameToughness(guard), tr("The hits it takes: the usual ones for its kind, half or twice as many"), traits.toughness != Toughness::Usual, next);
	m_buttons.back().isEnabled = !isInvincible(guard.kind);
	next = traits;
	next.pace = nextOf(traits.pace, kPaceCount);
	addTrait(namePace(guard), tr("How fast it goes. You can hardly get away from a fast one by running"), traits.pace != Pace::Usual, next);

	const Presence presence = nextOf(guard.presence, kPresenceCount);
	addButton({x, y + 2 * (kSmallRow + kSmallGap), width, kSmallRow}, namePresence(guard), [this, presence] { m_editor.setGuardPresence(presence); }, guard.presence != Presence::Always);
	m_buttons.back().help = tr("In which difficulties this guard is there. To see them all, test the level in Nightmare");
}

// Dos listas en una: los vigilantes, con la ronda del elegido, y los inofensivos. Va más apretada, para que quepa.
void EditorScreen::placeGuardOptions(float x, float y, float width) {
	const Blueprint& plan = blueprint();
	const auto addTitle = [&](const char* title) {
		m_labels.push_back({{x, y, width, 22}, title});
		y += 23;
	};
	const auto addRow = [&](const char* label, bool isOn, std::function<void()> press) {
		addButton({x, y, width, kSmallRow}, label, std::move(press), isOn);
		y += kSmallRow + kSmallGap;
	};
	const int count = static_cast<int>(plan.guards.size());
	const float size = (width - 2 * kGap) / 3;
	addTitle(tr("Guards"));
	const float number = (width - (kMaxPlacedGuards - 1) * kSmallGap) / kMaxPlacedGuards;
	for (int i = 0; i < std::min(count + 1, kMaxPlacedGuards); ++i) {
		const Rect rect = {x + static_cast<float>(i) * (number + kSmallGap), y, number, kSmallRow};
		const auto choose = [this, i] {
			m_editor.character.reset();
			m_editor.selectGuard(i);
		};
		addButton(rect, i < count ? std::to_string(i + 1) : "+", choose, !m_editor.character && m_editor.guard() == i);
	}
	y += kSmallRow + kSmallGap;
	if (count > 0) {
		addRow(tr("Clever, as a team"), plan.cleverGuards, [this] { m_editor.setCleverGuards(!blueprint().cleverGuards); });
	}
	if (!m_editor.character && m_editor.guard() < count) {
		// Su ronda, en una fila, y su clase, de tres en tres; la última ocupa lo que queda de su fila.
		const GuardPlan& guard = plan.guards[m_editor.guard()];
		const char* patrols[] = {tr("Random"), tr("Still"), tr("Route")};
		for (int i = 0; i < 3; ++i) {
			const auto patrol = static_cast<Patrol>(i);
			addButton({x + static_cast<float>(i) * (size + kGap), y, size, kSmallRow}, patrols[i], [this, patrol] { m_editor.setPatrol(patrol); }, guard.patrol == patrol);
		}
		y += kSmallRow + kSmallGap;
		for (int i = 0; i < kGuardKindCount; ++i) {
			const auto kind = static_cast<GuardKind>(i);
			const bool isLast = i == kGuardKindCount - 1;
			const float space = isLast ? static_cast<float>(3 - i % 3) * (size + kGap) - kGap : size;
			addButton({x + static_cast<float>(i % 3) * (size + kGap), y, space, kSmallRow}, nameGuard(kind), [this, kind] { m_editor.setGuardKind(kind); }, guard.kind == kind);
			y += i % 3 == 2 || isLast ? kSmallRow + kSmallGap : 0;
		}
		placeGuardTraits(guard, x, y, width);
		y += 3 * (kSmallRow + kSmallGap);
	}
	// Para que quepa todo, en la misma fila que su título.
	const bool isAutomatic = !plan.characters;
	const float half = (width - kSmallGap) / 2;
	m_labels.push_back({{x, y, half, 22}, tr("Harmless")});
	addButton({x + half + kSmallGap, y, half, kSmallRow}, tr("Automatic"), [this, isAutomatic] { m_editor.setOwnCharacters(isAutomatic); }, isAutomatic);
	y += kSmallRow + kSmallGap;
	const float sizes[] = {size + 20, size - 10, size - 10}; // el primer nombre es más largo
	static_assert(std::size(sizes) == kCharacterKindCount);
	for (int i = 0; i < kCharacterKindCount; ++i) {
		const auto kind = static_cast<CharacterKind>(i);
		addButton({x, y, sizes[i], kSmallRow}, nameCharacter(kind), [this, kind] { m_editor.character = kind; }, m_editor.character == kind);
		x += sizes[i] + kGap;
	}
}

// La música del nivel y, debajo, lo que se pone con el ratón: un sonido en una celda, el ambiente de una zona u otra música en ella. Lo que
// se elige, se oye.
void EditorScreen::placeSoundOptions(float x, float y, float width) {
	const Blueprint& plan = blueprint();
	const float half = (width - kSmallGap) / 2;
	const float third = (width - 2 * kSmallGap) / 3;
	m_labels.push_back({{x, y - 4, width, 22}, tr("Music of the level")});
	y += 20;
	constexpr float kSong = 44;
	addButton({x, y, width - kSong - kSmallGap, kSmallRow}, nameTune(plan.music), [this] {
		m_isTuneHeard = false;
		m_editor.setMusic(static_cast<Tune>((static_cast<int>(blueprint().music) + 1) % kTuneCount), blueprint().song);
	}, plan.music != Tune::Usual);
	const bool hasSongs = plan.music > Tune::Silence && plan.music != Tune::Calm; // la tranquila es una sola
	addButton({x + width - kSong, y, kSong, kSmallRow}, plan.song > 0 ? "♪ " + std::to_string(plan.song) : "♪", [this] {
		m_isTuneHeard = false;
		m_editor.setMusic(blueprint().music, (blueprint().song + 1) % (kSongCount + 1));
	}, false, hasSongs);
	y += kSmallRow + 10;
	const char* const options[] = {tr("Sound"), tr("Zone"), tr("Music")};
	for (int i = 0; i < 3; ++i) {
		const auto option = static_cast<SoundOption>(i);
		addButton({x + static_cast<float>(i) * (third + kSmallGap), y, third, kSmallRow}, options[i], [this, option] {
			m_isTuneHeard = false;
			m_editor.sound = option;
		}, m_editor.sound == option);
	}
	y += kSmallRow + 6;
	if (m_editor.sound == SoundOption::Music) {
		for (int i = 1; i < kTuneCount; ++i) {
			const auto tune = static_cast<Tune>(i);
			addButton({x, y, width, kSmallRow}, nameTune(tune), [this, tune] {
				m_isTuneHeard = true;
				m_editor.tune = tune;
			}, m_editor.tune == tune);
			m_buttons.back().color = palette::kTunes[i];
			y += kSmallRow + kSmallGap;
		}
		return;
	}
	for (int i = 1; i < kNoiseCount; ++i) {
		const auto noise = static_cast<Noise>(i);
		const Rect rect = {x + static_cast<float>((i - 1) % 2) * (half + kSmallGap), y + static_cast<float>((i - 1) / 2) * (kSmallRow + kSmallGap), half, kSmallRow};
		addButton(rect, nameNoise(noise), [this, noise] {
			m_noiseUntil = m_time + kNoiseSeconds;
			m_editor.noise = noise;
		}, m_editor.noise == noise);
		m_buttons.back().color = palette::kNoises[i];
	}
	y += static_cast<float>(kNoiseCount / 2) * (kSmallRow + kSmallGap) + 4;
	if (m_editor.sound == SoundOption::Ambience) {
		return;
	}
	for (int i = 0; i < 3; ++i) {
		const int reach = kReaches[i];
		addButton({x + static_cast<float>(i) * (third + kSmallGap), y, third, kSmallRow}, tr("{} steps", reach), [this, reach] { m_editor.reach = reach; }, m_editor.reach == reach);
	}
	y += kSmallRow + kSmallGap;
	for (const bool isRare : {false, true}) {
		addButton({x + (isRare ? half + kSmallGap : 0), y, half, kSmallRow}, isRare ? tr("Now and then") : tr("Always"), [this, isRare] { m_editor.isRare = isRare; }, m_editor.isRare == isRare);
	}
}

// Cuándo salta y qué pasa.
void EditorScreen::placeTriggerOptions(float x, float y, float width) {
	const auto addRow = [&](const std::string& label, bool isOn, const Rgba& color, std::function<void()> press) {
		addButton({x, y, width, kTriggerRow}, label, std::move(press), isOn);
		m_buttons.back().color = color;
		y += kTriggerRow + kSmallGap;
	};
	m_labels.push_back({{x, y - 5, width, 22}, tr("When...")});
	y += 19;
	for (int i = 0; i < kCauseCount; ++i) {
		const auto cause = static_cast<Cause>(i);
		addRow(nameCause(cause), m_editor.cause == cause, {0, 0, 0, 0}, [this, cause] {
			m_editor.cause = cause;
			m_editor.triggerCell = -1;
		});
	}
	m_labels.push_back({{x, y - 3, width, 22}, tr("...this happens")});
	y += 20;
	for (int i = 0; i < kEffectCount; ++i) {
		const auto effect = static_cast<Effect>(i);
		addRow(nameEffect(effect), m_editor.effect == effect, palette::kEffects[i], [this, effect] {
			m_editor.effect = effect;
			m_editor.triggerCell = -1;
		});
	}
	const Rgba& ownColor = palette::kEffects[static_cast<int>(m_editor.effect)]; // lo que falta por elegir: cada clic, el siguiente
	if (m_editor.effect == Effect::Flood || m_editor.effect == Effect::Drain) {
		addRow(tr("Each floor: {} s", m_editor.floodSeconds), false, ownColor, [this] {
			constexpr int kStep = 5;
			m_editor.floodSeconds = m_editor.floodSeconds >= kLongestFlood ? kShortestFlood : m_editor.floodSeconds + kStep;
		});
	}
	if (m_editor.effect == Effect::Light) {
		addRow(nameLight(m_editor.nextLight), false, ownColor, [this] {
			m_editor.nextLight = static_cast<Light>((static_cast<int>(m_editor.nextLight) + 1) % kLightCount);
		});
	}
	if (m_editor.effect == Effect::Ring) {
		addRow(nameNoise(m_editor.ringing), false, palette::kNoises[static_cast<int>(m_editor.ringing)], [this] { // el siguiente, y se oye
			m_editor.ringing = static_cast<Noise>(1 + static_cast<int>(m_editor.ringing) % (kNoiseCount - 1));
			m_noiseUntil = m_time + kNoiseSeconds;
		});
	}
}

void EditorScreen::placeSettings(float x, float y, float width) {
	const Blueprint& plan = blueprint();
	const float half = (width - kGap) / 2;
	addButton({x, y, half, kRow}, m_isViewLarge ? tr("Larger plan · Tab") : tr("Larger 3D · Tab"), [this] { m_isViewLarge = !m_isViewLarge; });
	addButton({x + half + kGap, y, half, kRow}, tr("Find · F3"), [this] { m_isListOpen = true; });
	m_buttons.back().help = tr("All the problems, and everything there is in the level: a click takes you there");
	y += kRow + 10;
	const std::pair<const char*, int> sizes[] = {{tr("Width"), 0}, {tr("Depth"), 2}, {tr("Floors"), 1}};
	for (const auto& [name, axis] : sizes) {
		m_labels.push_back({{x, y, width - 124, kRow}, name});
		m_labels.push_back({{x + width - 84, y, 44, kRow}, std::to_string(plan.layout.size[axis])});
		for (const int step : {-1, 1}) {
			Cell size = plan.layout.size;
			size[axis] += step;
			const Rect rect = {x + width - (step < 0 ? 120 : 36), y, 36, kRow};
			addButton(rect, step < 0 ? "−" : "+", [this, size] { m_editor.resize(size); }, false, isValidSize(size));
		}
		y += kRow + kGap;
	}
	m_labels.push_back({{x, y, width - 124, kRow}, tr("Gravity")});
	addButton({x + width - 120, y, 120, kRow}, plan.gravity ? tr("Yes") : tr("No"), [this] { m_editor.setGravity(!blueprint().gravity); }, plan.gravity);
	y += kRow + kGap;
	if (plan.gravity) {
		m_labels.push_back({{x, y, width - 124, kRow}, tr("Dangerous falls")});
		addButton({x + width - 120, y, 120, kRow}, plan.hardFalls ? tr("Yes") : tr("No"), [this] { m_editor.setHardFalls(!blueprint().hardFalls); }, plan.hardFalls);
		y += kRow + kGap;
	}
	m_labels.push_back({{x, y, width - 124, kRow}, tr("Landscape")});
	addButton({x + width - 120, y, 120, kRow}, nameLand(plan.land), [this] { m_editor.setLand(static_cast<Land>((static_cast<int>(blueprint().land) + 1) % kLandCount)); });
	y += kRow + 12;
	const bool hasWay = !m_wayOut.empty();
	const std::string way = hasWay ? trCount(static_cast<int>(m_wayOut.size()) - 1, "Way out · 1 step", "Way out · {} steps") : tr("Way out");
	addButton({x, y, width, kRow}, way, [this] { m_isWayShown = !m_isWayShown; }, hasWay && m_isWayShown, hasWay);
	y += kRow + kGap;
	const float narrow = 96; // el de vaciar
	addButton({x, y, width - narrow - kGap, kRow}, tr("Random passages"), [this] {
		std::string seed;
		for (int i = 0; i < 5; ++i) {
			seed += static_cast<char>('a' + SDL_rand(26));
		}
		m_editor.shufflePassages(seed);
	});
	addButton({x + width - narrow, y, narrow, kRow}, tr("Clear"), [this] { m_editor.clear(); });
	y += kRow + 12;
	m_labels.push_back({{x, y, width, 22}, tr("Tip at the start")});
	m_tipRect = {x, y + 28, width, kRow};
}

// Todos los fallos y, debajo, lo que hay en el nivel: con un clic se va a donde está. Lo que no cabe se ve con la rueda.
void EditorScreen::placeList(float x, float y, float width) {
	addButton({x, y, width, kRow}, tr("Settings · F3"), [this] { m_isListOpen = false; });
	y += kRow + 8;
	m_listRect = {x, y, width, kBottom - 8 - y};

	struct Row {
		float height;
		std::function<void(float)> place; // a esa altura
	};
	std::vector<Row> rows;
	const auto addTitle = [&](const std::string& title) {
		rows.push_back({24, [=, this](float top) { m_labels.push_back({{x, top, width, 22}, title}); }});
	};
	const std::string count = m_problems.empty() ? "" : " · " + std::to_string(m_problems.size());
	addTitle(m_problems.empty() ? tr("No problems") : tr("Problems") + count);
	for (std::size_t i = 0; i < m_problems.size(); ++i) {
		const Problem& problem = m_problems[i];
		constexpr float kRemove = 62;
		constexpr float kLetter = 7.4f; // lo que ocupa una, más o menos
		const float room = problem.fix ? width - kRemove - kGap : width;
		const std::vector<std::string> lines = wrapText(problem.text, static_cast<int>((room - 34) / kLetter));
		const float height = static_cast<float>(lines.size()) * kLineRow + 8;
		rows.push_back({height, [=, this](float top) {
			const Problem& shown = m_problems[i];
			addButton({x, top, room, height}, shown.text, [this, i] {
				m_problem = i;
				find(m_problems[i].cell);
			}, m_problem == i && m_found >= 0 && m_found == shown.cell);
			m_buttons.back().lines = lines;
			m_buttons.back().color = shown.isSerious ? palette::kRed : palette::kGold;
			if (shown.fix) {
				addButton({x + room + kGap, top, kRemove, height}, tr("Remove"), [this, i] {
					const std::function<void(Blueprint&)> fix = m_problems[i].fix; // copia: al cambiar el plano se rehacen
					m_editor.change(fix);
					notify(tr("Removed. Ctrl+Z puts it back"), palette::kGreen);
				});
			}
		}});
	}
	addTitle(tr("What there is in the level"));
	for (const Content& content : m_contents) {
		const std::string name = content.cells.size() == 1 ? content.name : content.name + " · " + std::to_string(content.cells.size());
		rows.push_back({kSmallRow, [=, this](float top) {
			const auto found = std::find(content.cells.begin(), content.cells.end(), m_found);
			const bool isLast = found == content.cells.end() || found + 1 == content.cells.end();
			const int next = isLast ? content.cells.front() : found[1];
			addButton({x, top, width, kSmallRow}, name, [this, next] { find(next); }, found != content.cells.end());
			m_buttons.back().color = content.color;
			m_buttons.back().help = tr("Click: show where it is; again, the next one");
		}});
	}

	// Como mucho, hasta que se vea la última.
	int last = static_cast<int>(rows.size());
	for (float height = 0; last > 0 && height + rows[last - 1].height + kGap <= m_listRect.h + kGap; --last) {
		height += rows[last - 1].height + kGap;
	}
	m_listFirst = std::clamp(m_listFirst, 0, last);
	if (last > 0) {
		const float size = m_listRect.h * static_cast<float>(rows.size() - last) / static_cast<float>(rows.size());
		m_listBar = {x + width + 4, y + (m_listRect.h - size) * static_cast<float>(m_listFirst) / static_cast<float>(last), 4, size};
	}
	for (std::size_t i = m_listFirst; i < rows.size() && y + rows[i].height <= m_listRect.y + m_listRect.h; ++i) {
		rows[i].place(y);
		y += rows[i].height + kGap;
	}
}

// ---------------------------------------------------------------------------------------------
// Órdenes
// ---------------------------------------------------------------------------------------------

void EditorScreen::selectTool(int tool) {
	m_editor.release();
	m_editor.stopPasting();
	m_editor.tool = static_cast<Tool>(tool);
	m_editor.triggerCell = -1;
	m_isTuneHeard = false;
	m_noiseUntil = 0;
	m_found = -1;
}

const SoundPlan* EditorScreen::findSound(int cell) const {
	const std::vector<SoundPlan>& sounds = blueprint().sounds;
	const auto found = std::find_if(sounds.begin(), sounds.end(), [&](const SoundPlan& sound) { return sound.cell == cell; });
	return found == sounds.end() ? nullptr : &*found;
}

Tune EditorScreen::tune() const {
	return m_isTuneHeard ? m_editor.tune : m_isInside ? blueprint().tuneAt(cellInside()) : m_editor.tool == Tool::Sound ? blueprint().music : Tune::Silence;
}

std::array<Hearing, kNoiseCount> EditorScreen::noises() const {
	std::array<Hearing, kNoiseCount> heard = {};
	if (m_isInside) {
		heard = hearNoises(*m_preview, m_time);
	}
	if (m_time < m_noiseUntil) {
		heard[static_cast<std::size_t>(m_editor.tool == Tool::Trigger ? m_editor.ringing : m_editor.noise)] = {0.5, 0.5};
	}
	return heard;
}

void EditorScreen::copySelection(bool isCut) {
	if (!m_editor.copySelection()) {
		notify(tr("First press B, and drag to choose what to copy"), palette::kGold);
		return;
	}
	if (isCut) {
		m_editor.wipeSelection();
	}
	notify(isCut ? tr("Cut. Ctrl+V to paste it") : tr("Copied. Ctrl+V to paste it"), palette::kGreen);
}

void EditorScreen::startPasting() {
	m_editor.startPasting();
	if (!m_editor.isPasting()) {
		notify(tr("First press B, and drag to choose what to copy"), palette::kGold);
	}
}

void EditorScreen::selectFloor(int floor) {
	m_floor = std::clamp(floor, 0, blueprint().layout.size[1] - 1);
	if (m_editor.isDrawing() || m_marks.hover.cell >= 0) {
		moveMouse(m_mouseX, m_mouseY); // el ratón está ahora sobre otra planta: el trazo sube o baja con él
	}
}

// Lleva el plano a la planta de esa celda y la señala.
void EditorScreen::showCell(int cell) {
	refresh();
	if (cell >= 0) {
		m_floor = blueprint().layout.cellOf(cell)[1];
		m_marks.hover = {cell, -1};
	}
}

void EditorScreen::showNextProblem() {
	if (m_problems.empty()) {
		return;
	}
	// El primer clic enseña dónde está el que se lee; los siguientes, los demás.
	const int cell = m_problems[m_problem].cell;
	if (m_found == cell && m_problems.size() > 1) {
		m_problem = (m_problem + 1) % m_problems.size();
	}
	find(m_problems[m_problem].cell);
}

// Va a esa celda y la deja marcada.
void EditorScreen::find(int cell) {
	showCell(cell);
	m_found = cell;
	if (cell >= 0 && (m_camera.isNear() || m_camera.isSection())) { // puede haber quedado fuera
		m_camera.center(blueprint().layout.cellOf(cell));
	}
}

void EditorScreen::requestTest(bool isFromHere) {
	refresh();
	m_testCell = !isFromHere ? -1 : m_isInside ? cellInside() : m_marks.hover.cell;
	if (isFromHere && m_testCell < 0) {
		notify(tr("To test from a cell, point at it and press F6"), palette::kGold);
	} else if (isFromHere && (m_testCell == blueprint().layout.exit || m_testCell == blueprint().secretExit)) {
		notify(tr("There is nothing to test from the exit"), palette::kGold);
	} else if (!isFromHere && !m_problems.empty() && m_problems[0].isSerious) {
		m_problem = 0;
		showCell(m_problems[0].cell);
		notify(tr("It can't be tested yet: {}", m_problems[0].text), palette::kRed);
	} else {
		m_request = Request::Test;
	}
}

void EditorScreen::requestFlight() {
	requestTest(false);
	m_request = m_request == Request::Test ? Request::Fly : m_request;
}

Blueprint EditorScreen::testBlueprint() const {
	Blueprint plan = blueprint();
	if (m_testCell >= 0) {
		plan.layout.start = m_testCell;
	}
	return plan;
}

void EditorScreen::finishSave(const std::string& path, const std::string& message) {
	if (path.empty()) {
		notify(tr("It could not be saved"), palette::kRed);
		return;
	}
	m_path = path;
	m_editor.markSaved();
	notify(message, palette::kGreen);
}

void EditorScreen::notify(const std::string& text, const Rgba& color) {
	m_notice = text;
	m_noticeColor = color;
	m_noticeUntil = m_time + kNoticeSeconds;
}

void EditorScreen::startTyping(Field field) {
	m_field = field;
	m_text = field == Field::Name ? blueprint().name : field == Field::Tip ? blueprint().tip : field == Field::Sign ? m_sign.text : m_message.text;
}

// Se escribe a la vista, igual que se leerá en la partida.
void EditorScreen::openSign(const Spot& spot) {
	const std::optional<SignPlan> sign = m_editor.signAt(spot);
	if (!sign) {
		notify(static_cast<int>(blueprint().signs.size()) == kMaxSigns ? tr("There can be up to {} signs", kMaxSigns) : tr("A sign needs a whole wall next to it"), palette::kGold);
		return;
	}
	m_sign = *sign;
	m_editor.signKind = sign->kind;
	startTyping(Field::Sign);
}

// El primer clic dice dónde salta y el segundo, sobre qué actúa. Un mensaje se escribe con el primero.
void EditorScreen::clickTrigger(const Spot& spot) {
	m_noticeUntil = 0; // si el clic anterior no valía, ya da igual
	if (m_editor.triggerCell >= 0) {
		if (const std::string problem = m_editor.addTrigger(spot); !problem.empty()) {
			notify(problem, palette::kGold);
		}
	} else if (!fitsCause(blueprint(), m_editor.cause, spot.cell)) {
		notify(m_editor.cause == Cause::Take ? tr("There is nothing to take in that cell. Put something there first") : tr("No guard starts in that cell. Put one there first"), palette::kGold);
	} else if (m_editor.effect == Effect::Say) {
		m_message = m_editor.messageAt(spot.cell);
		startTyping(Field::Message);
	} else {
		m_editor.triggerCell = spot.cell;
	}
}

// Las herramientas que no ponen algo con cada clic. Devuelve si lo era.
bool EditorScreen::click(const Spot& spot) {
	if (m_editor.tool == Tool::Sign) {
		openSign(spot);
	} else if (m_editor.tool == Tool::Trigger && spot.cell >= 0) {
		clickTrigger(spot);
	}
	return m_editor.tool == Tool::Sign || m_editor.tool == Tool::Trigger;
}

void EditorScreen::finishTyping(bool isKept) {
	if (isKept && m_field == Field::Sign) {
		m_sign.kind = m_editor.signKind;
		m_sign.text = cleanName(m_text, kLongestSign);
		m_editor.writeSign(m_sign);
	} else if (isKept && m_field == Field::Message) {
		m_message.text = cleanName(m_text, kLongestMessage);
		m_editor.writeMessage(m_message);
	} else if (isKept && m_field != Field::None) {
		const bool isName = m_field == Field::Name;
		m_editor.setTexts(isName ? m_text : blueprint().name, isName ? blueprint().tip : m_text);
	}
	m_field = Field::None;
}

// ---------------------------------------------------------------------------------------------
// Teclado
// ---------------------------------------------------------------------------------------------

void EditorScreen::handleText(const std::string& text) {
	const std::size_t limit = m_field == Field::Name ? kNameLimit : m_field == Field::Tip ? kTipLimit : m_field == Field::Sign ? kLongestSign : kLongestMessage; // en bytes: con acentos caben menos letras
	if (isTyping() && m_text.size() + text.size() <= limit) {
		m_text += text;
	}
}

void EditorScreen::handleKey(SDL_Scancode key, bool isCtrl, bool isShift) {
	if (isTyping() && isCtrl && (key == SDL_SCANCODE_S || key == SDL_SCANCODE_N || key == SDL_SCANCODE_O)) {
		finishTyping(true);
	}
	if (std::exchange(m_isHelpOpen, false)) {
		return; // con cualquier tecla se cierra
	}
	if (isTyping()) {
		if (key == SDL_SCANCODE_BACKSPACE) {
			removeLastLetter(m_text);
		} else if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER || key == SDL_SCANCODE_ESCAPE) {
			finishTyping(key != SDL_SCANCODE_ESCAPE);
		}
		return;
	}
	if (isCtrl) {
		if (key == SDL_SCANCODE_Z && !isShift) {
			showCell(m_editor.undo());
		} else if (key == SDL_SCANCODE_Y || key == SDL_SCANCODE_Z) {
			showCell(m_editor.redo());
		} else if (key == SDL_SCANCODE_S) {
			m_request = isShift ? Request::SaveAs : Request::Save;
		} else if (key == SDL_SCANCODE_N) {
			m_request = Request::New;
		} else if (key == SDL_SCANCODE_O) {
			m_request = Request::Open;
		} else if (m_isInside) {
			return; // dentro no se copia ni se pega
		} else if (key == SDL_SCANCODE_C || key == SDL_SCANCODE_X) {
			copySelection(key == SDL_SCANCODE_X);
		} else if (key == SDL_SCANCODE_V) {
			startPasting();
		}
		return;
	}
	if (key >= SDL_SCANCODE_1 && key < SDL_SCANCODE_1 + kNumberedToolCount) { // el 0 va detrás del 9: es la décima
		const int tool = key - SDL_SCANCODE_1;
		if (static_cast<int>(m_editor.tool) == tool) {
			m_editor.chooseNextOption(); // como en DOOM, repetir el número cambia entre las del mismo sitio
		} else {
			selectTool(tool);
		}
		return;
	}
	if (key == SDL_SCANCODE_N) {
		if (m_editor.tool == Tool::Sound) {
			m_editor.chooseNextOption();
			m_isTuneHeard = m_editor.sound == SoundOption::Music;
			m_noiseUntil = m_editor.sound == SoundOption::Music ? 0 : m_time + kNoiseSeconds;
		} else {
			selectTool(static_cast<int>(Tool::Sound));
		}
		return;
	}
	if (key == SDL_SCANCODE_T) {
		if (m_editor.tool == Tool::Sign) {
			m_editor.chooseNextOption();
		} else {
			selectTool(static_cast<int>(Tool::Sign));
		}
		return;
	}
	if (key == SDL_SCANCODE_E) {
		if (m_editor.tool == Tool::Trigger) {
			m_editor.chooseNextOption();
		} else {
			selectTool(static_cast<int>(Tool::Trigger));
		}
		return;
	}
	if (key == SDL_SCANCODE_ESCAPE && m_editor.triggerCell >= 0) {
		m_editor.triggerCell = -1; // a medio poner: se deja
		return;
	}
	if (m_isInside && (key == SDL_SCANCODE_ESCAPE || key == SDL_SCANCODE_F)) {
		if (key == SDL_SCANCODE_F) {
			m_hasLight = !m_hasLight;
		} else {
			toggleInside();
		}
		return;
	}
	if (m_isInside && key != SDL_SCANCODE_F5 && key != SDL_SCANCODE_F6 && key != SDL_SCANCODE_F7 && key != SDL_SCANCODE_F8) {
		return; // las demás son para moverse
	}
	switch (key) {
	case SDL_SCANCODE_PAGEUP:
		selectFloor(m_floor + 1);
		break;
	case SDL_SCANCODE_PAGEDOWN:
		selectFloor(m_floor - 1);
		break;
	case SDL_SCANCODE_TAB:
		m_editor.release();
		m_isViewLarge = !m_isViewLarge;
		break;
	case SDL_SCANCODE_V:
		m_camera.setModel(!m_camera.isModel());
		break;
	case SDL_SCANCODE_HOME:
		m_camera.reset();
		break;
	case SDL_SCANCODE_F:
		m_editor.release();
		approachMouse(false);
		break;
	case SDL_SCANCODE_F1:
		m_editor.release();
		m_isHelpOpen = true;
		break;
	case SDL_SCANCODE_F3:
		m_isListOpen = !m_isListOpen;
		break;
	case SDL_SCANCODE_F5:
		requestTest(false);
		break;
	case SDL_SCANCODE_F6:
		requestTest(true);
		break;
	case SDL_SCANCODE_F7:
		requestFlight();
		break;
	case SDL_SCANCODE_F8:
		toggleInside();
		break;
	case SDL_SCANCODE_ESCAPE:
		m_editor.stopPasting();
		break;
	case SDL_SCANCODE_B:
		selectTool(static_cast<int>(Tool::Block));
		break;
	case SDL_SCANCODE_C:
		if (m_editor.tool == Tool::Corner) {
			m_editor.chooseNextOption();
		} else {
			selectTool(static_cast<int>(Tool::Corner));
		}
		break;
	case SDL_SCANCODE_DELETE:
		m_editor.wipeSelection();
		break;
	case SDL_SCANCODE_R:
	case SDL_SCANCODE_M:
		if (m_editor.isPasting()) {
			key == SDL_SCANCODE_R ? m_editor.turnCopy() : m_editor.mirrorCopy();
		}
		break;
	default:
		break;
	}
}

// ---------------------------------------------------------------------------------------------
// Ratón
// ---------------------------------------------------------------------------------------------

void EditorScreen::setViewHabits(const ViewHabits& habits) {
	m_camera.setModel(habits.hasModel);
	m_zoomsOnClick = habits.zoomsOnClick;
}

const Session* EditorScreen::shownWalls() const {
	const bool hasCeilings = m_isInside || m_camera.isSection(); // en una sección no tapan nada
	return hasCeilings ? m_preview.get() : m_camera.isModel() ? m_model.get() : nullptr;
}

void EditorScreen::handleView(const Look& turn, double right, double forward, double seconds) {
	constexpr double kTurnPace = 1.6;
	constexpr double kSlidePace = 0.4;
	m_camera.turn(turn.yaw * kTurnPace * seconds, turn.pitch * kTurnPace * seconds);
	m_camera.slide(right * kSlidePace * seconds, forward * kSlidePace * seconds);
}

void EditorScreen::grabView(float x, float y, bool isMoving) {
	m_mouseX = x;
	m_mouseY = y;
	m_grab = m_isInside || m_isHelpOpen || m_editor.isDrawing() ? Grab::None : isMoving ? Grab::Slide : Grab::Turn;
	m_viewClick = m_grab == Grab::Turn ? std::optional(std::array{x, y}) : std::nullopt;
}

// Centra el 3D en la celda que está bajo el ratón, en el plano o en el propio 3D. Paso a paso, cada vez se acerca más; si no, solo si se
// miraba desde lejos.
void EditorScreen::approachMouse(bool isStep) {
	const int cell = m_isInside ? -1 : spotAt(m_mouseX, m_mouseY).cell;
	if (cell < 0) {
		return;
	}
	const Cell place = blueprint().layout.cellOf(cell);
	m_floor = place[1];
	m_camera.place(blueprint().layout.size, m_floor, m_view.w / m_view.h);
	if (isStep) {
		m_camera.center(place);
		m_camera.zoom(kClickZoom);
	} else {
		m_camera.approach(place);
	}
}

// La celda que está en medio del 3D, si se puede estar en ella; si no, la del inicio.
int EditorScreen::viewedCell() const {
	const Maze& maze = blueprint().layout;
	const int cell = maze.indexOf(m_camera.pivot());
	return m_camera.isNear() && maze.isInUse(cell) ? cell : maze.start;
}

// El 3D se prepara en cada imagen. El ratón puede llegar antes, con el nivel ya cambiado.
bool EditorScreen::isRock(int cell) const {
	return cell >= 0 && cell < m_preview->layout().cellCount() && isSolidRock(*m_preview, cell);
}

// Qué hay en ese punto de la maqueta: donde la mirada llega al suelo de la planta o, en la roca, a lo alto de ella. A partir de ahí es lo mismo
// que pinchar en el plano.
Spot EditorScreen::spotOnModel(float x, float y) const {
	const Maze& maze = blueprint().layout;
	const auto spotAtHeight = [&](double height) {
		const std::optional<Vec3> point = m_camera.pointAt(viewX(x), viewY(y), 1, height);
		if (!point) {
			return Spot{};
		}
		const auto [left, top] = m_plan.placeOf(*point);
		return m_editor.tool == Tool::Corner ? m_plan.pointAt(left, top, maze, m_floor) : m_plan.spotAt(left, top, maze, m_floor, false);
	};
	const Spot high = spotAtHeight(m_camera.cut()->place); // las esquinas también se ven arriba, donde acaban las paredes
	return m_editor.tool == Tool::Corner || isRock(high.cell) ? high : spotAtHeight(m_floor);
}

// Lo mismo en una sección, donde se ven todas las plantas: la celda de esa fila, o el lado, el suelo o el techo que se señala.
Spot EditorScreen::spotOnSection(float x, float y) const {
	const Maze& maze = blueprint().layout;
	const Cut cut = *m_camera.cut();
	const int wide = cut.axis == 2 ? 0 : 2;
	const auto spotAtDepth = [&](double depth) {
		const std::optional<Vec3> point = m_camera.pointAt(viewX(x), viewY(y), cut.axis, depth);
		if (!point || (*point)[wide] < 0 || (*point)[1] < 0 || (*point)[wide] >= maze.size[wide] || (*point)[1] >= maze.size[1]) {
			return Spot{};
		}
		Cell cell;
		cell[cut.axis] = m_camera.slice();
		cell[wide] = static_cast<int>((*point)[wide]);
		cell[1] = static_cast<int>((*point)[1]);
		Spot spot = {maze.indexOf(cell), -1};
		double nearest = kEdgeReach;
		for (const int direction : {2 * wide, 2 * wide + 1, static_cast<int>(Up), static_cast<int>(Down)}) {
			const double along = (*point)[axisOf(direction)] - cell[axisOf(direction)];
			const double distance = signOf(direction) > 0 ? 1 - along : along;
			if (distance < nearest) {
				nearest = distance;
				spot.direction = direction;
			}
		}
		return spot;
	};
	const Spot front = spotAtDepth(cut.place);
	return isRock(front.cell) ? front : spotAtDepth(m_camera.slice());
}

// La celda cuyo punto cae bajo el ratón en el 3D, o -1. Durante un trazo solo valen la celda por la que va
// y sus vecinas: así no salta a otra que esté detrás.
int EditorScreen::pickCell(float x, float y) const {
	const Maze& maze = blueprint().layout;
	const Matrix matrix = viewProjectionOf(m_camera.camera(), m_view.w / m_view.h);
	int best = -1;
	double bestScore = 1e9;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (m_editor.isDrawing()) {
			const Cell a = maze.cellOf(cell);
			const Cell b = maze.cellOf(m_marks.hover.cell);
			if (std::abs(a[0] - b[0]) + std::abs(a[1] - b[1]) + std::abs(a[2] - b[2]) > 1) {
				continue;
			}
		}
		const auto [u, v, distance] = projectPoint(matrix, centerOf(maze.cellOf(cell)));
		const double away = std::hypot((u + 1) / 2 * m_view.w + m_view.x - x, (1 - v) / 2 * m_view.h + m_view.y - y);
		// De las que están cerca del ratón, mejor las de la planta encendida y las de delante.
		const double score = away + distance + (maze.cellOf(cell)[1] == m_floor ? 0 : 6);
		if (distance > 0 && away < kPickReach && score < bestScore) {
			best = cell;
			bestScore = score;
		}
	}
	return best;
}

Spot EditorScreen::spotAt(float x, float y) const {
	const bool isInView = m_view.contains(x, y);
	if (isInView && std::any_of(m_buttons.begin(), m_buttons.end(), [&](const Button& button) { return button.rect.contains(x, y); })) {
		return {}; // se señala el botón, y no lo que hay detrás
	}
	if (isInView && !m_camera.isModel()) {
		return {m_editor.tool == Tool::Corner ? -1 : pickCell(x, y), -1}; // con solo las líneas no se sabe qué esquina es
	}
	if (m_editor.tool == Tool::Corner) {
		return !isInView ? m_plan.pointAt(x, y, blueprint().layout, m_floor) : m_camera.isSection() ? Spot{} : spotOnModel(x, y);
	}
	Spot spot = isInView ? (m_camera.isSection() ? spotOnSection(x, y) : spotOnModel(x, y)) : m_plan.spotAt(x, y, blueprint().layout, m_floor, m_editor.tool == Tool::Lock);
	if (!m_editor.usesSides()) {
		spot.direction = -1; // solo le importa la celda
	}
	return spot;
}

void EditorScreen::pressMouse(float x, float y, bool isRight) {
	if (std::exchange(m_isHelpOpen, false)) {
		return;
	}
	const bool wasWriting = isWriting();
	for (const Button& button : m_buttons) {
		if (m_field == Field::Sign && !m_isInside && button.keepsText && button.rect.contains(x, y)) {
			button.press();
			return;
		}
	}
	finishTyping(true); // pinchar fuera de un texto lo da por bueno
	place(m_width);
	if (wasWriting) {
		return; // y nada más: no se pone otro cartel donde se ha pinchado
	}
	if (isRight && m_editor.triggerCell >= 0) {
		m_editor.triggerCell = -1;
		return;
	}
	if (m_isInside && !isRight && click(spotInside(false))) {
		return;
	}
	if (m_isInside) {
		m_editor.press(spotInside(isRight), isRight);
		m_editor.release();
		return;
	}
	m_mouseX = x;
	m_mouseY = y;
	if (!isRight) {
		if (m_nameRect.contains(x, y) || m_tipRect.contains(x, y)) {
			startTyping(m_nameRect.contains(x, y) ? Field::Name : Field::Tip);
			return;
		}
		if (m_problemRect.contains(x, y)) {
			showNextProblem();
			return;
		}
		for (const Button& button : m_buttons) {
			if (button.isEnabled && button.rect.contains(x, y)) {
				const std::function<void()> press = button.press; // copia: puede rehacer los botones
				press();
				return;
			}
		}
	}
	if (m_zoomsOnClick && m_view.contains(x, y)) {
		if (isRight) {
			m_camera.zoom(1 / kClickZoom);
		} else {
			grabView(x, y, false);
		}
		return;
	}
	const Spot spot = spotAt(x, y);
	if (spot.cell >= 0) {
		m_found = -1;
		m_marks.hover = spot;
		m_floor = blueprint().layout.cellOf(spot.cell)[1]; // en el 3D se puede pinchar en cualquier planta
		if (isRight || !click(spot)) {
			m_editor.press(spot, isRight);
		}
	} else if (m_view.contains(x, y)) {
		m_grab = Grab::Turn;
	}
}

void EditorScreen::moveMouse(float x, float y) {
	const float moveX = x - m_mouseX;
	const float moveY = y - m_mouseY;
	m_mouseX = x;
	m_mouseY = y;
	if (m_viewClick && std::hypot(x - (*m_viewClick)[0], y - (*m_viewClick)[1]) > 4) {
		m_viewClick.reset(); // ya es arrastrar
	}
	if (m_viewClick) {
		return;
	}
	if (m_grab == Grab::Turn) {
		m_camera.turn(moveX * kTurnSpeed, -moveY * kTurnSpeed);
		return;
	}
	if (m_grab == Grab::Slide) { // lo que está bajo el ratón va con él
		const double lean = m_camera.isSection() ? 1 : std::max(0.3, std::abs(std::sin(m_camera.camera().look.pitch))); // el suelo se ve tumbado
		m_camera.slide(-moveX / m_view.h, moveY / m_view.h / lean);
		return;
	}
	const Spot spot = spotAt(x, y);
	if (!m_editor.isDrawing()) {
		m_marks.hover = spot;
	} else if (spot.cell >= 0) {
		m_marks.hover = spot;
		m_floor = blueprint().layout.cellOf(spot.cell)[1];
		m_editor.drag(spot);
	}
}

void EditorScreen::releaseMouse() {
	m_grab = Grab::None;
	m_editor.release();
	if (m_viewClick) {
		m_viewClick.reset();
		approachMouse(m_zoomsOnClick && m_view.contains(m_mouseX, m_mouseY));
	}
}

void EditorScreen::finishInput() {
	releaseMouse();
	finishTyping(true);
}

// La rueda acerca el 3D; en el plano, cambia de planta y, dentro del nivel, de opción.
void EditorScreen::turnWheel(double steps) {
	if (m_isInside) {
		if (steps != 0) {
			m_editor.chooseNextOption(steps > 0 ? -1 : 1);
		}
	} else if (m_view.contains(m_mouseX, m_mouseY)) {
		m_camera.zoom(std::exp(-0.12 * steps));
	} else if (m_plan.area().contains(m_mouseX, m_mouseY)) {
		selectFloor(m_floor + (steps > 0) - (steps < 0)); // con 0 es que la ha movido hacia un lado
	} else if (m_listRect.contains(m_mouseX, m_mouseY)) {
		m_listFirst += 2 * ((steps < 0) - (steps > 0));
	}
}

// ---------------------------------------------------------------------------------------------
// Dentro del nivel
// ---------------------------------------------------------------------------------------------

// Entra en la celda que señala el ratón o, si no señala ninguna, en la del inicio. Al salir, el plano queda en la planta en la
// que se estaba.
void EditorScreen::toggleInside() {
	releaseMouse();
	m_isInside = !m_isInside;
	if (!m_isInside) {
		m_marks.hover = {cellInside(), -1};
		return;
	}
	const Maze& maze = blueprint().layout;
	const int cell = m_marks.hover.cell >= 0 ? m_marks.hover.cell : viewedCell();
	m_mouseX = m_mouseY = -1; // el ratón ya no señala nada de la pantalla
	for (const int direction : {West, East, South, North}) { // mirando hacia un paso, si lo hay
		if (maze.hasLink(cell, direction)) {
			m_insideLook = {std::atan2(axisOf(direction) == 0 ? signOf(direction) : 0, axisOf(direction) == 2 ? -signOf(direction) : 0), 0};
		}
	}
	m_eye = centerOf(maze.cellOf(cell)) - basisOf(m_insideLook).forward * 0.36; // un poco atrás, para ver lo que haya en la celda
	if (m_editor.tool == Tool::Block || m_editor.tool == Tool::Corner) {
		selectTool(static_cast<int>(Tool::Passage));
	}
}

void EditorScreen::turnInside(double yaw, double pitch) {
	m_insideLook = {m_insideLook.yaw + yaw, std::clamp(m_insideLook.pitch + pitch, -1.55, 1.55)};
}

void EditorScreen::moveInside(const PlayerInput& input, double seconds) {
	const Basis basis = basisOf(m_insideLook);
	const Vec3 direction = basis.forward * input.forward + basis.right * input.right + Vec3{0, static_cast<double>(input.up - input.down), 0};
	m_eye = stepFlight(blueprint().layout, m_eye, direction, kInsidePace * std::min(1.0, length(direction)), seconds, true);
}

int EditorScreen::cellInside() const {
	return blueprint().layout.indexAt(m_eye);
}

// Sobre qué actúa un clic. Para lo que va en una celda, y no en una pared, se mira al suelo de la celda.
Spot EditorScreen::spotInside(bool isErasing) const {
	const Vec3 aim = basisOf(m_insideLook).forward;
	const bool isPassage = m_editor.tool == Tool::Passage;
	Spot spot = spotAhead(blueprint(), m_eye, aim, isPassage && isErasing ? 1 : kMaxCells); // un paso no se ve: se cierra el de delante
	if (!isPassage && (!m_editor.usesSides() || axisOf(spot.direction) == 1)) {
		spot.direction = -1;
	}
	return spot;
}

Scene EditorScreen::buildInside(double time, const Settings& settings) const {
	Scene scene = buildPlayScene(*m_preview, {}, settings.view, settings.reflections, 0, time);
	markUnfinished(scene);
	markSounds(scene);
	markTriggers(scene);
	markHover(scene);
	return scene;
}

// Un marco en la pared que se señala o, si es la celda, en su suelo.
void EditorScreen::markHover(Scene& scene) const {
	const Spot& spot = m_marks.hover;
	if (spot.cell < 0) {
		return;
	}
	if (m_marks.corner) {
		const auto& [x, z] = *m_marks.corner;
		const Vec3 corner = blueprint().layout.cornerAt(x, z);
		scene.addPoint({corner[0], m_floor + 0.9, corner[2]}, palette::kNearby, 0.16);
	}
	if (m_editor.tool == Tool::Corner) {
		return;
	}
	const Color3 color = {m_marks.hoverColor.r, m_marks.hoverColor.g, m_marks.hoverColor.b};
	const int side = spot.direction < 0 ? static_cast<int>(Down) : spot.direction;
	if (!m_isInside) {
		markSpotOnCut(scene, spot, color);
	}
	if (!m_isInside && m_camera.isSection()) {
		return;
	}
	if (const Maze& maze = blueprint().layout; axisOf(side) != 1 && maze.isBentWall(spot.cell, side)) {
		const double half = 0.44 * maze.lineOf(spot.cell, side).span();
		const auto cornerOf = [&](int turn) { return maze.pointOnWall(spot.cell, side, turn == 1 || turn == 2 ? half : -half, turn >= 2 ? 0.94 : 0.06, 0.03); };
		for (int turn = 0; turn < 4; ++turn) {
			scene.addLine(cornerOf(turn), cornerOf((turn + 1) % 4), color, 4);
		}
		return;
	}
	Vec3 center = centerOf(blueprint().layout.cellOf(spot.cell));
	Vec3 half = {0.44, 0.44, 0.44};
	center[axisOf(side)] += 0.47 * signOf(side);
	half[axisOf(side)] = 0;
	center[1] += side == Down ? blueprint().layout.raiseOf(spot.cell) : side == Up ? blueprint().layout.ceilingOf(spot.cell) - 1 : 0;
	scene.addBox(center, half, color, 4);
}

// En la maqueta, lo que se señala se marca también en el propio corte: la pared por arriba o, si es roca, la celda entera.
void EditorScreen::markSpotOnCut(Scene& scene, const Spot& spot, const Color3& color) const {
	const Maze& maze = blueprint().layout;
	const Cut cut = *m_camera.cut();
	const double place = cut.place - 0.004; // justo por debajo, para que no se corte también
	if (spot.direction >= 0 && cut.axis == 1) {
		WallLine line = maze.lineOf(spot.cell, spot.direction);
		line.from[1] = line.to[1] = place;
		scene.addLine(line.from, line.to, color, 7);
		return;
	}
	if (spot.direction < 0 && cut.axis == 1 && !isRock(spot.cell)) {
		return; // se marca en el suelo
	}
	Vec3 center = centerOf(maze.cellOf(spot.cell));
	Vec3 half = {0.46, 0.46, 0.46};
	center[cut.axis] = place;
	half[cut.axis] = 0;
	if (spot.direction < 0) {
		scene.addBox(center, half, color, 4);
		return;
	}
	center[axisOf(spot.direction)] += 0.5 * signOf(spot.direction);
	half[axisOf(spot.direction)] = 0;
	scene.addLine(center - half, center + half, color, 7);
}

// Con su herramienta, un punto de su color donde hay un sonido: no se ven de otra manera.
void EditorScreen::markSounds(Scene& scene) const {
	for (const SoundPlan& sound : blueprint().sounds) {
		if (m_editor.tool == Tool::Sound) {
			const Rgba& color = palette::kNoises[static_cast<int>(sound.noise)];
			scene.addPoint(centerOf(blueprint().layout.cellOf(sound.cell)), {color.r, color.g, color.b}, 0.3);
		}
	}
}

// Y otro donde hay un cartel, para verlos desde lejos.
void EditorScreen::markSigns(Scene& scene) const {
	for (const SignPlan& sign : blueprint().signs) {
		if (m_editor.tool == Tool::Sign) {
			const Rgba& color = palette::kSignMarks[static_cast<int>(sign.kind)];
			Vec3 at = centerOf(blueprint().layout.cellOf(sign.cell));
			at[axisOf(sign.wall)] += signOf(sign.wall) * 0.34;
			scene.addPoint(at, {color.r, color.g, color.b}, 0.2);
		}
	}
}

// Con su herramienta, los disparadores: un punto donde saltan y una línea hasta lo que hacen.
void EditorScreen::markTriggers(Scene& scene) const {
	const Maze& maze = blueprint().layout;
	const auto toColor = [](const Rgba& color) { return Color3{color.r, color.g, color.b}; };
	if (m_editor.tool != Tool::Trigger) {
		return;
	}
	for (const TriggerPlan& trigger : blueprint().triggers) {
		const Color3 color = toColor(palette::kEffects[static_cast<int>(trigger.effect)]);
		const Vec3 from = centerOf(maze.cellOf(trigger.cell)) + Vec3{0, -0.2, 0};
		Vec3 to = centerOf(maze.cellOf(trigger.target));
		if (movesWall(trigger.effect)) {
			to[axisOf(trigger.direction)] += 0.5 * signOf(trigger.direction);
		}
		scene.addPoint(from, color, 0.16);
		if (trigger.effect != Effect::Say) {
			scene.addPoint(to, color, 0.1);
			scene.addLine(from, to, color, 2.5);
		}
	}
	if (m_editor.triggerCell >= 0) {
		scene.addPoint(centerOf(maze.cellOf(m_editor.triggerCell)) + Vec3{0, -0.2, 0}, toColor(m_marks.triggerColor), 0.25);
	}
}

// Las puertas sin llave, las llaves sin puerta y los teletransportes sin pareja no están en la partida: se marcan con un punto.
void EditorScreen::markUnfinished(Scene& scene) const {
	const Blueprint& plan = blueprint();
	const Maze& maze = plan.layout;
	for (int color = 0; color < kMaxDoors; ++color) {
		const LockPlan& lock = plan.locks[color];
		if (lock.hasDoor() && !lock.hasKey()) {
			const Vec3 middle = (centerOf(maze.cellOf(lock.cell)) + centerOf(maze.cellOf(maze.neighborOf(lock.cell, lock.direction)))) * 0.5;
			scene.addPoint(middle, palette::kLocks[color], 0.4);
		} else if (lock.hasKey() && !lock.hasDoor()) {
			scene.addPoint(centerOf(maze.cellOf(lock.keyCell)), palette::kLocks[color], 0.4);
		}
	}
	for (int color = 0; color < kMaxTeleports; ++color) {
		const TeleportPlan& pair = plan.teleports[color];
		if (!pair.isWhole() && pair != TeleportPlan{}) {
			scene.addPoint(centerOf(maze.cellOf(std::max(pair.one, pair.other))), palette::kTeleports[color], 0.4);
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Dibujo
// ---------------------------------------------------------------------------------------------

Scene EditorScreen::buildScene(double time, const Settings& settings) const {
	return m_isInside ? buildInside(time, settings) : m_camera.isModel() ? buildModel(time) : buildLines(time);
}

// El nivel como quedaría, cortado para verlo por dentro.
Scene EditorScreen::buildModel(double time) const {
	Scene scene = buildPlayScene(*shownWalls(), m_marks.wayOut, WallView::Solid, false, 0, time, {}, m_camera.camera(), m_camera.cut());
	scene.focus = m_camera.distance();
	if (const int secret = blueprint().secretExit; secret >= 0) {
		scene.addCube(centerOf(blueprint().layout.cellOf(secret)), 0.3, 0, palette::kSecret, 3);
	}
	markEdits(scene);
	markHover(scene);
	return scene;
}

// El nivel entero, sin paredes: solo por dónde se puede ir y lo que hay.
Scene EditorScreen::buildLines(double time) const {
	const Maze& maze = blueprint().layout;
	const Camera camera = m_camera.camera();
	const Vec3 center = {maze.size[0] / 2.0, maze.size[1] / 2.0, maze.size[2] / 2.0};
	Scene scene = buildMapScene(*m_preview, camera.look, m_camera.distance(), MapScope::Everything, time, m_floor);
	scene.camera = camera;

	scene.addCube(centerOf(maze.cellOf(maze.start)), 0.26, 0, palette::kPlayer, 2);
	markTrail(scene, m_marks.wayOut, palette::kVisited);
	if (m_editor.tool == Tool::Guard) {
		for (const CharacterPlan& character : m_marks.characters) {
			const Rgba& color = palette::kCharacters[static_cast<int>(character.kind)];
			scene.addPoint(centerOf(maze.cellOf(character.cell)), {color.r, color.g, color.b}, 0.3);
		}
	}
	markEdits(scene);
	// Dónde acaba cada planta; la del plano, enmarcada, y la celda que se señala.
	for (int floor = 1; floor < maze.size[1]; ++floor) {
		scene.addBox({center[0], static_cast<double>(floor), center[2]}, {center[0], 0, center[2]}, palette::kFrame, 1);
	}
	if (maze.size[1] > 1) {
		scene.addBox({center[0], m_floor + 0.5, center[2]}, {center[0], 0.5, center[2]}, palette::kFloorFrame, 2);
	}
	if (m_marks.hover.cell >= 0) {
		scene.addCube(centerOf(maze.cellOf(m_marks.hover.cell)), 0.4, 0, palette::kNearby, 2.5);
	}
	return scene;
}

void EditorScreen::markTrail(Scene& scene, const std::vector<int>& cells, const Color3& color) const {
	const Maze& maze = blueprint().layout;
	for (std::size_t i = 1; i < cells.size(); ++i) {
		if (maze.areLinked(cells[i - 1], cells[i])) { // si no, va por un teletransporte
			scene.addLine(centerOf(maze.cellOf(cells[i - 1])), centerOf(maze.cellOf(cells[i])), color, 6);
		}
	}
}

// Lo que solo se ve al editar: lo que está a medias, lo elegido y, con su herramienta, los sonidos, los carteles, las rondas...
void EditorScreen::markEdits(Scene& scene) const {
	const Maze& maze = blueprint().layout;
	markUnfinished(scene);
	if (m_editor.tool == Tool::Prop || m_editor.tool == Tool::Light) {
		for (const Prop& prop : m_marks.props) {
			if (isLamp(prop.kind) != (m_editor.tool == Tool::Light)) {
				continue;
			}
			const Rgba& color = isLamp(prop.kind) && !isLit(prop) ? palette::kLampOff : palette::kProps[static_cast<int>(prop.kind)];
			Vec3 at = centerOf(maze.cellOf(prop.cell));
			at[axisOf(prop.wall)] += signOf(prop.wall) * 0.34;
			scene.addPoint(at, {color.r, color.g, color.b}, 0.16);
		}
	}
	markTrail(scene, m_marks.route, palette::kGuard);
	markSounds(scene);
	markSigns(scene);
	markTriggers(scene);
	if (m_marks.selection) {
		const BlockArea& area = *m_marks.selection;
		const Vec3 half = {area.width / 2.0, 0.4775, area.depth / 2.0}; // hasta justo por debajo del corte de la maqueta, y por encima de la roca
		scene.addBox(Vec3{static_cast<double>(area.corner[0]), static_cast<double>(area.corner[1]), static_cast<double>(area.corner[2])} + half, half, palette::kNearby, 3);
	}
}

// En el plano, por dónde se corta la sección que se ve en el 3D y, con unas puntas, hacia dónde se mira.
void EditorScreen::drawSlice(Canvas& canvas) const {
	if (!m_camera.isSection()) {
		return;
	}
	const Cell& size = blueprint().layout.size;
	const bool isRow = m_camera.view() == LevelView::Front;
	const double slice = m_camera.slice();
	const auto from = m_plan.placeOf(isRow ? Vec3{0, 0, slice} : Vec3{slice, 0, 0});
	const auto to = m_plan.placeOf(isRow ? Vec3{static_cast<double>(size[0]), 0, slice + 1} : Vec3{slice + 1, 0, static_cast<double>(size[2])});
	const Rgba color = palette::kGold;
	canvas.fillRect({from[0], from[1], to[0] - from[0], to[1] - from[1]}, {color.r, color.g, color.b, 0.1f});
	canvas.fillBar({isRow ? from[0] : to[0], to[1]}, {to[0], isRow ? to[1] : from[1]}, 2, color);
	const float reach = std::min(9.0f, (isRow ? to[1] - from[1] : to[0] - from[0]) / 3);
	if (isRow) {
		canvas.fillArrow(from[0], to[1] - reach, reach, 0, -1, color);
		canvas.fillArrow(to[0], to[1] - reach, reach, 0, -1, color);
	} else {
		canvas.fillArrow(to[0] - reach, from[1], reach, -1, 0, color);
		canvas.fillArrow(to[0] - reach, to[1], reach, -1, 0, color);
	}
}

void EditorScreen::draw(Canvas& canvas, double time) {
	m_time = time;
	if (m_isInside) {
		drawButtons(canvas);
		canvas.fillRect({m_width / 2 - 8, Canvas::kHeight / 2 - 1, 16, 2}, palette::kText);
		canvas.fillRect({m_width / 2 - 1, Canvas::kHeight / 2 - 8, 2, 16}, palette::kText);
		canvas.fillRect({0, kBottom - 8, m_width, Canvas::kHeight - kBottom + 8}, palette::kPanel);
		drawOpenSign(canvas, time);
		drawStatus(canvas, time);
		return;
	}
	if (isPlacingBlock() && !m_editor.isDrawing()) { // antes de pegarlo se ve ya cómo quedaría
		const Blueprint shown = m_editor.pastedAt(m_marks.hover.cell);
		PlanView::Marks marks = m_marks;
		fillMarks(marks, shown);
		m_plan.draw(canvas, shown, m_floor, marks);
	} else {
		m_plan.draw(canvas, blueprint(), m_floor, m_marks);
	}
	drawSlice(canvas);
	drawButtons(canvas);
	drawField(canvas, m_nameRect, Field::Name, blueprint().name, tr("Type a name here"), time);
	if (!m_isListOpen) {
		drawField(canvas, m_tipRect, Field::Tip, blueprint().tip, tr("None"), time);
	}
	canvas.fillRect(m_listBar, palette::kTextOff, 2);
	drawOpenSign(canvas, time);
	drawStatus(canvas, time);
	if (m_isHelpOpen) {
		drawHelpSheet(canvas, m_width);
	}
}

// Los botones y los textos que van entre ellos.
void EditorScreen::drawButtons(Canvas& canvas) const {
	const Button* named = nullptr;
	for (const Button& button : m_buttons) {
		canvas.fillRect(button.rect, button.isOn ? palette::kButtonSelected : palette::kButton, 7);
		const Rgba& color = button.isEnabled ? palette::kText : palette::kTextOff;
		const float size = std::min(17.0f, button.rect.h * 0.7f);
		if (!button.lines.empty()) {
			canvas.fillRect({button.rect.x + 9, button.rect.y + 9, 9, 9}, button.color, 5);
			for (std::size_t i = 0; i < button.lines.size(); ++i) { // si una no cabe, más pequeña
				const float fit = kLineSize * std::min(1.0f, (button.rect.w - 34) / canvas.textWidth(button.lines[i], kLineSize));
				canvas.drawText(button.lines[i], fit, button.rect.x + 26, button.rect.y + 4 + kLineRow * static_cast<float>(i), color);
			}
		} else if (button.isCheck) {
			constexpr float kBox = 11;
			const Rect box = {button.rect.x + 6, button.rect.y + (button.rect.h - kBox) / 2, kBox, kBox};
			canvas.fillRect(box, palette::kText, 3);
			canvas.fillRect({box.x + 1.5f, box.y + 1.5f, kBox - 3, kBox - 3}, button.isOn ? palette::kGold : palette::kButton, 2);
			const float room = (button.rect.w - kBox - 14) / canvas.textWidth(button.label, size);
			canvas.drawTextIn({box.x + kBox + 3, button.rect.y, button.rect.w - kBox - 12, button.rect.h}, button.label, std::floor(size * std::min(1.0f, room)), color);
		} else if (button.icon) {
			button.icon(canvas, button.rect);
			const bool isHovered = button.rect.contains(m_mouseX, m_mouseY);
			named = isHovered || (button.isOn && !named) ? &button : named;
		} else if (button.color.a > 0) {
			constexpr float kMark = 9;
			constexpr float kNarrow = 100;
			const bool isNarrow = button.rect.w < kNarrow; // va media fila: todo más junto
			const float left = isNarrow ? 19 : 34;
			const float room = (button.rect.w - left - 3) / canvas.textWidth(button.label, size);
			const float fit = isNarrow ? std::min(13.0f, size * std::min(1.0f, room)) : size;
			canvas.fillRect({button.rect.x + (isNarrow ? 5 : kMark), button.rect.y + (button.rect.h - kMark) / 2, kMark, kMark}, button.color, 3);
			canvas.drawText(button.label, fit, button.rect.x + left, button.rect.y + (button.rect.h - 1.35f * fit) / 2, color);
		} else {
			const float room = (button.rect.w - 6) / canvas.textWidth(button.label, size); // si no cabe, más pequeña
			canvas.drawTextIn(button.rect, button.label, std::floor(size * std::min(1.0f, room)), color);
		}
	}
	if (named) {
		canvas.drawTextIn(m_iconName, named->label, 17, palette::kText);
	}
	for (const Label& label : m_labels) {
		if (label.rect.w < 50) {
			canvas.drawTextIn(label.rect, label.text, 17, palette::kGold); // un número entre dos botones
		} else {
			canvas.drawText(label.text, 16, label.rect.x + 2, label.rect.y + 4, palette::kTextDim);
		}
	}
}

void EditorScreen::drawOpenSign(Canvas& canvas, double time) const {
	const std::string text = m_text + (std::fmod(time, 1.0) < 0.6 ? "|" : "");
	if (m_field == Field::Sign) {
		drawSign(canvas, m_editor.signKind, text, kBottom - 24);
	} else if (m_field == Field::Message) {
		drawMessage(canvas, text, kBottom - 24);
	}
}

void EditorScreen::drawField(Canvas& canvas, const Rect& rect, Field field, const std::string& value, const char* hint, double time) {
	const bool isActive = m_field == field;
	canvas.fillRect(rect, isActive ? palette::kButtonSelected : palette::kPanel, 7);
	canvas.fillRect({rect.x + 8, rect.y + rect.h - 4, rect.w - 16, 1}, palette::kTextOff);
	std::string text = isActive ? m_text : value;
	const float size = field == Field::Name ? 20.0f : 16.0f;
	const float room = rect.w - 22;
	if (isActive) {
		text += std::fmod(time, 1.0) < 0.6 ? "|" : "";
		while (canvas.textWidth(text, size) > room) {
			// Al escribir se ve el final: se quita por delante, letra a letra.
			std::size_t next = 1;
			while (next < text.size() && (static_cast<unsigned char>(text[next]) & 0xC0) == 0x80) {
				++next;
			}
			text.erase(0, next);
		}
	}
	const bool isHint = text.empty() && !isActive;
	canvas.drawText(canvas.shorten(isHint ? hint : text, size, room), size, rect.x + 10, rect.y + (rect.h - size * 1.35f) / 2, isHint ? palette::kTextOff : palette::kText);
}

// A qué celdas llegan los disparadores que mueven el agua o cambian la luz, y el que se está poniendo.
std::vector<int> EditorScreen::listReached() const {
	const Blueprint& plan = blueprint();
	std::vector<int> reached(plan.layout.cellCount(), -1);
	const auto fill = [&](Effect effect, int cell) {
		std::vector<std::vector<int>> floors = effect == Effect::Flood ? listFlood(plan, cell) : effect == Effect::Drain ? listDrain(plan, cell) : std::vector<std::vector<int>>{};
		if (effect == Effect::Light) {
			floors.push_back(listRelit(plan, cell));
		}
		for (const std::vector<int>& floor : floors) {
			for (const int next : floor) {
				reached[next] = static_cast<int>(effect);
			}
		}
	};
	for (const TriggerPlan& trigger : plan.triggers) {
		fill(trigger.effect, trigger.target);
	}
	if (m_editor.triggerCell >= 0 && m_marks.hover.cell >= 0) {
		fill(m_editor.effect, m_marks.hover.cell);
	}
	return reached;
}

// Lo que salta en esa celda y lo que pasa en ella porque ha saltado algo en otra.
std::string EditorScreen::describeTriggers(int cell) const {
	std::string text;
	for (const TriggerPlan& trigger : blueprint().triggers) {
		if (trigger.cell == cell || trigger.target == cell) {
			text += (text.empty() ? "" : " · ") + std::string(nameCause(trigger.cause)) + " → " + nameEffect(trigger.effect);
			if (trigger.effect == Effect::Say) {
				text += ": " + trigger.text;
			} else if (trigger.effect == Effect::Ring) {
				text += std::string(": ") + nameNoise(trigger.noise);
			} else if (trigger.effect == Effect::Light) {
				text += std::string(": ") + nameLight(trigger.light);
			} else if (trigger.effect == Effect::Flood || trigger.effect == Effect::Drain) {
				text += " · " + tr("Each floor: {} s", trigger.seconds);
			}
		}
	}
	return text;
}

std::string EditorScreen::helpText() const {
	const auto pointed = std::find_if(m_buttons.begin(), m_buttons.end(), [&](const Button& button) { return !button.help.empty() && button.rect.contains(m_mouseX, m_mouseY); });
	if (pointed != m_buttons.end()) {
		return pointed->help;
	}
	if (m_isInside && m_editor.tool == Tool::Passage) {
		return tr("Click: open the wall, the floor or the ceiling in front of you · Right button: put a wall on that side of your cell");
	}
	if (m_field == Field::Sign) {
		return tr("Write what the sign says · Enter: done · Esc: leave it as it was · With nothing written, it is removed");
	}
	if (m_field == Field::Message) {
		return tr("Write the message · Enter: done · Esc: leave it as it was · With nothing written, it is removed");
	}
	if (m_editor.tool == Tool::Trigger && m_editor.triggerCell >= 0) {
		return m_editor.effect == Effect::Open	   ? tr("Now click next to the wall that opens. If there isn't one, it is put there · Right button: leave it")
			   : m_editor.effect == Effect::Close  ? tr("Now click next to an open way, without a door: a wall comes down there. It never leaves anybody without a way out · Right button: leave it")
			   : m_editor.effect == Effect::Flood  ? tr("Now click on the highest place the water reaches: it fills everything from the lowest floor up to that one · Right button: leave it")
			   : m_editor.effect == Effect::Drain  ? tr("Now click on some water: all that is joined to it goes away, from the highest floor down to that one · Right button: leave it")
			   : m_editor.effect == Effect::Light  ? tr("Now click on the place whose light changes: the cells of that floor joined to it, up to a door or another light · Right button: leave it")
			   : m_editor.effect == Effect::Appear ? tr("Now click on the guard who comes out. Until then, nobody will be there · Right button: leave it")
												   : tr("Now click where it sounds · Right button: leave it");
	}
	if (m_editor.tool == Tool::Trigger) {
		if (const std::string text = describeTriggers(m_marks.hover.cell); !text.empty()) {
			return text;
		}
	}
	if (const SignPlan* const sign = m_editor.tool == Tool::Sign && m_marks.hover.cell >= 0 ? findSign(blueprint(), m_marks.hover.cell, m_marks.hover.direction) : nullptr) {
		return std::string(nameSign(sign->kind)) + ": " + sign->text;
	}
	if (m_editor.tool == Tool::Sound && m_editor.sound == SoundOption::Ambience) {
		return tr("Click, or drag: what is heard all over those cells · Right button: nothing");
	}
	if (m_editor.tool == Tool::Sound && m_editor.sound == SoundOption::Music) {
		return tr("Click, or drag: the music changes in those cells · Right button: the one of the level");
	}
	if (const SoundPlan* const sound = m_editor.tool == Tool::Sound ? findSound(m_marks.hover.cell) : nullptr) {
		return std::string(nameNoise(sound->noise)) + " · " + tr("{} steps", sound->range) + " · " + (sound->isRare ? tr("Now and then") : tr("Always"));
	}
	const std::vector<GuardPlan>& guards = blueprint().guards;
	if (m_marks.guard >= 0 && guards[m_marks.guard].patrol == Patrol::Route) {
		return tr("Click: add a stop to its route · Right button: remove it · Drag the guard: move it");
	}
	if (m_editor.isPasting()) {
		return tr("Click: paste it here, as many times as you like · R: turn it · M: mirror it · Right button: stop pasting");
	}
	const auto hovered = std::find_if(guards.begin(), guards.end(), [&](const GuardPlan& guard) { return guard.cell == m_marks.hover.cell; });
	if (m_editor.tool == Tool::Guard && hovered != guards.end()) {
		return std::string(nameGuard(hovered->kind)) + " · " + nameWits(*hovered) + " · " + nameEyes(*hovered) + " · " + nameToughness(*hovered) + " · " + namePace(*hovered) + (hovered->presence == Presence::Always ? "" : std::string(" · ") + namePresence(*hovered)) + " · " + tr("Drag: move it · Right button: remove");
	}
	if (m_editor.tool == Tool::Guard && !m_editor.character && m_editor.guard() < static_cast<int>(blueprint().guards.size())) {
		const GuardKind kind = blueprint().guards[m_editor.guard()].kind;
		if (kind == GuardKind::Hunter) {
			return tr("A hunter: when another guard is after the player, it goes to cut them off · Right button: remove");
		}
		if (kind == GuardKind::Boss) {
			return tr("A boss: very tough, and it throws three balls of fire in a row. The exit is closed until it falls · Right button: remove");
		}
		if (kind == GuardKind::Wraith) {
			return tr("A wraith: the player can only see it in the mirrors and the puddles, so put some around it · Right button: remove");
		}
		if (kind == GuardKind::Flyer) {
			return tr("A flyer: the shaft of a freight lift is one more way for it, and it shoots balls of fire up and down it · Right button: remove");
		}
		if (kind == GuardKind::Pursuer) {
			return tr("A pursuer: slow, but nothing brings it down, and it is always near. Leave a way around it, and places to hide · Right button: remove");
		}
		if (kind == GuardKind::Zombie) {
			return tr("A zombie: very slow, but it hears well and gets up again unless something heavy finishes it. Put several · Right button: remove");
		}
	}
	return helpOf(m_editor);
}

void EditorScreen::drawStatus(Canvas& canvas, double time) {
	const float room = m_width - 2 * kMargin;
	const bool hasNotice = time < m_noticeUntil;
	canvas.drawText(canvas.shorten(hasNotice ? m_notice : helpText(), 16, room), 16, kMargin, kBottom, hasNotice ? m_noticeColor : palette::kTextDim);

	const bool isFine = m_problems.empty();
	const bool isSerious = !isFine && m_problems[m_problem].isSerious;
	const Rgba& color = isFine ? palette::kGreen : isSerious ? palette::kRed : palette::kGold;
	std::string text = isFine ? tr("No problems: it can be finished") : m_problems[m_problem].text;
	if (m_problems.size() > 1) {
		text += " (" + tr("{} of {}", m_problem + 1, m_problems.size()) + ")";
	}
	canvas.fillRect({kMargin, m_problemRect.y + 7, 12, 12}, color, 6);
	text = canvas.shorten(text, 17, room - 20);
	canvas.drawText(text, 17, kMargin + 20, m_problemRect.y, color);
	const bool isInView = m_view.contains(m_mouseX, m_mouseY);
	const bool hasOptions = (m_editor.tool >= Tool::Exit && m_editor.tool != Tool::Block) || m_editor.tool == Tool::Hatch;
	const char* keys = m_isInside	   ? tr("Wheel: next option · F: flashlight · V: view · F6: test from here · F8: back to the plan")
					   : isInView && m_zoomsOnClick ? tr("Click: closer · Right button: away · Drag or arrows: turn · With Shift, or W A S D: move · Home: as it was")
					   : isInView	   ? tr("Middle button or arrows: turn · With Shift, or W A S D: move · F: center here · Wheel: zoom · Home: as it was")
					   : hasOptions ? tr("Same key again: next option · Wheel: floor · F6: test from here")
									: tr("Wheel: floor · F: see it in 3D · F3: find · F6: test from here · F1: help");
	if (canvas.textWidth(text, 17) + canvas.textWidth(keys, 15) + 44 < room) { // si no caben los dos, importa más el fallo
		canvas.drawText(keys, 15, m_width - kMargin, m_problemRect.y + 2, palette::kTextOff, Align::Right);
	}
}

std::string EditorScreen::describe() const {
	const Blueprint& plan = blueprint();
	const Maze& maze = plan.layout;
	int links = 0;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		links += maze.linkCount(cell);
	}
	std::string text = " herramienta=" + std::to_string(static_cast<int>(m_editor.tool) + 1) + " planta=" + std::to_string(m_floor + 1);
	text += " medidas=" + std::to_string(maze.size[0]) + "x" + std::to_string(maze.size[1]) + "x" + std::to_string(maze.size[2]);
	text += " pasos=" + std::to_string(links / 2) + " cristales=" + std::to_string(plan.crystals.size()) + " vigilantes=" + std::to_string(plan.guards.size());
	text += " armas=" + std::to_string(plan.items.size()) + " personajes=" + (plan.characters ? std::to_string(plan.characters->size()) : std::string("solos"));
	text += " objetos=" + (plan.props ? std::to_string(plan.props->size()) : std::string("solos"));
	text += " puertas=" + std::to_string(plan.doors.size()) + " oscuras=" + std::to_string(std::count(plan.lights.begin(), plan.lights.end(), Light::Dark)) + " linterna=" + std::to_string(plan.flashlight) + " niebla=" + std::to_string(std::count(plan.foggy.begin(), plan.foggy.end(), true)) + " gas=" + std::to_string(std::count_if(plan.gases.begin(), plan.gases.end(), [](Gas gas) { return gas != Gas::None; })) + " agua=" + std::to_string(std::count_if(plan.waters.begin(), plan.waters.end(), [](Water water) { return water != Water::None; }));
	text += " sonidos=" + std::to_string(plan.sounds.size()) + " musica=" + std::to_string(static_cast<int>(plan.music)) + "/" + std::to_string(plan.song);
	text += " carteles=" + std::to_string(plan.signs.size()) + " disparadores=" + std::to_string(plan.triggers.size());
	text += " cambios=" + std::to_string(hasChanges()) + " fallos=" + std::to_string(m_problems.size()) + " lista=" + std::to_string(m_isListOpen) + " buscado=" + std::to_string(m_found) + " nombre=" + plan.name;
	return text;
}

} // namespace meshmaze
