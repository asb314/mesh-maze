#pragma once

#include "core/progress.h"
#include "render/canvas.h"
#include "video/video_file.h"
#include "video/video_picture.h"

#include <memory>
#include <string>

namespace meshmaze {

inline constexpr double kVideoTail = 3; // segundos que sigue el vídeo cuando la partida ya ha acabado: la melodía de la salida dura eso

// Un vídeo que se está haciendo de una grabación (App::makeVideo).
struct VideoMaking {
	std::string path;
	std::unique_ptr<VideoFile> file;
	VideoPicture picture;
	Canvas canvas;	   // para lo que se escribe en la ventana, que mide otra cosa que el vídeo y no sale en él
	Settings settings; // los de quien juega: mientras tanto se usan otros
	double tail = kVideoTail; // lo que falta cuando la partida ya ha acabado
	double spent = 0;		  // segundos de verdad que se lleva
};

} // namespace meshmaze
