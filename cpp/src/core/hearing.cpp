#include "core/hearing.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

// Más lejos de estas celdas de camino no se oye nada.
constexpr double kGuardRange = 9;
constexpr double kExitRange = 10;
constexpr double kCurrentRange = 5;
constexpr double kFireRange = 5; // y el agua tóxica y el gas
constexpr double kFountainRange = 9;
constexpr double kLampRange = 4;
constexpr double kCableRange = 7;
constexpr double kAmbienceLoudness = 0.45; // en cada oído, lo que se oye por toda una zona
// Lo que se carga a un oído un sonido que viene justo de su lado. Con 1, el otro no oiría nada.
constexpr double kSideShare = 0.85;

// Reparte un sonido que llega con esa fuerza y viene desde `source`.
Hearing shareOut(const Session& session, double loudness, const Vec3& source) {
	const Vec3 way = source - session.position();
	const double distance = std::max(length(way), 0.3);
	const Vec3 right = basisOf(session.look()).right;
	const double side = kSideShare * dot(way, right) / distance; // -1 izquierda, 1 derecha
	// Con raíces, la fuerza total es la misma venga de donde venga.
	return {loudness * std::sqrt((1 - side) / 2), loudness * std::sqrt((1 + side) / 2), way * (1 / distance)};
}

// Cómo se oye la celda más cercana de las que cumplen `isSource`. Tiene que haber alguna.
template <typename Test>
Hearing hearNearest(const Session& session, double range, Test isSource) {
	const Maze& layout = session.layout();
	const std::vector<int> steps = stepsFrom(layout, session.currentCell());
	int nearest = -1;
	for (int cell = 0; cell < layout.cellCount(); ++cell) {
		if (isSource(cell) && (nearest < 0 || steps[cell] < steps[nearest])) {
			nearest = cell;
		}
	}
	return hearPoint(session, layout, centerOf(layout.cellOf(nearest)), range);
}

} // namespace

Hearing hearPoint(const Session& session, const Maze& maze, const Vec3& point, double range) {
	const std::vector<int> path = findPath(maze, session.currentCell(), maze.indexAt(point));
	if (path.empty()) {
		return {};
	}
	const double steps = static_cast<double>(path.size()) - 1;
	// Por un teletransporte puede estar mucho más cerca que en línea recta.
	bool isStraight = true;
	for (std::size_t i = 1; i < path.size(); ++i) {
		isStraight = isStraight && maze.jumpFrom(path[i - 1]) != path[i];
	}
	const double distance = std::max(isStraight ? length(point - session.position()) : 0, steps - 0.5);
	if (distance >= range) {
		return {};
	}
	const double loudness = std::pow(1 - distance / range, 2);
	// De dónde viene: del propio punto si está al lado; si no, de la primera puerta del camino.
	return shareOut(session, loudness, steps <= 1 ? point : centerOf(maze.cellOf(path[1])));
}

Hearing hearStraight(const Session& session, const Vec3& point, double range) {
	const double distance = length(point - session.position());
	return distance >= range ? Hearing{} : shareOut(session, std::pow(1 - distance / range, 2), point);
}

Hearing hearGuards(const Session& session) {
	Hearing total;
	double loudest = 0;
	for (const Guard& guard : session.guards()) {
		if (!guard.isAlive() || guard.kind() == GuardKind::Zombie) { // un zombi no zumba: gime (cry.h)
			continue;
		}
		// Las puertas no paran ni a los vigilantes ni a su zumbido: por eso, layout().
		const Hearing one = hearPoint(session, session.layout(), guard.position(), kGuardRange);
		total.left += one.left;
		total.right += one.right;
		if (strengthOf(one) > loudest) {
			loudest = strengthOf(one);
			total.way = one.way; // se señala el que más se oye
		}
	}
	return {std::min(total.left, 1.0), std::min(total.right, 1.0), total.way};
}

Hearing hearExit(const Session& session) {
	const Maze& maze = session.maze();
	return session.isArena() ? Hearing{} : hearPoint(session, maze, centerOf(maze.cellOf(session.goal())), kExitRange);
}

Hearing hearFire(const Session& session) {
	return session.blueprint().hasFires() ? hearNearest(session, kFireRange, [&](int cell) { return session.now().burning[cell]; }) : Hearing{};
}

Hearing hearToxicWater(const Session& session) {
	return session.blueprint().hasToxicWater() ? hearNearest(session, kFireRange, [&](int cell) { return isToxic(session.now().waters[cell]); }) : Hearing{};
}

