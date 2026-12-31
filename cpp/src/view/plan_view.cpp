#include "view/plan_view.h"

#include "core/ceiling_shape.h"
#include "core/trap.h"
#include "view/icons.h"
#include "view/palette.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace meshmaze {

namespace {

constexpr float kLargestSide = 72;
constexpr float kEdgeReach = 0.28f; // más cerca del borde que esto, se señala el lado y no la celda
constexpr float kHatchSize = 0.36f; // las flechas de subir y bajar, en las esquinas de la derecha

Rgba toRgba(const Color3& color, float shade, float opacity = 1) {
	return {color[0] * shade, color[1] * shade, color[2] * shade, opacity};
}

// Las flechas de subir y bajar de una celda.
Rect hatchRect(const Rect& cell, int direction) {
	const float size = cell.w * kHatchSize;
	const float margin = cell.w * 0.05f;
	return {cell.x + cell.w - size - margin, direction == Up ? cell.y + margin : cell.y + cell.h - size - margin, size, size};
}

// En el editor se sabe todo; en la partida, lo que el jugador haya visto.
bool knowsCell(const PlanView::Marks& marks, int cell) {
	return !marks.session || marks.session->discovery().knows(cell);
}

bool knowsSide(const PlanView::Marks& marks, const Maze& maze, int cell, int direction) {
	return !marks.session || marks.session->discovery().knowsSide(maze, cell, direction);
}

} // namespace

void PlanView::place(const Rect& area, const Maze& maze) {
	m_area = area;
	const auto columns = static_cast<float>(maze.size[0]);
	const auto rows = static_cast<float>(maze.size[2]);
	m_side = std::min({(area.w - 8) / columns, (area.h - 8) / rows, kLargestSide});
	m_left = area.x + (area.w - m_side * columns) / 2;
	m_top = area.y + (area.h - m_side * rows) / 2;
}

Rect PlanView::rectOf(const Cell& cell) const {
	return {m_left + static_cast<float>(cell[0]) * m_side, m_top + static_cast<float>(cell[2]) * m_side, m_side, m_side};
}

// Una barra en un lado de la celda. `length` es su largo, en celdas.
Rect PlanView::sideOf(const Cell& cell, int direction, float length, float thickness) const {
	const Rect rect = rectOf(cell);
	const float half = m_side * length / 2;
	const float middleX = rect.x + rect.w / 2;
	const float middleY = rect.y + rect.h / 2;
	const float reach = signOf(direction) * m_side / 2;
	if (axisOf(direction) == 0) {
		return {middleX + reach - thickness / 2, middleY - half, thickness, half * 2};
	}
	return {middleX - half, middleY + reach - thickness / 2, half * 2, thickness};
}

Spot PlanView::spotAt(float x, float y, const Maze& maze, int floor, bool withHatches) const {
	if (!m_area.contains(x, y)) {
		return {};
	}
	const float column = (x - m_left) / m_side;
	const float row = (y - m_top) / m_side;
	const Cell cell = maze.placeOf({column, floor + 0.5, row});
	if (cell[0] < 0 || cell[2] < 0 || cell[0] >= maze.size[0] || cell[2] >= maze.size[2]) {
		return {};
	}
	Spot spot = {maze.indexOf(cell), -1};
	if (withHatches) {
		for (const int direction : {Up, Down}) {
			if (maze.hasLink(spot.cell, direction) && !maze.isStairWay(spot.cell, direction) && hatchRect(rectOf(cell), direction).contains(x, y)) {
				spot.direction = direction;
				return spot;
			}
		}
	}
	const Vec3 flat = maze.unbent({column, floor + 0.5, row});
	const float u = static_cast<float>(flat[0]) - static_cast<float>(cell[0]);
	const float v = static_cast<float>(flat[2]) - static_cast<float>(cell[2]);
	float nearest = kEdgeReach;
	for (const auto& [direction, distance] : {std::pair{East, 1 - u}, {West, u}, {South, 1 - v}, {North, v}}) {
		if (distance < nearest) {
			nearest = distance;
			spot.direction = direction;
		}
	}
	return spot;
}

Spot PlanView::pointAt(float x, float y, const Maze& maze, int floor) const {
	constexpr double kBeyond = 0.6;
	const double column = (x - m_left) / m_side;
	const double row = (y - m_top) / m_side;
	if (!m_area.contains(x, y) || column < -kBeyond || row < -kBeyond || column > maze.size[0] + kBeyond || row > maze.size[2] + kBeyond) {
		return {};
	}
	const Vec3 point = {std::clamp(column, 0.0, static_cast<double>(maze.size[0])), static_cast<double>(floor), std::clamp(row, 0.0, static_cast<double>(maze.size[2]))};
	return {maze.indexOf({std::min(static_cast<int>(point[0]), maze.size[0] - 1), floor, std::min(static_cast<int>(point[2]), maze.size[2] - 1)}), -1, point};
}

std::array<float, 2> PlanView::placeOf(const Vec3& point) const {
	return {m_left + static_cast<float>(point[0]) * m_side, m_top + static_cast<float>(point[2]) * m_side};
}

void PlanView::fillCell(Canvas& canvas, const Maze& maze, const Cell& cell, const Rgba& color) const {
	if (!maze.isBentCell(maze.indexOf(cell))) {
		canvas.fillRect(rectOf(cell), color);
		return;
	}
	const auto cornerAt = [&](int x, int z) { return placeOf(maze.cornerAt(cell[0] + x, cell[2] + z)); };
	canvas.fillQuad({cornerAt(0, 0), cornerAt(1, 0), cornerAt(1, 1), cornerAt(0, 1)}, color);
}

void PlanView::bendCell(Canvas& canvas, const Maze& maze, const Cell& cell) const {
	canvas.setWarp({});
	if (maze.isBentCell(maze.indexOf(cell))) {
		canvas.setWarp([this, &maze](float x, float y) { return placeOf(maze.bent({(x - m_left) / m_side, 0, (y - m_top) / m_side})); });
	}
}

void PlanView::fillWall(Canvas& canvas, const Maze& maze, const Cell& cell, int direction, float length, float thickness, const Rgba& color) const {
	if (!maze.isBentWall(maze.indexOf(cell), direction)) {
		canvas.fillRect(sideOf(cell, direction, length, thickness), color);
		return;
	}
	const WallLine line = maze.lineOf(maze.indexOf(cell), direction);
	canvas.fillBar(placeOf(line.from), placeOf(line.to), thickness, color, (length - 1) / 2 * m_side);
}

