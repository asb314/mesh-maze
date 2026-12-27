#include "video/video_file.h"

#ifdef _WIN32
#include "windows/com.h"

#include <codecapi.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#endif

namespace meshmaze {

#ifdef _WIN32

namespace {

// Media Foundation, lo de Windows para vídeo y sonido. Se carga al usarla, y no con el juego: hay ediciones de Windows que no la traen
// (las «N»), y ahí el juego ni se abriría.
struct MediaLibrary {
	HMODULE platform = LoadLibraryW(L"mfplat.dll");
	HMODULE files = LoadLibraryW(L"mfreadwrite.dll");
	decltype(&MFStartup) start = nullptr;
	decltype(&MFShutdown) stop = nullptr;
	decltype(&MFCreateMediaType) createType = nullptr;
	decltype(&MFCreateSample) createSample = nullptr;
	decltype(&MFCreateMemoryBuffer) createBuffer = nullptr;
	decltype(&MFCreateSinkWriterFromURL) createWriter = nullptr;
	bool isReady = false;

	MediaLibrary() {
		isReady = find(platform, "MFStartup", start) && find(platform, "MFShutdown", stop) && find(platform, "MFCreateMediaType", createType) && find(platform, "MFCreateSample", createSample) && find(platform, "MFCreateMemoryBuffer", createBuffer) && find(files, "MFCreateSinkWriterFromURL", createWriter);
	}

private:
	template <typename Function>
	static bool find(HMODULE library, const char* name, Function& function) {
		function = library ? reinterpret_cast<Function>(reinterpret_cast<void*>(GetProcAddress(library, name))) : nullptr;
		return function != nullptr;
	}
};

const MediaLibrary& media() {
	static const MediaLibrary library; // se queda cargada hasta que se cierra el juego
	return library;
}

constexpr UINT32 kPictureBits = 12'000'000; // por segundo, de media
constexpr UINT32 kSoundBytes = 24'000;		// lo más que da el codificador de Windows: 192 kbit/s
constexpr LONGLONG kSecond = 10'000'000;	// Windows cuenta el tiempo del vídeo en diezmillonésimas

std::wstring widen(const std::string& text) {
	const int length = static_cast<int>(text.size());
	std::wstring wide(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, 0, text.data(), length, nullptr, 0)), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, text.data(), length, wide.data(), static_cast<int>(wide.size()));
	return wide;
}

Held<IMFMediaType> createType(const GUID& major, const GUID& format) {
	IMFMediaType* type = nullptr;
	media().createType(&type);
	type->SetGUID(MF_MT_MAJOR_TYPE, major);
	type->SetGUID(MF_MT_SUBTYPE, format);
	return Held<IMFMediaType>(type);
}

Held<IMFMediaType> createPictureType(const GUID& format) {
	Held<IMFMediaType> type = createType(MFMediaType_Video, format);
	MFSetAttributeSize(type.get(), MF_MT_FRAME_SIZE, kVideoWidth, kVideoHeight);
	MFSetAttributeRatio(type.get(), MF_MT_FRAME_RATE, kVideoRate, 1);
	MFSetAttributeRatio(type.get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
	type->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
	// Los colores, como los convierte VideoPicture: los de la televisión en alta definición.
	type->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709);
	type->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709);
	type->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709);
	type->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235);
	return type;
}

Held<IMFMediaType> createSoundType(const GUID& format, int rate) {
	Held<IMFMediaType> type = createType(MFMediaType_Audio, format);
	type->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2);
	type->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, static_cast<UINT32>(rate));
	type->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
	return type;
}

} // namespace

struct VideoFile::Writer {
	ComLibrary com;
	bool isStarted = SUCCEEDED(media().start(MF_VERSION, MFSTARTUP_LITE));
	Held<IMFSinkWriter> sink;
	DWORD pictures = 0; // el número de cada pista
	DWORD sounds = 0;
	int soundRate = 0;
	LONGLONG frame = 0;

	~Writer() {
		sink.reset(); // antes de apagar la biblioteca
		if (isStarted) {
			media().stop();
		}
	}

	bool open(const std::string& path);
	bool addPictures();
	bool addSounds();
	// Manda a una pista `size` bytes, que escribe `fill`, para el fotograma actual.
	template <typename Fill>
	bool send(DWORD track, DWORD size, Fill fill);
};

bool VideoFile::Writer::open(const std::string& path) {
	// Codifica el procesador: el resultado es el mismo en todos los ordenadores, y no siempre es más lento que la tarjeta gráfica.
	IMFSinkWriter* created = nullptr;
	if (!isStarted || FAILED(media().createWriter(widen(path).c_str(), nullptr, nullptr, &created))) {
		return false;
	}
	sink.reset(created);
	return addPictures() && addSounds() && SUCCEEDED(sink->BeginWriting());
}

