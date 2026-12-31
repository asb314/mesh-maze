#include "core/rumble.h"

#include <algorithm>

namespace meshmaze {

namespace {

Rumble rumbleOf(GameEvent event) {
	if (isDowning(event)) {
		return {1, 0.8, 0.6};
	}
	if (isWound(event)) {
		return {0.6, 0.6, 0.25};
	}
	switch (event) {
	case GameEvent::PistolFired:
		return {0.15, 0.4, 0.08};
	case GameEvent::PlasmaFired: // dispara a ráfagas: que canse poco
		return {0.05, 0.3, 0.06};
	case GameEvent::ShotgunFired:
		return {0.6, 0.5, 0.16};
	case GameEvent::DoubleShotgunFired:
		return {0.85, 0.7, 0.22};
	case GameEvent::RifleFired:
		return {0.7, 0.6, 0.2};
	case GameEvent::RocketFired:
		return {0.7, 0.3, 0.25};
	case GameEvent::AxeStuck:
		return {0.45, 0.2, 0.1};
	case GameEvent::CrackPushed: // empuja algo que pesa
	case GameEvent::WallPushed:
		return {0.3, 0.1, 0.15};
	default:
		return {};
	}
}

} // namespace

Rumble rumbleOf(const std::vector<GameEvent>& events) {
	Rumble strongest;
	for (const GameEvent event : events) {
		strongest = std::max(strongest, rumbleOf(event), [](const Rumble& one, const Rumble& other) { return one.strength() < other.strength(); });
	}
	return strongest;
}

Rumble rumbleOfBlast(double loudness) {
	const double share = std::clamp(loudness, 0.0, 1.0);
	return {share, 0.5 * share, 0.15 + 0.3 * share};
}

} // namespace meshmaze
