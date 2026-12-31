#pragma once

#include "render/surface.h"

// Las texturas de las habitaciones: el papel pintado y la moqueta de un hotel, el mármol del vestíbulo, los azulejos de la cocina y de la piscina,
// el hormigón del garaje y el parqué del gimnasio. En las de pared, `v` va del suelo, 0, al techo, 1.
namespace meshmaze::surface {

SurfaceFunction makeWallpaper(Random& random);
SurfaceFunction makeCarpet(Random& random);
SurfaceFunction makePlaster(Random& random);
SurfaceFunction makeMarbleWall(Random& random);
SurfaceFunction makeMarbleFloor(Random& random);
SurfaceFunction makeCoffer(Random& random);
SurfaceFunction makeKitchenWall(Random& random);
SurfaceFunction makeKitchenFloor(Random& random);
SurfaceFunction makeOfficeCeiling(Random& random);
SurfaceFunction makePoolWall(Random& random);
SurfaceFunction makePoolFloor(Random& random);
SurfaceFunction makeGarageWall(Random& random);
SurfaceFunction makeConcrete(Random& random);
SurfaceFunction makeGymWall(Random& random);
SurfaceFunction makeParquet(Random& random);

} // namespace meshmaze::surface