bool VideoFile::Writer::addPictures() {
	const Held<IMFMediaType> coded = createPictureType(MFVideoFormat_H264);
	coded->SetUINT32(MF_MT_AVG_BITRATE, kPictureBits);
	coded->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High);
	const Held<IMFMediaType> plain = createPictureType(MFVideoFormat_NV12);
	plain->SetUINT32(MF_MT_DEFAULT_STRIDE, kVideoWidth);
	return SUCCEEDED(sink->AddStream(coded.get(), &pictures)) && SUCCEEDED(sink->SetInputMediaType(pictures, plain.get(), nullptr));
}

bool VideoFile::Writer::addSounds() {
	const Held<IMFMediaType> coded = createSoundType(MFAudioFormat_AAC, soundRate);
	coded->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, kSoundBytes);
	const Held<IMFMediaType> plain = createSoundType(MFAudioFormat_PCM, soundRate);
	plain->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4);
	plain->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, static_cast<UINT32>(soundRate) * 4);
	return SUCCEEDED(sink->AddStream(coded.get(), &sounds)) && SUCCEEDED(sink->SetInputMediaType(sounds, plain.get(), nullptr));
}

template <typename Fill>
bool VideoFile::Writer::send(DWORD track, DWORD size, Fill fill) {
	IMFMediaBuffer* buffer = nullptr;
	if (FAILED(media().createBuffer(size, &buffer))) {
		return false;
	}
	const Held<IMFMediaBuffer> heldBuffer(buffer);
	BYTE* bytes = nullptr;
	if (FAILED(buffer->Lock(&bytes, nullptr, nullptr))) {
		return false;
	}
	fill(bytes);
	buffer->Unlock();
	buffer->SetCurrentLength(size);
	IMFSample* sample = nullptr;
	if (FAILED(media().createSample(&sample))) {
		return false;
	}
	const Held<IMFSample> heldSample(sample);
	const LONGLONG start = frame * kSecond / kVideoRate;
	sample->AddBuffer(buffer);
	sample->SetSampleTime(start);
	sample->SetSampleDuration((frame + 1) * kSecond / kVideoRate - start);
	return SUCCEEDED(sink->WriteSample(track, sample)); // se codifica en otros hilos; si van con retraso, espera
}

bool VideoFile::isSupported() {
	return media().isReady;
}

VideoFile::VideoFile(std::unique_ptr<Writer> writer) : m_writer(std::move(writer)) {}
VideoFile::~VideoFile() = default;

std::unique_ptr<VideoFile> VideoFile::create(const std::string& path, int soundRate) {
	if (!isSupported()) {
		return nullptr;
	}
	auto writer = std::make_unique<Writer>();
	writer->soundRate = soundRate;
	return writer->open(path) ? std::unique_ptr<VideoFile>(new VideoFile(std::move(writer))) : nullptr;
}

bool VideoFile::add(const unsigned char* picture, const float* sound) {
	constexpr DWORD kPictureSize = kVideoWidth * kVideoRows;
	const int values = 2 * m_writer->soundRate / kVideoRate;
	const bool isDone = m_writer->send(m_writer->pictures, kPictureSize, [&](BYTE* bytes) { std::memcpy(bytes, picture, kPictureSize); })
						&& m_writer->send(m_writer->sounds, static_cast<DWORD>(values) * sizeof(std::int16_t), [&](BYTE* bytes) {
							   for (int i = 0; i < values; ++i) {
								   const auto value = static_cast<std::int16_t>(std::lround(std::clamp(sound[i], -1.0f, 1.0f) * 32767));
								   std::memcpy(bytes + i * sizeof(value), &value, sizeof(value));
							   }
						   });
	++m_writer->frame;
	return isDone;
}

bool VideoFile::finish() {
	return SUCCEEDED(m_writer->sink->Finalize());
}

#else

struct VideoFile::Writer {};

bool VideoFile::isSupported() {
	return false;
}

VideoFile::VideoFile(std::unique_ptr<Writer> writer) : m_writer(std::move(writer)) {}
VideoFile::~VideoFile() = default;

std::unique_ptr<VideoFile> VideoFile::create(const std::string&, int) {
	return nullptr;
}

bool VideoFile::add(const unsigned char*, const float*) {
	return false;
}

bool VideoFile::finish() {
	return false;
}

#endif

} // namespace meshmaze
