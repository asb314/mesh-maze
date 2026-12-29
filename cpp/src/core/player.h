#pragma once

#include "core/game_event.h"
#include "core/look.h"
#include "core/movement.h"
#include "core/power.h"
#include "core/throwable.h"
#include "core/vec3.h"
#include "core/water.h"
#include "core/weapon.h"

#include <array>
#include <vector>

namespace meshmaze {

// Las personas que pueden jugar juntas: las mismas que en DOOM.
inline constexpr int kMostPlayers = 4;

// De qué se calienta o se envenena el jugador.
enum class Hazard { Fire, Water, Gas };

// Picaduras de araña que aguanta el jugador: con la última, vuelve al principio. Un barril que explota a su lado le quita
// dos y, algo más lejos, uno. También los quitan los clavos, quedarse donde quema el suelo, en el agua tóxica, en el gas o sin aire bajo el agua y un jefe, dos de cada vez. En el
// inicio se cura; con un botiquín, uno.
inline constexpr int kHearts = 3;
inline constexpr int kMostHearts = kHearts + 1; // con el corazón extra; si lo pierde, no vuelve a salir

// Dónde ha caído alguien por última vez. Es solo para verlo: en la partida ya está en otro sitio.
struct Downfall {
	Vec3 body = {0, 0, 0}; // como Session::bodyAt
	double yaw = 0;
	double age = 1e6; // segundos desde entonces
	bool isAdrift = false; // sin gravedad o bajo el agua: no llega al suelo
	bool isBurst = false;  // ha reventado: con un cohete, un barril o una prensa
};

// Lo que es de cada persona que juega: dónde está, cómo se encuentra y lo que lleva encima. Lo demás de Session es del laberinto, y
// en compañía es de todos: las llaves, las puertas, los cristales, el mapa, el reloj...
struct Player {
	bool isGone = false; // se ha ido: el laberinto sigue sin ella
	bool isDown = false; // aguantando oleadas (horde.h), ha caído, y espera a la próxima
	bool isAway() const { return isGone || isDown; }

	// Dónde está. `previous` es donde estaba en el instante anterior.
	Vec3 position = {0, 0, 0};
	Vec3 previous = {0, 0, 0};
	// Una intermedia entre las dos, de 0 a 1, para dibujar sin tirones; algo más abajo si anda por un estanque.
	Vec3 positionAt(double blend) const { return previous + (position - previous) * blend - Vec3{0, kWadeDepth * (previousSink + (sink - previousSink) * blend), 0}; }
	Look look;
	int cell = 0;
	int lastCell = -1;	  // en qué celda estaba antes que en esta
	int arrival = -1;	  // la celda en la que ha aparecido, mientras no salga de ella
	double jumpAge = 1e6; // segundos desde el último teletransporte

	// Cómo se mueve.
	Walker walker;			 // solo se usa con gravedad
	Vec3 glide = {0, 0, 0};	 // hacia dónde lo lleva el vuelo guiado, y con cuánta fuerza
	bool isLost = false;	 // el vuelo guiado no encuentra por dónde ir
	double peak = kNoPlatform; // lo más alto que han estado sus pies desde que cae o salta (ver Session::land)
	double walked = 0;		 // celdas recorridas
	double stepDistance = 0; // desde el último ruido de pasos
	double sink = 0;		 // lo hundido que está en un estanque, de 0 a 1
	double previousSink = 0;
	std::vector<int> liftCalls; // desde qué planta llama a cada ascensor (ver stepLift), estando en callCell
	int callCell = -1;
	bool isCarried = false; // lo está llevando uno: la tecla de subir es para el ascensor, y no salta
	bool isOnHoist = false; // va en un montacargas: tampoco salta ni se agacha

	// Cómo se encuentra.
	int hearts = kHearts;
	double heat = 0;
	Hazard hazard = Hazard::Fire; // lo último que lo ha calentado
	double dizziness = 0; // lo que lo ha mareado el gas, de 0 a 1
	double air = 1;
	double choke = 0; // segundos que lleva sin aire desde el último corazón perdido
	std::array<double, kPowerCount> powerLeft = {};
	double truce = 0; // segundos que faltan para que otra persona pueda volver a herirla
	double hurtAge = 1e6; // segundos desde que perdió un corazón; solo para verlo
	Downfall downfall;

	// En una arena (versus.h y horde.h).
	int points = 0;
	int falls = 0;
	double mercy = 0; // lo que queda de estar a salvo tras un golpe
	int streak = 0; // los vigilantes que ha derribado seguidos, y lo que le queda para que valga el siguiente
	double streakLeft = 0;
	double shield = 0;						// segundos que le quedan a salvo, recién aparecida
	int foe = -1;							// quién la ha herido, con qué, y cuánto le queda para que su caída sea cosa suya
	ItemKind foeWeapon = ItemKind::Pistol;
	double blame = 0;

	// Lo que lleva.
	bool hasArmor = false;
	bool hasMask = false;
	bool isMaskOn = false;
	double maskShare = 0;
	bool areGogglesOn = false; // su batería es powerLeft: solo se gasta con ellas puestas
	bool hasFlashlight = true;
	bool isFlashlightOn = false;
	bool hasUsedFlashlight = false;
	std::array<int, kThrowableCount> throwables = {}; // cuántas le quedan de cada
	Throwable throwable = Throwable::Bottle;		  // la que eligió para lanzar
	std::array<bool, kWeaponCount> hasWeapon = {};
	std::array<int, kWeaponCount> ammo = {};
	Weapon weapon = Weapon::Pistol; // la última que eligió
	double reload = 0;				// segundos hasta que pueda volver a disparar
	double shotAge = 1e6;
	double drawAge = 1e6;
	bool isLeftNext = false; // con dos pistolas, si el próximo disparo es de la izquierda
	bool isAiming = false;	 // está mirando de cerca
	bool isKnifeAway = false; // ha lanzado el puñal y aún no ha usado otra arma: al recogerlo, vuelve a su mano

	// Lo que tiene delante.
	int blockingLock = -1; // una puerta cerrada, sin su llave
	int leftItem = -1;	   // algo que tiene a mano y no le hace falta
	bool isAtExit = false;

	std::vector<int> line; // las personas que lo siguen (su sitio en Session::survivors), de la primera de la fila a la última
	int rescue = -1;	   // la celda de la próxima a por la que ir

	std::vector<GameEvent> events; // lo que ha pasado y tiene que oír, ver o saber (ver Session::takeEvents)
	int newsFrom = 0;			   // de los que hablan de otra persona, de cuál habla el último
};

} // namespace meshmaze