void PlanView::draw(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const {
	const Maze& maze = plan.layout;
	if (marks.session) {
		// Hasta dónde llega el laberinto, para saber cuánto falta.
		const Rect whole = {m_left - 5, m_top - 5, m_side * static_cast<float>(maze.size[0]) + 10, m_side * static_cast<float>(maze.size[2]) + 10};
		canvas.fillRect(whole, toRgba(palette::kFrame, 1), 6);
		canvas.fillRect({whole.x + 1.5f, whole.y + 1.5f, whole.w - 3, whole.h - 3}, {0.01f, 0.014f, 0.032f}, 5);
	}
	const std::vector<Space> spaces = spacesOf(maze, plan.materials);
	for (int z = 0; z < maze.size[2]; ++z) {
		for (int x = 0; x < maze.size[0]; ++x) {
			const int cell = maze.indexOf({x, floor, z});
			bendCell(canvas, maze, {x, floor, z});
			if (!knowsCell(marks, cell)) {
				if (marks.isRestShown) {
					canvas.fillRect(rectOf({x, floor, z}), toRgba(palette::kUnseen, 0.4f));
				}
				continue;
			}
			const float shade = marks.reachable[cell] ? 0.36f : 0.13f;
			canvas.fillRect(rectOf({x, floor, z}), toRgba(palette::kMaterials[static_cast<int>(plan.materials[cell])], shade));
			if (spaces[cell] == Space::Grove) { // una arboleda: un árbol visto desde arriba
				const Rect rect = rectOf({x, floor, z});
				const float crown = m_side * 0.56f;
				canvas.fillRect({rect.x + (m_side - crown) / 2, rect.y + (m_side - crown) / 2, crown, crown}, toRgba(palette::kMaterials[static_cast<int>(Material::Field)], 0.62f), crown / 2);
				canvas.fillRect({rect.x + (m_side - crown * 0.5f) / 2, rect.y + (m_side - crown * 0.5f) / 2, crown * 0.5f, crown * 0.5f}, toRgba(palette::kMaterials[static_cast<int>(Material::Field)], 0.85f), crown / 4);
			}
			const Water water = plan.waters[cell];
			if (plan.burning[cell] || isShallow(water)) { // lo que está en el suelo, sin llegar a las paredes
				const float edge = m_side * 0.1f;
				const Rect rect = rectOf({x, floor, z});
				canvas.fillRect({rect.x + edge, rect.y + edge, m_side - 2 * edge, m_side - 2 * edge}, toRgba(plan.burning[cell] ? palette::kFire : palette::waterColor(water), 1, 0.5f), edge);
			}
			if (isDeep(water)) {
				canvas.fillRect(rectOf({x, floor, z}), toRgba(palette::waterColor(water), 1, 0.45f));
			}
			if (plan.isMisty(cell)) {
				canvas.fillRect(rectOf({x, floor, z}), toRgba(palette::kGases[static_cast<int>(plan.gases[cell])], 1, 0.42f));
			}
			// La oscuridad, un velo que deja a la vista el borde: así se sabe también de qué es la pared.
			const Light light = marks.lights[cell];
			if (light == Light::Flickering) { // donde fallan las lámparas, a rayas
				const Rect rect = rectOf({x, floor, z});
				for (const float along : {0.16f, 0.42f, 0.68f}) {
					canvas.fillRect({rect.x + along * m_side, rect.y + 0.13f * m_side, 0.14f * m_side, 0.74f * m_side}, {0, 0, 0.02f, 0.65f}, 0.04f * m_side);
				}
			} else if (light != Light::Lit) {
				const float margin = m_side * 0.13f;
				const Rect rect = rectOf({x, floor, z});
				canvas.fillRect({rect.x + margin, rect.y + margin, m_side - 2 * margin, m_side - 2 * margin}, {0, 0, 0.02f, light == Light::Dim ? 0.4f : 0.8f}, margin);
			}
		}
	}
	// Los techos, solo en el editor: al jugar se ven.
	const std::optional<CeilingPlan> ceilings = !marks.session && hasCeilingShapes(plan) ? std::optional<CeilingPlan>(plan) : std::nullopt;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		bendCell(canvas, maze, maze.cellOf(cell));
		if (plan.crushers[cell] && maze.cellOf(cell)[1] == floor && knowsCell(marks, cell)) {
			drawCrusher(canvas, rectOf(maze.cellOf(cell)));
		}
		if (plan.lows[cell] && maze.cellOf(cell)[1] == floor && knowsCell(marks, cell)) {
			drawLow(canvas, rectOf(maze.cellOf(cell)));
		}
		if (maze.raiseAt(cell) > 0 && maze.cellOf(cell)[1] == floor && knowsCell(marks, cell)) {
			drawRaise(canvas, rectOf(maze.cellOf(cell)), maze.raiseAt(cell));
		}
		if (maze.dropAt(cell) > 0 && maze.cellOf(cell)[1] == floor && knowsCell(marks, cell)) {
			drawDrop(canvas, rectOf(maze.cellOf(cell)), maze.dropAt(cell));
		}
		if (ceilings && plan.ceilings[cell] != CeilingShape::Flat && maze.cellOf(cell)[1] == floor) {
			drawCeilingMark(canvas, rectOf(maze.cellOf(cell)), plan.ceilings[cell], ceilings->runOf(cell), toRgba(palette::kCeiling, 1, 0.6f));
		}
		if (maze.isHall(cell) && maze.cellOf(cell)[1] == floor && knowsCell(marks, cell)) {
			drawHall(canvas, rectOf(maze.cellOf(cell)), maze.isHollow(cell));
		}
		if (plan.currents[cell] >= 0 && maze.cellOf(cell)[1] == floor && knowsCell(marks, cell)) {
			drawCurrent(canvas, rectOf(maze.cellOf(cell)), plan.currents[cell]);
		}
	}
	canvas.setWarp({});
	if (marks.session) {
		drawRoute(canvas, maze, floor, *marks.session);
	}
	drawTrail(canvas, maze, floor, marks.wayOut, marks.wayColor);
	drawPatrol(canvas, plan, floor, marks);
	drawSounds(canvas, plan, floor, marks);
	drawSigns(canvas, plan, floor, marks);
	drawWalls(canvas, maze, floor, marks);
	drawWindows(canvas, plan, floor);
	drawTraps(canvas, plan, floor, marks);
	drawProps(canvas, maze, floor, marks);
	drawCharacters(canvas, maze, floor, marks);
	drawThings(canvas, plan, floor, marks);
	if (marks.session) {
		drawChalk(canvas, *marks.session, floor);
	}
	for (const Arrow& arrow : marks.arrows) {
		if (static_cast<int>(std::floor(arrow.position[1])) == floor) {
			drawArrow(canvas, arrow);
		}
	}
	if (marks.selection) {
		drawSelection(canvas, maze, floor, *marks.selection);
	}
	drawTriggers(canvas, plan, floor, marks);
	if (marks.areCornersShown) {
		drawCorners(canvas, maze, marks);
	} else {
		drawHover(canvas, maze, floor, marks);
	}
}

// Con su herramienta: un punto en cada esquina movida, otro mayor en la que se señala y la línea que se está trazando.
void PlanView::drawCorners(Canvas& canvas, const Maze& maze, const Marks& marks) const {
	const auto addDot = [&](int x, int z, float size, const Rgba& color) {
		const auto [left, top] = placeOf(maze.cornerAt(x, z));
		canvas.fillRect({left - size / 2, top - size / 2, size, size}, color, size / 2);
	};
	const float size = std::clamp(m_side * 0.16f, 5.0f, 11.0f);
	for (int z = 0; z <= maze.size[2]; ++z) {
		for (int x = 0; x <= maze.size[0]; ++x) {
			if (maze.bendAt(x, z) != Bend{}) {
				addDot(x, z, size, palette::kCyan);
			}
		}
	}
	if (marks.guide) {
		canvas.fillBar(placeOf(marks.guide->from), placeOf(marks.guide->to), 2, palette::kGold);
	}
	if (marks.corner) {
		addDot((*marks.corner)[0], (*marks.corner)[1], size * 1.7f, palette::kGold);
	}
}

// Una corriente: dos puntas de flecha, una detrás de otra, hacia donde lleva. Si es hacia arriba o hacia abajo, una suya.
void PlanView::drawCurrent(Canvas& canvas, const Rect& cell, int direction) const {
	const Rgba color = toRgba(palette::kBubble, 1, 0.7f);
	if (axisOf(direction) == 1) {
		canvas.drawTextIn(cell, direction == Up ? "▲" : "▼", m_side * 0.5f, color);
		return;
	}
	constexpr int kSlices = 5; // tiras de cada punta, cada vez más cortas
	const float thickness = 0.055f * m_side;
	for (const float start : {0.16f, 0.52f}) {
		for (int i = 0; i < kSlices; ++i) {
			const float along = start * m_side + static_cast<float>(i) * thickness;
			const float half = 0.26f * m_side * static_cast<float>(kSlices - i) / kSlices;
			const float from = signOf(direction) > 0 ? along : m_side - along - thickness;
			canvas.fillRect(axisOf(direction) == 0 ? Rect{cell.x + from, cell.y + m_side / 2 - half, thickness, 2 * half} : Rect{cell.x + m_side / 2 - half, cell.y + from, 2 * half, thickness}, color);
		}
	}
}

