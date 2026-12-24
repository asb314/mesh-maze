#pragma once

#include "audio/calm_tune.h"
#include "audio/metal_tune.h"
#include "core/progress.h"

#include <atomic>
#include <optional>
#include <string>

namespace meshmaze {

// La música de fondo, del estilo elegido en las opciones.
class Music {
public:
	// De 0 a 1. Se llega poco a poco. Se puede llamar desde otro hilo mientras se calcula la música.
	void setVolume(float volume) { m_volume = volume; }

	// Cambia de canción: la de ahora se apaga y empieza la otra. Cada semilla tiene la suya; con la misma, sigue la que
	// suena. La tranquila es una sola. No se puede llamar a la vez que a render.
	void choose(MusicStyle style, const std::string& seed);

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
};

} // namespace meshmaze
