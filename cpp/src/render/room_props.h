#pragma once

#include "core/prop.h"
#include "render/shape.h"

namespace meshmaze {

// Los muebles y las lámparas de las habitaciones: hotel, vestíbulo, cocina, piscina, garaje y gimnasio. Los que van en una pared cuentan desde ella,
// como todos los objetos (prop_maker.cpp): a lo largo, hacia arriba y hacia fuera.
void addSofa(Shape& shape, int variant);
void addCabinet(Shape& shape, int variant);
void addCurtain(Shape& shape, int variant, bool isOnWindow); // en una ventana, recogida a los lados
void addCooker(Shape& shape, int variant);
void addRack(Shape& shape, int variant);
void addRug(Shape& shape, int variant);
void addMarking(Shape& shape, int variant);
void addBarrier(Shape& shape, int variant);
// Los grandes cuentan desde el centro de su celda, y su frente mira hacia fuera de su pared.
void addCar(Shape& shape, int variant);
void addFurniture(Shape& shape, int variant);
void addMachine(Shape& shape, int variant);

// En un hotel, las lámparas son arañas, y los apliques, de latón con pantalla. `isHigh`: cuelga de una sala alta, y es mucho mayor.
void addHotelLamp(Shape& body, Shape& glass, bool isOn, bool isHigh);
void addHotelSconce(Shape& body, Shape& glass, int model, bool isOn);

} // namespace meshmaze
