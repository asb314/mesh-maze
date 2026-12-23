#pragma once

#include "core/random.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

namespace meshmaze {

inline constexpr int kAudioRate = 48000; // valores por segundo de todo el sonido del juego

// La música de fondo: acordes largos y graves que se funden unos con otros y, encima, alguna nota suelta
// con eco. No hay partitura: los acordes dan vueltas y las notas se eligen al azar sobre la marcha.
class Music {
public:
	Music();

	// De 0 a 1. Se llega poco a poco. Se puede llamar desde otro hilo mientras se calcula la música.
	void setVolume(float volume) { m_volume = volume; }

	// Calcula lo siguiente que suena. Escribe `count` parejas de valores: oído izquierdo y derecho.
	void render(float* samples, int count);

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
	std::atomic<float> m_volume = 0; // el pedido
	double m_loudness = 0;			 // y el que lleva
};

} // namespace meshmaze
