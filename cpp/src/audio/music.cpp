#include "audio/music.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace meshmaze {

namespace {

constexpr double kTurn = 2 * std::numbers::pi;
constexpr double kChordSeconds = 12;
constexpr double kFadeSeconds = 5; // lo que tarda un acorde en entrar, mientras el anterior se va
constexpr double kBeatSeconds = 1.5;
constexpr double kEchoSeconds = 0.56;
constexpr double kVolumeSeconds = 0.3; // lo que tarda, más o menos, en notarse un cambio de volumen

// Las notas van con los números de MIDI: 60 es el do central y cada unidad, medio tono.
constexpr int kChords[4][5] = {
	{38, 45, 53, 60, 64}, // re menor con novena
	{34, 46, 53, 57, 60}, // si bemol mayor
	{41, 48, 52, 57, 60}, // fa mayor
	{36, 43, 52, 57, 62}, // do mayor con sexta y novena
};
// Notas sueltas que suenan bien sobre los cuatro acordes.
constexpr int kMelody[] = {62, 65, 67, 69, 72, 74, 77};

double frequencyOf(int note) {
	return 440 * std::pow(2, (note - 69) / 12.0);
}

double smooth(double t) {
	t = std::clamp(t, 0.0, 1.0);
	return t * t * (3 - 2 * t);
}

} // namespace

Music::Music() : m_random("musica") {
	for (std::size_t chord = 0; chord < m_chords.size(); ++chord) {
		std::transform(std::begin(kChords[chord]), std::end(kChords[chord]), m_chords[chord].begin(), frequencyOf);
	}
	constexpr int kSize = 4096;
	m_wave.resize(kSize + 1); // el último repite el primero: así se puede mezclar cada uno con el siguiente
	for (int i = 0; i <= kSize; ++i) {
		const double angle = kTurn * i / kSize;
		m_wave[i] = static_cast<float>(std::sin(angle) + 0.35 * std::sin(2 * angle) + 0.12 * std::sin(3 * angle));
	}
	for (std::vector<float>& ear : m_echo) {
		ear.assign(static_cast<std::size_t>(kEchoSeconds * kAudioRate), 0.0f);
	}
}

double Music::waveAt(double turns) const {
	const double place = (turns - std::floor(turns)) * static_cast<double>(m_wave.size() - 1);
	const auto index = static_cast<std::size_t>(place);
	const double rest = place - static_cast<double>(index);
	return m_wave[index] * (1 - rest) + m_wave[index + 1] * rest;
}

void Music::addChords(double time, double& left, double& right) const {
	const auto turn = static_cast<std::int64_t>(time / kChordSeconds);
	const double inside = time - static_cast<double>(turn) * kChordSeconds;
	const double entered = smooth(inside / kFadeSeconds);
	// El acorde actual y, mientras no se apague del todo, el anterior.
	for (const std::int64_t offset : {0, 1}) {
		const double loudness = offset == 0 ? entered : 1 - entered;
		if (loudness <= 0 || turn < offset) {
			continue;
		}
		const std::array<double, 5>& chord = m_chords[(turn - offset) % static_cast<std::int64_t>(m_chords.size())];
		for (int i = 0; i < 5; ++i) {
			// Cada nota sube y baja a su ritmo, y a cada oído le llega además algo desafinada, uno por
			// debajo y otro por encima: así el acorde parece moverse.
			const double swell = 0.65 + 0.35 * std::sin(kTurn * (0.045 + 0.013 * i) * time + i);
			const double strength = 0.018 * loudness * swell;
			const double middle = waveAt(chord[i] * time);
			left += strength * (middle + waveAt(chord[i] * 0.9985 * time));
			right += strength * (middle + waveAt(chord[i] * 1.0015 * time));
		}
	}
}

void Music::addNotes(double time, double& left, double& right) {
	const auto beat = static_cast<std::int64_t>(time / kBeatSeconds);
	if (beat != m_beat) {
		m_beat = beat;
		if (m_random.next() < 0.45) {
			const int note = kMelody[m_random.below(static_cast<int>(std::size(kMelody)))];
			m_notes[beat % m_notes.size()] = {time, frequencyOf(note), m_random.next() * 1.4 - 0.7};
		}
	}
	for (const Note& note : m_notes) {
		const double age = time - note.start;
		if (age > 5) {
			continue;
		}
		const double angle = kTurn * note.frequency * age;
		const double wave = std::sin(angle) + 0.4 * std::exp(-4 * age) * std::sin(2 * angle);
		const double strength = 0.05 * std::min(1.0, age / 0.012) * std::exp(-1.6 * age) * (1 - age / 5);
		left += strength * wave * std::sqrt((1 - note.side) / 2);
		right += strength * wave * std::sqrt((1 + note.side) / 2);
	}
}

void Music::render(float* samples, int count) {
	for (int i = 0; i < count; ++i) {
		const double time = static_cast<double>(m_clock++) / kAudioRate;
		double left = 0;
		double right = 0;
		addNotes(time, left, right);
		// El eco de un oído sale por el otro, cada vez más flojo.
		const double fromLeft = m_echo[0][m_echoAt];
		const double fromRight = m_echo[1][m_echoAt];
		left += 0.45 * fromRight;
		right += 0.45 * fromLeft;
		m_echo[0][m_echoAt] = static_cast<float>(left);
		m_echo[1][m_echoAt] = static_cast<float>(right);
		m_echoAt = (m_echoAt + 1) % m_echo[0].size();

		addChords(time, left, right);
		m_loudness += (m_volume - m_loudness) / (kVolumeSeconds * kAudioRate);
		samples[2 * i] = static_cast<float>(left * m_loudness);
		samples[2 * i + 1] = static_cast<float>(right * m_loudness);
	}
}

} // namespace meshmaze
