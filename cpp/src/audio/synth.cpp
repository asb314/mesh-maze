#include "audio/synth.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace meshmaze {

namespace {

// Da para notas desde 24 Hz.
constexpr std::size_t kRingSize = 2048;
// Por debajo de esto ya es cero: con números tan pequeños, el procesador va mucho más despacio.
constexpr double kSilence = 1e-12;

} // namespace

double frequencyOf(int note) {
	return 440 * std::pow(2, (note - 69) / 12.0);
}

double fadeOver(double seconds) {
	return std::pow(0.001, 1 / (seconds * kAudioRate));
}

void PluckedString::pluck(double frequency, double seconds, double dullness, double loudness, Random& random) {
	m_ring.assign(kRingSize, 0.0f);
	m_period = kAudioRate / frequency;
	m_dullness = dullness;
	damp(seconds);
	// La púa la deja en forma de diente de sierra, que tiene todos los armónicos, y algo de ruido, que es el roce.
	const auto count = static_cast<std::size_t>(m_period) + 2;
	for (std::size_t i = 0; i < count; ++i) {
		const double ramp = 2 * std::fmod(static_cast<double>(i) / m_period, 1.0) - 1;
		m_ring[i] = static_cast<float>(loudness * (0.75 * ramp + 0.25 * (2 * random.next() - 1)));
	}
	m_at = count;
}

void PluckedString::damp(double seconds) {
	m_keep = std::pow(fadeOver(seconds), m_period);
}

double PluckedString::next(double bend) {
	if (m_ring.empty()) {
		return 0;
	}
	// Una vuelta atrás, casi nunca cae justo en un valor: se mezclan los dos de al lado. Mezclar un poco más quita agudos.
	const double back = m_period / bend - m_dullness;
	const auto whole = static_cast<std::size_t>(back);
	const double rest = back - static_cast<double>(whole);
	const auto read = [&](std::size_t steps) { return static_cast<double>(m_ring[(m_at + kRingSize - steps) % kRingSize]); };
	const double near1 = read(whole);
	const double near2 = read(whole + 1);
	const double near3 = read(whole + 2);
	const double now = near1 * (1 - rest) + near2 * rest;
	const double before = near2 * (1 - rest) + near3 * rest;
	double value = m_keep * (now * (1 - m_dullness) + before * m_dullness);
	value = std::abs(value) < kSilence ? 0 : value;
	m_ring[m_at] = static_cast<float>(value);
	m_at = (m_at + 1) % kRingSize;
	return value;
}

Filter::Filter(double b0, double b1, double b2, double a0, double a1, double a2)
	: m_b0(b0 / a0), m_b1(b1 / a0), m_b2(b2 / a0), m_a1(a1 / a0), m_a2(a2 / a0) {}

Filter Filter::lowPass(double frequency, double width) {
	const double angle = 2 * std::numbers::pi * frequency / kAudioRate;
	const double alpha = std::sin(angle) / (2 * width);
	const double cosine = std::cos(angle);
	return {(1 - cosine) / 2, 1 - cosine, (1 - cosine) / 2, 1 + alpha, -2 * cosine, 1 - alpha};
}

Filter Filter::highPass(double frequency, double width) {
	const double angle = 2 * std::numbers::pi * frequency / kAudioRate;
	const double alpha = std::sin(angle) / (2 * width);
	const double cosine = std::cos(angle);
	return {(1 + cosine) / 2, -1 - cosine, (1 + cosine) / 2, 1 + alpha, -2 * cosine, 1 - alpha};
}

Filter Filter::peak(double frequency, double width, double decibels) {
	const double angle = 2 * std::numbers::pi * frequency / kAudioRate;
	const double alpha = std::sin(angle) / (2 * width);
	const double cosine = std::cos(angle);
	const double gain = std::pow(10, decibels / 40);
	return {1 + alpha * gain, -2 * cosine, 1 - alpha * gain, 1 + alpha / gain, -2 * cosine, 1 - alpha / gain};
}

double Filter::next(double value) {
	double result = m_b0 * value + m_first;
	result = std::abs(result) < kSilence ? 0 : result;
	m_first = m_b1 * value - m_a1 * result + m_second;
	m_second = m_b2 * value - m_a2 * result;
	return result;
}

} // namespace meshmaze
