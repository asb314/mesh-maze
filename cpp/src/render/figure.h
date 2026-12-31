#pragma once

#include "core/look.h"
#include "core/missile.h"
#include "core/traveler.h"
#include "core/vec3.h"

#include <array>

namespace meshmaze {

enum class FigureKind {
	Guard, Shooter, Hunter, Boss, Wraith, Flyer, Pursuer, Zombie, Explorer, Robot, Critter, Spider, Spiderling,
	Friend, // el del jugador; con `isInPain`, está disparando
	Survivor, // una persona atrapada; con `isGesturing`, encogida de miedo
	Bystander, // una inocente; con `isGesturing`, agachada
	Player, // el jugador, en un espejo
	Ghost,	// y en su mejor partida (core/ghost.h)
	Item,	// un arma, munición o un poder que nadie ha cogido; `variant` es su ItemKind (core/weapon.h)
	Barrel, // uno de los que explotan; con `isInPain`, está ardiendo. Con `variant` 1, la explosión de un cohete
	Impact, // donde ha dado una bala; con `variant` 1, sangre
	Missile, // algo que vuela (core/missile.h); `variant` es su MissileKind
	Held,	// el arma que lleva el jugador; `variant` es su Weapon
};
inline constexpr int kFigureVariants = 3; // aspectos distintos de cada criatura

// Un personaje, un vigilante o cualquier otra cosa pintada en una lámina: lo que hace falta para dibujarla.
struct Figure {
	FigureKind kind = FigureKind::Guard;
	int variant = 0;
	bool isFloating = false; // sin gravedad
	Stance stance = {};
	bool isGesturing = false; // un vigilante que acaba de ver al jugador, un explorador que señala...
	bool isInPain = false;	  // le acaban de dar
	bool isBurst = false;	  // una persona que ha muerto reventada, o un zombi rematado
	bool isLeftHand = false;  // de las dos pistolas, la que ha disparado es la izquierda
	double light = 1;		  // la que hay donde está
	double opacity = 1;		  // menos de 1, se ve a través
	double headroom = 1;	  // el hueco que tiene, desde el suelo: en un pasadizo bajo va encogida
	// Va pegada a la cara del jugador. Entonces `stance` cuenta por dónde de la pantalla anda: x e y, de -1 (abajo) a 1
	// (arriba), y `yaw`, lo inclinada que va.
	bool isOnFace = false;
	// Segundos que lleva muerta, desde que saltó la chispa, desde la explosión o desde el último disparo. Una criatura viva,
	// un barril entero y una bola de fuego que vuela, menos de 0. En un zombi que se levanta va hacia atrás.
	double age = -1;
};

// Las figuras se dibujan como en DOOM: son láminas planas que siempre dan la cara al jugador, con la criatura pintada
// desde varios lados. Según hacia dónde va ella y desde dónde se la mira, toca un dibujo u otro.
//
// Cada hoja de assets/sprites es una rejilla de esos dibujos (ver tools/make_sprites.py, que las hace). Las de las
// criaturas tienen una columna por lado (de frente, girada 45°, de lado, casi de espaldas y de espaldas) y una fila por
// paso; detrás van el gesto y, en las que se pueden matar, el dolor. Las demás son una fila de dibujos sueltos.
//
// El nombre del fichero dice qué es: `monster_`, un vigilante o una araña, y con `_death`, cómo cae; `character_`, un personaje;
// `weapon_`, un arma en la mano; y `shot_`, lo que vuela. Aparte van `barrel`, `items` (lo que se coge) e `impacts` (las chispas).
enum class Sheet {
	Serpent, Worm, Brute, Trilobite, Soldier, Explorer, Robot, Critter, Spider, Friend,
	SerpentDeath, WormDeath, BruteDeath, TrilobiteDeath, SoldierDeath, SpiderDeath,
	Items, Impacts, Barrel, Fireball, Pistol, Shotgun, Colossus, ColossusDeath, Axe, Plasma, Launcher, PlasmaBolt, Rocket,
	Wraith, WraithDeath, Bottle, Survivor, Flyer, FlyerDeath, ExplorerDeath, ExplorerBurst,
	Pistols, Knife, DoubleShotgun, ThrownKnife, Rifle, ThrownGrenade, ThrownSmokeBomb,
	Bystander, BystanderDeath, Pursuer,
	Guest, Bellhop, Cook, GuestDeath, BellhopDeath, CookDeath, GuestBurst, BellhopBurst, CookBurst,
};
inline constexpr int kSheetCount = 56;
struct SheetPlan {
	const char* file;
	int columns;
	int rows;
	int steps;	   // las filas con los pasos al andar; 0 si es una fila de dibujos sueltos
	double height; // lo que mide un dibujo, en celdas del laberinto; un arma en la mano, en medias pantallas
};
const SheetPlan& planOf(Sheet sheet);
bool isHeld(Sheet sheet); // ¿es un arma en la mano?
bool isRound(Sheet sheet); // ¿se le da volumen (render/relief.h)? A las criaturas, a las personas y a los barriles

Sheet sheetOf(const Figure& figure);

// Una lámina ya colocada.
struct Board {
	std::array<Vec3, 4> corners; // abajo a la izquierda, abajo a la derecha, arriba a la derecha y arriba a la izquierda
	int column = 0;
	int row = 0;
	bool isMirrored = false; // los otros tres lados son los mismos dibujos, en espejo
	// Lo que falta por girar el dibujo, en radianes: hay uno cada 45 grados, y el volumen (render/relief.h) pone lo que queda entre dos.
	double turn = 0;
};
// Vista desde `eye`, mirando hacia `look`. `aspect` es lo ancho que es un dibujo de su hoja respecto a lo alto.
Board placeBoard(const Figure& figure, double aspect, const Vec3& eye, const Look& look, double time);

} // namespace meshmaze