// Una prensa: un marco a franjas, como el que tiene en el suelo.
void PlanView::drawCrusher(Canvas& canvas, const Rect& cell) const {
	constexpr int kDashes = 4;
	const float inset = 0.1f * m_side;
	const float length = (m_side - 2 * inset) / (2 * kDashes - 1);
	const float thickness = std::max(2.0f, 0.09f * m_side);
	const Rgba color = {palette::kCrusher[0], palette::kCrusher[1], palette::kCrusher[2]};
	for (int i = 0; i < kDashes; ++i) {
		const float along = inset + 2 * static_cast<float>(i) * length;
		for (const float across : {inset, m_side - inset - thickness}) {
			canvas.fillRect({cell.x + along, cell.y + across, length, thickness}, color);
			canvas.fillRect({cell.x + across, cell.y + along, thickness, length}, color);
		}
	}
}

// Un pasadizo bajo: rayas finas, como un techo de tablas.
void PlanView::drawLow(Canvas& canvas, const Rect& cell) const {
	constexpr int kBoards = 4;
	const float inset = 0.14f * m_side;
	const float thickness = std::max(1.0f, 0.06f * m_side);
	const Rgba color = {palette::kLow[0], palette::kLow[1], palette::kLow[2], 0.8f};
	for (int i = 0; i < kBoards; ++i) {
		const float across = inset + static_cast<float>(i) * (m_side - 2 * inset - thickness) / (kBoards - 1);
		canvas.fillRect({cell.x + inset, cell.y + across, m_side - 2 * inset, thickness}, color);
	}
}

// Lo alto de una sala: el hueco, con un aspa, como en los planos de los arquitectos, y las galerías, con un marco fino.
void PlanView::drawHall(Canvas& canvas, const Rect& cell, bool isHollow) const {
	constexpr int kDots = 9;
	const Rgba color = {palette::kHall[0], palette::kHall[1], palette::kHall[2], 0.75f};
	const float thickness = std::max(1.5f, 0.05f * m_side);
	for (int dot = 0; dot < kDots && isHollow; ++dot) {
		const float along = (static_cast<float>(dot) + 0.5f) / kDots * m_side - thickness / 2;
		canvas.fillRect({cell.x + along, cell.y + along, thickness, thickness}, color);
		canvas.fillRect({cell.x + m_side - along - thickness, cell.y + along, thickness, thickness}, color);
	}
	const float inset = 0.09f * m_side;
	const float length = m_side - 2 * inset;
	if (!isHollow) {
		for (const float across : {inset, m_side - inset - thickness}) {
			canvas.fillRect({cell.x + inset, cell.y + across, length, thickness}, color);
			canvas.fillRect({cell.x + across, cell.y + inset, thickness, length}, color);
		}
	}
}

void drawCeilingMark(Canvas& canvas, const Rect& cell, CeilingShape shape, int run, const Rgba& color) {
	constexpr int kDots = 11;
	const float side = std::min(cell.w, cell.h);
	const float thickness = std::max(1.5f, 0.055f * side);
	const float left = cell.x + (cell.w - side) / 2;
	const float top = cell.y + (cell.h - side) / 2;
	for (const double at : kBeamPlaces) {
		const float along = static_cast<float>(at) * side - thickness / 2;
		if (shape == CeilingShape::Beams) {
			canvas.fillRect(axisOf(run) == 0 ? Rect{left + along, top + 0.08f * side, thickness, 0.84f * side} : Rect{left + 0.08f * side, top + along, 0.84f * side, thickness}, color);
		}
	}
	for (const float reach : {0.38f, 0.2f}) {
		if (shape == CeilingShape::Beams || (shape == CeilingShape::Arches && reach < 0.3f)) {
			continue;
		}
		for (int dot = 0; dot < kDots; ++dot) {
			const float angle = std::numbers::pi_v<float> * static_cast<float>(dot) / (kDots - 1);
			canvas.fillRect({left + side / 2 + reach * side * std::cos(angle) - thickness / 2, top + 0.68f * side - reach * side * std::sin(angle) - thickness / 2, thickness, thickness}, color);
		}
	}
}

// Un suelo elevado: un marco por cada escalón, uno dentro de otro.
void PlanView::drawRaise(Canvas& canvas, const Rect& cell, int raise) const {
	const float thickness = std::max(1.0f, 0.05f * m_side);
	for (int step = 0; step < raise; ++step) {
		const Color3& color = palette::kRaises[raise - 1];
		const float inset = (0.06f + 0.11f * static_cast<float>(step)) * m_side;
		const float length = m_side - 2 * inset;
		canvas.fillRect({cell.x + inset, cell.y + inset, length, length}, {color[0], color[1], color[2], 0.13f});
		for (const float across : {inset, m_side - inset - thickness}) {
			canvas.fillRect({cell.x + inset, cell.y + across, length, thickness}, {color[0], color[1], color[2], 0.8f});
			canvas.fillRect({cell.x + across, cell.y + inset, thickness, length}, {color[0], color[1], color[2], 0.8f});
		}
	}
}

// Un techo que ha bajado: las esquinas de un marco por cada escalón. Así se distingue de un suelo, y se ven los dos.
void PlanView::drawDrop(Canvas& canvas, const Rect& cell, int drop) const {
	const float thickness = std::max(1.0f, 0.045f * m_side);
	const Color3& color = palette::kDrops[drop - 1];
	const Rgba ink = {color[0], color[1], color[2], 0.9f};
	for (int step = 0; step < drop; ++step) {
		const float inset = (0.11f + 0.09f * static_cast<float>(step)) * m_side;
		const float arm = 0.2f * m_side;
		for (const bool isEast : {false, true}) {
			for (const bool isSouth : {false, true}) {
				const float left = isEast ? m_side - inset - arm : inset;
				const float top = isSouth ? m_side - inset - arm : inset;
				canvas.fillRect({cell.x + left, cell.y + (isSouth ? m_side - inset - thickness : inset), arm, thickness}, ink);
				canvas.fillRect({cell.x + (isEast ? m_side - inset - thickness : inset), cell.y + top, thickness, arm}, ink);
			}
		}
	}
}

// Una escalera de peldaños: una raya por peldaño y una punta de flecha hacia donde se sube o, desde la planta de arriba, hacia donde se baja. En una
// rampa, la punta y sus dos costados.
void PlanView::drawStair(Canvas& canvas, const Rect& cell, int direction, bool isRamp, const Rgba& color) const {
	constexpr int kLines = 6;
	constexpr int kSlices = 6; // tiras de la punta, cada vez más cortas
	const float thickness = std::max(1.0f, 0.045f * m_side);
	const auto addBar = [&](float along, float half, float deep, const Rgba& paint) {
		const float from = (signOf(direction) > 0 ? along : 1 - along) * m_side - deep / 2;
		canvas.fillRect(axisOf(direction) == 0 ? Rect{cell.x + from, cell.y + m_side / 2 - half, deep, 2 * half} : Rect{cell.x + m_side / 2 - half, cell.y + from, 2 * half, deep}, paint);
	};
	Rgba faint = color;
	faint.a *= 0.55f;
	for (const float at : {0.08f, 0.92f}) {
		if (isRamp) {
			const float from = at * m_side - thickness / 2;
			canvas.fillRect(axisOf(direction) == 0 ? Rect{cell.x, cell.y + from, m_side, thickness} : Rect{cell.x + from, cell.y, thickness, m_side}, faint);
		}
	}
	for (int line = 0; line < kLines && !isRamp; ++line) {
		addBar((static_cast<float>(line) + 0.5f) / kLines, 0.42f * m_side, thickness, faint);
	}
	const float deep = 0.3f * m_side / kSlices;
	for (int slice = 0; slice < kSlices; ++slice) {
		addBar(0.4f + 0.3f * (static_cast<float>(slice) + 0.5f) / kSlices, 0.24f * m_side * static_cast<float>(kSlices - slice) / kSlices, deep, color);
	}
}

