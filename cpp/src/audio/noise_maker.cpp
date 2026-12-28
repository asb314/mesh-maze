#include "audio/noise_maker.h"

#include "audio/synth.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <utility>

namespace meshmaze {

namespace {

constexpr double kTurn = 2 * std::numbers::pi;

// Unos segundos que se repiten: lo que se pasa del final sigue por el principio.
class Loop {
public:
	explicit Loop(double seconds, const char* seed) : m_samples(static_cast<std::size_t>(seconds * kAudioRate)), m_random(seed) {}

	std::size_t size() const { return m_samples.size(); }
	double seconds() const { return static_cast<double>(size()) / kAudioRate; }
	double noise() { return m_random.next() * 2 - 1; }
	double between(double low, double high) { return low + (high - low) * m_random.next(); }
	float& at(std::size_t place) { return m_samples[place % size()]; }

	// Una onda lenta, de -1 a 1, que da `turns` vueltas enteras: al repetirse casa.
	double sway(std::size_t place, int turns, double start = 0) const { return std::sin(kTurn * (turns * static_cast<double>(place) / static_cast<double>(size()) + start)); }

	// Suma lo que da `wave(segundos)` durante ese rato, a partir de `start`.
	template <typename Wave>
	void add(double start, double seconds, Wave wave) {
		const auto first = static_cast<std::size_t>(start * kAudioRate);
		const auto count = static_cast<std::size_t>(seconds * kAudioRate);
		for (std::size_t i = 0; i < count; ++i) {
			at(first + i) += static_cast<float>(wave(static_cast<double>(i) / kAudioRate));
		}
	}

	// Rellena todo con lo que da `wave(valor)`, que no sabe que se va a repetir: el final se funde con lo que venía antes del principio.
	template <typename Wave>
	void fill(Wave wave) {
		const std::size_t overlap = kAudioRate / 2;
		for (std::size_t i = 0; i < size() + overlap; ++i) {
			const double value = wave(i % size());
			const double part = static_cast<double>(i < overlap ? i : i - size()) / static_cast<double>(overlap);
			const double share = i < overlap ? std::sqrt(part) : i >= size() ? std::sqrt(1 - part) : 1; // con raíces, el ruido no baja a mitad
			at(i) += static_cast<float>(value * share);
		}
	}

	// Lo deja con ese pico.
	std::vector<float> finish(float peak) {
		float highest = 0.0001f;
		for (const float sample : m_samples) {
			highest = std::max(highest, std::abs(sample));
		}
		for (float& sample : m_samples) {
			sample *= peak / highest;
		}
		return std::move(m_samples);
	}

private:
	std::vector<float> m_samples;
	Random m_random;
};

// Se apaga: 1 al empezar y casi nada a los `seconds`.
double fall(double time, double seconds) {
	return std::exp(-5 * time / seconds) * std::min(1.0, time / 0.003); // sube en 3 ms, para que no chasquee
}

// Dos filtros que siguen al sonido, uno detrás de otro: deja lo que hay entre los dos.
struct Band {
	double high = 0;
	double low = 0;

