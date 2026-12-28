#pragma once

#include "core/session.h"
#include "render/canvas.h"

#include <string>
#include <vector>

namespace meshmaze {

// Lo que se escribe encima cuando se juega en una arena, todos contra todos (core/versus.h) o a aguantar oleadas (core/horde.h). `names` son los de las personas, por su número.

// En el sitio de los cristales, quién va ganando y, debajo, quién acaba de caer y con qué.
void drawScoreboard(Canvas& canvas, const Session& session, const std::vector<std::string>& names);

// La misma tabla con todo, para la pausa y para el final. Devuelve dónde acaba.
float drawStandings(Canvas& canvas, const Session& session, const std::vector<std::string>& names, float top);

} // namespace meshmaze