// Por dónde ha pasado el jugador, de una celda a otra.
void PlanView::drawRoute(Canvas& canvas, const Maze& maze, int floor, const Session& session) const {
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (const int direction : {East, South}) { // los otros dos son los mismos, vistos al revés
			if (session.hasCrossed(cell, direction)) {
				drawTrail(canvas, maze, floor, {cell, maze.neighborOf(cell, direction)}, palette::kGreen);
			}
		}
	}
}

// Una gota con la punta hacia donde mira, hecha de círculos cada vez más pequeños.
// Las marcas de tiza, junto a su pared.
void PlanView::drawChalk(Canvas& canvas, const Session& session, int floor) const {
	const float size = std::clamp(m_side * 0.13f, 3.5f, 8.0f);
	for (const ChalkMark& mark : session.chalk()) {
		if (session.maze().cellOf(mark.cell)[1] != floor) {
			continue;
		}
		const auto [x, y] = placeOf(mark.position + mark.normal() * (axisOf(mark.wall) == 1 ? 0 : 0.17));
		const Rgba color = toRgba(palette::chalkOf(mark.owner, session.playerCount()), 1, 1);
		const auto sideX = static_cast<float>(mark.side[0]);
		const auto sideY = static_cast<float>(mark.side[2]);
		const float thickness = std::max(2.0f, size * 0.45f);
		switch (mark.shape) {
		case ChalkShape::Cross:
			for (const auto& [ink, extra] : {std::pair(palette::kDark, 2.5f), std::pair(color, 0.0f)}) { // primero, un borde oscuro
				canvas.fillBar({x - size, y - size}, {x + size, y + size}, thickness + extra, ink, extra / 2);
				canvas.fillBar({x + size, y - size}, {x - size, y + size}, thickness + extra, ink, extra / 2);
			}
			break;
		case ChalkShape::Left:
		case ChalkShape::Right: {
			const float way = mark.shape == ChalkShape::Right ? 1.0f : -1.0f;
			canvas.fillArrow(x, y, size * 1.3f + 2, way * sideX, way * sideY, palette::kDark);
			canvas.fillArrow(x, y, size * 1.3f, way * sideX, way * sideY, color);
			break;
		}
		case ChalkShape::Ring:
			for (const auto& [ink, radius] : {std::pair(palette::kDark, size + 1.5f), std::pair(color, size), std::pair(palette::kDark, size - thickness * 0.8f)}) {
				canvas.fillRect({x - radius, y - radius, 2 * radius, 2 * radius}, ink, radius);
			}
			break;
		}
	}
}

void PlanView::drawArrow(Canvas& canvas, const Arrow& arrow) const {
	constexpr int kCircles = 9;
	const float size = std::max(9.0f, m_side * 0.32f);
	const float x = m_left + static_cast<float>(arrow.position[0]) * m_side;
	const float y = m_top + static_cast<float>(arrow.position[2]) * m_side;
	for (const float edge : {2.0f, 0.0f}) { // primero, un borde oscuro
		for (int i = 0; i < kCircles; ++i) {
			const float part = static_cast<float>(i) / kCircles;
			const float away = part * size * 1.1f;
			const float half = (1 - part) * size / 2 + edge;
			const Rect circle = {x + static_cast<float>(std::sin(arrow.yaw)) * away - half, y - static_cast<float>(std::cos(arrow.yaw)) * away - half, 2 * half, 2 * half};
			canvas.fillRect(circle, edge > 0 ? palette::kDark : arrow.color, half);
		}
	}
}

void PlanView::drawWalls(Canvas& canvas, const Maze& maze, int floor, const Marks& marks) const {
	const float thickness = std::clamp(m_side * 0.08f, 1.5f, 4.0f);
	const float length = 1 + thickness / m_side; // para que las esquinas casen
	for (int z = 0; z < maze.size[2]; ++z) {
		for (int x = 0; x < maze.size[0]; ++x) {
			const Cell cell = {x, floor, z};
			for (const int direction : {East, South, West, North}) {
				const bool isBorder = maze.neighborOf(maze.indexOf(cell), direction) < 0;
				if (signOf(direction) < 0 && !isBorder) {
					continue; // ya la dibuja la celda vecina
				}
				const bool isKnown = knowsSide(marks, maze, maze.indexOf(cell), direction);
				const bool isAir = maze.opensHall(maze.indexOf(cell), direction) && maze.isHollow(maze.indexOf(cell)) && maze.isHollow(maze.neighborOf(maze.indexOf(cell), direction));
				if ((!isKnown && !marks.isRestShown) || isAir) {
					continue;
				}
				if (maze.hasLink(maze.indexOf(cell), direction)) {
					fillWall(canvas, maze, cell, direction, 1, 1, palette::kPlanOpen);
				} else if (isKnown && maze.hasLowWall(maze.indexOf(cell), direction)) {
					fillWall(canvas, maze, cell, direction, 1, 1, palette::kPlanOpen);
					fillWall(canvas, maze, cell, direction, 0.86f, thickness, toRgba(palette::kLowWall, 1));
				} else {
					fillWall(canvas, maze, cell, direction, length, thickness, isKnown ? palette::kPlanWall : toRgba(palette::kUnseen, 1.5f));
				}
			}
		}
	}
}

// Una línea por el medio de esas celdas, en orden: lo que cae en esta planta.
void PlanView::drawTrail(Canvas& canvas, const Maze& maze, int floor, const std::vector<int>& cells, Rgba color) const {
	color.a = 0.7f;
	const float thickness = std::max(2.0f, m_side * 0.09f);
	for (std::size_t i = 1; i < cells.size(); ++i) {
		const Cell from = maze.cellOf(cells[i - 1]);
		const Cell to = maze.cellOf(cells[i]);
		if (from[1] == floor && to[1] == floor && maze.areLinked(cells[i - 1], cells[i])) {
			const Rect a = rectOf({std::min(from[0], to[0]), floor, std::min(from[2], to[2])});
			const float width = static_cast<float>(std::abs(from[0] - to[0])) * m_side + thickness;
			const float height = static_cast<float>(std::abs(from[2] - to[2])) * m_side + thickness;
			canvas.fillRect({a.x + (m_side - thickness) / 2, a.y + (m_side - thickness) / 2, width, height}, color);
		}
	}
}

