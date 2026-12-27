#pragma once

#include "core/blueprint.h"
#include "core/random.h"
#include "render/shape.h"

#include <vector>

namespace meshmaze {

// Lo que hay al aire libre y no pone nadie: la valla del campo, las almenas, lo alto de los setos, la hierba y los árboles de las
// arboledas y de alrededor, y los tejados de las casas. Se añade a los objetos (prop_maker.h).
void addScenery(std::vector<float>& values, const Blueprint& plan);

// Un árbol con el pie en `base`: roble, pino, ciprés o uno seco, según `variant` (de 0 a 6). `size` es 1 para uno de celda y media.
void addTree(Shape& shape, const Vec3& base, double size, int variant, Random& random);
inline constexpr int kSlimTree = 4; // el ciprés: el único que cabe junto a una pared
inline constexpr int kDeadTree = 6; // el que no tiene hojas
void addBush(Shape& shape, const Vec3& base, int variant, Random& random);

// Dos lápidas en dos esquinas de la celda, lejos de por donde se pasa, y más bajas que los ojos. Los ejes son los del suelo.
void addTombstones(Shape& shape, int variant, Random& random);
void addHay(Shape& shape, int variant, Random& random); // pacas de paja, junto a una pared

// Los adornos de un castillo, en los ejes de su pared: x a lo largo, y hacia arriba y z lo que se separa de ella.
void addBanner(Shape& shape, int variant);
void addSuitOfArmor(Shape& shape, int variant);
void addTorch(Shape& body, Shape& flame, bool isOn);
void addChandelier(Shape& body, Shape& flame, bool isOn);

} // namespace meshmaze
