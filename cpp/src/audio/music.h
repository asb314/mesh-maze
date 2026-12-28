#pragma once

#include "audio/calm_tune.h"
#include "audio/metal_tune.h"
#include "core/progress.h"

#include <array>
#include <atomic>
#include <optional>
#include <string>

namespace meshmaze {

// La música de fondo, del estilo elegido en las opciones.
class Music {
public:
	// De 0 a 1. Se llega poco a poco. Se puede llamar desde otro hilo mientras se calcula la música.
	void setVolume(float volume) { m_volume = volume; }
	// Como se oye desde debajo del agua: solo los graves. También se puede llamar desde otro hilo.
	void setMuffled(bool isMuffled) { m_isMuffled = isMuffled; }

	// Cambia de canción: la de ahora se apaga y empieza la otra. Cada semilla tiene la suya; con la misma, sigue la que
	// suena. La tranquila es una sola. No se puede llamar a la vez que a render.
	void choose(MusicStyle style, const std::string& seed);
	// Sin música, hasta que se diga lo contrario: se apaga poco a poco y, al volver, sigue por donde iba. Desde cualquier hilo.
	void setSilent(bool isSilent) { m_isSilent = isSilent; }
	// Empieza la canción elegida desde el principio, sin esperar a que se apague la de ahora. Tampoco a la vez que render.
	void restart();

	// Calcula lo siguiente que suena. Escribe `count` parejas de valores: oído izquierdo y derecho.
	void render(float* samples, int count);

private:
	void start(); // la canción elegida

	MusicStyle m_style = MusicStyle::Calm;
	std::string m_seed;
	bool m_isChanging = false; // la de antes se está apagando
	CalmTune m_calm;
	std::optional<MetalTune> m_metal; // si no, suena la tranquila
	std::atomic<float> m_volume = 0; // el pedido
	double m_loudness = 0;			 // y el que lleva
	std::atomic<bool> m_isSilent = false;
	std::atomic<bool> m_isMuffled = false;
	double m_muffle = 0;			   // de 0 a 1, lo apagada que suena ahora
	std::array<double, 2> m_low = {0, 0}; // los graves de cada oído
};

} // namespace meshmaze
