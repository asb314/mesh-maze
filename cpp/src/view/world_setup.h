#pragma once

#include "core/progress.h"
#include "core/session.h"
#include "render/renderer.h"

namespace meshmaze {

// Lo que hay que darle a Renderer antes de dibujar un laberinto. Lo que cambia en cada fotograma va aparte, en scene_builder.h.

// Cómo se dibuja, según los ajustes.
DrawQuality drawQualityOf(const Settings& settings);

// Sube a la tarjeta gráfica las paredes de ese laberinto, sus objetos y su niebla, como estén ahora en la partida.
void raiseWalls(Renderer& renderer, const Session& session);

// Solo los objetos. Los que se han roto dejan sus trozos en el suelo.
void showProps(Renderer& renderer, const Session& session);

} // namespace meshmaze
