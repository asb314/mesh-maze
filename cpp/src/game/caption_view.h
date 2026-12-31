#pragma once

#include "base/canvas.h"
#include "core/caption.h"

namespace meshmaze {

// Lo que suena, escrito: una línea por sonido, con una flecha hacia donde hay que ir para dar con él, si se sabe. Hacia arriba es de frente, y
// hacia abajo, detrás. `basis` es hacia dónde se mira, y la primera línea empieza en ese punto.
void drawCaptions(Canvas& canvas, const CaptionBoard& board, const Basis& basis, float left, float top);

} // namespace meshmaze
