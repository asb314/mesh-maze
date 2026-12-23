#pragma once

#include <SDL3/SDL.h>

#include <map>
#include <vector>

namespace meshmaze {

enum class Sound { MenuMove, MenuPick, Step, Landing, Crystal, Hint, Win };

// Los sonidos del juego. No hay ficheros de audio: se calculan al arrancar.
// Si el equipo no tiene sonido, play() no hace nada.
class SoundPlayer {
public:
	SoundPlayer();
	~SoundPlayer();
	SoundPlayer(const SoundPlayer&) = delete;
	SoundPlayer& operator=(const SoundPlayer&) = delete;

	void play(Sound sound);
	void setVolume(int volume); // de 0 a 10

private:
	// Cada sonido tiene su propio canal, para que uno no corte a otro.
	struct Channel {
		SDL_AudioStream* stream = nullptr;
		std::vector<float> samples; // la onda: 48 000 valores por segundo, de -1 a 1
	};

	SDL_AudioDeviceID m_device = 0;
	std::map<Sound, Channel> m_channels;
};

} // namespace meshmaze
