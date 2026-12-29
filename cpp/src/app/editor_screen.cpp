#include "app/editor_screen.h"

#include "app/hud.h"
#include "app/palette.h"
#include "app/scene_builder.h"
#include "core/language.h"
#include "core/letters.h"
#include "core/lock.h"
#include "core/teleport.h"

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
constexpr float kPropRow = 21; // y en la de los objetos, la más larga
constexpr float kTriggerRow = 19; // los disparadores, con sus dos listas
constexpr float kSmallGap = 2;
constexpr float kTop = 54;		// donde acaba la barra de arriba
constexpr float kBottom = 664; // y donde empieza la de abajo
constexpr double kNoticeSeconds = 4;
constexpr double kNoiseSeconds = 5; // lo que se oye un sonido al elegirlo
constexpr double kInsidePace = 2; // dentro del nivel se vuela más deprisa que jugando
constexpr double kTurnSpeed = 0.008; // radianes por unidad arrastrada
constexpr float kPickReach = 18;	 // lo lejos que se puede pinchar del punto de una celda, en 3D
constexpr std::size_t kNameLimit = 60; // en bytes
constexpr std::size_t kTipLimit = 110;

struct ToolText {
	const char* name;
	const char* help;
};

ToolText textOf(Tool tool) {
	const ToolText texts[] = {
		{tr("Passages"), tr("Drag to open a corridor; with the right button, to close it. A click next to a wall removes it or puts it back")},
		{tr("Ways up, floor"), tr("Click: open the way to the floor above · Right button: close it")},
		{tr("Start"), tr("Click, or drag: the player starts here")},
		{tr("Exit"), tr("Click, or drag: the player wins here")},
		{tr("Items, barrels"), tr("Click, or drag: put the one chosen on the left · Right button: remove")},
		{tr("Characters"), tr("Click: add the one chosen on the left · Drag: move it · Right button: remove it")},
		{tr("Doors, windows"), tr("Click near a side, or on ▲ ▼: the door · In the middle: its key; again, a lever, a timed one or a target · Right button: remove")},
		{tr("Walls, outdoors"), tr("Click, or drag: what the walls of the cell are made of · Right button: plain")},
		{tr("Objects"), tr("Click near a wall: put it there; on one already there, the next model · Drag: one per cell · Right button: remove")},
		{tr("Light"), tr("Click, or drag: how much light there is · Right button: lit")},
		{tr("Copy, paste"), tr("Drag: choose a piece of the floor, to copy it, cut it or empty it · Right button: forget it")},
		{tr("Sounds, music"), tr("Click: put the sound chosen on the left; it is heard along the corridors · Drag: move it · Right button: remove")},
		{tr("Signs"), tr("Click next to a wall: write a sign on it, or change the one there is. It is read by standing in front · Right button: remove")},
		{tr("Triggers"), tr("Click the cell where it goes off and then, on what it does. Each one, only once in a game · Right button: remove")},
		{tr("Crooked walls"), tr("Drag a corner: its walls go with it, at any angle, on every floor · Right button: put it back")},
	};
	static_assert(std::size(texts) == kToolCount);
	return texts[static_cast<int>(tool)];
}

} // namespace

