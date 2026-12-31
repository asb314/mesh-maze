#include "audio/sound_player.h"

#include "audio/noise_maker.h"
#include "audio/sound_files.h"
#include "core/random.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <numbers>

namespace meshmaze {

namespace {

constexpr int kRate = kAudioRate;
constexpr int kPairBytes = 2 * sizeof(float); // un valor por oído
constexpr double kTurn = 2 * std::numbers::pi;
constexpr int kEchoCount = 4; // veces que rebota cada sonido
constexpr double kCracklesPerSecond = 11; // los chasquidos del fuego
constexpr double kSparkFade = 0.994;		// y uno de un cable roto, antes
constexpr double kCrackleFade = 0.997;		// y lo que queda de uno un valor después: se apagan en unas centésimas
// Las grabaciones vienen al máximo. Las voces, algo por encima de lo demás, para que se entiendan.
constexpr double kSpeechLoudness = 0.6;
constexpr double kNoiseLoudness = 0.45;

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

// Suma un golpe: ruido que empieza en `start` y se apaga deprisa. `sharpness`, de 0 a 1, es cuántos agudos lleva.
void addNoise(std::vector<float>& samples, double start, double seconds, double sharpness, double loudness) {
	const auto first = static_cast<std::size_t>(start * kRate);
	const auto count = static_cast<std::size_t>(seconds * kRate);
	samples.resize(std::max(samples.size(), first + count), 0.0f);
	Random random("golpe");
	double smoothed = 0;
	for (std::size_t i = 0; i < count; ++i) {
		// Quedarse cerca del valor anterior quita los agudos.
		smoothed += (random.next() * 2 - 1 - smoothed) * sharpness;
		const double fall = 1 - static_cast<double>(i) / static_cast<double>(count);
		samples[first + i] += static_cast<float>(smoothed * fall * fall * loudness);
	}
}

// Un golpe sordo, como el de los pasos.
void addThud(std::vector<float>& samples, double seconds, double loudness) {
	addNoise(samples, 0, seconds, 0.04, loudness);
}

// Aplasta los picos para que ninguno pase de `peak`. Un disparo así suena seco, y no satura al mezclarse con lo demás.
void limitPeaks(std::vector<float>& samples, float peak) {
	for (float& sample : samples) {
		sample = peak * std::tanh(sample / peak);
	}
}

// Suma un gruñido: un tono áspero que baja de una frecuencia a otra y tiembla.
void addGrowl(std::vector<float>& samples, double from, double to, double seconds, double loudness) {
	const auto count = static_cast<std::size_t>(seconds * kRate);
	samples.resize(std::max(samples.size(), count), 0.0f);
	double phase = 0;
	double smoothed = 0;
	for (std::size_t i = 0; i < count; ++i) {
		const double part = static_cast<double>(i) / static_cast<double>(count);
		const double time = static_cast<double>(i) / kRate;
		phase = std::fmod(phase + (from + (to - from) * part) * (1 + 0.12 * std::sin(kTurn * 27 * time)) / kRate, 1.0);
		smoothed += (2 * phase - 1 - smoothed) * 0.25; // un diente de sierra, algo limado
		const double envelope = std::min(1.0, time / 0.015) * (1 - part) * (0.7 + 0.3 * std::sin(kTurn * 38 * time));
		samples[i] += static_cast<float>(smoothed * envelope * loudness);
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
	case Sound::Locked:
		addThud(samples, 0.12, 2);
		addNote(samples, 0, 196, 0.1, 0.18);
		addNote(samples, 0.12, 165, 0.16, 0.18);
		break;
	case Sound::Bite: // un chasquido seco y un quejido
		addThud(samples, 0.12, 3);
		addNote(samples, 0, 1900, 0.03, 0.14);
		addNote(samples, 0.03, 196, 0.25, 0.22);
		addNote(samples, 0.08, 139, 0.35, 0.2);
		break;
	case Sound::Skitter: // patitas
		for (int tap = 0; tap < 9; ++tap) {
			addNote(samples, 0.035 * tap + 0.012 * (tap % 3), 2300 + 260 * (tap * 5 % 4), 0.018, 0.07);
		}
		break;
	case Sound::Secret: // piedra que se arrastra y, encima, cuatro notas que suben
		for (int push = 0; push < 9; ++push) {
			addNote(samples, 0.13 * push, 52 + 5 * (push * 4 % 3), 0.2, 0.2);
		}
		addThud(samples, 1.5, 3.2);
		addNote(samples, 0.1, 659, 0.3, 0.1);
		addNote(samples, 0.22, 831, 0.3, 0.1);
		addNote(samples, 0.34, 988, 0.3, 0.1);
		addNote(samples, 0.46, 1319, 0.8, 0.12);
		limitPeaks(samples, 0.5f); // suele sonar a la vez que una explosión
		break;
	case Sound::Heartbeat: // dos golpes; el segundo, más flojo
		addNote(samples, 0, 58, 0.16, 0.5);
		addNote(samples, 0, 116, 0.09, 0.14);
		addNote(samples, 0.24, 50, 0.18, 0.4);
		addNote(samples, 0.24, 100, 0.09, 0.1);
		break;
	case Sound::Ambush: // piedra que sube deprisa y, detrás, alguien que gruñe
		for (int push = 0; push < 6; ++push) {
			addNote(samples, 0.1 * push, 48 + 6 * (push * 4 % 3), 0.18, 0.2);
		}
		addNoise(samples, 0, 0.7, 0.05, 1.6);
		addNote(samples, 0.05, 311, 0.5, 0.12);
		addNote(samples, 0.05, 220, 0.6, 0.14);
		addGrowl(samples, 120, 70, 1.1, 0.4);
		limitPeaks(samples, 0.6f);
		break;
	case Sound::Push: // una pared de verdad
		addThud(samples, 0.1, 1.8);
		addNote(samples, 0, 92, 0.12, 0.2);
		break;
	case Sound::Switch:
		addThud(samples, 0.03, 1.2);
		addNote(samples, 0.01, 2100, 0.03, 0.07);
		break;
	case Sound::Lamps: // el golpe de un interruptor de los grandes
		addThud(samples, 0.05, 0.8);
		addNote(samples, 0, 100, 0.1, 0.08);
		addNoise(samples, 0, 0.015, 0.6, 0.12);
		break;
	case Sound::Drain: // una compuerta que se abre, y el agua que se va por ella
		addThud(samples, 0.12, 1.4);
		addNote(samples, 0.02, 74, 0.3, 0.16);
		addNoise(samples, 0.15, 1.6, 0.12, 0.3);
		addGrowl(samples, 95, 48, 1.5, 0.25);
		limitPeaks(samples, 0.55f);
		break;
	case Sound::Beep: // una cámara que ha visto algo
		for (int beep = 0; beep < 3; ++beep) {
			addNote(samples, 0.16 * beep, 1760, 0.09, 0.13);
		}
		break;
	case Sound::Alarm: // una sirena de dos tonos
		for (int turn = 0; turn < 4; ++turn) {
			for (const double part : {1.0, 2.0, 3.0}) { // con armónicos: suena a bocina
				addNote(samples, 0.36 * turn, 622 * part, 0.22, 0.12 / part);
				addNote(samples, 0.36 * turn + 0.18, 466 * part, 0.22, 0.12 / part);
			}
		}
		limitPeaks(samples, 0.5f);
		break;
	case Sound::Chalk: // dos trazos que raspan
		for (const double stroke : {0.0, 0.17}) {
			addNoise(samples, stroke, 0.012, 0.9, 0.3);
			for (int grain = 0; grain < 8; ++grain) {
				addNoise(samples, stroke + 0.014 * grain, 0.03, 0.75, 0.1 + 0.012 * (grain * 3 % 4));
			}
		}
		break;
	case Sound::ChalkRub: // la mano que la borra
		for (int rub = 0; rub < 3; ++rub) {
			addNoise(samples, 0.09 * rub, 0.12, 0.25, 0.2);
		}
		break;
	case Sound::Empty:
		addNoise(samples, 0, 0.02, 0.8, 0.25);
		addNote(samples, 0, 1500, 0.025, 0.08);
		break;
	case Sound::Draw:
		addNoise(samples, 0, 0.05, 0.4, 0.25);
		addNote(samples, 0.05, 1100, 0.03, 0.06);
		break;
	case Sound::Weapon: // la carga: dos chasquidos y una nota
		addNoise(samples, 0, 0.07, 0.4, 0.45);
		addNote(samples, 0, 700, 0.04, 0.1);
		addNoise(samples, 0.16, 0.08, 0.35, 0.5);
		addNote(samples, 0.16, 520, 0.05, 0.12);
		addNote(samples, 0.24, 784, 0.35, 0.12);
		break;
	case Sound::Ammo: // balas que se cuentan
		for (int bullet = 0; bullet < 4; ++bullet) {
			addNoise(samples, 0.055 * bullet, 0.03, 0.6, 0.22);
			addNote(samples, 0.055 * bullet, 1250 + 180 * (bullet % 2), 0.05, 0.08);
		}
		break;
	case Sound::Teleport: // un remolino de notas que suben muy deprisa, y un golpe de aire al llegar
		for (int note = 0; note < 12; ++note) {
			addNote(samples, 0.022 * note, 260 * std::pow(1.19, note), 0.16, 0.05 + 0.004 * note);
		}
		addNoise(samples, 0.2, 0.35, 0.1, 0.9);
		addNote(samples, 0.28, 1568, 0.4, 0.07);
		break;
	case Sound::Idol: // un gong, y la piedra que se abre a lo lejos
		for (int part = 0; part < 5; ++part) {
			addNote(samples, 0, 82.4 * (1 + 1.37 * part), 2.4 - 0.35 * part, 0.24 / (1 + part));
		}
		addNoise(samples, 0, 0.08, 0.3, 0.4);
		for (int push = 0; push < 8; ++push) {
			addNote(samples, 0.5 + 0.13 * push, 46 + 5 * (push * 4 % 3), 0.2, 0.2);
		}
		addNoise(samples, 0.5, 1.2, 0.03, 2.2);
		limitPeaks(samples, 0.7f);
		break;
	case Sound::Tick:
		addNote(samples, 0, 880, 0.07, 0.2);
		addNote(samples, 0, 440, 0.1, 0.12);
		break;
	case Sound::Power: // un acorde que se abre
		for (int note = 0; note < 5; ++note) {
			constexpr double kNotes[] = {294, 440, 587, 880, 1109};
			addNote(samples, 0.05 * note, kNotes[note], 1.0 - 0.1 * note, 0.09);
		}
		break;
	case Sound::PowerEnd:
		addNote(samples, 0, 880, 0.2, 0.1);
		addNote(samples, 0.12, 587, 0.25, 0.1);
		addNote(samples, 0.24, 392, 0.5, 0.11);
		break;
	case Sound::Heal: // dos notas suaves que suben
		addNote(samples, 0, 523, 0.25, 0.12);
		addNote(samples, 0.1, 659, 0.25, 0.12);
		addNote(samples, 0.2, 1047, 0.5, 0.12);
		break;
	case Sound::Drink: // tres tragos, y se siente uno mejor
		for (int gulp = 0; gulp < 3; ++gulp) {
			addNoise(samples, 0.24 * gulp, 0.07, 0.12, 0.35);
			addNote(samples, 0.24 * gulp + 0.05, 240 + 35 * gulp, 0.07, 0.2);
			addNote(samples, 0.24 * gulp + 0.09, 340 + 45 * gulp, 0.06, 0.14);
		}
		addNote(samples, 0.75, 659, 0.25, 0.09);
		addNote(samples, 0.85, 1047, 0.5, 0.09);
		limitPeaks(samples, 0.4f);
		break;
	case Sound::Armor: // las hebillas, y un golpe en la chapa
		addNoise(samples, 0, 0.05, 0.5, 0.35);
		addNoise(samples, 0.11, 0.05, 0.5, 0.35);
		addNote(samples, 0.2, 392, 0.3, 0.12);
		addNote(samples, 0.2, 1031, 0.2, 0.06);
		break;
	case Sound::Bottles: // dos vidrios que chocan, dos veces
		for (const double start : {0.0, 0.13}) {
			addNote(samples, start, 2093, 0.35, 0.12);
			addNote(samples, start, 3322, 0.22, 0.06);
			addNote(samples, start + 0.012, 2637, 0.3, 0.09);
		}
		break;
	case Sound::ArmorBreak: // una chapa que se parte: tonos que no casan entre sí, y los trozos al caer
		addNoise(samples, 0, 0.18, 0.5, 0.8);
		for (const double tone : {311.0, 487.0, 743.0, 1151.0, 1733.0}) {
			addNote(samples, 0, tone, 0.45, 0.09);
		}
		for (int piece = 0; piece < 4; ++piece) {
			addNote(samples, 0.22 + 0.09 * piece, 1400 + 330 * (piece * 3 % 4), 0.09, 0.06);
		}
		limitPeaks(samples, 0.7f);
		break;
	case Sound::Friend: // un silbido de saludo: sube, y otra vez, más arriba
		addNote(samples, 0, 784, 0.18, 0.12);
		addNote(samples, 0.14, 1047, 0.3, 0.12);
		addNote(samples, 0.42, 784, 0.16, 0.12);
		addNote(samples, 0.54, 1319, 0.6, 0.13);
		break;
	case Sound::Splash: // el golpe contra el agua, y las gotas
		addNoise(samples, 0, 0.5, 0.25, 0.9);
		addNoise(samples, 0.04, 0.8, 0.08, 1.4);
		for (int drop = 0; drop < 6; ++drop) {
			addNote(samples, 0.12 + 0.07 * drop, 520 + 190 * (drop * 5 % 4), 0.06, 0.05);
		}
		limitPeaks(samples, 0.5f);
		break;
	case Sound::Wade: // un paso por el agua: el pie que entra y el que sale
		addNoise(samples, 0, 0.16, 0.12, 0.45);
		addNoise(samples, 0.09, 0.28, 0.22, 0.4);
		addNote(samples, 0.1, 610, 0.05, 0.035);
		addNote(samples, 0.17, 880, 0.04, 0.025);
		limitPeaks(samples, 0.3f);
		break;
	case Sound::Gasp: // sale a la superficie y coge aire
		addNoise(samples, 0, 0.35, 0.2, 0.6);
		addNoise(samples, 0.18, 0.55, 0.45, 0.35);
		addNoise(samples, 0.8, 0.4, 0.3, 0.18);
		limitPeaks(samples, 0.45f);
		break;
	case Sound::Mask: // la goma, al estirarse, y el aire que se cierra
		addNoise(samples, 0, 0.09, 0.35, 0.35);
		addNote(samples, 0.02, 175, 0.09, 0.12);
		addNote(samples, 0.1, 235, 0.07, 0.1);
		addThud(samples, 0.05, 0.9);
		addNoise(samples, 0.16, 0.3, 0.5, 0.18);
		limitPeaks(samples, 0.4f);
		break;
	case Sound::Goggles: // un chasquido y el pitido que sube, al encenderse
		addThud(samples, 0, 0.5);
		addNoise(samples, 0, 0.03, 0.6, 0.3);
		for (int i = 0; i < 6; ++i) {
			addNote(samples, 0.05 + 0.045 * i, 900 + 260 * i, 0.07, 0.05);
		}
		addNote(samples, 0.32, 2460, 0.25, 0.04);
		limitPeaks(samples, 0.3f);
		break;
	case Sound::Cough: // tres golpes de tos
		for (const auto& [start, strength] : {std::pair{0.0, 1.0}, {0.24, 0.85}, {0.52, 0.5}}) {
			addNoise(samples, start, 0.17, 0.22, 1.1 * strength);
			addNote(samples, start, 205, 0.1, 0.16 * strength);
			addNote(samples, start + 0.02, 148, 0.12, 0.16 * strength);
		}
		limitPeaks(samples, 0.45f);
		break;
	case Sound::Choke: // burbujas de golpe, cada vez más graves
		for (int bubble = 0; bubble < 9; ++bubble) {
			addNote(samples, 0.055 * bubble, 420 - 28 * bubble + 90 * (bubble * 3 % 4), 0.09, 0.13);
		}
		addNoise(samples, 0, 0.6, 0.05, 1.2);
		limitPeaks(samples, 0.5f);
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

SoundPlayer::SoundPlayer() : m_airRandom("aire") {
	const SDL_AudioSpec format{SDL_AUDIO_F32, 1, kRate};
	const SDL_AudioSpec stereo{SDL_AUDIO_F32, 2, kRate};
	m_device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &stereo);
	if (m_device == 0) {
		SDL_Log("No sound: %s", SDL_GetError());
	}
	for (int sound = 0; sound < kSoundCount; ++sound) {
		Channel& channel = m_channels[sound];
		channel = {SDL_CreateAudioStream(&format, nullptr), makeSamples(static_cast<Sound>(sound))};
	}
	for (SDL_AudioStream*& lane : m_lanes) {
		lane = SDL_CreateAudioStream(&stereo, nullptr);
	}
	m_speech = SDL_CreateAudioStream(&stereo, nullptr);
	m_echo.fill(std::vector<float>(static_cast<std::size_t>(4 * kRate), 0.0f)); // cuatro segundos
	m_ambience = SDL_CreateAudioStream(&stereo, nullptr);
	// La música la pide SDL cuando le hace falta, desde su propio hilo: así no se corta aunque el juego se
	// pare un momento. Desde aquí, a m_music solo se le puede cambiar el volumen;
	// para lo demás, antes hay que parar ese hilo con SDL_LockAudioStream.
	m_musicStream = SDL_CreateAudioStream(&stereo, nullptr);
	SDL_SetAudioStreamGetCallback(m_musicStream, feedMusic, &m_music);
	attach();
}

SoundPlayer::~SoundPlayer() {
	for (SDL_AudioStream* stream : listStreams()) {
		SDL_DestroyAudioStream(stream);
	}
	SDL_CloseAudioDevice(m_device);
}

std::vector<SDL_AudioStream*> SoundPlayer::listStreams() const {
	std::vector<SDL_AudioStream*> streams = {m_speech, m_ambience, m_musicStream};
	streams.insert(streams.end(), m_lanes.begin(), m_lanes.end());
	for (const Channel& channel : m_channels) {
		streams.push_back(channel.stream);
	}
	return streams;
}

// Corta lo que esté sonando, con sus ecos.
void SoundPlayer::silence() {
	for (SDL_AudioStream* stream : listStreams()) {
		SDL_ClearAudioStream(stream);
	}
	for (std::vector<float>& ring : m_echo) {
		std::fill(ring.begin(), ring.end(), 0.0f);
	}
	m_echoLeft = 0;
	m_current = {};
}

void SoundPlayer::attach() {
	silence();
	std::vector<SDL_AudioStream*> streams = listStreams();
	if (m_device != 0) {
		SDL_BindAudioStreams(m_device, streams.data(), static_cast<int>(streams.size()));
	}
}

void SoundPlayer::detach() {
	const SDL_AudioSpec stereo{SDL_AUDIO_F32, 2, kRate};
	for (SDL_AudioStream* stream : listStreams()) {
		SDL_UnbindAudioStream(stream);
		SDL_SetAudioStreamFormat(stream, nullptr, &stereo); // hasta ahora, el de los altavoces
	}
	silence();
	m_music.restart(); // el hilo del sonido ya no la usa
}

void SoundPlayer::render(float* samples, int count) {
	std::vector<float> part(2 * static_cast<std::size_t>(count));
	std::fill(samples, samples + part.size(), 0.0f);
	for (SDL_AudioStream* stream : listStreams()) {
		const int bytes = SDL_GetAudioStreamData(stream, part.data(), static_cast<int>(part.size() * sizeof(float)));
		for (int i = 0; i < bytes / static_cast<int>(sizeof(float)); ++i) {
			samples[i] += part[i];
		}
	}
}

void SoundPlayer::play(Sound sound) {
	const Channel& channel = m_channels[static_cast<int>(sound)];
	SDL_ClearAudioStream(channel.stream); // si aún sonaba, vuelve a empezar
	SDL_PutAudioStreamData(channel.stream, channel.samples.data(), static_cast<int>(channel.samples.size() * sizeof(float)));
	SDL_FlushAudioStream(channel.stream);
	addEcho(channel.samples);
}

void SoundPlayer::play(Sound sound, const Hearing& hearing) {
	playFrom(m_channels[static_cast<int>(sound)].samples, 1, hearing, false);
}

void SoundPlayer::playRecording(const std::string& name, const Hearing& hearing, bool isSpeech) {
	playFrom(findRecording(name), isSpeech ? kSpeechLoudness : kNoiseLoudness, hearing, isSpeech);
}

void SoundPlayer::playFrom(std::vector<float> samples, double loudness, const Hearing& hearing, bool isSpeech) {
	std::vector<float> stereo;
	stereo.reserve(2 * samples.size());
	for (float& sample : samples) {
		sample *= static_cast<float>(loudness);
		stereo.push_back(static_cast<float>(sample * hearing.left));
		stereo.push_back(static_cast<float>(sample * hearing.right));
		sample *= static_cast<float>((hearing.left + hearing.right) / 2); // como le llega al eco
	}
	SDL_AudioStream* stream = isSpeech ? m_speech : m_lanes[m_nextLane];
	if (!isSpeech) {
		m_nextLane = (m_nextLane + 1) % m_lanes.size();
	}
	SDL_ClearAudioStream(stream);
	SDL_PutAudioStreamData(stream, stereo.data(), static_cast<int>(stereo.size() * sizeof(float)));
	SDL_FlushAudioStream(stream);
	if (!isSpeech) {
		addEcho(samples); // con eco, a las personas no se les entiende
	}
}

// La primera vez la descomprime y la pasa a como suena el resto del juego.
const std::vector<float>& SoundPlayer::findRecording(const std::string& name) {
	const auto [place, isNew] = m_recordings.try_emplace(name);
	std::vector<float>& samples = place->second;
	if (!isNew) {
		return samples;
	}
	const std::span<const unsigned char> file = findSoundFile(name);
	SDL_AudioSpec format;
	Uint8* raw = nullptr;
	Uint32 rawBytes = 0;
	if (SDL_LoadWAV_IO(SDL_IOFromConstMem(file.data(), file.size()), true, &format, &raw, &rawBytes)) {
		const SDL_AudioSpec wanted{SDL_AUDIO_F32, 1, kRate};
		Uint8* converted = nullptr;
		int bytes = 0;
		if (SDL_ConvertAudioSamples(&format, raw, static_cast<int>(rawBytes), &wanted, &converted, &bytes)) {
			samples.resize(static_cast<std::size_t>(bytes) / sizeof(float));
			std::memcpy(samples.data(), converted, samples.size() * sizeof(float));
		}
		SDL_free(converted);
	}
	SDL_free(raw);
	if (samples.empty()) {
		SDL_Log("No recording \"%s\": %s", name.c_str(), SDL_GetError());
	}
	return samples;
}

void SDLCALL SoundPlayer::feedMusic(void* music, SDL_AudioStream* stream, int missing, int) {
	std::vector<float> samples(static_cast<std::size_t>(missing / kPairBytes + 1) * 2);
	static_cast<Music*>(music)->render(samples.data(), static_cast<int>(samples.size() / 2));
	SDL_PutAudioStreamData(stream, samples.data(), static_cast<int>(samples.size() * sizeof(float)));
}

// Apunta los rebotes de un sonido que empieza ahora: copias cada vez más tardías, flojas y sordas.
void SoundPlayer::addEcho(const std::vector<float>& samples) {
	const double echo = m_current.echo;
	if (echo < 0.05) {
		return;
	}
	const int queued = SDL_GetAudioStreamQueued(m_ambience) / kPairBytes; // lo ya calculado no se puede tocar
	std::vector<float> muffled = samples;
	for (int bounce = 1; bounce <= kEchoCount; ++bounce) {
		// Las paredes se comen los agudos: quedarse cerca del valor anterior los quita.
		double smoothed = 0;
		for (float& value : muffled) {
			smoothed += (value - smoothed) * 0.35;
			value = static_cast<float>(smoothed);
		}
		const double strength = 0.55 * echo * std::pow(0.5, bounce - 1);
		for (int ear = 0; ear < 2; ++ear) {
			// Cuanto más largo el pasillo, más tarda en volver. A cada oído, en un momento distinto.
			const double seconds = bounce * (0.11 + 0.1 * echo) * (ear == 0 ? 1 : 1.21);
			const int delay = std::max(0, static_cast<int>(seconds * kRate) - queued);
			std::vector<float>& ring = m_echo[ear];
			std::size_t at = (m_echoAt + delay) % ring.size();
			for (const float value : muffled) {
				ring[at] += static_cast<float>(strength * value);
				at = at + 1 == ring.size() ? 0 : at + 1;
			}
			m_echoLeft = std::max(m_echoLeft, delay + static_cast<int>(muffled.size()));
		}
	}
}

double SoundPlayer::Bubble::next(Random& random, double rate, double length, double lowest, double highest) {
	age += 1.0 / kRate;
	if (age > length && random.next() < rate / kRate) {
		age = 0;
		tone = lowest + (highest - lowest) * random.next();
	}
	phase = std::fmod(phase + tone * (1 + 0.42 * age / length) / kRate, 1.0);
	return age < length ? std::sin(kTurn * phase) * std::sin(std::numbers::pi * age / length) : 0;
}

void SoundPlayer::prepare(Noise noise) {
	loopOf(noise);
}

const std::vector<float>& SoundPlayer::loopOf(Noise noise) {
	std::vector<float>& loop = m_loops[static_cast<std::size_t>(noise)];
	if (loop.empty()) {
		loop = makeNoise(noise);
	}
	return loop;
}

void SoundPlayer::updateAmbience(const Ambience& ambience) {
	// Mientras persiguen al jugador, la música baja: lo que importa es oír por dónde vienen. Y si alguien habla, también.
	const bool isQuieter = ambience.isChased || SDL_GetAudioStreamQueued(m_speech) > 0;
	m_music.setVolume(static_cast<float>(m_musicVolume * (isQuieter ? 0.4 : 1)));
	m_music.setMuffled(ambience.isUnderwater || ambience.isDizzy);

	constexpr double kSilence = 0.001;
	const auto isQuiet = [](const Ambience& a) {
		return std::max({a.guards.left, a.guards.right, a.exit.left, a.exit.right, a.fire.left, a.fire.right, a.toxic.left, a.toxic.right, a.gas.left, a.gas.right, a.isMasked ? 1.0 : 0.0, a.fountain.left, a.fountain.right, a.current.left, a.current.right, a.lamps.left, a.lamps.right, a.cables.hearing.left, a.cables.hearing.right, a.echo, a.isUnderwater ? 1.0 : 0.0}) < kSilence;
	};
	// De los sonidos del nivel, solo los que se oyen o se están yendo. El que empieza, lo hace desde el principio.
	std::vector<std::size_t> playing;
	for (std::size_t noise = 0; noise < ambience.noises.size(); ++noise) {
		const bool wasPlaying = m_current.noises[noise].left + m_current.noises[noise].right > kSilence;
		if (wasPlaying || ambience.noises[noise].left + ambience.noises[noise].right > kSilence) {
			playing.push_back(noise);
			m_loopAt[noise] = wasPlaying ? m_loopAt[noise] : 0;
			if (!wasPlaying && (noise == static_cast<std::size_t>(Noise::Bell) || noise == static_cast<std::size_t>(Noise::Thunder))) {
				m_current.noises[noise] = ambience.noises[noise]; // un golpe no puede entrar poco a poco
			}
			loopOf(static_cast<Noise>(noise));
		}
	}
	if (playing.empty() && isQuiet(ambience) && isQuiet(m_current) && m_urgency < kSilence && m_depth < kSilence && m_mask < kSilence && m_echoLeft <= 0) {
		return;
	}
	// Se tienen siempre preparadas unas ocho centésimas de segundo: menos se cortaría entre fotogramas,
	// y más llegaría tarde.
	const int missing = kRate / 12 - SDL_GetAudioStreamQueued(m_ambience) / kPairBytes;
	if (missing <= 0) {
		return;
	}
	constexpr double kApproach = 1.0 / (0.06 * kRate); // tarda unas seis centésimas en llegar a lo pedido
	constexpr double kDrift = 1.0 / (0.25 * kRate);	 // y los del nivel, algo más: al entrar en una zona no aparecen de golpe
	const auto approach = [](double& value, double goal) { value += (goal - value) * kApproach; };
	std::vector<float> samples;
	samples.reserve(static_cast<std::size_t>(missing) * 2);
	for (int i = 0; i < missing; ++i) {
		approach(m_current.guards.left, ambience.guards.left);
		approach(m_current.guards.right, ambience.guards.right);
		approach(m_current.exit.left, ambience.exit.left);
		approach(m_current.exit.right, ambience.exit.right);
		approach(m_current.fire.left, ambience.fire.left);
		approach(m_current.fire.right, ambience.fire.right);
		approach(m_current.toxic.left, ambience.toxic.left);
		approach(m_current.toxic.right, ambience.toxic.right);
		approach(m_current.gas.left, ambience.gas.left);
		approach(m_current.gas.right, ambience.gas.right);
		approach(m_mask, ambience.isMasked ? 1 : 0);
		approach(m_current.fountain.left, ambience.fountain.left);
		approach(m_current.fountain.right, ambience.fountain.right);
		approach(m_current.current.left, ambience.current.left);
		approach(m_current.current.right, ambience.current.right);
		approach(m_current.lamps.left, ambience.lamps.left);
		approach(m_current.lamps.right, ambience.lamps.right);
		approach(m_current.cables.hearing.left, ambience.cables.hearing.left);
		approach(m_current.cables.hearing.right, ambience.cables.hearing.right);
		approach(m_current.cables.spark, ambience.cables.spark);
		approach(m_current.echo, ambience.echo);
		approach(m_urgency, ambience.isChased ? 1 : 0);
		approach(m_depth, ambience.isUnderwater ? 1 : 0);

		// Los vigilantes: un tono grave con otros más agudos encima, para que también se oiga en altavoces
		// pequeños.
		m_humPhase = std::fmod(m_humPhase + (98 + 49 * m_urgency) / kRate, 1.0);
		m_beatPhase = std::fmod(m_beatPhase + (1.6 + 4.4 * m_urgency) / kRate, 1.0);
		const double angle = kTurn * m_humPhase;
		const double wave = std::sin(angle) + 0.6 * std::sin(2 * angle) + 0.4 * std::sin(3 * angle) + 0.25 * std::sin(5 * angle);
		const double beat = 0.45 + 0.55 * std::pow(0.5 + 0.5 * std::cos(kTurn * m_beatPhase), 2);
		const double hum = 0.22 * wave * beat;

		// La salida: tres notas limpias (re, la y re), que suben y bajan cada una a su ritmo.
		m_exitTime += 1.0 / kRate;
		const auto note = [&](double frequency, double sway) {
			return std::sin(kTurn * frequency * m_exitTime) * (0.6 + 0.4 * std::sin(kTurn * sway * m_exitTime));
		};
		const double song = 0.13 * (note(587.33, 0.7) + 0.6 * note(880, 0.9) + 0.35 * note(1174.66, 1.3));

		// En los pasillos largos corre el aire: ruido muy flojo, suavizado dos veces, que va y viene.
		m_air[0] += (m_airRandom.next() * 2 - 1 - m_air[0]) * 0.03;
		m_air[1] += (m_air[0] - m_air[1]) * 0.03;
		const double air = 0.2 * m_air[1] * m_current.echo * (0.7 + 0.3 * std::sin(kTurn * 0.13 * m_exitTime));

		// El suelo que quema: un soplo grave que tiembla y, a cada poco, un chasquido.
		const double noise = m_airRandom.next() * 2 - 1;
		m_flame += (noise - m_flame) * 0.02;
		m_crackle = m_airRandom.next() < kCracklesPerSecond / kRate ? 0.4 + 0.6 * m_airRandom.next() : m_crackle * kCrackleFade;
		const double fire = 1.1 * m_flame * (0.75 + 0.25 * std::sin(kTurn * 2.3 * m_exitTime)) + 0.35 * noise * m_crackle * m_crackle;

		// Bajo el agua: un rumor muy grave y, a cada poco, una burbuja, que sube de tono según sale.
		m_rumble[0] += (noise - m_rumble[0]) * 0.012;
		m_rumble[1] += (m_rumble[0] - m_rumble[1]) * 0.012;
		const double bubble = 0.06 * m_bubble.next(m_airRandom, 5, 0.07, 260, 680);
		// El agua tóxica: burbujas gordas que revientan, sobre un siseo muy flojo.
		const double slime = 0.3 * m_slimeBubble.next(m_airRandom, 7, 0.11, 95, 260) + 0.02 * noise + 1.2 * m_rumble[1];
		// El gas: un siseo agudo, que va y viene.
		m_hiss += (noise - m_hiss) * 0.4;
		const double hiss = 0.09 * (noise - m_hiss) * (0.7 + 0.3 * std::sin(kTurn * 0.31 * m_exitTime)) + 0.5 * m_rumble[1];
		// Dentro de la careta se oye uno respirar: el aire entra por el filtro, más agudo, y sale por la válvula, más grave.
		m_breathPhase = std::fmod(m_breathPhase + 1 / (3.4 * kRate), 1.0);
		const bool isInhaling = m_breathPhase < 0.4;
		const double lungs = isInhaling ? std::sin(std::numbers::pi * m_breathPhase / 0.4) : m_breathPhase > 0.48 && m_breathPhase < 0.95 ? std::sin(std::numbers::pi * (m_breathPhase - 0.48) / 0.47) : 0;
		m_breath[0] += (noise - m_breath[0]) * (isInhaling ? 0.24 : 0.1);
		m_breath[1] += (m_breath[0] - m_breath[1]) * (isInhaling ? 0.07 : 0.02);
		const double breath = 0.42 * m_mask * lungs * (m_breath[0] - m_breath[1]);
		// Una fuente: el ruido del agua al caer, que no es ni grave ni muy agudo, y el gorgoteo donde cae.
		m_fall[0] += (noise - m_fall[0]) * 0.3;
		m_fall[1] += (m_fall[0] - m_fall[1]) * 0.06;
		const double drips = m_drips[0].next(m_airRandom, 14, 0.05, 520, 1150) + m_drips[1].next(m_airRandom, 9, 0.07, 330, 720);
		const double fountain = 0.16 * (m_fall[0] - m_fall[1]) * (0.85 + 0.15 * std::sin(kTurn * 0.9 * m_exitTime)) + 0.05 * drips;
		// El agua que corre: un soplo ancho y grave, que va y viene sin pararse.
		m_rapids[0] += (noise - m_rapids[0]) * 0.11;
		m_rapids[1] += (m_rapids[0] - m_rapids[1]) * 0.016;
		const double rapids = 0.5 * (m_rapids[0] - m_rapids[1]) * (0.7 + 0.2 * std::sin(kTurn * 0.37 * m_exitTime) + 0.1 * std::sin(kTurn * 1.3 * m_exitTime));
		// Las lámparas que fallan: el zumbido de la electricidad, áspero y agudo. Al volver, entra y sale unas cuantas veces.
		const double current = std::fmod(100 * m_exitTime, 1.0);
		const double isOn = !ambience.areLampsStarting || std::fmod(9 * m_exitTime, 1.0) < 0.45 ? 1 : 0;
		const double lamps = isOn * (0.05 * (std::sin(kTurn * current) + 0.6 * std::sin(3 * kTurn * current) + 0.5 * std::sin(8 * kTurn * current)) + 0.02 * noise * (current < 0.2 ? 1 : 0));
		// Los cables rotos: chasquidos secos, cada vez más seguidos y, en la descarga, un zumbido que rasca.
		const double spark = m_current.cables.spark;
		m_spark = m_airRandom.next() < (5 + 130 * spark * spark) / kRate ? 0.5 + 0.5 * m_airRandom.next() : m_spark * kSparkFade;
		const double arc = std::pow(std::max(0.0, spark - 0.6) / 0.4, 2) * (0.16 * (2 * current - 1) + 0.12 * noise * (current < 0.35 ? 1 : 0.25));
		const double cables = 0.5 * noise * m_spark * m_spark + arc;
		const double water = m_depth * (2.6 * m_rumble[1] * (0.8 + 0.2 * std::sin(kTurn * 0.4 * m_exitTime)) + bubble);

		double levelLeft = 0;
		double levelRight = 0;
		for (const std::size_t noise : playing) {
			Hearing& heard = m_current.noises[noise];
			heard.left += (ambience.noises[noise].left - heard.left) * kDrift;
			heard.right += (ambience.noises[noise].right - heard.right) * kDrift;
			const float value = m_loops[noise][m_loopAt[noise]];
			levelLeft += value * heard.left;
			levelRight += value * heard.right;
			m_loopAt[noise] = (m_loopAt[noise] + 1) % m_loops[noise].size();
		}

		const double left = levelLeft + hum * m_current.guards.left + song * m_current.exit.left + fire * m_current.fire.left + slime * m_current.toxic.left + hiss * m_current.gas.left + fountain * m_current.fountain.left + rapids * m_current.current.left + lamps * m_current.lamps.left + cables * m_current.cables.hearing.left + air + breath + water + m_echo[0][m_echoAt];
		const double right = levelRight + hum * m_current.guards.right + song * m_current.exit.right + fire * m_current.fire.right + slime * m_current.toxic.right + hiss * m_current.gas.right + fountain * m_current.fountain.right + rapids * m_current.current.right + lamps * m_current.lamps.right + cables * m_current.cables.hearing.right + air + breath + water + m_echo[1][m_echoAt];
		samples.push_back(static_cast<float>(left));
		samples.push_back(static_cast<float>(right));
		m_echo[0][m_echoAt] = 0;
		m_echo[1][m_echoAt] = 0;
		m_echoAt = (m_echoAt + 1) % m_echo[0].size();
	}
	m_echoLeft = std::max(0, m_echoLeft - missing);
	SDL_PutAudioStreamData(m_ambience, samples.data(), static_cast<int>(samples.size() * sizeof(float)));
}

void SoundPlayer::setMusicVolume(int volume) {
	m_musicVolume = volume / 10.0; // se aplica en updateAmbience
}

void SoundPlayer::setEffectsVolume(int volume) {
	for (SDL_AudioStream* stream : listStreams()) {
		if (stream != m_speech && stream != m_musicStream) {
			SDL_SetAudioStreamGain(stream, static_cast<float>(volume) / 10);
		}
	}
}

void SoundPlayer::setVoicesVolume(int volume) {
	SDL_SetAudioStreamGain(m_speech, static_cast<float>(volume) / 10);
}

void SoundPlayer::setMusic(std::optional<MusicStyle> style, const std::string& seed) {
	m_music.setSilent(!style);
	if (!style) {
		return;
	}
	SDL_LockAudioStream(m_musicStream);
	m_music.choose(*style, seed);
	SDL_UnlockAudioStream(m_musicStream);
}

void SoundPlayer::setTune(Tune tune, int song, MusicStyle usual, const std::string& seed) {
	if (tune == Tune::Usual) {
		setMusic(usual, seed);
	} else if (tune == Tune::Silence) {
		setMusic(std::nullopt, seed);
	} else {
		setMusic(styleOf(tune), song > 0 ? "song " + std::to_string(song) : seed);
	}
}

void SoundPlayer::setVolume(int volume) {
	m_volume = static_cast<float>(volume) / 10;
	SDL_SetAudioDeviceGain(m_device, m_isMuted ? 0 : m_volume);
}

void SoundPlayer::setMuted(bool isMuted) {
	if (isMuted != m_isMuted) {
		m_isMuted = isMuted;
		SDL_SetAudioDeviceGain(m_device, m_isMuted ? 0 : m_volume);
	}
}

} // namespace meshmaze
