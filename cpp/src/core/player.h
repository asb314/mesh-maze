#pragma once

#include "core/look.h"
#include "core/movement.h"
#include "core/power.h"
#include "core/vec3.h"
#include "core/weapon.h"

#include <array>
#include <vector>

namespace meshmaze {

// De qué se calienta o se envenena el jugador.
enum class Hazard { Fire, Water, Gas };

// Picaduras de araña que aguanta el jugador: con la última, vuelve al principio. Un barril que explota a su lado le quita
// dos y, algo más lejos, uno. También los quitan los clavos, quedarse donde quema el suelo, en el agua tóxica, en el gas o sin aire bajo el agua y un jefe, dos de cada vez. En el
// inicio se cura; con un botiquín, uno.
inline constexpr int kHearts = 3;
inline constexpr int kMostHearts = kHearts + 1; // con el corazón extra; si lo pierde, no vuelve a salir

// Lo que es de quien juega: dónde está, cómo se encuentra y lo que lleva encima. Lo demás de Session es del laberinto, y sería
// de todos si jugasen varios: las llaves, las puertas, los cristales, el mapa, el reloj...
struct Player {
	// Dónde está. `previous` es donde estaba en el instante anterior.
	Vec3 position = {0, 0, 0};
	Vec3 previous = {0, 0, 0};
	Look look;
	int cell = 0;
	int lastCell = -1;	  // en qué celda estaba antes que en esta
	int arrival = -1;	  // la celda en la que ha aparecido, mientras no salga de ella
	double jumpAge = 1e6; // segundos desde el último teletransporte

	// Cómo se mueve.
	Walker walker;			 // solo se usa con gravedad
	Vec3 glide = {0, 0, 0};	 // hacia dónde lo lleva el vuelo guiado, y con cuánta fuerza
	bool isLost = false;	 // el vuelo guiado no encuentra por dónde ir
	double walked = 0;		 // celdas recorridas
	double stepDistance = 0; // desde el último ruido de pasos
	double sink = 0;		 // lo hundido que está en un estanque, de 0 a 1
	double previousSink = 0;
	std::vector<int> liftCalls; // desde qué planta llama a cada ascensor (ver stepLift), estando en callCell
	int callCell = -1;

	// Cómo se encuentra.
	int hearts = kHearts;
	double heat = 0;
	Hazard hazard = Hazard::Fire; // lo último que lo ha calentado
	double air = 1;
	double choke = 0; // segundos que lleva sin aire desde el último corazón perdido
	std::array<double, kPowerCount> powerLeft = {};

	// Lo que lleva.
	bool hasArmor = false;
	bool hasMask = false;
	bool isMaskOn = false;
	double maskShare = 0;
	bool hasFlashlight = true;
	bool isFlashlightOn = false;
	bool hasUsedFlashlight = false;
	int bottles = 0;
	std::array<bool, kWeaponCount> hasWeapon = {};
	std::array<int, kWeaponCount> ammo = {};
	Weapon weapon = Weapon::Pistol; // la última que eligió
	double reload = 0;				// segundos hasta que pueda volver a disparar
	double shotAge = 1e6;
	double drawAge = 1e6;

	// Lo que tiene delante.
	int blockingLock = -1; // una puerta cerrada, sin su llave
	int leftItem = -1;	   // algo que tiene a mano y no le hace falta
	bool isAtClosedExit = false;
};

} // namespace meshmaze