EditorScreen::EditorScreen(const Blueprint& blueprint, const std::string& path, const std::optional<Blueprint>& copiedBlock) : m_editor(blueprint), m_path(path) {
	m_editor.setCopiedBlock(copiedBlock);
	m_floor = blueprint.layout.cellOf(blueprint.layout.start)[1];
	m_look.pitch = mapPitchFor(blueprint.layout) - 0.2;
	refresh();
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
	}

	m_marks.wayOut = m_isWayShown ? m_wayOut : std::vector<int>{};
	m_marks.hoverColor = m_editor.tool == Tool::Lock ? palette::lockRgba(m_editor.lock) : palette::kText;
	m_marks.selection = isPlacingBlock() ? m_editor.pasteArea(m_marks.hover.cell) : m_editor.isPasting() ? std::nullopt : m_editor.tool == Tool::Corner ? m_editor.roundArea() : m_editor.selection();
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

	// Arriba: el nombre y las órdenes.
	float right = width - kMargin;
	const auto addCommand = [&](const char* label, float size, bool isEnabled, std::function<void()> press) {
		right -= size;
		addButton({right, 10, size, 34}, label, std::move(press), false, isEnabled);
		right -= kGap;
	};
	addCommand(tr("Close"), 68, true, [this] { m_request = Request::Leave; });
	addCommand(hasChanges() || m_path.empty() ? tr("Save") : tr("Saved"), 92, hasChanges() || m_path.empty(), [this] { m_request = Request::Save; });
	addCommand(tr("Test · F5"), 112, true, [this] { requestTest(false); });
	addCommand(tr("Fly · F7"), 104, true, [this] { requestFlight(); });
	addCommand(tr("Inside · F8"), 118, true, [this] { toggleInside(); });
	addCommand(tr("Redo"), 84, m_editor.canRedo(), [this] { showCell(m_editor.redo()); });
	addCommand(tr("Undo"), 92, m_editor.canUndo(), [this] { showCell(m_editor.undo()); });
	m_nameRect = {kMargin, 10, std::min(right - kMargin - 8, 460.0f), 34};

	placeTools();

	// En medio y a la derecha: el plano y el 3D, uno grande y otro pequeño.
	const float sideWidth = std::clamp(width * 0.24f, 232.0f, 340.0f);
	const float sideLeft = width - kMargin - sideWidth;
	const float floorsLeft = kMargin + kToolWidth + 14;
	const Rect small = {sideLeft, kTop, sideWidth, std::min(sideWidth * 0.8f, 240.0f)};
	const Rect large = {floorsLeft + 38, kTop, sideLeft - 14 - floorsLeft - 38, kBottom - kTop - 4};
	m_plan.place(m_isViewLarge ? small : large, maze);
	m_view = m_isViewLarge ? large : small;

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
	placeSettings(sideLeft, small.y + small.h + 8, sideWidth);

	m_problemRect = {kMargin, kBottom + 26, width - 2 * kMargin, 26};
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
	const Blueprint& plan = blueprint();
	// Las listas largas van más apretadas, para que quepan.
	const bool isLong = m_editor.tool == Tool::Lock || m_editor.tool == Tool::Hatch || m_editor.tool == Tool::Material;
	const float height = m_editor.tool == Tool::Hatch ? kSmallRow - 6 : isLong ? kSmallRow : kRow;
	const auto addSample = [&](const std::string& label, const Rgba& color, bool isOn, std::function<void()> press) {
		addButton({x, y, width, height}, label, std::move(press), isOn);
		m_buttons.back().color = color;
		y += height + (isLong ? kSmallGap : kGap);
	};
	if (m_editor.tool == Tool::Hatch) {
		addSample(tr("Way up"), palette::kPlanHatch, m_editor.way == kLadderWay, [this] { m_editor.way = kLadderWay; });
		addSample(tr("Lift"), {palette::kLiftEdge[0], palette::kLiftEdge[1], palette::kLiftEdge[2]}, m_editor.way == kLiftWay, [this] { m_editor.way = kLiftWay; });
		addSample(tr("Stairs"), {palette::kStair[0], palette::kStair[1], palette::kStair[2]}, m_editor.way == kStairWay, [this] { m_editor.way = kStairWay; });
		addSample(tr("Ramp"), {palette::kStair[0], palette::kStair[1], palette::kStair[2]}, m_editor.way == kRampWay, [this] { m_editor.way = kRampWay; });
		addSample(tr("Freight lift"), {palette::kHoist[0], palette::kHoist[1], palette::kHoist[2]}, m_editor.way == kHoistWay, [this] { m_editor.way = kHoistWay; });
		addSample(tr("Moving platform"), {palette::kRaft[0], palette::kRaft[1], palette::kRaft[2]}, m_editor.way == kRaftWay, [this] { m_editor.way = kRaftWay; });
		// Las opciones que van juntas en una fila: el nombre y un botón de cada color.
		constexpr float kName = 112;
		const float size = (width - kName - (kMaxTeleports - 1) * kSmallGap) / kMaxTeleports;
		const auto addColors = [&](const char* name, const std::vector<std::pair<int, Color3>>& options) {
			m_labels.push_back({{x + 6, y - 5, kName, height}, name});
			for (std::size_t i = 0; i < options.size(); ++i) {
				const auto& [way, color] = options[i];
				const float left = x + width - static_cast<float>(options.size() - i) * (size + kSmallGap) + kSmallGap;
				addButton({left, y, size, height}, "", [this, way] { m_editor.way = way; }, m_editor.way == way);
				m_buttons.back().icon = [color](Canvas& canvas, const Rect& rect) { canvas.fillRect({rect.x + 4, rect.y + 4, rect.w - 8, rect.h - 8}, {color[0], color[1], color[2]}, 4); };
			}
			y += height + kSmallGap;
		};
		std::vector<std::pair<int, Color3>> teleports;
		for (int i = 0; i < kMaxTeleports; ++i) {
			teleports.push_back({kTeleportWay + i, palette::kTeleports[i]});
		}
		addColors(tr("Teleporter"), teleports);
		addSample(tr("Burning floor"), {palette::kFire[0], palette::kFire[1], palette::kFire[2]}, m_editor.way == kFireWay, [this] { m_editor.way = kFireWay; });
		const auto waterOption = [](Water water) { return std::pair{kWaterWay + static_cast<int>(water) - 1, palette::waterColor(water)}; };
		addColors(tr("Water"), {waterOption(Water::Deep), waterOption(Water::ToxicDeep)});
		addColors(tr("Pond"), {waterOption(Water::Pond), waterOption(Water::ToxicPond)});
		addSample(tr("Crusher"), {palette::kCrusher[0], palette::kCrusher[1], palette::kCrusher[2]}, m_editor.way == kCrusherWay, [this] { m_editor.way = kCrusherWay; });
		addSample(tr("Current"), {palette::kBubble[0], palette::kBubble[1], palette::kBubble[2]}, m_editor.way == kCurrentWay, [this] { m_editor.way = kCurrentWay; });
		addSample(tr("Low passage"), {palette::kLow[0], palette::kLow[1], palette::kLow[2]}, m_editor.way == kLowWay, [this] { m_editor.way = kLowWay; });
		addSample(tr("Tall room"), {palette::kHall[0], palette::kHall[1], palette::kHall[2]}, m_editor.way == kHallWay, [this] { m_editor.way = kHallWay; });
		std::vector<std::pair<int, Color3>> raises;
		std::vector<std::pair<int, Color3>> drops;
		for (int i = 0; i < kTallestRaise; ++i) {
			raises.push_back({kRaiseWay + i, palette::kRaises[i]});
			drops.push_back({kDropWay + i, palette::kDrops[i]});
		}
		addColors(tr("Raised floor"), raises);
		addColors(tr("Lower ceiling"), drops);
	} else if (m_editor.tool == Tool::Exit) {
		addSample(tr("The exit"), palette::kGold, !m_editor.putsSecretExit, [this] { m_editor.putsSecretExit = false; });
		addSample(tr("Secret exit"), {palette::kSecret[0], palette::kSecret[1], palette::kSecret[2]}, m_editor.putsSecretExit, [this] { m_editor.putsSecretExit = true; });
	} else if (m_editor.tool == Tool::Material) {
		for (const Material material : kCellMaterials) {
			const Color3& color = palette::kMaterials[static_cast<int>(material)];
			addSample(nameMaterial(material), {color[0], color[1], color[2]}, m_editor.ceiling == CeilingShape::Flat && m_editor.material == material, [this, material] {
				m_editor.material = material;
				m_editor.ceiling = CeilingShape::Flat;
			});
		}
		// Los techos con forma, en una fila: el nombre y un botón con dibujo por cada uno.
		constexpr float kName = 76;
		constexpr int kShapes = kCeilingShapeCount - 1;
		const float size = (width - kName - (kShapes - 1) * kGap) / kShapes;
		m_labels.push_back({{x + 6, y - 1, kName, height}, tr("Ceiling")});
		for (int i = 0; i < kShapes; ++i) {
			const auto shape = static_cast<CeilingShape>(i + 1);
			addButton({x + kName + static_cast<float>(i) * (size + kGap), y, size, height}, "", [this, shape] { m_editor.ceiling = shape; }, m_editor.ceiling == shape);
			m_buttons.back().icon = [shape](Canvas& canvas, const Rect& rect) {
				const Color3& color = palette::kCeiling;
				drawCeilingMark(canvas, {rect.x + 2, rect.y + 2, rect.w - 4, rect.h - 4}, shape, East, {color[0], color[1], color[2]});
			};
		}
		y += height + kSmallGap;
	} else if (m_editor.tool == Tool::Corner) {
		const char* const names[] = {tr("Move a corner"), tr("Round a room"), tr("Straight line")};
		static_assert(std::size(names) == kCornerOptionCount);
		for (int i = 0; i < kCornerOptionCount; ++i) {
			const auto option = static_cast<CornerOption>(i);
			addButton({x, y, width, height}, names[i], [this, option] { m_editor.corner = option; }, m_editor.corner == option);
			y += height + kGap;
		}
	} else if (m_editor.tool == Tool::Prop) {
		const bool isAutomatic = !plan.props;
		addButton({x, y, width, kSmallRow}, tr("Automatic"), [this, isAutomatic] { m_editor.setOwnProps(isAutomatic); }, isAutomatic);
		y += kSmallRow + 2 * kSmallGap;
		const float half = (width - kSmallGap) / 2; // de dos en dos, que son muchos
		for (int i = 0; i < kPropKindCount - kLampKindCount; ++i) {
			const auto kind = static_cast<PropKind>(i);
			const Rect rect = {x + static_cast<float>(i % 2) * (half + kSmallGap), y + static_cast<float>(i / 2) * (kPropRow + kSmallGap), half, kPropRow};
			addButton(rect, nameProp(kind), [this, kind] { m_editor.prop = kind; }, m_editor.prop == kind);
			m_buttons.back().color = palette::kProps[i];
		}
	} else if (m_editor.tool == Tool::Light) {
		constexpr float kLightRow = 22;
		const auto shadeOf = [](Light light) {
			const auto shade = static_cast<float>(0.12 + 0.88 * brightnessOf(light));
			return Rgba{shade, shade, shade};
		};
		// Las opciones que van juntas en una fila: el nombre y, al lado, un botón con dibujo por cada una.
		const auto addTrio = [&](LightOption first, const char* name, const std::function<void(Canvas&, const Rect&, int)>& draw) {
			constexpr float kName = 76;
			const float size = (width - kName - 2 * kGap) / 3;
			m_labels.push_back({{x + 6, y - 2, kName, kLightRow}, name});
			for (int i = 0; i < 3; ++i) {
				const auto option = static_cast<LightOption>(static_cast<int>(first) + i);
				addButton({x + kName + static_cast<float>(i) * (size + kGap), y, size, kLightRow}, "", [this, option] { m_editor.light = option; }, m_editor.light == option);
				m_buttons.back().icon = [draw, i](Canvas& canvas, const Rect& rect) { draw(canvas, {rect.x + 6, rect.y + 6, rect.w - 12, rect.h - 12}, i); };
			}
			y += kLightRow + kSmallGap;
		};
		const std::pair<const char*, Rgba> options[] = {
			{nameLight(Light::Lit), shadeOf(Light::Lit)},
			{nameLight(Light::Dim), shadeOf(Light::Dim)},
			{nameLight(Light::Dark), shadeOf(Light::Dark)},
			{nameLight(Light::Flickering), {0.95f, 0.85f, 0.45f}},
			{tr("Fog"), {palette::kFog[0], palette::kFog[1], palette::kFog[2]}},
		};
		const auto addOption = [&](LightOption option, const char* name, const Rgba& color) {
			addButton({x, y, width, kLightRow}, name, [this, option] { m_editor.light = option; }, m_editor.light == option);
			m_buttons.back().color = color;
			y += kLightRow + kSmallGap;
		};
		for (std::size_t i = 0; i < std::size(options); ++i) {
			addOption(static_cast<LightOption>(i), options[i].first, options[i].second);
		}
		addTrio(LightOption::GreenGas, tr("Gas"), [](Canvas& canvas, const Rect& rect, int color) {
			const Color3& gas = palette::kGases[1 + color];
			canvas.fillRect(rect, {gas[0], gas[1], gas[2]}, 5);
		});
		addOption(LightOption::Flashlight, tr("Flashlight"), {0.6f, 0.62f, 0.68f});
		// Encendida, apagada y floja: esta, a trozos.
		const auto addLamps = [&](LightOption first, PropKind kind) {
			addTrio(first, nameProp(kind), [color = palette::kProps[static_cast<int>(kind)]](Canvas& canvas, const Rect& rect, int state) {
				if (state < 2) {
					canvas.fillRect(rect, state == 0 ? color : palette::kLampOff, 5);
					return;
				}
				for (int part = 0; part < 3; ++part) {
					canvas.fillRect({rect.x + static_cast<float>(part) * rect.w * 0.37f, rect.y, rect.w * 0.26f, rect.h}, color, 1);
				}
			});
		};
		addLamps(LightOption::Lamp, PropKind::Lamp);
		addLamps(LightOption::Sconce, PropKind::Sconce);
	} else if (m_editor.tool == Tool::Crystal) {
		// Son muchas para una lista: van en una rejilla, con su dibujo.
		constexpr int kColumns = 5;
		constexpr float kIconRow = 36;
		const float size = (width - (kColumns - 1) * kGap) / kColumns;
		int slot = 0;
		const auto addIcon = [&](const char* name, bool isOn, std::function<void()> press, std::function<void(Canvas&, const Rect&)> icon) {
			const Rect rect = {x + static_cast<float>(slot % kColumns) * (size + kGap), y + static_cast<float>(slot / kColumns) * (kIconRow + kGap), size, kIconRow};
			addButton(rect, name, std::move(press), isOn);
			m_buttons.back().icon = std::move(icon);
			++slot;
		};
		addIcon(tr("Crystal"), !m_editor.item, [this] { m_editor.item.reset(); }, [](Canvas& canvas, const Rect& rect) { canvas.drawTextIn(rect, "◆", 26, palette::kCyan); });
		const char* names[] = {
			nameWeapon(Weapon::Pistol), nameWeapon(Weapon::Shotgun), tr("Ammunition"), tr("Explosive barrel"), tr("Idol: final escape"), tr("Invisibility"), tr("Night vision"), tr("Floor plan"), tr("Friend"),
			tr("Medikit"), tr("Extra heart"), tr("Armor"), tr("Protective suit"), tr("Strength"),
			nameWeapon(Weapon::Axe), nameWeapon(Weapon::Plasma), nameWeapon(Weapon::Launcher), tr("Bottles to throw"), tr("Fountain"), tr("Trapped person"), tr("Security camera"), tr("Gas mask"), tr("Broken cable"),
		};
		static_assert(std::size(names) == kItemKindCount);
		for (int i = 0; i < kItemKindCount; ++i) {
			const auto kind = static_cast<ItemKind>(i);
			addIcon(names[i], m_editor.item == kind, [this, kind] { m_editor.item = kind; }, [kind](Canvas& canvas, const Rect& rect) {
				drawItemIcon(canvas, rect.x + (rect.w - 30) / 2, rect.y + rect.h / 2, kind, palette::kItems[static_cast<int>(kind)]);
			});
		}
		y += static_cast<float>((slot + kColumns - 1) / kColumns) * (kIconRow + kGap);
		m_iconName = {x, y, width, 24};
		y += 26;
		if (plan.idolCell() >= 0) {
			const std::string time = plan.escapeSeconds == 0 ? tr("automatic") : tr("{} s", plan.escapeSeconds);
			addButton({x, y + 4, width, kSmallRow}, tr("Escape") + (": " + time), [this] { m_editor.changeEscape(); }, false);
		}
	} else if (m_editor.tool == Tool::Lock) {
		for (int color = 0; color < kLockOptionCount; ++color) {
			const char* others[] = {tr("no key"), tr("secret"), tr("cracked"), tr("ambush"), tr("window"), tr("no glass"), tr("low wall"), tr("nail trap")};
			static_assert(kMaxDoors + std::size(others) == kLockOptionCount);
			const char* name = color < kMaxDoors ? nameLock(color) : others[color - kMaxDoors];
			addSample(name, palette::lockRgba(color), m_editor.lock == color, [this, color] { m_editor.lock = color; });
		}
	} else if (m_editor.tool == Tool::Sound) {
		placeSoundOptions(x, y, width);
	} else if (m_editor.tool == Tool::Trigger) {
		placeTriggerOptions(x, y, width);
	} else if (m_editor.tool == Tool::Sign) {
		for (int i = 0; i < kSignKindCount; ++i) {
			const auto kind = static_cast<SignKind>(i);
			addSample(nameSign(kind), palette::kSignMarks[i], m_editor.signKind == kind, [this, kind] { m_editor.signKind = kind; });
			m_buttons.back().keepsText = true;
		}
	} else if (m_editor.tool == Tool::Block) {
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
	} else if (m_editor.tool == Tool::Guard) {
		// Dos listas en una: los vigilantes, con la ronda del elegido, y los inofensivos. Va más apretada, para que quepa.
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
		for (int i = 0; i < std::min(count + 1, kMaxGuards); ++i) {
			const Rect rect = {x + static_cast<float>(i) * (size + kGap), y, size, kSmallRow};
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
			// Su ronda, en una fila, y su clase, de tres en tres.
			const GuardPlan& guard = plan.guards[m_editor.guard()];
			const char* patrols[] = {tr("Random"), tr("Still"), tr("Route")};
			for (int i = 0; i < 3; ++i) {
				const auto patrol = static_cast<Patrol>(i);
				addButton({x + static_cast<float>(i) * (size + kGap), y, size, kSmallRow}, patrols[i], [this, patrol] { m_editor.setPatrol(patrol); }, guard.patrol == patrol);
			}
			y += kSmallRow + kSmallGap;
			const char* kinds[] = {tr("Common"), tr("Spider"), tr("Shooter"), tr("Hunter"), tr("Boss"), tr("Wraith"), tr("Flyer")};
			static_assert(std::size(kinds) == kGuardKindCount);
			for (int i = 0; i < kGuardKindCount; ++i) {
				const auto kind = static_cast<GuardKind>(i);
				addButton({x + static_cast<float>(i % 3) * (size + kGap), y, size, kSmallRow}, kinds[i], [this, kind] { m_editor.setGuardKind(kind); }, guard.kind == kind);
				y += i % 3 == 2 || i == kGuardKindCount - 1 ? kSmallRow + kSmallGap : 0;
			}
		}
		addTitle(tr("Harmless"));
		const bool isAutomatic = !plan.characters;
		addRow(tr("Automatic"), isAutomatic, [this, isAutomatic] { m_editor.setOwnCharacters(isAutomatic); });
		for (int i = 0; i < kCharacterKindCount; ++i) {
			const auto kind = static_cast<CharacterKind>(i);
			addRow(nameCharacter(kind), m_editor.character == kind, [this, kind] { m_editor.character = kind; });
			m_buttons.back().color = palette::kCharacters[i];
		}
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
	addButton({x, y, width, kRow}, m_isViewLarge ? tr("Larger plan · Tab") : tr("Larger 3D · Tab"), [this] { m_isViewLarge = !m_isViewLarge; });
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
}

