#pragma once

#include "audio/music.h"
#include "core/hearing.h"
#include "core/soundscape.h"

#include <SDL3/SDL.h>

#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

enum class Sound {
	MenuMove, MenuPick, Step, Landing, Crystal, Hint, Win, Alert, Caught, Key, Locked, Bite, Skitter, Switch, Secret, Push,
	Empty, Draw, Weapon, Ammo, Teleport, Idol, Tick, Power, PowerEnd, Heal, Armor, ArmorBreak, Friend, Splash, Wade, Gasp, Choke, Bottles, Drink, Lamps, Drain, Beep, Alarm, Mask, Goggles, Cough, Heartbeat, Chalk, ChalkRub, Ambush,
};
inline constexpr int kSoundCount = static_cast<int>(Sound::Ambush) + 1; // Ambush tiene que seguir siendo el último

// Lo que suena sin parar alrededor del jugador (ver core/hearing.h).
struct Ambience {
	Hearing guards; // el zumbido de los vigilantes
	bool isChased = false; // más agudo y más rápido
	Hearing exit; // el canto de la salida
	Hearing fire; // el crepitar del suelo que quema
	Hearing toxic; // el borboteo del agua tóxica
	Hearing gas; // el siseo del gas
	Hearing fountain; // el agua que cae en una fuente
	Hearing current; // la que corre
	Hearing lamps; // el zumbido de las lámparas que fallan
	bool areLampsStarting = false; // a medias: tartamudean
	CableHearing cables; // los cables rotos
	std::array<Hearing, kNoiseCount> noises = {}; // los que lleva el nivel, en el orden de Noise
	double echo = 0; // cuánto resuena el sitio, de 0 a 1
	bool isMasked = false; // la respiración dentro de la careta
	bool isUnderwater = false; // un rumor de burbujas, y la música llega apagada
	bool isDizzy = false; // la música también llega apagada
};

// Los sonidos del juego. Los avisos y el ambiente se calculan; las voces, los gritos, los disparos, las puertas y lo que se
// rompe son grabaciones (assets/sounds).
// Si el equipo no tiene sonido, no se oye nada, pero en los vídeos sí sale.
class SoundPlayer {
public:
	SoundPlayer();
	~SoundPlayer();
	SoundPlayer(const SoundPlayer&) = delete;
	SoundPlayer& operator=(const SoundPlayer&) = delete;

	void play(Sound sound);
	void play(Sound sound, const Hearing& hearing); // desde donde está quien lo hace
	// Toca una grabación desde donde dice `hearing`. Las frases tienen un canal para ellas: una corta la anterior.
	void playRecording(const std::string& name, const Hearing& hearing, bool isSpeech = false);
	void setVolume(int volume); // de todo, de 0 a 10
	void setMuted(bool isMuted); // sin cambiar el volumen elegido
	void setMusicVolume(int volume);
	void setEffectsVolume(int volume); // de lo que no es música ni voces, el ambiente incluido
	void setVoicesVolume(int volume);
	// La música que suena: un estilo y, con la semilla, una de sus canciones (ver Music::choose). Sin estilo, ninguna.
	void setMusic(std::optional<MusicStyle> style, const std::string& seed);
	// La que pide un nivel: `song` es el número de una canción de ese estilo, o 0. Lo que no pida, como siempre: el estilo elegido y la canción de
	// esa semilla.
	void setTune(Tune tune, int song, MusicStyle usual, const std::string& seed);
	// Calcula ya ese sonido de un nivel, para que no haya que hacerlo en plena partida.
	void prepare(Noise noise);
	// Hay que llamarla en cada fotograma.
	void updateAmbience(const Ambience& ambience);

	// Para hacer un vídeo: a partir de ahora no sale nada por los altavoces, y lo que suena se pide con render, al paso que se quiera. La
	// canción empieza desde el principio.
	void detach();
	// `count` parejas de valores: oído izquierdo y derecho. El volumen elegido no cuenta, que es para los altavoces; los de la música, los
	// efectos y las voces, sí.
	void render(float* samples, int count);
	// Vuelve a los altavoces.
	void attach();

private:
	// Cada sonido tiene su propio canal, para que uno no corte a otro.
	struct Channel {
		SDL_AudioStream* stream = nullptr;
		std::vector<float> samples; // la onda: kAudioRate valores por segundo, de -1 a 1
	};

