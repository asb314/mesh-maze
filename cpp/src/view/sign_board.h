#pragma once

#include "base/canvas.h"
#include "core/sign.h"

#include <string>

namespace meshmaze {

// Lo que pone en un cartel, en las líneas que hagan falta, sobre un fondo como el suyo que acaba en `bottom`. Devuelve dónde empieza.
float drawSign(Canvas& canvas, SignKind kind, const std::string& text, float bottom, float opacity = 1);
// Lo mismo, un mensaje de un disparador.
float drawMessage(Canvas& canvas, const std::string& text, float bottom, float opacity = 1);

} // namespace meshmaze