const SoundPlan* EditorScreen::findSound(int cell) const {
	const std::vector<SoundPlan>& sounds = blueprint().sounds;
	const auto found = std::find_if(sounds.begin(), sounds.end(), [&](const SoundPlan& sound) { return sound.cell == cell; });
	return found == sounds.end() ? nullptr : &*found;
}

Tune EditorScreen::tune() const {
	return m_isTuneHeard ? m_editor.tune : m_isInside ? blueprint().tuneAt(cellInside()) : blueprint().music;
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
	if (m_marks.hover.cell == cell && m_problems.size() > 1) {
		m_problem = (m_problem + 1) % m_problems.size();
	}
	showCell(m_problems[m_problem].cell);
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

void EditorScreen::finishSave(const std::string& path) {
	if (path.empty()) {
		notify(tr("It could not be saved"), palette::kRed);
		return;
	}
	m_path = path;
	m_editor.markSaved();
	notify(tr("Saved to My levels"), palette::kGreen);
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
	if (isTyping() && isCtrl && key == SDL_SCANCODE_S) {
		finishTyping(true);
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
			m_request = Request::Save;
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
		if (m_editor.isPasting()) {
			m_editor.stopPasting();
		} else {
			m_request = Request::Leave;
		}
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

Camera EditorScreen::viewCamera() const {
	const Cell& size = blueprint().layout.size;
	const Vec3 center = {size[0] / 2.0, size[1] / 2.0, size[2] / 2.0};
	// `length(center)` es medio laberinto en diagonal: desde aquí se ve entero, se gire como se gire.
	const double narrowness = std::min(1.0f, m_view.w / m_view.h); // si es más alta que ancha, desde más lejos
	return {center - basisOf(m_look).forward * (length(center) * 1.65 / narrowness * m_zoom), m_look};
}

// La celda cuyo punto cae bajo el ratón en el 3D, o -1. Durante un trazo solo valen la celda por la que va
// y sus vecinas: así no salta a otra que esté detrás.
int EditorScreen::pickCell(float x, float y) const {
	const Maze& maze = blueprint().layout;
	const Matrix matrix = viewProjectionOf(viewCamera(), m_view.w / m_view.h);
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
	if (m_editor.tool == Tool::Corner) {
		return m_view.contains(x, y) ? Spot{} : m_plan.pointAt(x, y, blueprint().layout, m_floor); // en el 3D no se sabe qué esquina es
	}
	if (m_view.contains(x, y)) {
		return {pickCell(x, y), -1};
	}
	Spot spot = m_plan.spotAt(x, y, blueprint().layout, m_floor, m_editor.tool == Tool::Lock);
	if (!m_editor.usesSides()) {
		spot.direction = -1; // solo le importa la celda
	}
	return spot;
}

void EditorScreen::pressMouse(float x, float y, bool isRight) {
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
	const Spot spot = spotAt(x, y);
	if (spot.cell >= 0) {
		m_marks.hover = spot;
		m_floor = blueprint().layout.cellOf(spot.cell)[1]; // en el 3D se puede pinchar en cualquier planta
		if (isRight || !click(spot)) {
			m_editor.press(spot, isRight);
		}
	} else if (m_view.contains(x, y)) {
		m_isTurning = true;
	}
}

void EditorScreen::moveMouse(float x, float y) {
	const float moveX = x - m_mouseX;
	const float moveY = y - m_mouseY;
	m_mouseX = x;
	m_mouseY = y;
	if (m_isTurning) {
		m_look.yaw += moveX * kTurnSpeed;
		m_look.pitch = std::clamp(m_look.pitch - moveY * kTurnSpeed, -1.55, 1.55);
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
	m_isTurning = false;
	m_editor.release();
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
		m_zoom = std::clamp(m_zoom * std::exp(-0.12 * steps), 0.2, 2.5);
	} else if (m_plan.area().contains(m_mouseX, m_mouseY)) {
		selectFloor(m_floor + (steps > 0) - (steps < 0)); // con 0 es que la ha movido hacia un lado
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
	const int cell = m_marks.hover.cell >= 0 ? m_marks.hover.cell : maze.start;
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
	const Spot& spot = m_marks.hover;
	if (spot.cell < 0) {
		return scene;
	}
	// Un marco en la pared que se señala o, si es la celda, en su suelo.
	const int side = spot.direction < 0 ? static_cast<int>(Down) : spot.direction;
	if (const Maze& maze = blueprint().layout; axisOf(side) != 1 && maze.isBentWall(spot.cell, side)) {
		const double half = 0.44 * maze.lineOf(spot.cell, side).span();
		const auto cornerOf = [&](int turn) { return maze.pointOnWall(spot.cell, side, turn == 1 || turn == 2 ? half : -half, turn >= 2 ? 0.94 : 0.06, 0.03); };
		for (int turn = 0; turn < 4; ++turn) {
			scene.addLine(cornerOf(turn), cornerOf((turn + 1) % 4), {m_marks.hoverColor.r, m_marks.hoverColor.g, m_marks.hoverColor.b}, 4);
		}
		return scene;
	}
	Vec3 center = centerOf(blueprint().layout.cellOf(spot.cell));
	Vec3 half = {0.44, 0.44, 0.44};
	center[axisOf(side)] += 0.47 * signOf(side);
	half[axisOf(side)] = 0;
	center[1] += side == Down ? blueprint().layout.raiseOf(spot.cell) : side == Up ? blueprint().layout.ceilingOf(spot.cell) - 1 : 0;
	scene.addBox(center, half, {m_marks.hoverColor.r, m_marks.hoverColor.g, m_marks.hoverColor.b}, 4);
	return scene;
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
	if (m_isInside) {
		return buildInside(time, settings);
	}
	const Blueprint& plan = blueprint();
	const Maze& maze = plan.layout;
	const Camera camera = viewCamera();
	const Vec3 center = {maze.size[0] / 2.0, maze.size[1] / 2.0, maze.size[2] / 2.0};
	Scene scene = buildMapScene(*m_preview, m_look, length(camera.eye - center), MapScope::Everything, time, m_floor);

	scene.addCube(centerOf(maze.cellOf(maze.start)), 0.26, 0, palette::kPlayer, 2);
	markUnfinished(scene);
	const auto addTrail = [&](const std::vector<int>& cells, const Color3& color) {
		for (std::size_t i = 1; i < cells.size(); ++i) {
			if (!maze.areLinked(cells[i - 1], cells[i])) {
				continue; // va por un teletransporte
			}
			scene.addLine(centerOf(maze.cellOf(cells[i - 1])), centerOf(maze.cellOf(cells[i])), color, 6);
		}
	};
	addTrail(m_marks.wayOut, palette::kVisited);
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
	if (m_editor.tool == Tool::Guard) {
		for (const CharacterPlan& character : m_marks.characters) {
			const Rgba& color = palette::kCharacters[static_cast<int>(character.kind)];
			scene.addPoint(centerOf(maze.cellOf(character.cell)), {color.r, color.g, color.b}, 0.3);
		}
	}
	addTrail(m_marks.route, palette::kGuard);
	markSounds(scene);
	markSigns(scene);
	markTriggers(scene);
	// Dónde acaba cada planta; la del plano, enmarcada, y la celda que se señala.
	for (int floor = 1; floor < maze.size[1]; ++floor) {
		scene.addBox({center[0], static_cast<double>(floor), center[2]}, {center[0], 0, center[2]}, palette::kFrame, 1);
	}
	if (maze.size[1] > 1) {
		scene.addBox({center[0], m_floor + 0.5, center[2]}, {center[0], 0.5, center[2]}, palette::kFloorFrame, 2);
	}
	if (m_marks.selection) {
		const BlockArea& area = *m_marks.selection;
		const Vec3 half = {area.width / 2.0, 0.5, area.depth / 2.0};
		scene.addBox(Vec3{static_cast<double>(area.corner[0]), static_cast<double>(area.corner[1]), static_cast<double>(area.corner[2])} + half, half, palette::kNearby, 3);
	}
	if (m_marks.hover.cell >= 0) {
		scene.addCube(centerOf(maze.cellOf(m_marks.hover.cell)), 0.4, 0, palette::kNearby, 2.5);
	}
	return scene;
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
	drawButtons(canvas);
	drawField(canvas, m_nameRect, Field::Name, blueprint().name, tr("Type a name here"), time);
	drawField(canvas, m_tipRect, Field::Tip, blueprint().tip, tr("None"), time);
	drawOpenSign(canvas, time);
	drawStatus(canvas, time);
}

// Los botones y los textos que van entre ellos.
void EditorScreen::drawButtons(Canvas& canvas) const {
	const Button* named = nullptr;
	for (const Button& button : m_buttons) {
		canvas.fillRect(button.rect, button.isOn ? palette::kButtonSelected : palette::kButton, 7);
		const Rgba& color = button.isEnabled ? palette::kText : palette::kTextOff;
		const float size = std::min(17.0f, button.rect.h * 0.7f);
		if (button.icon) {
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
	if (m_editor.tool == Tool::Hatch && m_editor.way == kLiftWay) {
		return tr("Click: a lift to the floor above. It needs floor under it, and only moves with gravity · Right button: close the way");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way == kHoistWay) {
		return tr("Click: the shaft of a freight lift to the floor above. One on top of another make a longer one. It needs gravity, and a way out at the bottom · Right button: close the way");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way == kRaftWay) {
		return tr("Click on burning floor or a pond: a platform comes and goes over it, in a straight line. Another click turns it · Right button: remove");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way == kFireWay) {
		return tr("Click, or drag: the floor burns. One cell can be crossed; two in a row cost a heart · Right button: remove");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way == kCrusherWay) {
		return tr("Click: the ceiling comes down every few seconds. In a corridor without doors, windows or other crushers beside it · Right button: remove");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way == kLowWay) {
		return tr("Click, or drag: the ceiling is so low that you have to crouch. Big guards don't fit; spiders do. It needs gravity · Right button: remove");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way == kStairWay) {
		return tr("Click: stairs that you walk up, and come out one cell further on · Another click turns them · Side by side, wider ones. They need gravity · Right button: remove");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way == kRampWay) {
		return tr("Click: a ramp that comes out one cell further on, or stairs into a ramp · Another click turns it · Side by side, a wider one. It needs gravity · Right button: remove");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way == kRaiseWay) {
		return tr("Click, or drag: a step: the floor is a little higher, and you walk up onto it. It needs gravity · Right button: remove");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way == kRaiseWay + 1) {
		return tr("Click, or drag: a platform, twice as high as a step: you jump onto it, or go up from a step. It needs gravity · Right button: remove");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way >= kRaiseWay && m_editor.way < kDropWay) {
		return tr("Click, or drag: a floor three steps up: put a lower one beside it first, to get onto it. Under a ceiling you crouch · Right button: remove");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way >= kDropWay) {
		return tr("Click, or drag: the ceiling comes down, one, two or three steps. With three, counting those of the floor, you crouch · Right button: remove");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way == kHallWay) {
		return tr("Drag over the floor above a room: the room goes on up there. A cell with no way in is just air; the others are a balcony. It needs gravity · Right button: remove");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way == kCurrentWay) {
		return tr("Drag: water that flows that way, and carries the player along · Click: turns it, also up and down · Right button: stops it");
	}
	if (m_editor.tool == Tool::Hatch && m_editor.way >= kWaterWay) {
		switch (m_editor.water()) {
		case Water::Pond:
			return tr("Click, or drag: water up to the knees. It slows the player down, and the guards nearby hear the splashing · Right button: remove");
		case Water::ToxicPond:
			return tr("Click, or drag: toxic water up to the knees. Two cells can be crossed; three in a row cost a heart · Right button: remove");
		case Water::ToxicDeep:
			return tr("Click, or drag: toxic water up to the ceiling. Leave a protective suit before it · Right button: remove");
		default:
			return tr("Click, or drag: water up to the ceiling. The player swims, for as long as the air lasts, and guards don't go in · Right button: remove");
		}
	}
	if (m_editor.tool == Tool::Exit && m_editor.putsSecretExit) {
		return tr("Click, or drag: another way to finish, with no sign that leads to it. Hide it behind a secret door · Right button: remove");
	}
	if (m_editor.putsTeleports()) {
		return tr("Click twice, in two cells: you go into one and come out of the other · Drag: move it · Right button: remove");
	}
	if (m_editor.tool == Tool::Light && m_editor.light == LightOption::Fog) {
		return tr("Click, or drag: fog. Neither the player nor the guards see far through it · Right button: remove");
	}
	if (m_editor.tool == Tool::Light && isGas(m_editor.light)) {
		return tr("Click, or drag: toxic gas. It hides whoever is in it, and takes hearts from the player without a mask. The colors are all alike · Right button: remove");
	}
	if (m_editor.tool == Tool::Light && m_editor.light == LightOption::Flashlight) {
		return tr("Click, or drag: the player finds it here · Right button: remove it, and the player carries it from the start");
	}
	if (m_editor.tool == Tool::Light && m_editor.light > LightOption::Flashlight) {
		switch (m_editor.light) {
		case LightOption::LampOff:
		case LightOption::SconceOff:
			return tr("Click: one that is off; on one already there, the next model · Right button: remove");
		case LightOption::LooseLamp:
		case LightOption::LooseSconce:
			return tr("Click: a loose one, that flickers now and then. For the guards, it is on · Right button: remove");
		default:
			return tr("Click: one that is on, which lights up a dark cell; on one already there, the next model · Right button: remove");
		}
	}
	if (m_editor.tool == Tool::Lock && m_editor.lock == kNoColor) {
		return tr("Click near a side of the cell, or on ▲ ▼: a door that opens by itself · Right button: remove");
	}
	if (m_editor.tool == Tool::Lock && m_editor.lock == kSecretColor) {
		return tr("Click near a side of the cell: it looks like a wall until someone pushes it · Right button: remove");
	}
	if (m_editor.tool == Tool::Lock && m_editor.lock == kCrackColor) {
		return tr("Click near a side of the cell: a wall that falls when a barrel or a rocket explodes next to it · Right button: remove");
	}
	if (m_editor.tool == Tool::Crystal && m_editor.item == ItemKind::Barrel) {
		return tr("Click: a barrel that explodes when shot. It hurts anyone nearby and opens cracked walls · Right button: remove");
	}
	if (m_editor.tool == Tool::Crystal && m_editor.item == ItemKind::Idol) {
		return tr("Click: the exit stays closed until someone takes it, and then the clock runs down. There is only one · Right button: remove");
	}
	if (m_editor.tool == Tool::Crystal && m_editor.item == ItemKind::Friend) {
		return tr("Click: a friend who waits there, and then goes with the player and stuns whoever chases them. There is only one · Right button: remove");
	}
	if (m_editor.tool == Tool::Crystal && m_editor.item >= ItemKind::Medikit) {
		const char* uses[] = {
			tr("Click: it gives one heart back. While the player has them all, it stays there · Right button: remove"),
			tr("Click: it fills the hearts and adds one more, until it is lost. Best well hidden · Right button: remove"),
			tr("Click: it takes one blow for the player, even from a guard, and breaks · Right button: remove"),
			tr("Click: for 30 seconds nothing burns or poisons the player, who can breathe under water too · Right button: remove"),
			tr("Click: for 20 seconds each bullet counts for four · Right button: remove"),
			tr("Click: an axe. It makes no noise, and fells in one blow whoever isn't ready · Right button: remove"),
			tr("Click: a plasma rifle, which fires in bursts · Right button: remove"),
			tr("Click: a rocket launcher. The blast hurts the player too, and brings down cracked walls · Right button: remove"),
			tr("Click: two bottles to throw. The guards go to see what broke, wherever it is · Right button: remove"),
			tr("Click: a fountain on a wall. It is heard from afar, and drinking gives one heart back, once · Right button: remove"),
			tr("Click: someone who is trapped. The exit stays closed until everybody follows the player · Right button: remove"),
			tr("Click: a camera on the ceiling. It looks down one corridor after another, and calls every guard if it sees the player · Right button: remove"),
			tr("Click: a gas mask, to breathe in the gas. If there is gas and no mask, the player carries it from the start · Right button: remove"),
			tr("Click: a broken cable on the ceiling. Every few seconds it gives a shock; over a pond, to all the water · Right button: remove"),
		};
		static_assert(static_cast<int>(ItemKind::Medikit) + std::size(uses) == kItemKindCount);
		return uses[static_cast<int>(*m_editor.item) - static_cast<int>(ItemKind::Medikit)];
	}
	if (m_editor.tool == Tool::Corner && m_editor.corner == CornerOption::Round) {
		return tr("Drag from one end of a room to the other: it becomes round · Right button, on a corner: put it back");
	}
	if (m_editor.tool == Tool::Corner && m_editor.corner == CornerOption::Align) {
		return tr("Drag through the middle of a zigzag of walls: it becomes one slanted wall · Right button, on a corner: put it back");
	}
	if (m_editor.tool == Tool::Material && m_editor.ceiling == CeilingShape::Beams) {
		return tr("Click, or drag: beams on the ceiling, from one wall to the other. Only for looks · Right button: a flat ceiling");
	}
	if (m_editor.tool == Tool::Material && m_editor.ceiling == CeilingShape::Arches) {
		return tr("Click, or drag: an arch between each cell and the next, from one wall to the other. Only for looks · Right button: a flat ceiling");
	}
	if (m_editor.tool == Tool::Material && m_editor.ceiling == CeilingShape::Vault) {
		return tr("Click, or drag: a vault, which crosses others where two corridors meet. Only for looks · Right button: a flat ceiling");
	}
	if (m_editor.tool == Tool::Material && m_editor.material == Material::Field) {
		return tr("Outdoors: grass, hedges for walls and a fence at the edge. A cell with no way in has trees · Right button: plain");
	}
	if (m_editor.tool == Tool::Material && m_editor.material == Material::OpenAir) {
		return tr("Outdoors: a roof to walk on, with battlements; a cell with no way in is just air · Right button: plain");
	}
	if (m_editor.tool == Tool::Lock && m_editor.lock == kAmbushColor) {
		return tr("Click near a side of the cell: a wall that opens when the player takes the nearest thing · Right button: remove");
	}
	if (m_editor.tool == Tool::Lock && m_editor.lock == kLowWallColor) {
		return tr("Click near a side of the cell: a low wall, to see and shoot over it and to crouch behind it. It needs gravity · Right button: a whole wall");
	}
	if (m_editor.tool == Tool::Lock && m_editor.lock == kTrapColor) {
		return tr("Click near a side of the cell: from that wall, nails sweep the whole corridor every so often · Right button: remove");
	}
	if (m_editor.tool == Tool::Guard && !m_editor.character && m_editor.guard() < static_cast<int>(blueprint().guards.size())) {
		const GuardKind kind = blueprint().guards[m_editor.guard()].kind;
		if (kind == GuardKind::Boss) {
			return tr("A boss: very tough, and it throws three balls of fire in a row. The exit is closed until it falls · Right button: remove");
		}
		if (kind == GuardKind::Wraith) {
			return tr("A wraith: the player can only see it in the mirrors and the puddles, so put some around it · Right button: remove");
		}
		if (kind == GuardKind::Flyer) {
			return tr("A flyer: the shaft of a freight lift is one more way for it, and it shoots balls of fire up and down it · Right button: remove");
		}
	}
	if (m_editor.tool == Tool::Lock && m_editor.lock > kAmbushColor) {
		return tr("Click near a side of the cell: a window. In an outer wall it shows the landscape · Right button: remove");
	}
	return textOf(m_editor.tool).help;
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
					   : isInView	   ? tr("Drag the background: turn · Wheel: zoom")
					   : hasOptions ? tr("Same key again: next option · Wheel: floor · F6: test from here")
									: tr("Wheel: floor · F6: test from here");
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
	text += " cambios=" + std::to_string(hasChanges()) + " fallos=" + std::to_string(m_problems.size()) + " nombre=" + plan.name;
	return text;
}

} // namespace meshmaze
