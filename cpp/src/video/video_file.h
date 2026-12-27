#pragma once

#include <memory>
#include <string>

namespace meshmaze {

// Cómo es un vídeo del juego. Sesenta fotogramas por segundo: cada uno dura dos pasos de la partida.
inline constexpr int kVideoWidth = 1920;
inline constexpr int kVideoHeight = 1080;
inline constexpr int kVideoRate = 60;
// Cada fotograma llega como lo quieren los codificadores (NV12): un byte de brillo por píxel y, debajo, el color, con la mitad de
// ancho y de alto, en dos bytes seguidos.
inline constexpr int kVideoRows = kVideoHeight * 3 / 2;

// Un vídeo MP4 que se va escribiendo, con los codificadores que trae Windows: H.264 para la imagen y AAC para el sonido.
class VideoFile {
public:
	// ¿Puede hacer vídeos este ordenador? Fuera de Windows, no.
	static bool isSupported();
	// Empieza uno; si ya había un fichero con ese nombre, lo sustituye. Si no se puede, nullptr.
	static std::unique_ptr<VideoFile> create(const std::string& path, int soundRate);
	~VideoFile();
	VideoFile(const VideoFile&) = delete;
	VideoFile& operator=(const VideoFile&) = delete;

	// El siguiente fotograma, de kVideoWidth × kVideoRows bytes, y lo que suena mientras se ve: soundRate / kVideoRate parejas de
	// valores, de -1 a 1. Devuelve false si no se ha podido: el disco está lleno, por ejemplo.
	bool add(const unsigned char* picture, const float* sound);
	// Lo termina: sin esto, el fichero no se puede ver.
	bool finish();

private:
	struct Writer;
	explicit VideoFile(std::unique_ptr<Writer> writer);

	std::unique_ptr<Writer> m_writer;
};

} // namespace meshmaze
