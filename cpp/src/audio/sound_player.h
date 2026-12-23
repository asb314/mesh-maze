#pragma once

#include <SDL3/SDL.h>

#include <map>
#include <vector>

namespace meshmaze {

enum class Sound { MenuMove, MenuPick, Step, Landing, Crystal, Hint, Win, Alert, Caught, Key, Door, Locked };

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

	// El zumbido de los vigilantes, en estéreo. Hay que llamarla en cada fotograma, con la fuerza en cada
	// oído (de 0 a 1). `isUrgent` lo vuelve más agudo y más rápido.
	void updateHum(double left, double right, bool isUrgent);

private:
	// Cada sonido tiene su propio canal, para que uno no corte a otro.
	struct Channel {
		SDL_AudioStream* stream = nullptr;
		std::vector<float> samples; // la onda: 48 000 valores por segundo, de -1 a 1
	};

	SDL_AudioDeviceID m_device = 0;
	std::map<Sound, Channel> m_channels;

	// El zumbido no tiene final: se va calculando poco antes de que suene.
	SDL_AudioStream* m_hum = nullptr;
	double m_humLeft = 0; // la fuerza que lleva; se acerca poco a poco a la pedida, para que no chasquee
	double m_humRight = 0;
	double m_humUrgency = 0;
	double m_humPhase = 0; // por dónde va la onda, de 0 a 1
	double m_beatPhase = 0; // y el latido
};

} // namespace meshmaze