	double next(double value, double upper, double lower) {
		high += (value - high) * upper;
		low += (high - low) * lower;
		return high - low;
	}
};

// El silbido del viento sube y baja de tono con las rachas: un filtro que resuena, y por dónde lo hace se mueve.
std::vector<float> makeWind() {
	Loop loop(14, "viento");
	double low = 0;
	double band = 0;
	Band breath;
	loop.fill([&](std::size_t i) {
		const double gust = 0.5 + 0.25 * loop.sway(i, 2) + 0.15 * loop.sway(i, 3, 0.3) + 0.1 * loop.sway(i, 7, 0.6); // de 0 a 1
		const double value = loop.noise();
		const double speed = kTurn * (230 + 420 * gust) / kAudioRate;
		low += speed * band;
		band += speed * (value - low - 0.12 * band);
		return (0.12 * band + 0.8 * breath.next(value, 0.05, 0.008)) * (0.25 + 0.75 * gust * gust);
	});
	return loop.finish(0.5f);
}

// Un rumor parejo y, encima, las gotas que caen cerca.
std::vector<float> makeRain() {
	Loop loop(9, "lluvia");
	Band veil;
	loop.fill([&](std::size_t i) { return veil.next(loop.noise(), 0.28, 0.06) * (0.9 + 0.1 * loop.sway(i, 3)); });
	for (int drop = 0; drop < 700; ++drop) {
		const double tone = loop.between(1400, 5200);
		const double loudness = 0.35 * std::pow(loop.between(0, 1), 3);
		loop.add(loop.between(0, loop.seconds()), 0.02, [&](double time) { return loudness * std::sin(kTurn * tone * time) * fall(time, 0.012); });
	}
	return loop.finish(0.3f);
}

// El chasquido y, detrás, el retumbar, que se aleja a golpes. Y mucho rato callado hasta el siguiente.
std::vector<float> makeThunder() {
	Loop loop(17, "trueno");
	double crack = 0;
	loop.add(0, 0.7, [&](double time) {
		crack += (loop.noise() - crack) * 0.35;
		return 0.9 * crack * fall(time, 0.5);
	});
	for (const auto& [start, seconds, loudness] : std::initializer_list<std::array<double, 3>>{{0.03, 3.0, 5.0}, {0.55, 2.6, 3.6}, {1.3, 3.4, 3.0}, {2.4, 4.0, 2.1}, {3.9, 5.0, 1.3}}) {
		double first = 0;
		double second = 0;
		loop.add(start, seconds, [&, seconds = seconds, loudness = loudness](double time) {
			first += (loop.noise() - first) * 0.014;
			second += (first - second) * 0.02;
			return loudness * (second + 0.12 * first) * std::min(1.0, time / 0.08) * fall(time, seconds);
		});
	}
	return loop.finish(0.6f);
}

// Dos olas: vienen, rompen y se retiran por la arena.
std::vector<float> makeWaves() {
	Loop loop(15, "olas");
	Band deep;
	Band foam;
	loop.fill([&](std::size_t i) {
		const double time = std::fmod(static_cast<double>(i) / kAudioRate, 7.5);
		const double swell = time < 1.8 ? std::pow(time / 1.8, 2) : std::exp(-(time - 1.8) / 1.9);
		const double hiss = time < 1.5 ? 0 : std::min(1.0, (time - 1.5) / 0.5) * std::exp(-(time - 1.5) / 1.4);
		const double value = loop.noise();
		return 1.3 * deep.next(value, 0.05, 0.004) * (0.25 + swell) + 0.35 * foam.next(value, 0.6, 0.12) * hiss;
	});
	return loop.finish(0.5f);
}

// Gotas en un charco, con su eco de cueva.
std::vector<float> makeDripping() {
	Loop loop(11, "goteo");
	for (double start = 0; start < loop.seconds() - 0.7; start += loop.between(0.55, 1.7)) {
		const double tone = loop.between(620, 1150);
		for (int echo = 0; echo < 4; ++echo) {
			const double loudness = std::pow(0.4, echo);
			double phase = 0;
			loop.add(start + 0.19 * echo, 0.16, [&](double time) {
				phase += tone * (1 + 5 * time) / kAudioRate; // sube de tono según se cierra la burbuja
				return loudness * std::sin(kTurn * phase) * fall(time, 0.13);
			});
		}
	}
	return loop.finish(0.35f);
}

// Un motor que zumba y, a compás, un émbolo que golpea y suelta vapor.
std::vector<float> makeMachine() {
	Loop loop(8, "máquina");
	Band steam;
	for (int beat = 0; beat < 5; ++beat) {
		const double start = 1.6 * beat;
		loop.add(start, 0.5, [&](double time) { return 0.9 * (std::sin(kTurn * 62 * time) + 0.35 * std::sin(kTurn * 397 * time) + 0.25 * std::sin(kTurn * 611 * time)) * fall(time, 0.35); });
		loop.add(start + 0.75, 0.6, [&](double time) { return 0.9 * steam.next(loop.noise(), 0.5, 0.15) * std::min(1.0, time / 0.05) * fall(time, 0.6); });
	}
	loop.fill([&](std::size_t i) { // 50 vueltas por segundo son un número entero en todo el rato: casa solo
		double hum = 0;
		for (const auto& [times, loudness] : {std::pair{1, 0.3}, {2, 0.35}, {3, 0.16}, {6, 0.08}}) {
			hum += loudness * loop.sway(i, 50 * 8 * times);
		}
		return hum * (0.75 + 0.25 * loop.sway(i, 20));
	});
	return loop.finish(0.4f);
}

// Un reloj de pie: tic, tac.
std::vector<float> makeClock() {
	Loop loop(4, "reloj");
	for (int tick = 0; tick < 4; ++tick) {
		const double tone = tick % 2 == 0 ? 1750 : 1290;
		loop.add(tick, 0.12, [&](double time) { return (std::sin(kTurn * tone * time) + 0.6 * std::sin(kTurn * 2.7 * tone * time) + 0.5 * loop.noise()) * fall(time, 0.035) + 0.8 * std::sin(kTurn * 190 * time) * fall(time, 0.09); });
	}
	return loop.finish(0.35f);
}

// Una campana de torre. Sus tonos no van a compás unos de otros, y los graves duran más: por eso suena a campana.
std::vector<float> makeBell() {
	Loop loop(12, "campana");
	constexpr double kTone = 220;
	for (const double start : {0.0, 6.0}) {
		for (const auto& [times, seconds, loudness] : std::initializer_list<std::array<double, 3>>{{0.5, 9.0, 0.5}, {1.0, 7.0, 0.7}, {1.2, 5.0, 0.6}, {1.5, 4.0, 0.3}, {2.0, 4.0, 0.6}, {2.52, 2.4, 0.3}, {3.01, 1.8, 0.28}, {4.1, 1.2, 0.2}, {5.4, 0.7, 0.16}}) {
			loop.add(start, seconds, [&, times = times, seconds = seconds, loudness = loudness](double time) {
				return loudness * (std::sin(kTurn * kTone * times * time) + 0.5 * std::sin(kTurn * kTone * times * 1.004 * time)) * fall(time, seconds) * std::min(1.0, (seconds - time) / 0.05);
			});
		}
	}
	return loop.finish(0.5f);
}

// Pájaros: cada uno repite su canto, unas cuantas notas que suben o bajan deprisa, y calla un rato.
std::vector<float> makeBirds() {
	Loop loop(13, "pájaros");
	for (double start = 0; start < loop.seconds() - 1.6; start += loop.between(0.35, 1.5)) {
		const double tone = loop.between(2300, 4300);
		const double slide = loop.between(-0.35, 0.45);
		const double length = loop.between(0.05, 0.13);
		const double loudness = loop.between(0.25, 1);
		const int notes = 2 + static_cast<int>(loop.between(0, 5));
		for (int note = 0; note < notes; ++note) {
			double phase = 0;
			loop.add(start + note * length * 1.45, length, [&](double time) {
				const double part = time / length;
				phase += tone * (1 + slide * part + 0.04 * (note % 2)) / kAudioRate;
				return loudness * std::sin(kTurn * phase) * std::sin(std::numbers::pi * part);
			});
		}
	}
	return loop.finish(0.3f);
}

// Dos grillos: cada canto son tres roces seguidos.
std::vector<float> makeCrickets() {
	Loop loop(6, "grillos");
	for (const auto& [tone, every, first, loudness] : std::initializer_list<std::array<double, 4>>{{4350.0, 0.75, 0.0, 1.0}, {4720.0, 0.6, 0.28, 0.45}}) {
		for (double start = first; start < loop.seconds() - 0.01; start += every) {
			for (int rub = 0; rub < 3; ++rub) {
				loop.add(start + 0.05 * rub, 0.036, [&, tone = tone, loudness = loudness](double time) { return loudness * std::sin(kTurn * tone * time) * std::sin(std::numbers::pi * time / 0.036) * (0.7 + 0.15 * rub); });
			}
		}
	}
	return loop.finish(0.22f);
}

} // namespace

std::vector<float> makeNoise(Noise noise) {
	switch (noise) {
	case Noise::Wind:
		return makeWind();
	case Noise::Rain:
		return makeRain();
	case Noise::Thunder:
		return makeThunder();
	case Noise::Waves:
		return makeWaves();
	case Noise::Dripping:
		return makeDripping();
	case Noise::Machine:
		return makeMachine();
	case Noise::Clock:
		return makeClock();
	case Noise::Bell:
		return makeBell();
	case Noise::Birds:
		return makeBirds();
	case Noise::Crickets:
		return makeCrickets();
	case Noise::None:
		break;
	}
	return {};
}

} // namespace meshmaze
