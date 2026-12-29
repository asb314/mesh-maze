#pragma once

#include "core/controls.h"
#include "core/look.h"
#include "core/movement.h"
#include "core/progress.h"

#include <SDL3/SDL.h>

#include <set>
#include <string>

namespace meshmaze {

// Moverse por un laberinto con el teclado y el ratón, con las teclas que haya elegido quien juega: igual en la partida que dentro de un nivel
// que se edita. `held` son las que se están pulsando, con su nombre (core/controls.h).

std::string controlOf(Uint8 mouseButton);
bool isDoing(const std::set<std::string>& held, const Controls& controls, Action action); // tiene pulsado algo que hace eso
PlayerInput readMove(const std::set<std::string>& held, const Controls& controls);
// Las flechas también giran, para quien no quiera usar el ratón; y la cruceta del mando, hacia los lados. Salvo que se hayan elegido para otra cosa.
Look readKeyTurn(const std::set<std::string>& held, const Controls& controls, double seconds);
// Lo que gira la cabeza con ese movimiento.
Look readMouseTurn(const SDL_MouseMotionEvent& motion, const Settings& settings);

} // namespace meshmaze
