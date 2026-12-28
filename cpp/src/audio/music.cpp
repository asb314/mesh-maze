#include "audio/music.h"

namespace meshmaze {

namespace {

constexpr double kVolumeSeconds = 0.3; // lo que tarda, más o menos, en notarse un cambio de volumen
constexpr double kMuffleSeconds = 0.15; // y en apagarse o aclararse al cruzar la superficie del agua
constexpr double kChangeSeconds = 0.1; // y en apagarse, para cambiar de canción
constexpr double kHushSeconds = 0.8;	 // o para quedarse en silencio
constexpr double kInaudible = 0.0005;

} // namespace

void Music::choose(MusicStyle style, const std::string& seed) {
	const bool isSame = style == m_style && (seed == m_seed || style == MusicStyle::Calm);
	m_style = style;
	m_seed = seed;
	m_isChanging = m_isChanging || !isSame;
}

void Music::restart() {
	m_isChanging = true;
	m_loudness = 0;
}

void Music::start() {
	m_isChanging = false;
	m_metal.reset();
	if (m_style != MusicStyle::Calm) {
		m_metal.emplace(m_style, m_seed);
	}
}

void Music::render(float* samples, int count) {
	for (int i = 0; i < count; ++i) {
		if (m_isChanging && m_loudness < 0.001) {
			start();
		}
		const double seconds = m_isChanging ? kChangeSeconds : m_isSilent ? kHushSeconds : kVolumeSeconds;
		m_loudness += ((m_isChanging || m_isSilent ? 0 : m_volume.load()) - m_loudness) / (seconds * kAudioRate);
		if (m_isSilent && !m_isChanging && m_loudness < kInaudible) {
			samples[2 * i] = samples[2 * i + 1] = 0; // la canción espera
			continue;
		}
		double left = 0;
		double right = 0;
		if (m_metal) {
			m_metal->next(left, right);
		} else {
			m_calm.next(left, right);
		}
		// Quedarse cerca del valor anterior quita los agudos.
		m_muffle += ((m_isMuffled ? 1 : 0) - m_muffle) / (kMuffleSeconds * kAudioRate);
		m_low[0] += (left - m_low[0]) * 0.05;
		m_low[1] += (right - m_low[1]) * 0.05;
		left += (m_low[0] - left) * m_muffle;
		right += (m_low[1] - right) * m_muffle;
		samples[2 * i] = static_cast<float>(left * m_loudness);
		samples[2 * i + 1] = static_cast<float>(right * m_loudness);
	}
}

} // namespace meshmaze
