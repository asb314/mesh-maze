#pragma once

#include <cstdint>

namespace meshmaze {

// Lo que suena en un nivel porque lo ha puesto quien lo ha hecho: su música, los sonidos que hay en algunos sitios y el ambiente de
// cada zona. No cambia nada de la partida: ni lo oyen los vigilantes ni cuenta para los récords (ver levelIdOf). Cómo se oye está en
// hearing.h, y cómo suena, en audio/noise_maker.h.

// Los estilos de la música de fondo.
enum class MusicStyle { Heavy, Thrash, Doom, Calm };
inline constexpr int kMusicStyleCount = 4;

// La música que pide un nivel, o una de sus zonas: la que tenga elegida quien juega, ninguna, o la de un estilo.
enum class Tune : std::uint8_t { Usual, Silence, Heavy, Thrash, Doom, Calm }; // en el orden de sus letras, en blueprint_text.cpp
inline constexpr int kTuneCount = 6;
inline constexpr int kSongCount = 9; // las que se pueden elegir de cada estilo, con su número

const char* nameTune(Tune tune);
// El estilo que pide. Tiene que pedir uno.
MusicStyle styleOf(Tune tune);

enum class Noise : std::uint8_t { None, Wind, Rain, Thunder, Waves, Dripping, Machine, Clock, Bell, Birds, Crickets }; // en el orden de sus letras, en blueprint_text.cpp
inline constexpr int kNoiseCount = 11;

const char* nameNoise(Noise noise);

// Lo que se puede poner: un sonido en una celda, el ambiente de una zona u otra música en ella.
enum class SoundOption { Source, Ambience, Music };

// Un sonido puesto en una celda. No ocupa sitio: puede haber otra cosa en ella.
struct SoundPlan {
	Noise noise = Noise::Wind;
	int cell = 0;
	int range = 8;		 // a cuántos pasos deja de oírse
	bool isRare = false; // suena solo de vez en cuando

	bool operator==(const SoundPlan&) const = default;
};
inline constexpr int kMaxSounds = 40;
inline constexpr int kLongestReach = 40;

// Con qué fuerza suena en ese momento, de 0 a 1. El que suena de vez en cuando está unos segundos y se calla un rato, cada uno a su ritmo.
double noisePowerAt(const SoundPlan& sound, double seconds);
// Y el que suena una sola vez, a los segundos de empezar.
double noiseTailAt(double seconds);

} // namespace meshmaze
