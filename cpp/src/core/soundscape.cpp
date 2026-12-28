#include "core/soundscape.h"

#include "core/language.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace meshmaze {

namespace {

constexpr double kRareSeconds = 5.5; // lo que suena cada vez el que suena de vez en cuando: una campanada, y no dos
constexpr double kFadeSeconds = 1.5; // y, de ellos, los que tarda en irse
constexpr double kShortestPause = 14;
constexpr double kPauseSpread = 12; // las pausas de unos y de otros no duran lo mismo

} // namespace

const char* nameTune(Tune tune) {
	const char* names[] = {tr("The player's"), tr("Silence"), tr("Heavy metal"), tr("Thrash metal"), tr("Doom metal"), tr("Calm")};
	static_assert(std::size(names) == kTuneCount);
	return names[static_cast<int>(tune)];
}

MusicStyle styleOf(Tune tune) {
	return static_cast<MusicStyle>(static_cast<int>(tune) - static_cast<int>(Tune::Heavy));
}

const char* nameNoise(Noise noise) {
	const char* names[] = {tr("None"), tr("Wind"), tr("Rain"), tr("Thunder"), tr("Waves"), tr("Dripping"), tr("Machine"), tr("Clock"), tr("Bell"), tr("Birds"), tr("Crickets")};
	static_assert(std::size(names) == kNoiseCount);
	return names[static_cast<int>(noise)];
}

double noisePowerAt(const SoundPlan& sound, double seconds) {
	if (!sound.isRare) {
		return 1;
	}
	const double own = std::fmod(sound.cell * 0.618034, 1.0); // de 0 a 1, distinto en cada celda
	const double turn = kRareSeconds + kShortestPause + kPauseSpread * own;
	const double time = std::fmod(seconds + own * turn, turn);
	return noiseTailAt(time);
}

double noiseTailAt(double seconds) {
	return std::clamp((kRareSeconds - seconds) / kFadeSeconds, 0.0, 1.0);
}

} // namespace meshmaze
