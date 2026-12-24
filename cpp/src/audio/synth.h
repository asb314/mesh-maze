#pragma once

#include "core/random.h"

#include <vector>

namespace meshmaze {

inline constexpr int kAudioRate = 48000; // valores por segundo de todo el sonido del juego

// La frecuencia de una nota, en hercios. Van con los números de MIDI: 60 es el do central y cada unidad, medio tono.
double frequencyOf(int note);

// Cuánto queda, valor a valor, de algo que se apaga en esos segundos (hasta la milésima parte).
double fadeOver(double seconds);

// Una cuerda pulsada. Es un anillo con una vuelta de la onda: cada valor que sale vuelve a entrar algo más flojo y más
// sordo, y por eso suena a cuerda y se apaga como una.
class PluckedString {
public:
	// `seconds` es lo que tarda en apagarse; `dullness`, de 0 a 0.5, cómo de deprisa pierde los agudos.
	void pluck(double frequency, double seconds, double dullness, double loudness, Random& random);
	void damp(double seconds); // la apaga antes, como al posar la mano
	// `bend` la afina un poco mientras suena: 1 es la nota tal cual.
	double next(double bend = 1);

private:
	std::vector<float> m_ring;
	std::size_t m_at = 0;
	double m_period = 1; // lo que mide una vuelta, en valores
	double m_dullness = 0;
	double m_keep = 0; // lo que queda de la onda en cada vuelta
};

// Un filtro: deja pasar unas frecuencias y rebaja otras. Las cuentas son las de siempre («Audio EQ Cookbook»).
class Filter {
public:
	static Filter lowPass(double frequency, double width = 0.707);
	static Filter highPass(double frequency, double width = 0.707);
	// Sube o baja esos decibelios alrededor de una frecuencia.
	static Filter peak(double frequency, double width, double decibels);

	double next(double value);

private:
	Filter(double b0, double b1, double b2, double a0, double a1, double a2);

	double m_b0, m_b1, m_b2, m_a1, m_a2;
	double m_first = 0;
	double m_second = 0;
};

} // namespace meshmaze
