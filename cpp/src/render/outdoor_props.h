#pragma once

#include "core/blueprint.h"
#include "core/random.h"
#include "render/shape.h"

#include <vector>

namespace meshmaze {

// Lo que hay al aire libre y no pone nadie: la valla del campo, las almenas, lo alto de los setos, la hierba y los árboles de las
// arboledas y de alrededor. Se añade a los objetos (prop_maker.h).
void addScenery(std::vector<float>& values, const Blueprint& plan);

// Un árbol con el pie en `base`: roble, pino o ciprés, según `variant` (de 0 a 5). `size` es 1 para uno de celda y media.
void addTree(Shape& shape, const Vec3& base, double size, int variant, Random& random);
inline constexpr int kSlimTree = 4; // el ciprés: el único que cabe junto a una pared
void addBush(Shape& shape, const Vec3& base, int variant, Random& random);

// Los adornos de un castillo, en los ejes de su pared: x a lo largo, y hacia arriba y z lo que se separa de ella.
void addBanner(Shape& shape, int variant);
void addSuitOfArmor(Shape& shape, int variant);
void addTorch(Shape& body, Shape& flame, bool isOn);
void addChandelier(Shape& body, Shape& flame, bool isOn);

} // namespace meshmaze
