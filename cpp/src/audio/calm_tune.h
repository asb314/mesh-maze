#pragma once

#include "audio/synth.h"
#include "core/random.h"

#include <array>
#include <cstdint>
#include <vector>

namespace meshmaze {

// La música tranquila: acordes largos y graves que se funden unos con otros y, encima, alguna nota suelta
// con eco. No hay partitura: los acordes dan vueltas y las notas se eligen al azar sobre la marcha.
class CalmTune {
public:
	CalmTune();

	// El siguiente valor para cada oído.
	void next(double& left, double& right);

private:
	struct Note {
		double start = -1000; // en segundos desde que empezó la música
		double frequency = 440;
		double side = 0; // de -1 (izquierda) a 1 (derecha)
	};

	double waveAt(double turns) const;
	void addChords(double time, double& left, double& right) const;
	void addNotes(double time, double& left, double& right);

	std::array<std::array<double, 5>, 4> m_chords; // cuatro acordes de cinco notas, en hercios
	std::vector<float> m_wave; // una vuelta de la onda de los acordes, ya calculada: leerla es más rápido
	Random m_random;
	std::array<Note, 4> m_notes; // las últimas; cada nueva ocupa el sitio de la más vieja
	std::int64_t m_beat = -1;
	// Lo que sonó hace un momento. De aquí sale el eco, que va rebotando de un oído al otro.
	std::array<std::vector<float>, 2> m_echo;
	std::size_t m_echoAt = 0;
	std::int64_t m_clock = 0; // valores calculados desde el principio
};

} // namespace meshmaze
