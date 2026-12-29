#include "core/bystander.h"

#include "core/barrel.h"
#include "core/random.h"

#include <algorithm>
#include <utility>

namespace meshmaze {

namespace {

constexpr double kRunSpeed = 1.15; // celdas por segundo: algo menos que quien la persigue
constexpr double kPlanSeconds = 0.25;
constexpr int kFarEnough = 10;	   // a estos pasos de los vigilantes, da igual más lejos
// Al azar, a estos pasos por lo menos del inicio, de cada vigilante y de otra persona.
constexpr int kNearest = 4;
constexpr int kGuardGap = 2;
constexpr int kApart = 4;

} // namespace

Bystander::Bystander(const Maze& layout, int home, CornerList takenCorners) : m_roads(layout), m_takenCorners(std::move(takenCorners)), m_refuge(home) {
	m_traveler.placeIn(layout, home);
	m_traveler.moveTo(layout, false, home, standInCorner(layout, home, m_takenCorners[home]), 1); // de un salto: aún no ha empezado
	m_traveler.begin();
}

void Bystander::flee(const Maze& roads, const std::vector<int>& dangers) {
	m_roads = roads;
	const int here = cell();
	const std::vector<int> steps = stepsFrom(m_roads, here);
	const auto safetyOf = [&](int place) { return steps[place] < dangers[place] ? std::min(dangers[place], kFarEnough) : 0; };
	int best = here;
	for (int place = 0; place < m_roads.cellCount(); ++place) {
		const int gain = safetyOf(place) - safetyOf(best);
		if (steps[place] < kUnreachable && (gain > 0 || (gain == 0 && steps[place] < steps[best]))) {
			best = place;
		}
	}
	// Si a donde iba sigue siendo casi igual de bueno, no cambia de idea.
	const bool isStillGood = m_isFleeing && steps[m_refuge] < kUnreachable && safetyOf(m_refuge) > 0 && safetyOf(m_refuge) + 1 >= safetyOf(best);
	m_refuge = isStillGood ? m_refuge : best;
	m_isFleeing = m_refuge != here;
	m_plannedIn = here;
	m_planAge = 0;
}

bool Bystander::needsPlan() const {
	return m_plannedIn != cell() || m_planAge > kPlanSeconds;
}

void Bystander::die() {
	m_isAlive = false;
	m_isFleeing = false;
}

void Bystander::step(bool gravity, const Vec3& gaze, double seconds) {
	m_traveler.begin();
	if (!m_isAlive) {
		m_dead += seconds;
		m_traveler.finish(seconds);
		return;
	}
	m_planAge += seconds;
	const Vec3 corner = standInCorner(m_roads, m_refuge, m_takenCorners[m_refuge]);
	const bool hasWay = m_traveler.moveTo(m_roads, gravity, m_refuge, corner, kRunSpeed * seconds);
	if (position() == corner || !hasWay) {
		m_isFleeing = false;
		m_refuge = hasWay ? m_refuge : cell();
	}
	m_traveler.finish(seconds, m_isFleeing ? std::nullopt : std::optional(gaze));
}

void placeBystanders(Blueprint& blueprint, int count) {
	const Maze maze = layoutWithoutSecrets(blueprint);
	const std::vector<int> steps = stepsFrom(maze, maze.start);
	std::vector<int> best; // los callejones sin luz; después, los demás callejones, y después, el resto
	std::vector<int> deadEnds;
	std::vector<int> others;
	std::vector<bool> isWatched(maze.links.size(), false);
	for (const GuardPlan& guard : blueprint.guards) {
		const std::vector<int> away = stepsFrom(maze, guard.cell);
		for (int cell = 0; cell < maze.cellCount(); ++cell) {
			isWatched[cell] = isWatched[cell] || away[cell] < kGuardGap;
		}
	}
	const std::vector<Light> lights = lightsOf(blueprint);
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		if (steps[cell] >= kNearest && steps[cell] < kUnreachable && !isWatched[cell] && !blueprint.isTaken(cell) && isClear(blueprint, cell)) {
			(maze.linkCount(cell) != 1 ? others : lights[cell] == Light::Dark ? best : deadEnds).push_back(cell);
		}
	}
	Random random("inocentes:" + blueprint.seed);
	for (int number = 0; number < count; ++number) {
		const std::vector<int>& places = !best.empty() ? best : !deadEnds.empty() ? deadEnds : others;
		if (places.empty()) {
			return;
		}
		const int cell = places[random.below(static_cast<int>(places.size()))];
		blueprint.items.push_back({ItemKind::Bystander, cell});
		const std::vector<int> away = stepsFrom(maze, cell);
		for (std::vector<int>* cells : {&best, &deadEnds, &others}) {
			std::erase_if(*cells, [&](int other) { return away[other] < kApart; });
		}
	}
}

} // namespace meshmaze
