#include "game/wound_pulse.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr double kBeatSeconds = 1.1;
constexpr double kSecondBeat = 0.24; // cada latido son dos golpes: lo que tarda el otro (ver Sound::Heartbeat)
constexpr double kFadeSeconds = 0.4;

} // namespace

bool WoundPulse::update(bool isWounded, double seconds) {
	m_share = std::clamp(m_share + (isWounded ? 1 : -1) * seconds / kFadeSeconds, 0.0, 1.0);
	if (!isWounded) {
		m_age = 0;
		return false;
	}
	const double before = m_age;
	m_age += seconds;
	return before == 0 || std::floor(m_age / kBeatSeconds) > std::floor(before / kBeatSeconds);
}

double WoundPulse::strength(bool isSteady) const {
	if (isSteady) {
		return 0.8 * m_share;
	}
	const double part = std::fmod(m_age, kBeatSeconds);
	const double beat = std::exp(-8 * part) + (part > kSecondBeat ? 0.7 * std::exp(-8 * (part - kSecondBeat)) : 0);
	return (0.7 + 0.3 * std::min(1.0, beat)) * m_share;
}

double WoundPulse::loudness() const {
	return 0.35 + 0.65 * std::clamp((8 - m_age) / 4, 0.0, 1.0);
}

} // namespace meshmaze
