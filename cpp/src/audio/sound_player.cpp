#include "audio/sound_player.h"

#include "core/random.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace meshmaze {

namespace {

constexpr int kRate = 48000; // valores por segundo

// Suma a la onda una nota que empieza en `start` segundos y se va apagando.
void addNote(std::vector<float>& samples, double start, double frequency, double seconds, double loudness) {
	const auto first = static_cast<std::size_t>(start * kRate);
	const auto count = static_cast<std::size_t>(seconds * kRate);
	samples.resize(std::max(samples.size(), first + count), 0.0f);
	for (std::size_t i = 0; i < count; ++i) {
		const double time = static_cast<double>(i) / kRate;
		const double phase = 2 * std::numbers::pi * frequency * time;
		// El segundo tono, una octava más alto, la hace menos sosa que un pitido.
		const double wave = std::sin(phase) + 0.3 * std::sin(2 * phase);
		// Sube en 4 ms, para que no chasquee, y baja hasta cero justo al final.
		const double envelope = std::min(1.0, time / 0.004) * std::pow(1 - time / seconds, 2);
		samples[first + i] += static_cast<float>(wave * envelope * loudness);
	}
}

// Suma un golpe sordo: ruido suavizado que se apaga deprisa. Sirve para los pasos.
void addThud(std::vector<float>& samples, double seconds, double loudness) {
	const auto count = static_cast<std::size_t>(seconds * kRate);
	samples.resize(std::max(samples.size(), count), 0.0f);
	Random random("golpe");
	double smoothed = 0;
	for (std::size_t i = 0; i < count; ++i) {
		// Quedarse cerca del valor anterior quita los agudos.
		smoothed += (random.next() * 2 - 1 - smoothed) * 0.04;
		const double fall = 1 - static_cast<double>(i) / static_cast<double>(count);
		samples[i] += static_cast<float>(smoothed * fall * fall * loudness);
	}
}

std::vector<float> makeSamples(Sound sound) {
	// Notas usadas, en hercios: la 440, do 523, mi 659, sol 784, do agudo 1047, sol agudo 1568.
	std::vector<float> samples;
	switch (sound) {
	case Sound::MenuMove:
		addNote(samples, 0, 440, 0.05, 0.08);
		break;
	case Sound::MenuPick:
		addNote(samples, 0, 523, 0.07, 0.12);
		addNote(samples, 0.05, 784, 0.1, 0.12);
		break;
	case Sound::Step:
		addThud(samples, 0.09, 0.9);
		break;
	case Sound::Landing:
		addThud(samples, 0.22, 2.2);
		break;
	case Sound::Crystal:
		addNote(samples, 0, 1047, 0.25, 0.16);
		addNote(samples, 0.08, 1568, 0.45, 0.16);
		break;
	case Sound::Hint:
		addNote(samples, 0, 784, 0.2, 0.12);
		addNote(samples, 0.12, 659, 0.3, 0.12);
		break;
	case Sound::Win:
		addNote(samples, 0, 523, 0.3, 0.16);
		addNote(samples, 0.13, 659, 0.3, 0.16);
		addNote(samples, 0.26, 784, 0.3, 0.16);
		addNote(samples, 0.39, 1047, 1.0, 0.18);
		addNote(samples, 0.39, 659, 1.0, 0.1);
		break;
	}
	return samples;
}

} // namespace

SoundPlayer::SoundPlayer() {
	const SDL_AudioSpec format{SDL_AUDIO_F32, 1, kRate};
	m_device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format);
	if (m_device == 0) {
		SDL_Log("Sin sonido: %s", SDL_GetError());
		return;
	}
	for (const Sound sound : {
			 Sound::MenuMove,
			 Sound::MenuPick,
			 Sound::Step,
			 Sound::Landing,
			 Sound::Crystal,
			 Sound::Hint,
			 Sound::Win,
		 }) {
		Channel channel{SDL_CreateAudioStream(&format, nullptr), makeSamples(sound)};
		SDL_BindAudioStream(m_device, channel.stream);
		m_channels[sound] = std::move(channel);
	}
}

SoundPlayer::~SoundPlayer() {
	for (const auto& [sound, channel] : m_channels) {
		SDL_DestroyAudioStream(channel.stream);
	}
	SDL_CloseAudioDevice(m_device);
}

void SoundPlayer::play(Sound sound) {
	const auto found = m_channels.find(sound);
	if (found == m_channels.end()) {
		return;
	}
	const Channel& channel = found->second;
	SDL_ClearAudioStream(channel.stream); // si aún sonaba, vuelve a empezar
	SDL_PutAudioStreamData(channel.stream, channel.samples.data(), static_cast<int>(channel.samples.size() * sizeof(float)));
	SDL_FlushAudioStream(channel.stream);
}

void SoundPlayer::setVolume(int volume) {
	if (m_device != 0) {
		SDL_SetAudioDeviceGain(m_device, static_cast<float>(volume) / 10);
	}
}

} // namespace meshmaze