	// Burbujas, una detrás de otra: cada una es una nota que sube de tono según sale.
	struct Bubble {
		double phase = 0;
		double age = 1; // segundos desde que empezó
		double tone = 300;

		// El siguiente valor de la onda. Salen unas `rate` por segundo, de `length` segundos y con un tono entre esos dos.
		double next(Random& random, double rate, double length, double lowest, double highest);
	};

	std::vector<SDL_AudioStream*> listStreams() const;
	void silence();
	const std::vector<float>& loopOf(Noise noise);
	static void SDLCALL feedMusic(void* music, SDL_AudioStream* stream, int missing, int total);
	void playFrom(std::vector<float> samples, double loudness, const Hearing& hearing, bool isSpeech);
	void addEcho(const std::vector<float>& samples);
	const std::vector<float>& findRecording(const std::string& name);

	SDL_AudioDeviceID m_device = 0;
	std::array<Channel, kSoundCount> m_channels; // uno por Sound, en su orden

	std::map<std::string, std::vector<float>> m_recordings; // las que ya han sonado alguna vez, listas para tocar
	SDL_AudioStream* m_speech = nullptr;
	std::array<SDL_AudioStream*, 8> m_lanes = {}; // las demás grabaciones se los van turnando
	std::size_t m_nextLane = 0;

	// El ambiente no tiene final: se va calculando poco antes de que suene.
	SDL_AudioStream* m_ambience = nullptr;
	Ambience m_current; // lo que suena ahora; se acerca poco a poco a lo pedido, para que no chasquee
	double m_urgency = 0;
	double m_humPhase = 0; // por dónde va la onda del zumbido, de 0 a 1
	double m_beatPhase = 0; // y su latido
	double m_exitTime = 0; // segundos que lleva calculados el canto de la salida
	std::array<double, 2> m_air = {0, 0}; // último valor del rumor del aire, a medio suavizar y suavizado
	Random m_airRandom;
	double m_flame = 0; // el fuego: su soplo y lo que queda del último chasquido
	double m_crackle = 0;
	double m_spark = 0; // y lo mismo en los cables rotos
	double m_mask = 0; // con la careta puesta, 1. Y por dónde va la respiración, de 0 a 1
	double m_breathPhase = 0;
	std::array<double, 2> m_breath = {0, 0};
	double m_hiss = 0; // el gas
	double m_depth = 0; // bajo el agua, 1. Y el rumor y las burbujas que suenan
	std::array<double, 2> m_rumble = {0, 0};
	Bubble m_bubble;
	Bubble m_slimeBubble; // las del agua tóxica: más graves y más largas
	std::array<double, 2> m_rapids = {0, 0}; // lo mismo, con el agua que corre, que suena más grave
	std::array<double, 2> m_fall = {0, 0}; // el agua que cae: su ruido, sin lo más agudo, y lo grave que se le quita
	std::array<Bubble, 2> m_drips; // y el gorgoteo en el pilón
	std::array<std::vector<float>, kNoiseCount> m_loops; // los sonidos de los niveles: los que ya han hecho falta, y por dónde va cada uno
	std::array<std::size_t, kNoiseCount> m_loopAt = {};
	// El eco que está por llegar, un anillo por oído: m_echoAt es el valor que toca ahora.
	std::array<std::vector<float>, 2> m_echo;
	std::size_t m_echoAt = 0;
	int m_echoLeft = 0; // valores que faltan para que se apague

	Music m_music;
	SDL_AudioStream* m_musicStream = nullptr;
	double m_musicVolume = 0; // el elegido en las opciones, de 0 a 1
	float m_volume = 1; // y el de todo
	bool m_isMuted = false;
};

} // namespace meshmaze
