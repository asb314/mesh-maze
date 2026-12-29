#pragma once

#include "core/maze.h"

#include <optional>
#include <vector>

namespace meshmaze {

// Las armas. Cuál es cada una lo dice kTraits, en weapon.cpp.
enum class Weapon { Pistol, Shotgun, Axe, Plasma, Launcher, Pistols, Knife, DoubleShotgun, Rifle };
inline constexpr int kWeaponCount = 9;
const char* nameWeapon(Weapon weapon); // en el idioma del jugador

struct WeaponTraits {
	int pellets = 1;	 // lo que sale en cada disparo
	int damage = 1;		 // los puntos de vida que quita cada uno que da
	int surprise = 1;	 // y por cuánto se multiplican si coge por sorpresa (ver Guard::isUnready)
	int each = 1;		 // la munición que gasta un disparo
	double spread = 0;	 // ángulo entre uno y el siguiente, en radianes
	double sway = 0;	 // lo que se desvía cada disparo, en radianes: uno a la derecha y el siguiente a la izquierda
	double help = 0;	 // lo que perdona al apuntar: ensancha el blanco esto por cada celda de distancia
	double seconds = 0;	 // lo que tarda en poder disparar otra vez
	int noise = 0;		 // a cuántos pasos se oye; con 0, nadie lo oye
	int loaded = 0;		 // los disparos que trae al encontrarla; con 0, no gasta munición
	int box = 0;		 // y los que da para ella una caja
	double reach = 0;	 // hasta dónde llega un golpe, en celdas; con 0, es un arma de fuego
	double speed = 0;	 // las celdas por segundo a las que vuela lo que lanza (missile.h); con 0, da al instante
	bool hasScope = false; // lleva una mira telescópica: mirando por ella, no se desvía

	bool needsAmmo() const { return loaded > 0; }
};
const WeaponTraits& traitsOf(Weapon weapon);

// Lo que hay por el suelo. Una caja lleva munición para todas las armas; y los barriles no se cogen: explotan (barrel.h).
// Después, el ídolo que abre la salida (escape.h), dos poderes que duran un rato (power.h) y el plano, que enseña el mapa
// entero. Y un amigo, que espera ahí a que el jugador lo recoja (friend.h). Las botellas van de dos en dos y se lanzan, para que
// los vigilantes vayan a ver qué se ha roto (missile.h). Las fuentes tampoco se cogen: se bebe de ellas (fountain.h). Y las
// personas atrapadas, a las que hay que sacar de allí (survivor.h). Las cámaras de seguridad cuelgan del techo (security_camera.h).
// La careta se pone y se quita, para respirar en el gas (gas.h). El puñal, además de pinchar, se lanza, y se queda en el suelo donde cae.
// Las granadas y las bombas de humo también van de dos en dos (throwable.h). Las
// personas inocentes se esconden de los vigilantes, que las matan (bystander.h).
enum class ItemKind {
	Pistol, Shotgun, Ammo, Barrel, Idol, Invisibility, NightVision, Plan, Friend, Medikit, Heart, Armor, Suit, Strength,
	Axe, Plasma, Launcher, Bottles, Fountain, Survivor, Camera, Mask, Cable,
	Pistols, Knife, DoubleShotgun, Rifle, Grenades, SmokeBombs, Bystander,
};
inline constexpr int kItemKindCount = 30;
ItemKind itemOf(Weapon weapon);
std::optional<Weapon> weaponOf(ItemKind kind); // vacío si no es un arma
inline bool isWeapon(ItemKind kind) {
	return weaponOf(kind).has_value();
}
inline bool isPower(ItemKind kind) {
	return (kind >= ItemKind::Invisibility && kind <= ItemKind::Plan) || kind == ItemKind::Suit || kind == ItemKind::Strength;
}
inline bool isPerson(ItemKind kind) {
	return kind == ItemKind::Friend || kind == ItemKind::Survivor || kind == ItemKind::Bystander;
}
// Solo puede haber uno en cada nivel.
inline bool isUnique(ItemKind kind) {
	return kind == ItemKind::Idol || kind == ItemKind::Friend;
}

struct ItemPlan {
	ItemKind kind = ItemKind::Pistol;
	int cell = 0;

	bool operator==(const ItemPlan&) const = default;
};

// Algo a lo que se puede dar. Es un cilindro que va del suelo al techo de su celda: como en DOOM, no hace falta apuntar
// arriba o abajo.
struct Target {
	Vec3 position; // a media altura de la celda
	double radius = 0; // si es negativo, no se le puede dar
	bool isExact = false; // con este no se perdona la puntería: hay que apuntarle justo a él
};

struct Hit {
	Vec3 position;	// dónde ha dado
	int target = -1; // a cuál de los blancos, o -1 si a ninguno
	bool isOutside = false; // ha salido por una ventana: no ha dado en nada
	bool isMiss = false;	// hasta donde se ha mirado, no ha dado en nada
	// Las ventanas que ha cruzado: de qué celda salía y hacia dónde.
	struct Crossing {
		int cell;
		int direction;
	};
	std::vector<Crossing> windows = {};
};

// Sigue una bala desde un punto hasta lo primero con lo que choca. `walls` es el laberinto tal como está ahora: una puerta
// cerrada la para, y una ventana no. `aim` mide 1. Más allá de `range` no se mira.
Hit traceShot(const Maze& walls, bool gravity, const Vec3& from, const Vec3& aim, const std::vector<Target>& targets, double help = 0, double range = 1e6);
inline constexpr double kHitMargin = 0.02; // lo que se queda antes de una pared

} // namespace meshmaze
