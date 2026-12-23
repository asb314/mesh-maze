#include "audio/music.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>

using namespace meshmaze;

TEST_CASE("La música suena suave, no satura y no da chasquidos") {
	Music music;
	music.setVolume(1);
	constexpr int kSeconds = 60;
	std::vector<float> samples(2 * kSeconds * kAudioRate);
	// En trozos de tamaño raro, como los pide SDL: no se tienen que notar las uniones.
	for (int done = 0; done < kSeconds * kAudioRate;) {
		const int count = std::min(777, kSeconds * kAudioRate - done);
		music.render(samples.data() + 2 * done, count);
		done += count;
	}
	float peak = 0;
	float jump = 0;
	for (std::size_t i = 2; i < samples.size(); ++i) {
		peak = std::max(peak, std::abs(samples[i]));
		jump = std::max(jump, std::abs(samples[i] - samples[i - 2]));
	}
	CHECK(peak > 0.05f);
	CHECK(peak < 0.4f);
	CHECK(jump < 0.03f);
	CHECK(std::abs(samples[0]) < 0.001f); // entra poco a poco
}
