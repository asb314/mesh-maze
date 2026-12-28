#include "core/security_camera.h"

#include "core/guard.h"
#include "core/random.h"
#include "core/trig.h"
#include "core/water.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace meshmaze {

namespace {

constexpr int kTurnOrder[] = {East, South, West, North}; // los cuatro lados, como los recorre un reloj
constexpr int kNearest = 5;								 // a cuántos pasos del inicio, como poco
constexpr int kApart = 5;								 // y unas de otras
constexpr int kFewestSeen = 4;							 // no merece la pena ponerla donde vea menos celdas

// Cuántas celdas ve desde ahí, entre todos los lados.
int countSeen(const Maze& maze, bool gravity, int cell) {
	int count = 0;
	for (int other = 0; other < maze.cellCount(); ++other) {
		const bool isLevel = maze.cellOf(other)[1] == maze.cellOf(cell)[1];
		count += other != cell && isLevel && canSee(maze, gravity, cell, other);
	}
	return count;
}

} // namespace

SecurityCamera::SecurityCamera(const Maze& layout, int cell) : m_cell(cell), m_position(centerOf(layout.cellOf(cell)) + Vec3{0, kCameraHeight, 0}) {
	std::copy_if(std::begin(kTurnOrder), std::end(kTurnOrder), std::back_inserter(m_ways), [&](int direction) { return layout.hasLink(cell, direction); });
	if (m_ways.empty()) {
		m_ways.push_back(East); // solo puede pasar si su única salida era una puerta secreta
	}
	if (m_ways.size() == 1) {
		m_ways.push_back(oppositeOf(m_ways[0])); // en un callejón, se vuelve un rato hacia la pared
	}
	// Cada una empieza por un lado, según dónde esté. Así, dos seguidas no van a la vez.
	const Cell place = layout.cellOf(cell);
	m_way = (place[0] + place[1] + place[2]) % static_cast<int>(m_ways.size());
}

SecurityCamera::News SecurityCamera::step(bool seesPlayer, double seconds) {
	if (m_isBroken) {
		return News::None;
	}
	m_silence = std::max(0.0, m_silence - seconds);
	if (seesPlayer) {
		const bool wasCalm = m_alert <= 0;
		m_alert = std::min(1.0, m_alert + seconds / kCameraWarning);
		if (m_alert >= 1 && m_silence <= 0) {
			m_silence = kCameraCall;
			return News::Alarm;
		}
		return wasCalm ? News::Spotted : News::None;
	}
	if (m_alert > 0) {
		m_alert = std::max(0.0, m_alert - seconds / kCameraMemory);
		return News::None;
	}
	m_time += seconds;
	if (m_time > kCameraStare + kCameraTurn) {
		m_time = 0;
		m_way = (m_way + 1) % static_cast<int>(m_ways.size());
	}
	return News::None;
}

Vec3 SecurityCamera::aim() const {
	const auto angleTo = [](int direction) { return angleOf(axisOf(direction) == 2 ? signOf(direction) : 0, axisOf(direction) == 0 ? signOf(direction) : 0); };
	const double from = angleTo(m_ways[m_way]);
	const double turn = std::remainder(angleTo(m_ways[(m_way + 1) % m_ways.size()]) - from, 2 * std::numbers::pi); // por el lado más corto
	const double part = std::clamp((m_time - kCameraStare) / kCameraTurn, 0.0, 1.0);
	const double angle = from + turn * part * part * (3 - 2 * part); // arranca y para con suavidad
	return {cosine(angle), 0, sine(angle)};
}

bool fitsCamera(const Blueprint& blueprint, int cell) {
	const Maze& maze = blueprint.layout;
	const bool hasWay = std::any_of(std::begin(kTurnOrder), std::end(kTurnOrder), [&](int direction) { return maze.hasLink(cell, direction); });
	return hasWay && cell != maze.start && !maze.hasLink(cell, Up) && !maze.opensHall(cell, Up) && !isDeep(blueprint.waters[cell]) && !blueprint.crushers[cell];
}

void placeCameras(Blueprint& blueprint, int count) {
	const Maze maze = layoutWithoutSecrets(blueprint);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	std::vector<bool> hasLamp(maze.links.size(), false); // cuelga del mismo sitio
	for (const Prop& prop : propsOf(blueprint)) {
		hasLamp[prop.cell] = hasLamp[prop.cell] || prop.wall == Up;
	}
	std::vector<int> cells;
	std::vector<int> seen(maze.links.size(), 0);
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		const bool isFree = steps[cell] >= kNearest && steps[cell] < kUnreachable && !hasLamp[cell] && !blueprint.isTaken(cell) && fitsCamera(blueprint, cell);
		seen[cell] = isFree ? countSeen(maze, blueprint.gravity, cell) : 0;
		if (seen[cell] >= kFewestSeen) {
			cells.push_back(cell);
		}
	}
	Random random("camaras:" + blueprint.seed);
	for (int number = 0; number < count && !cells.empty(); ++number) {
		// Una de las mejores, no siempre la mejor.
		std::stable_sort(cells.begin(), cells.end(), [&](int one, int other) { return seen[one] > seen[other]; });
		const int cell = cells[random.below(static_cast<int>(cells.size() + 2) / 3)];
		blueprint.items.push_back({ItemKind::Camera, cell});
		const std::vector<int> away = stepsFrom(maze, cell);
		std::erase_if(cells, [&](int other) { return away[other] < kApart; });
	}
}

} // namespace meshmaze
