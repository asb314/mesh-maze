#pragma once

namespace meshmaze {

// Cuando al jugador le queda un solo corazón: la sangre de los bordes de la vista, que late con él.
class WoundPulse {
public:
	// Devuelve true cada vez que late.
	bool update(bool isWounded, double seconds);
	// Cuánta sangre se ve, de 0 a 1. Con `isSteady`, sin latir.
	double strength(bool isSteady) const;
	// Cómo de fuerte se oye. Al principio avisa; después se queda de fondo.
	double loudness() const;

private:
	double m_share = 0; // aparece y se va poco a poco
	double m_age = 0;	// segundos que lleva así
};

} // namespace meshmaze