Hearing hearGas(const Session& session) {
	return session.blueprint().hasGas() ? hearNearest(session, kFireRange, [&](int cell) { return session.now().gases[cell] != Gas::None; }) : Hearing{};
}

Hearing hearFountain(const Session& session) {
	const std::vector<Item>& items = session.items();
	const auto isFountain = [&](int cell) { return std::any_of(items.begin(), items.end(), [&](const Item& item) { return item.kind == ItemKind::Fountain && item.cell == cell; }); };
	return session.blueprint().hasItem(ItemKind::Fountain) ? hearNearest(session, kFountainRange, isFountain) : Hearing{};
}

Hearing hearCurrent(const Session& session) {
	const Blueprint& plan = session.blueprint();
	const auto isRunning = [&](int cell) { return session.now().currents[cell] >= 0 || (session.waterRise(cell) > 0 && session.waterRise(cell) < 1); }; // también la que está subiendo o bajando
	return plan.hasCurrents() || plan.movesWater() ? hearNearest(session, kCurrentRange, isRunning) : Hearing{};
}

Hearing hearLamps(const Session& session) {
	const std::vector<Light>& lights = session.plannedLights();
	const bool hasAny = std::find(lights.begin(), lights.end(), Light::Flickering) != lights.end();
	return hasAny ? hearNearest(session, kLampRange, [&](int cell) { return lights[cell] == Light::Flickering; }) : Hearing{};
}

Hearing hearLooseLamps(const Session& session) {
	Hearing loudest;
	for (const int cell : session.looseLamps()) {
		const Hearing one = hearPoint(session, session.layout(), centerOf(session.layout().cellOf(cell)), kLampRange);
		const double power = loosePowerAt(session.age(), cell);
		if (power * (one.left + one.right) > loudest.left + loudest.right) {
			loudest = soften(one, power);
		}
	}
	return loudest;
}

CableHearing hearCables(const Session& session) {
	CableHearing total;
	double loudest = 0;
	for (const Cable& cable : session.cables()) {
		const Hearing one = hearPoint(session, session.layout(), centerOf(session.layout().cellOf(cable.cell)), kCableRange);
		const double spark = sparkAt(cable.time);
		const double strength = 0.25 + 0.75 * spark;
		total.hearing.left += strength * one.left;
		total.hearing.right += strength * one.right;
		if (strength * (one.left + one.right) > loudest) {
			loudest = strength * (one.left + one.right);
			total.spark = spark;
			total.hearing.way = one.way;
		}
	}
	total.hearing = {std::min(total.hearing.left, 1.0), std::min(total.hearing.right, 1.0), total.hearing.way};
	return total;
}

std::array<Hearing, kNoiseCount> hearNoises(const Session& session, double seconds) {
	const Blueprint& plan = session.blueprint();
	std::array<Hearing, kNoiseCount> heard = {};
	const auto add = [&](Noise noise, const Hearing& one) {
		Hearing& loudest = heard[static_cast<std::size_t>(noise)];
		loudest = one.left + one.right > loudest.left + loudest.right ? one : loudest;
	};
	if (const Noise ambience = plan.ambiences[session.currentCell()]; ambience != Noise::None) {
		add(ambience, {kAmbienceLoudness, kAmbienceLoudness});
	}
	for (const SoundPlan& sound : plan.sounds) {
		if (const double power = noisePowerAt(sound, seconds); power > 0) {
			const Hearing one = hearPoint(session, session.layout(), centerOf(session.layout().cellOf(sound.cell)), sound.range);
			add(sound.noise, soften(one, power));
		}
	}
	for (const Trigger& trigger : session.triggers()) {
		const double power = trigger.isSprung && trigger.plan.effect == Effect::Ring ? noiseTailAt(trigger.age) : 0;
		if (power > 0) { // se tiene que oír, haya o no camino hasta allí
			const Hearing one = hearStraight(session, centerOf(session.layout().cellOf(trigger.plan.target)), kLongestReach);
			add(trigger.plan.noise, soften(one, power));
		}
	}
	return heard;
}

double measureEcho(const Session& session) {
	const Maze& maze = session.walls();
	int longest = 0;
	for (const int forward : {East, Up, South}) {
		// Celdas seguidas en línea recta, hacia un lado y hacia el otro.
		int run = 1;
		for (const int direction : {forward, oppositeOf(forward)}) {
			for (int cell = session.currentCell(); maze.hasLink(cell, direction); ++run) {
				cell = maze.neighborOf(cell, direction);
			}
		}
		longest = std::max(longest, run);
	}
	return std::clamp((longest - 2) / 5.0, 0.0, 1.0);
}

} // namespace meshmaze