// La ronda del vigilante elegido: por dónde va o, si pasea al azar, entre qué celdas.
void PlanView::drawPatrol(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const {
	if (marks.guard < 0) {
		return;
	}
	const Maze& maze = plan.layout;
	Rgba color = palette::kRed;
	color.a = 0.22f;
	for (std::size_t cell = 0; cell < marks.zone.size(); ++cell) {
		if (marks.zone[cell] && maze.cellOf(static_cast<int>(cell))[1] == floor) {
			fillCell(canvas, maze, maze.cellOf(static_cast<int>(cell)), color);
		}
	}
	drawTrail(canvas, maze, floor, marks.route, palette::kRed);
	const std::vector<int>& points = plan.guards[marks.guard].route;
	for (std::size_t i = 0; i < points.size(); ++i) {
		const Cell cell = maze.cellOf(points[i]);
		if (cell[1] == floor && plan.guards[marks.guard].patrol == Patrol::Route) {
			const Rect rect = rectOf(cell);
			const float size = m_side * 0.42f;
			const Rect dot = {rect.x + m_side * 0.08f, rect.y + m_side * 0.5f, size, size};
			canvas.fillRect(dot, palette::kRed, size / 2);
			canvas.fillRect({dot.x + 1.5f, dot.y + 1.5f, size - 3, size - 3}, palette::kDark, size / 2);
			canvas.drawTextIn(dot, std::to_string(i + 1), size * 0.62f, palette::kRed);
		}
	}
}

// Los objetos, pegados a su pared: una barra los planos y las enredaderas, y un punto los demás.
void PlanView::drawProps(Canvas& canvas, const Maze& maze, int floor, const Marks& marks) const {
	for (const Prop& prop : marks.props) {
		const Cell cell = maze.cellOf(prop.cell);
		if (cell[1] != floor) {
			continue;
		}
		const bool isOff = isLamp(prop.kind) && !isLit(prop);
		Rgba color = isOff ? palette::kLampOff : palette::kProps[static_cast<int>(prop.kind)];
		color.a = (isLamp(prop.kind) ? marks.areLampsBright : marks.arePropsBright) ? 1 : 0.55f;
		if (axisOf(prop.wall) == 1) {
			// En medio de la celda: una lámpara, un círculo; un charco, una mancha alargada; una alcantarilla, un aro con una barra.
			const Rect rect = rectOf(cell);
			const float size = m_side * (prop.kind == PropKind::Lamp ? 0.24f : 0.34f);
			const Rect round = {rect.x + (m_side - size) / 2, rect.y + (m_side - size) / 2, size, size};
			if (prop.kind == PropKind::Puddle) {
				canvas.fillRect({round.x - size * 0.35f, round.y + size * 0.1f, size * 1.7f, size * 0.8f}, color, size * 0.4f);
				continue;
			}
			canvas.fillRect(round, color, size / 2);
			if (prop.kind == PropKind::Drain) {
				const float edge = std::max(1.5f, size * 0.16f);
				canvas.fillRect({round.x + edge, round.y + edge, size - 2 * edge, size - 2 * edge}, palette::kDark, size / 2 - edge);
				canvas.fillRect({round.x + (size - edge) / 2, round.y, edge, size}, color);
			}
			continue;
		}
		if (fillsCell(prop.kind)) {
			const Rect rect = rectOf(cell);
			const float gap = m_side * 0.14f;
			canvas.fillRect({rect.x + gap, rect.y + gap, m_side - 2 * gap, m_side - 2 * gap}, color, m_side * 0.1f);
			continue;
		}
		const bool isFlat = prop.kind == PropKind::Vine || (prop.kind >= PropKind::Sofa && prop.kind <= PropKind::Barrier) || prop.kind == PropKind::Shelf || prop.kind == PropKind::Picture || prop.kind == PropKind::Mirror || prop.kind == PropKind::Banner || prop.kind == PropKind::Outlet || isOutward(prop.kind);
		const float deep = m_side * (isFlat ? 0.09f : 0.17f);
		const float wide = m_side * (isFlat || prop.kind == PropKind::Bed ? 0.38f : 0.17f);
		const Rect rect = rectOf(cell);
		const float along = m_side * static_cast<float>(0.5 + placeAlong(maze, prop)) - wide / 2;
		const float gap = m_side * 0.06f;
		const float away = signOf(prop.wall) > 0 ? m_side - deep - gap : gap;
		if (maze.isBentWall(prop.cell, prop.wall)) { // se gira con ella
			const double middle = placeAlong(maze, prop);
			const double half = wide / m_side / 2;
			const auto pointAlong = [&](double place) { return placeOf(maze.pointOnWall(prop.cell, prop.wall, place, 0, (gap + deep / 2) / m_side)); };
			canvas.fillBar(pointAlong(middle - half), pointAlong(middle + half), deep, color);
			continue;
		}
		const Rect box = axisOf(prop.wall) == 0 ? Rect{rect.x + away, rect.y + along, deep, wide} : Rect{rect.x + along, rect.y + away, wide, deep};
		canvas.fillRect(box, color, isFlat || prop.kind == PropKind::Crate || prop.kind == PropKind::Bed ? 1 : deep / 2);
	}
}

// También solo en el editor: una tablilla pegada a su pared, con dos rayas por letras.
void PlanView::drawSigns(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const {
	for (const SignPlan& sign : plan.signs) {
		const Cell cell = plan.layout.cellOf(sign.cell);
		if (cell[1] != floor || marks.session) {
			continue;
		}
		const float wide = m_side * (marks.areSignsBright ? 0.62f : 0.42f);
		const float deep = m_side * (marks.areSignsBright ? 0.26f : 0.15f);
		const float gap = m_side * 0.05f;
		const Rect rect = rectOf(cell);
		const bool isSide = axisOf(sign.wall) == 0;
		const float away = signOf(sign.wall) > 0 ? m_side - deep - gap : gap;
		const Rect box = isSide ? Rect{rect.x + away, rect.y + (m_side - wide) / 2, deep, wide} : Rect{rect.x + (m_side - wide) / 2, rect.y + away, wide, deep};
		const Rgba& ink = palette::kSignInks[static_cast<int>(sign.kind)];
		canvas.fillRect(box, ink, 2);
		canvas.fillRect({box.x + 1, box.y + 1, box.w - 2, box.h - 2}, palette::kSigns[static_cast<int>(sign.kind)], 2);
		for (const float part : {0.32f, 0.62f}) {
			canvas.fillRect(isSide ? Rect{box.x + box.w * part, box.y + box.h * 0.2f, 1.5f, box.h * 0.6f} : Rect{box.x + box.w * 0.2f, box.y + box.h * part, box.w * 0.6f, 1.5f}, ink);
		}
	}
}

// De una celda a otra de la misma planta, o a uno de sus lados si `side` no es -1: primero a lo ancho y después al fondo, con una punta en
// el medio.
void PlanView::drawThread(Canvas& canvas, const Cell& from, const Cell& to, int side, const Rgba& color) const {
	const float half = m_side / 2;
	const float reach = side < 0 ? 0 : signOf(side) * half;
	const float startX = rectOf(from).x + half;
	const float startY = rectOf(from).y + half;
	const float endX = rectOf(to).x + half + (side >= 0 && axisOf(side) == 0 ? reach : 0);
	const float endY = rectOf(to).y + half + (side >= 0 && axisOf(side) == 2 ? reach : 0);
	const float wide = std::abs(endX - startX);
	const float deep = std::abs(endY - startY);
	const float thick = std::max(2.0f, m_side * 0.05f);
	const float size = m_side * 0.17f;
	if (wide > 1) {
		canvas.fillRect({std::min(startX, endX) - thick / 2, startY - thick / 2, wide + thick, thick}, color, thick / 2);
	}
	if (deep > 1) {
		canvas.fillRect({endX - thick / 2, std::min(startY, endY) - thick / 2, thick, deep + thick}, color, thick / 2);
		canvas.fillArrow(endX, (startY + endY) / 2, size, 0, endY > startY ? 1.0f : -1.0f, color);
	} else if (wide > 1) {
		canvas.fillArrow((startX + endX) / 2, startY, size, endX > startX ? 1.0f : -1.0f, 0, color);
	}
}

// Solo en el editor: arriba a la derecha de la celda en la que salta, un cuadro con lo que lo hace saltar, del color de lo que pasa. Con su
// herramienta, un hilo lo une con lo que pasa, que se marca también; si es en otra planta, va el número de la planta.
void PlanView::drawTriggers(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const {
	if (marks.session) {
		return;
	}
	const Maze& maze = plan.layout;
	for (int cell = 0; cell < static_cast<int>(marks.reached.size()); ++cell) {
		if (marks.reached[cell] >= 0 && maze.cellOf(cell)[1] == floor) {
			Rgba color = palette::kEffects[marks.reached[cell]];
			color.a = 0.28f;
			canvas.fillRect(rectOf(maze.cellOf(cell)), color);
		}
	}
	if (marks.triggerCell >= 0 && maze.cellOf(marks.triggerCell)[1] == floor) {
		Rgba color = marks.triggerColor;
		color.a = 0.3f;
		canvas.fillRect(rectOf(maze.cellOf(marks.triggerCell)), color, 4);
		if (marks.hover.cell >= 0 && maze.cellOf(marks.hover.cell)[1] == floor) {
			drawThread(canvas, maze.cellOf(marks.triggerCell), maze.cellOf(marks.hover.cell), marks.hover.direction, marks.triggerColor);
		}
	}
	std::vector<int> counts(maze.cellCount(), 0); // los que ya se han dibujado en cada celda
	for (const TriggerPlan& trigger : plan.triggers) {
		const Cell from = maze.cellOf(trigger.cell);
		const Cell to = maze.cellOf(trigger.target);
		Rgba color = palette::kEffects[static_cast<int>(trigger.effect)];
		color.a = marks.areTriggersBright ? 1 : 0.5f;
		if (marks.areTriggersBright && to[1] == floor && trigger.effect != Effect::Say) {
			if (from[1] == floor) {
				drawThread(canvas, from, to, movesWall(trigger.effect) ? trigger.direction : -1, color);
			}
			const Rect rect = rectOf(to);
			if (movesWall(trigger.effect)) {
				canvas.fillRect(sideOf(to, trigger.direction, 0.9f, std::max(4.0f, m_side * 0.16f)), color, 2);
			} else if (trigger.effect == Effect::Ring) {
				canvas.drawTextIn(rect, "♪", m_side * 0.55f, color);
			} else if (trigger.effect == Effect::Flood || trigger.effect == Effect::Drain) {
				canvas.drawTextIn(rect, "≈", m_side * 0.7f, color);
			} else if (trigger.effect == Effect::Light) {
				canvas.drawTextIn(rect, "☼", m_side * 0.7f, color);
			} else {
				const float size = m_side * 0.72f;
				Rgba halo = color;
				halo.a = 0.35f;
				canvas.fillRect({rect.x + (m_side - size) / 2, rect.y + (m_side - size) / 2, size, size}, halo, size / 2);
			}
		}
		if (from[1] != floor) {
			continue;
		}
		constexpr const char* kMarks[] = {"↓", "+", "×"}; // en el orden de Cause
		static_assert(std::size(kMarks) == kCauseCount);
		const float size = m_side * (marks.areTriggersBright ? 0.34f : 0.24f);
		const Rect rect = rectOf(from);
		const Rect box = {rect.x + m_side * 0.95f - size - static_cast<float>(counts[trigger.cell]++ % 3) * (size * 0.8f), rect.y + m_side * 0.05f, size, size};
		canvas.fillRect(box, color, 3);
		canvas.fillRect({box.x + 1.5f, box.y + 1.5f, box.w - 3, box.h - 3}, palette::kDark, 2);
		const bool isFar = marks.areTriggersBright && to[1] != floor;
		canvas.drawTextIn(box, isFar ? std::to_string(to[1] + 1) : kMarks[static_cast<int>(trigger.cause)], size * 0.8f, color);
	}
}

// Solo en el editor. Con su herramienta, las zonas de cada ambiente o de cada música, de su color, y hasta dónde llega el sonido que se
// señala. Los sonidos, una nota abajo a la derecha: con las demás herramientas, apagada.
void PlanView::drawSounds(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const {
	if (marks.session) {
		return;
	}
	for (int cell = 0; cell < plan.layout.cellCount() && marks.sounds; ++cell) {
		if (plan.layout.cellOf(cell)[1] != floor) {
			continue;
		}
		const Rect rect = rectOf(plan.layout.cellOf(cell));
		const int index = marks.sounds == SoundOption::Ambience ? static_cast<int>(plan.ambiences[cell]) : marks.sounds == SoundOption::Music ? static_cast<int>(plan.tunes[cell]) : 0;
		if (index > 0) {
			Rgba color = marks.sounds == SoundOption::Music ? palette::kTunes[index] : palette::kNoises[index];
			color.a = 0.6f;
			canvas.fillRect(rect, color);
		}
		if (marks.sounds == SoundOption::Source && cell < static_cast<int>(marks.heard.size()) && marks.heard[cell]) {
			Rgba color = palette::kCyan;
			color.a = 0.16f;
			canvas.fillRect(rect, color);
		}
	}
	for (const SoundPlan& sound : plan.sounds) {
		const Cell cell = plan.layout.cellOf(sound.cell);
		if (cell[1] != floor) {
			continue;
		}
		const bool isBright = marks.sounds == SoundOption::Source;
		Rgba color = palette::kNoises[static_cast<int>(sound.noise)];
		color.a = isBright ? 1 : 0.5f;
		const float size = m_side * (isBright ? 0.46f : 0.3f);
		const Rect rect = rectOf(cell);
		const Rect dot = {rect.x + m_side * 0.93f - size, rect.y + m_side * 0.93f - size, size, size};
		canvas.fillRect(dot, palette::kDark, size / 2);
		canvas.drawTextIn(dot, "♪", size * 0.95f, color);
	}
}

// Los personajes: una cabeza y unos hombros, del color de su clase. Abajo a la izquierda, por si hay un vigilante.
void PlanView::drawCharacters(Canvas& canvas, const Maze& maze, int floor, const Marks& marks) const {
	for (const CharacterPlan& character : marks.characters) {
		const Cell cell = maze.cellOf(character.cell);
		if (cell[1] != floor) {
			continue;
		}
		Rgba color = palette::kCharacters[static_cast<int>(character.kind)];
		color.a = marks.areCharactersBright ? 1 : 0.6f;
		const Rect rect = rectOf(cell);
		const float head = m_side * 0.17f;
		const float middle = rect.x + m_side * 0.32f;
		const float top = rect.y + m_side * 0.47f;
		canvas.fillRect({middle - head / 2, top, head, head}, color, head / 2);
		canvas.fillRect({middle - m_side * 0.14f, top + head * 1.15f, m_side * 0.28f, m_side * 0.2f}, color, m_side * 0.09f);
	}
}

// Una puerta: una barra en su lado o, en una trampilla, la flecha de cada planta sobre un cuadro de su color.
void PlanView::drawDoor(Canvas& canvas, const Maze& maze, int floor, int cell, int direction, const Rgba& color, int lock) const {
	const auto isHere = [&](int place) { return maze.cellOf(place)[1] == floor; };
	if (axisOf(direction) != 1) {
		if (isHere(cell)) {
			canvas.fillRect(sideOf(maze.cellOf(cell), direction, 0.8f, m_side * 0.2f), palette::kDark, 3);
			const Rect bar = sideOf(maze.cellOf(cell), direction, 0.72f, m_side * 0.13f);
			canvas.fillRect(bar, color, 2);
			if (lock >= 0) {
				drawLockShape(canvas, bar.x + bar.w / 2, bar.y + bar.h / 2, m_side * 0.2f, lock, palette::kDark);
				drawLockShape(canvas, bar.x + bar.w / 2, bar.y + bar.h / 2, m_side * 0.14f, lock, color);
			}
		}
		return;
	}
	for (const auto& [place, way] : {std::pair{cell, direction}, {maze.neighborOf(cell, direction), oppositeOf(direction)}}) {
		if (isHere(place)) {
			const Rect rect = hatchRect(rectOf(maze.cellOf(place)), way);
			canvas.fillRect(rect, color, 3);
			canvas.drawTextIn(rect, way == Up ? "▲" : "▼", rect.w * 0.8f, palette::kDark);
		}
	}
}

// Una ventana: una barra clara en su pared. Sin vidrio, solo los dos bordes del hueco.
void PlanView::drawWindows(Canvas& canvas, const Blueprint& plan, int floor) const {
	const float thickness = std::clamp(m_side * 0.14f, 3.0f, 8.0f);
	for (const WindowPlan& window : plan.windows) {
		const Cell cell = plan.layout.cellOf(window.cell);
		if (cell[1] != floor) {
			continue;
		}
		canvas.fillRect(sideOf(cell, window.direction, 0.62f, thickness), palette::lockRgba(window.hasGlass ? kGlassColor : kOpeningColor), 1);
		canvas.fillRect(sideOf(cell, window.direction, window.hasGlass ? 0.5f : 0.46f, thickness * (window.hasGlass ? 0.3f : 1)), palette::kDark);
	}
}

// Un lanzaclavos: una barra en su pared, con tres púas hacia donde dispara. En el editor, además, por dónde pasan los clavos.
void PlanView::drawTraps(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const {
	const Maze& maze = plan.layout;
	const Rgba color = palette::lockRgba(kTrapColor);
	const float thickness = std::clamp(m_side * 0.12f, 3.0f, 7.0f);
	const auto drawSpike = [&](const Rect& cell, int direction, float aside, float from, float to, const Rgba& paint) {
		const bool isOnX = axisOf(direction) == 0;
		const float width = std::max(1.0f, m_side * 0.05f);
		const float start = (signOf(direction) > 0 ? from : 1 - to) * m_side;
		const float middle = m_side * (0.5f + aside) - width / 2;
		canvas.fillRect(isOnX ? Rect{cell.x + start, cell.y + middle, (to - from) * m_side, width} : Rect{cell.x + middle, cell.y + start, width, (to - from) * m_side}, paint);
	};
	for (const TrapPlan& trap : plan.traps) {
		const Cell cell = maze.cellOf(trap.cell);
		if (cell[1] != floor) {
			continue;
		}
		Rgba faint = color;
		faint.a = 0.3f;
		for (const int other : marks.session ? std::vector<int>{} : listTrapLine(maze, trap.cell, trap.direction)) {
			for (const float dash : {0.05f, 0.38f, 0.71f}) {
				drawSpike(rectOf(maze.cellOf(other)), trap.direction, 0, dash, dash + 0.2f, faint);
			}
		}
		canvas.fillRect(sideOf(cell, oppositeOf(trap.direction), 0.62f, thickness), color, 1);
		for (const float aside : {-0.2f, 0.0f, 0.2f}) {
			drawSpike(rectOf(cell), trap.direction, aside, 0, 0.24f, color);
		}
	}
}

// Una línea por donde pasa cada plataforma y un cuadrado donde está. En el editor, en su primera celda.
void PlanView::drawRafts(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const {
	const Rgba color = toRgba(palette::kRaft, 1);
	const float thick = std::max(1.0f, 0.06f * m_side);
	for (const Raft& raft : marks.session ? marks.session->rafts() : listRafts(plan)) {
		if (plan.layout.cellOf(raft.row[0])[1] != floor) {
			continue;
		}
		for (const int cell : raft.row) {
			if (!knowsCell(marks, cell)) {
				continue;
			}
			const Rect rect = rectOf(plan.layout.cellOf(cell));
			// Hacia los lados por los que sigue: en las puntas, media línea.
			const double before = cell != raft.row.front() ? 0.5 : 0;
			const double after = cell != raft.row.back() ? 0.5 : 0;
			const bool isForward = raft.way[0] + raft.way[2] > 0;
			const double low = -(isForward ? before : after);
			const double high = isForward ? after : before;
			const float from = static_cast<float>(0.5 + low) * m_side;
			const float length = static_cast<float>(high - low) * m_side;
			canvas.fillRect(raft.way[0] != 0 ? Rect{rect.x + from, rect.y + (m_side - thick) / 2, length, thick} : Rect{rect.x + (m_side - thick) / 2, rect.y + from, thick, length}, color);
		}
		const int here = plan.layout.indexAt(raft.center + Vec3{0, 0.5, 0});
		if (knowsCell(marks, here)) {
			const Rect rect = rectOf(plan.layout.cellOf(here));
			const float half = 0.3f * m_side;
			const float x = rect.x + static_cast<float>(raft.center[0] - std::floor(raft.center[0])) * m_side;
			const float y = rect.y + static_cast<float>(raft.center[2] - std::floor(raft.center[2])) * m_side;
			canvas.fillRect({x - half, y - half, 2 * half, 2 * half}, color, 2);
			canvas.fillRect({x - half + thick, y - half + thick, 2 * (half - thick), 2 * (half - thick)}, toRgba(palette::kRaftWood, 1), 1);
		}
	}
}

void PlanView::drawThings(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const {
	const Maze& maze = plan.layout;
	const auto isHere = [&](int cell) { return cell >= 0 && maze.cellOf(cell)[1] == floor; };
	// Un cuadro en medio de la celda, de ese tamaño. Si hay flechas, algo a la izquierda, para que se vean.
	const auto middleOf = [&](int cell, float size) {
		const Rect rect = rectOf(maze.cellOf(cell));
		const float aside = maze.hasLink(cell, Up) || maze.hasLink(cell, Down) ? 0.14f : 0;
		return Rect{rect.x + m_side * ((1 - size) / 2 - aside), rect.y + m_side * (1 - size) / 2, m_side * size, m_side * size};
	};

	drawRafts(canvas, plan, floor, marks);
	for (int z = 0; z < maze.size[2]; ++z) {
		for (int x = 0; x < maze.size[0]; ++x) {
			const int cell = maze.indexOf({x, floor, z});
			if (plan.isInShaft(cell) && knowsCell(marks, cell)) { // el hueco de un montacargas: un marco
				const Rect rect = rectOf({x, floor, z});
				const float edge = std::max(1.0f, 0.07f * m_side);
				const float inset = 0.1f * m_side;
				const Rgba color = toRgba(palette::kHoist, 1);
				for (const float at : {inset, m_side - inset - edge}) {
					canvas.fillRect({rect.x + inset, rect.y + at, m_side - 2 * inset, edge}, color);
					canvas.fillRect({rect.x + at, rect.y + inset, edge, m_side - 2 * inset}, color);
				}
			}
			for (const int direction : {Up, Down}) {
				const bool isKnown = knowsSide(marks, maze, cell, direction);
				if (maze.hasLink(cell, direction) && (isKnown || marks.isRestShown)) {
					const Rect rect = hatchRect(rectOf({x, floor, z}), direction);
					const bool isCrossed = marks.session && marks.session->hasCrossed(cell, direction);
					const Rgba color = isCrossed ? palette::kGreen : isKnown ? palette::kPlanHatch : toRgba(palette::kUnseen, 1.8f);
					if (maze.isStairWay(cell, direction)) {
						const int way = maze.flightAt(cell);
						drawStair(canvas, rectOf({x, floor, z}), direction == Up ? way : oppositeOf(way), maze.isRamp(direction == Up ? cell : maze.neighborOf(cell, Down)), isCrossed || !isKnown ? color : toRgba(palette::kStair, 1));
						continue;
					}
					if (plan.hasLift(direction == Up ? cell : maze.neighborOf(cell, Down))) { // un ascensor: la flecha, en su caja
						const float edge = std::max(1.0f, rect.w * 0.1f);
						canvas.fillRect(rect, color, 2);
						canvas.fillRect({rect.x + edge, rect.y + edge, rect.w - 2 * edge, rect.h - 2 * edge}, palette::kDark, 1);
					}
					canvas.drawTextIn(rect, direction == Up ? "▲" : "▼", rect.w * 0.95f, color);
				}
			}
		}
	}

	const auto isEnd = [&](int cell) { return isHere(cell) && !(marks.session && marks.session->isArena()); }; // en una arena no hay inicio ni salida
	if (isEnd(maze.start) && marks.session) {
		// En la partida, un aro: con la flecha parecería el jugador.
		const Rect box = middleOf(maze.start, 0.5f);
		const float edge = box.w * 0.16f;
		canvas.fillRect(box, palette::kGreen, box.w / 2);
		canvas.fillRect({box.x + edge, box.y + edge, box.w - 2 * edge, box.h - 2 * edge}, palette::kDark, box.w / 2 - edge);
	} else if (isEnd(maze.start)) {
		const Rect box = middleOf(maze.start, 0.56f);
		canvas.fillRect(box, palette::kGreen, box.w / 2);
		canvas.drawTextIn(box, "▶", box.w * 0.6f, palette::kDark);
	}
	for (const auto& [exit, color] : {std::pair{maze.exit, palette::kGold}, {plan.secretExit, toRgba(palette::kSecret, 1)}}) {
		if (isEnd(exit)) {
			const Rect box = middleOf(exit, 0.56f);
			canvas.fillRect(box, color, box.w * 0.2f);
			canvas.drawTextIn(box, "⚑", box.w * 0.75f, palette::kDark);
		}
	}
	for (const int crystal : plan.crystals) {
		if (isHere(crystal)) {
			canvas.drawTextIn(middleOf(crystal, 1), "◆", m_side * 0.5f, palette::kCyan);
		}
	}
	const auto isUsed = [&](const ItemPlan& item) { // una fuente de la que ya ha bebido
		return marks.session && item.kind == ItemKind::Fountain && std::any_of(marks.session->items().begin(), marks.session->items().end(), [&](const Item& other) { return other.cell == item.cell && marks.session->hasTaken(other); });
	};
	for (const ItemPlan& item : plan.items) {
		if (isHere(item.cell)) {
			const Rect box = middleOf(item.cell, 0.6f);
			const Rgba& color = isUsed(item) ? palette::kTextOff : palette::kItems[static_cast<int>(item.kind)];
			drawItemIcon(canvas, box.x, box.y + box.h / 2, item.kind, color, box.w / 30);
		}
	}
	for (int color = 0; color < kMaxTeleports; ++color) {
		for (const int cell : {plan.teleports[color].one, plan.teleports[color].other}) {
			for (int ring = 0; ring < 4 && isHere(cell); ++ring) { // dos aros de su color
				const Rect box = middleOf(cell, 0.6f - 0.14f * static_cast<float>(ring));
				canvas.fillRect(box, ring % 2 == 0 ? toRgba(palette::kTeleports[color], 1) : palette::kDark, box.w / 2);
			}
		}
	}
	if (isHere(plan.flashlight)) {
		const Rect box = middleOf(plan.flashlight, 0.6f);
		const float unit = box.w / 30;
		const float middle = box.y + box.h / 2;
		canvas.fillRect({box.x, middle - 3.5f * unit, 15 * unit, 7 * unit}, palette::kText, 2 * unit);
		canvas.fillRect({box.x + 13 * unit, middle - 7 * unit, 7 * unit, 14 * unit}, palette::kText, 2 * unit);
		for (const float ray : {-6.0f, -1.0f, 4.0f}) {
			canvas.fillRect({box.x + 22 * unit, middle + ray * unit, 8 * unit, 2 * unit}, palette::kGold);
		}
	}
	for (int color = 0; color < kMaxDoors; ++color) {
		const LockPlan& lock = plan.locks[color];
		if (isHere(lock.keyCell)) {
			const Rect box = middleOf(lock.keyCell, 0.6f);
			drawLockIcon(canvas, box.x, box.y + box.h / 2, color, palette::lockRgba(color), lock.isLever, lock.isTimed, lock.isTarget, box.w / 30);
		}
		if (lock.hasDoor()) {
			drawDoor(canvas, maze, floor, lock.cell, lock.direction, palette::lockRgba(color), color);
		}
	}
	for (const DoorPlan& door : plan.doors) {
		drawDoor(canvas, maze, floor, door.cell, door.direction, palette::lockRgba(door.isCracked ? kCrackColor : door.isAmbush ? kAmbushColor : door.isSecret ? kSecretColor : kNoColor));
	}
	for (std::size_t i = 0; i < plan.guards.size(); ++i) {
		if (isHere(plan.guards[i].cell)) {
			// Arriba a la izquierda, por si en la celda hay algo más.
			const Rect rect = rectOf(maze.cellOf(plan.guards[i].cell));
			const Rect box = {rect.x + m_side * 0.07f, rect.y + m_side * 0.07f, m_side * 0.5f, m_side * 0.5f};
			for (const float place : {0.15f, 0.43f, 0.71f}) { // las patas de una araña
				if (plan.guards[i].kind == GuardKind::Spider) {
					canvas.fillRect({box.x - 0.16f * box.w, box.y + place * box.h, 1.32f * box.w, 0.12f * box.h}, palette::kRed);
				}
			}
			// Un aro: dorado, el de un tirador; verde, el de un cazador; blanco y grueso, el de un jefe; de cristal, el de un espectro; azul, el de un volador; negro y grueso, el de un perseguidor; blanco, el de un zombi.
			if (const GuardKind kind = plan.guards[i].kind; kind != GuardKind::Plain && kind != GuardKind::Spider) {
				const float edge = (kind == GuardKind::Boss || kind == GuardKind::Pursuer ? 0.24f : 0.13f) * box.w;
				const Rgba& ring = kind == GuardKind::Shooter ? palette::kGold : kind == GuardKind::Hunter ? palette::kGreen : kind == GuardKind::Wraith ? palette::kProps[static_cast<int>(PropKind::Mirror)] : kind == GuardKind::Flyer ? palette::kCyan : kind == GuardKind::Pursuer ? palette::kDark : palette::kText;
				canvas.fillRect({box.x - edge, box.y - edge, box.w + 2 * edge, box.h + 2 * edge}, ring, box.w / 2 + edge);
			}
			Rgba color = palette::kRed; // más apagado, el que no está en todas las dificultades
			color.a = plan.guards[i].presence == Presence::Always ? 1 : 0.55f;
			canvas.fillRect(box, color, box.w / 2);
			canvas.drawTextIn(box, std::to_string(i + 1), box.w * 0.72f, palette::kDark);
		}
	}
}

// Un marco alrededor del trozo. Lo que se sale del nivel no se dibuja.
void PlanView::drawSelection(Canvas& canvas, const Maze& maze, int floor, const BlockArea& area) const {
	const int left = std::max(area.corner[0], 0);
	const int top = std::max(area.corner[2], 0);
	const int right = std::min(area.corner[0] + area.width, maze.size[0]);
	const int bottom = std::min(area.corner[2] + area.depth, maze.size[2]);
	if (area.corner[1] != floor || left >= right || top >= bottom) {
		return;
	}
	const Rect first = rectOf({left, floor, top});
	const Rect all = {first.x, first.y, m_side * static_cast<float>(right - left), m_side * static_cast<float>(bottom - top)};
	Rgba color = palette::kCyan;
	color.a = 0.1f;
	canvas.fillRect(all, color);
	color.a = 0.95f;
	constexpr float kEdge = 3;
	canvas.fillRect({all.x - kEdge, all.y - kEdge, all.w + 2 * kEdge, kEdge}, color);
	canvas.fillRect({all.x - kEdge, all.y + all.h, all.w + 2 * kEdge, kEdge}, color);
	canvas.fillRect({all.x - kEdge, all.y, kEdge, all.h}, color);
	canvas.fillRect({all.x + all.w, all.y, kEdge, all.h}, color);
}

void PlanView::drawHover(Canvas& canvas, const Maze& maze, int floor, const Marks& marks) const {
	const Spot& hover = marks.hover;
	if (hover.cell < 0 || maze.cellOf(hover.cell)[1] != floor) {
		return;
	}
	const Cell cell = maze.cellOf(hover.cell);
	Rgba color = marks.hoverColor;
	color.a = 0.16f;
	fillCell(canvas, maze, cell, color);
	if (hover.direction < 0) {
		return;
	}
	color.a = 0.8f;
	if (axisOf(hover.direction) == 1) {
		const Rect rect = hatchRect(rectOf(cell), hover.direction);
		canvas.fillRect({rect.x - 2, rect.y + rect.h, rect.w + 4, 2}, color);
	} else {
		fillWall(canvas, maze, cell, hover.direction, 0.9f, std::max(3.0f, m_side * 0.12f), color);
	}
}

} // namespace meshmaze
