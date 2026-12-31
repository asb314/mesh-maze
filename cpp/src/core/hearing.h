#pragma once

#include "core/session.h"

#include <array>
#include <cmath>

namespace meshmaze {

// Con qué fuerza llega un sonido a cada oído, de 0 a 1, y por dónde.
struct Hearing {
	double left = 0;
	double right = 0;
	Vec3 way = {}; // hacia dónde hay que ir para dar con él: mide uno, o menos si está encima. Cero, si viene de todas partes
};

inline bool isSilent(const Hearing& hearing) {
	return hearing.left + hearing.right < 0.02;
}

// Lo fuerte que se oye en total: lo mismo, venga del lado que venga.
inline double strengthOf(const Hearing& hearing) {
	return std::hypot(hearing.left, hearing.right);
}

// Lo mismo, pero más flojo.
inline Hearing soften(const Hearing& hearing, double power) {
	return {power * hearing.left, power * hearing.right, hearing.way};
}

// Cómo se oye algo que está en ese punto y llega hasta `range` pasos, siguiendo los de `maze`.
Hearing hearPoint(const Session& session, const Maze& maze, const Vec3& point, double range);

// Un golpe tan fuerte que atraviesa las paredes: llega en línea recta, hasta `range` celdas.
Hearing hearStraight(const Session& session, const Vec3& point, double range);

// Cómo se oye a los vigilantes desde donde está el jugador. El sonido no atraviesa paredes: viene por
// los pasillos. Así, suena fuerte el que puede llegar pronto, y por el lado por el que llegaría.
Hearing hearGuards(const Session& session);

// Lo mismo con la salida, que suena cuando ya queda poco camino. Una puerta cerrada la calla.
Hearing hearExit(const Session& session);

// Y con el suelo que quema y el agua tóxica: crepita o borbotea el trozo que esté más cerca.
Hearing hearFire(const Session& session);
Hearing hearToxicWater(const Session& session);
Hearing hearGas(const Session& session);
// La fuente más cercana, que se oye desde bastante más lejos: sirve para orientarse.
Hearing hearFountain(const Session& session);
// Y la corriente más cercana, bajo el agua o desde fuera.
Hearing hearCurrent(const Session& session);
// La zona más cercana en la que fallan las lámparas, para su zumbido. No mira si ahora están apagadas.
Hearing hearLamps(const Session& session);
// Y las lámparas flojas, según lo que alumbre ahora cada una.
Hearing hearLooseLamps(const Session& session);
// Los cables rotos: más fuerte cuanto más chisporrotean. `spark` es lo que chisporrotea el que más se oye (sparkAt, en cable.h).
struct CableHearing {
	Hearing hearing;
	double spark = 0;
};
CableHearing hearCables(const Session& session);

// Los sonidos que ha puesto quien ha hecho el nivel (soundscape.h): cómo se oye cada clase, en el orden de Noise. Si hay varios de la
// misma, el que se oiga más; y si la celda tiene ese ambiente, por los dos lados. `seconds` es por dónde van los que suenan de vez en cuando.
std::array<Hearing, kNoiseCount> hearNoises(const Session& session, double seconds);

// Cuánto resuena el sitio en el que está el jugador: 0 en un recodo y 1 en un pasillo recto muy largo.
double measureEcho(const Session& session);

} // namespace meshmaze
