#pragma once

#include "core/sign.h"
#include "render/shape.h"

namespace meshmaze {

// Un cartel, con rayas en vez de letras: una por palabra, tan larga como ella. Lo que pone se lee en la pantalla (drawSign, en
// game/hud.h). El origen de la forma está en el suelo, al pie de la pared. Al aire libre, sin pared detrás, va en un poste.
void addSign(Shape& shape, const SignPlan& sign, bool isOnPost);

} // namespace meshmaze
