#include "audio/music.h"

namespace meshmaze {

namespace {

constexpr double kVolumeSeconds = 0.3; // lo que tarda, más o menos, en notarse un cambio de volumen
constexpr double kChangeSeconds = 0.1; // y en apagarse, para cambiar de canción

} // namespace

void Music::choose(MusicStyle style, const std::string& seed) {
	const bool isSame = style == m_style && (seed == m_seed || style == MusicStyle::Calm);
	m_style = style;
	m_seed = seed;
	m_isChanging = m_isChanging || !isSame;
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
		const double seconds = m_isChanging ? kChangeSeconds : kVolumeSeconds;
		m_loudness += ((m_isChanging ? 0 : m_volume.load()) - m_loudness) / (seconds * kAudioRate);
		double left = 0;
		double right = 0;
		if (m_metal) {
			m_metal->next(left, right);
		} else {
			m_calm.next(left, right);
		}
		samples[2 * i] = static_cast<float>(left * m_loudness);
		samples[2 * i + 1] = static_cast<float>(right * m_loudness);
	}
}

} // namespace meshmaze
