#include "audio/music.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

// Lo siguiente que suena, en trozos de tamaño raro, como los pide SDL: no se tienen que notar las uniones.
std::vector<float> listen(Music& music, double seconds) {
	const int total = static_cast<int>(seconds * kAudioRate);
	std::vector<float> samples(2 * static_cast<std::size_t>(total));
	for (int done = 0; done < total;) {
		const int count = std::min(777, total - done);
		music.render(samples.data() + 2 * done, count);
		done += count;
	}
	return samples;
}

double strengthOf(const std::vector<float>& samples, std::size_t from, std::size_t to) {
	double sum = 0;
	for (std::size_t i = from; i < to; ++i) {
		sum += samples[i] * samples[i];
	}
	return std::sqrt(sum / static_cast<double>(to - from));
}

float peakOf(const std::vector<float>& samples) {
	float peak = 0;
	for (const float sample : samples) {
		peak = std::max(peak, std::abs(sample));
	}
	return peak;
}

// Cuánto hay de una frecuencia.
double weigh(const std::vector<double>& samples, double frequency) {
	double real = 0;
	double imaginary = 0;
	for (std::size_t i = 0; i < samples.size(); ++i) {
		const double angle = 2 * std::numbers::pi * frequency * static_cast<double>(i) / kAudioRate;
		real += samples[i] * std::cos(angle);
		imaginary += samples[i] * std::sin(angle);
	}
	return std::hypot(real, imaginary);
}

} // namespace

TEST_CASE("La música tranquila suena suave, no satura y no da chasquidos") {
	Music music;
	music.setVolume(1);
	const std::vector<float> samples = listen(music, 60);
	float jump = 0;
	for (std::size_t i = 2; i < samples.size(); ++i) {
		jump = std::max(jump, std::abs(samples[i] - samples[i - 2]));
	}
	CHECK(peakOf(samples) > 0.05f);
	CHECK(peakOf(samples) < 0.4f);
	CHECK(jump < 0.03f);
	CHECK(std::abs(samples[0]) < 0.001f); // entra poco a poco
}

TEST_CASE("Una canción puede empezar otra vez desde el principio, para un vídeo") {
	const auto listenFresh = [](Music& music) {
		music.choose(MusicStyle::Heavy, "abc");
		music.setVolume(1);
		music.restart();
		return listen(music, 2);
	};
	Music used;
	used.choose(MusicStyle::Heavy, "abc");
	used.setVolume(1);
	listen(used, 7);
	Music fresh;
	CHECK(listenFresh(used) == listenFresh(fresh));
}

TEST_CASE("Los estilos cañeros suenan fuerte y parejo, sin saturar ni callarse") {
	for (const MusicStyle style : {MusicStyle::Heavy, MusicStyle::Thrash, MusicStyle::Doom}) {
		CAPTURE(static_cast<int>(style));
		Music music;
		music.setVolume(1);
		music.choose(style, "n05");
		const std::vector<float> samples = listen(music, 40);
		CHECK(peakOf(samples) < 0.35f);
		constexpr std::size_t kWindow = 2 * 4 * kAudioRate;
		for (std::size_t from = kWindow; from + kWindow <= samples.size(); from += kWindow) {
			const double strength = strengthOf(samples, from, from + kWindow);
			CHECK((strength > 0.03 && strength < 0.15));
		}
	}
}

TEST_CASE("Cada semilla tiene su canción, siempre la misma") {
	const auto play = [](const std::string& seed) {
		Music music;
		music.setVolume(1);
		music.choose(MusicStyle::Thrash, seed);
		return listen(music, 6);
	};
	CHECK(play("n05") == play("n05"));
	CHECK(play("n05") != play("n06"));
}

TEST_CASE("Al cambiar de canción, la de antes se apaga; pedir la que ya suena no hace nada") {
	Music music;
	Music other;
	for (Music* one : {&music, &other}) {
		one->setVolume(1);
		one->choose(MusicStyle::Heavy, "n05");
		listen(*one, 3);
	}
	music.choose(MusicStyle::Heavy, "n05");
	CHECK(listen(music, 2) == listen(other, 2));

	music.choose(MusicStyle::Doom, "n05");
	const std::vector<float> samples = listen(music, 4);
	constexpr std::size_t kWindow = 2 * kAudioRate / 50;
	double quietest = 1;
	for (std::size_t from = 0; from + kWindow <= samples.size() / 4; from += kWindow) {
		quietest = std::min(quietest, strengthOf(samples, from, from + kWindow));
	}
	CHECK(quietest < 0.002);
	CHECK(strengthOf(samples, samples.size() / 2, samples.size()) > 0.03);
}

TEST_CASE("Una cuerda suena en su nota") {
	for (const int note : {28, 36, 40, 52, 64, 76, 84}) {
		CAPTURE(note);
		Random random("cuerda");
		PluckedString string;
		string.pluck(frequencyOf(note), 5, 0.15, 1, random);
		std::vector<double> samples;
		for (int i = 0; i < 2 * kAudioRate; ++i) {
			samples.push_back(string.next());
		}
		// Desafinada un poco, seis centésimas de semitono, ya encajaría peor.
		const double right = weigh(samples, frequencyOf(note));
		CHECK(right > weigh(samples, frequencyOf(note) * std::pow(2, 0.06 / 12)));
		CHECK(right > weigh(samples, frequencyOf(note) * std::pow(2, -0.06 / 12)));
	}
}
