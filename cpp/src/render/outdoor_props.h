#pragma once

#include "core/blueprint.h"
#include "core/random.h"
#include "render/shape.h"

#include <vector>

namespace meshmaze {

// Lo que hay al aire libre y no pone nadie: la valla del campo, las almenas, lo alto de los setos, la hierba y los árboles de las
// arboledas y de alrededor, y los tejados de las casas. Se añade a los objetos (prop_maker.h).
void addScenery(std::vector<float>& values, const Blueprint& plan);

// Un árbol con el pie en `base`, de los de prop.h, según `variant`. `size` es 1 para uno de celda y media.
void addTree(Shape& shape, const Vec3& base, double size, int variant, Random& random);
void addBush(Shape& shape, const Vec3& base, int variant, Random& random);

// Dos lápidas en dos esquinas de la celda, lejos de por donde se pasa, y más bajas que los ojos. Los ejes son los del suelo.
void addTombstones(Shape& shape, int variant, Random& random);
void addHay(Shape& shape, int variant, Random& random); // pacas de paja, junto a una pared

// Lo de cada paisaje: contra una pared, una estatua o un muñeco de nieve; en los ejes del suelo, un mástil, y en los de una pared pero mirando
// hacia fuera, la proa de un barco y el eje de un molino.
void addStatue(Shape& shape, int variant, Random& random);
void addSnowman(Shape& shape, int variant);
void addMast(Shape& shape, int variant);
void addProw(Shape& shape, int variant);
void addMillShaft(Shape& shape);

// Los adornos de un castillo, en los ejes de su pared: x a lo largo, y hacia arriba y z lo que se separa de ella.
void addBanner(Shape& shape, int variant);
void addSuitOfArmor(Shape& shape, int variant);
void addTorch(Shape& body, Shape& flame, bool isOn);
void addChandelier(Shape& body, Shape& flame, bool isOn);

} // namespace meshmaze
