#pragma once

#include "audio/synth.h"
#include "core/progress.h"
#include "core/random.h"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace meshmaze {

// La música cañera: dos guitarras distorsionadas, una a cada lado, bajo, batería y, en los estribillos, dos guitarras más
// que cantan a dos voces. Los riffs están escritos en metal_tune.cpp; con cuáles se hace la canción, en qué tono y con qué
// melodía sale de la semilla: así cada nivel tiene la suya, siempre la misma.
class MetalTune {
public:
	MetalTune(MusicStyle style, const std::string& seed);

	// El siguiente valor para cada oído.
	void next(double& left, double& right);

private:
	// Una guitarra con su amplificador. La de la derecha entra un pelo tarde: así suenan a dos y no a una más fuerte.
	class Guitar {
	public:
		Guitar(int delay, double drive, const std::string& seed);
		void strike(int root, bool isMuted); // un acorde de quinta; apagado con la palma de la mano o abierto
		void sing(int note);				 // una nota larga, con vibrato
		void silence();
		double next();

	private:
		void pluck();

		std::array<PluckedString, 3> m_strings;
		std::array<Filter, 2> m_tight;
		std::array<Filter, 5> m_cabinet;
		Random m_random;
		int m_delay;
		double m_drive;
		int m_root = 0;
		bool m_isMuted = false;
		bool m_isSinging = false;
		int m_countdown = 0; // valores que faltan para que suene lo pedido; 0, nada pendiente
		double m_age = 0;
		double m_last = 0;
	};
	enum class Drum { Kick, Snare, Hat, Ride, Crash, HighTom, LowTom };
	struct Hit {
		Drum drum;
		std::size_t at = 0;
		double loudness = 1;
	};

	void writeMelody();
	void playStep();
	void playDrums(int step, bool isIntro);
	void hit(Drum drum, double loudness);
	int stepAbove(int note, int steps) const;

	const struct Style& m_style;
	Random m_random;
	int m_root;			  // la cuerda más grave
	double m_stepLength;  // valores por semicorchea
	double m_untilStep = 0;
	std::array<std::string, 4> m_riffs; // las dos estrofas, el estribillo y el puente
	std::vector<int> m_melody;			// una nota por corchea, o -1 si sigue la de antes
	std::size_t m_section = 0;
	int m_step = 0; // semicorcheas desde que empezó la sección
	bool m_isFirst = true;

	std::array<Guitar, 2> m_guitars;
	std::array<Guitar, 2> m_leads;
	PluckedString m_bass;
	std::array<Filter, 2> m_bassTone;
	std::array<std::vector<float>, 7> m_drums; // por Drum
	std::vector<Hit> m_hits;				   // los que están sonando
	std::array<std::vector<float>, 2> m_echo;  // de la caja y de las guitarras que cantan
	std::size_t m_echoAt = 0;
};

} // namespace meshmaze
