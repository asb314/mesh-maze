#pragma once

#include "core/soundscape.h"

#include <vector>

namespace meshmaze {

// Calcula un sonido de los que se ponen en los niveles (core/soundscape.h): unos segundos, a kAudioRate valores por segundo, que se
// pueden repetir uno detrás de otro sin que se note la unión. Empieza por lo que más lo distingue: la campanada, el trueno...
std::vector<float> makeNoise(Noise noise);

} // namespace meshmaze
