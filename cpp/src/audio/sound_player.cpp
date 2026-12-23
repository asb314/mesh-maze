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
	case Sound::Alert:
		addNote(samples, 0, 330, 0.12, 0.2);
		addNote(samples, 0.09, 494, 0.12, 0.2);
		addNote(samples, 0.18, 740, 0.35, 0.22);
		break;
	case Sound::Caught:
		addThud(samples, 0.35, 3);
		addNote(samples, 0, 220, 0.35, 0.22);
		addNote(samples, 0.16, 165, 0.4, 0.22);
		addNote(samples, 0.34, 110, 0.7, 0.26);
		break;
	case Sound::Key:
		addNote(samples, 0, 1175, 0.12, 0.14);
		addNote(samples, 0.07, 1480, 0.12, 0.14);
		addNote(samples, 0.14, 1760, 0.4, 0.16);
		break;
	case Sound::Door:
		addThud(samples, 0.5, 2.4);
		addNote(samples, 0, 147, 0.4, 0.2);
		addNote(samples, 0.12, 220, 0.4, 0.18);
		addNote(samples, 0.24, 294, 0.5, 0.18);
		break;
	case Sound::Locked:
		addThud(samples, 0.12, 2);
		addNote(samples, 0, 196, 0.1, 0.18);
		addNote(samples, 0.12, 165, 0.16, 0.18);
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
	const SDL_AudioSpec stereo{SDL_AUDIO_F32, 2, kRate};
	m_device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &stereo);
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
			 Sound::Alert,
			 Sound::Caught,
			 Sound::Key,
			 Sound::Door,
			 Sound::Locked,
		 }) {
		Channel channel{SDL_CreateAudioStream(&format, nullptr), makeSamples(sound)};
		SDL_BindAudioStream(m_device, channel.stream);
		m_channels[sound] = std::move(channel);
	}
	m_hum = SDL_CreateAudioStream(&stereo, nullptr);
	SDL_BindAudioStream(m_device, m_hum);
}

SoundPlayer::~SoundPlayer() {
	for (const auto& [sound, channel] : m_channels) {
		SDL_DestroyAudioStream(channel.stream);
	}
	SDL_DestroyAudioStream(m_hum);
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

void SoundPlayer::updateHum(double left, double right, bool isUrgent) {
	constexpr double kSilence = 0.001;
	if (!m_hum || std::max({left, right, m_humLeft, m_humRight}) < kSilence) {
		return;
	}
	// Se tienen siempre preparadas unas ocho centésimas de segundo: menos se cortaría entre fotogramas,
	// y más llegaría tarde.
	constexpr int kAhead = kRate / 12;
	constexpr int kPairBytes = 2 * sizeof(float); // un valor por oído
	const int missing = kAhead - SDL_GetAudioStreamQueued(m_hum) / kPairBytes;
	if (missing <= 0) {
		return;
	}
	constexpr double kApproach = 1.0 / (0.06 * kRate); // tarda unas seis centésimas en llegar a lo pedido
	std::vector<float> samples;
	samples.reserve(static_cast<std::size_t>(missing) * 2);
	for (int i = 0; i < missing; ++i) {
		m_humLeft += (left - m_humLeft) * kApproach;
		m_humRight += (right - m_humRight) * kApproach;
		m_humUrgency += ((isUrgent ? 1 : 0) - m_humUrgency) * kApproach;
		m_humPhase = std::fmod(m_humPhase + (98 + 49 * m_humUrgency) / kRate, 1.0);
		m_beatPhase = std::fmod(m_beatPhase + (1.6 + 4.4 * m_humUrgency) / kRate, 1.0);
		// Un tono grave con otros más agudos encima, para que también se oiga en altavoces pequeños.
		const double angle = 2 * std::numbers::pi * m_humPhase;
		const double wave = std::sin(angle) + 0.6 * std::sin(2 * angle) + 0.4 * std::sin(3 * angle) + 0.25 * std::sin(5 * angle);
		const double beat = 0.45 + 0.55 * std::pow(0.5 + 0.5 * std::cos(2 * std::numbers::pi * m_beatPhase), 2);
		samples.push_back(static_cast<float>(0.22 * wave * beat * m_humLeft));
		samples.push_back(static_cast<float>(0.22 * wave * beat * m_humRight));
	}
	SDL_PutAudioStreamData(m_hum, samples.data(), static_cast<int>(samples.size() * sizeof(float)));
}

void SoundPlayer::setVolume(int volume) {
	if (m_device != 0) {
		SDL_SetAudioDeviceGain(m_device, static_cast<float>(volume) / 10);
	}
}

} // namespace meshmaze
