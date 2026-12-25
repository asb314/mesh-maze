#pragma once

#include "core/maze.h"

#include <vector>

namespace meshmaze {

// Las armas. Cuál es cada una lo dice kTraits, en weapon.cpp.
enum class Weapon { Pistol, Shotgun };
inline constexpr int kWeaponCount = 2;
const char* nameWeapon(Weapon weapon); // en el idioma del jugador

struct WeaponTraits {
	int pellets;	// lo que sale en cada disparo; cada uno que da quita un punto de vida
	double spread;	// ángulo entre uno y el siguiente, en radianes
	double help;	// lo que perdona al apuntar: ensancha el blanco esto por cada celda de distancia
	double seconds; // lo que tarda en poder disparar otra vez
	int noise;		// a cuántos pasos se oye
	int loaded;		// los disparos que trae al encontrarla...
	int box;		// ...y los que da para ella una caja de munición
};
const WeaponTraits& traitsOf(Weapon weapon);

// Lo que hay por el suelo. Las armas, en el orden de Weapon; una caja lleva munición para las dos; y los barriles no se
// cogen: explotan (barrel.h). Después, el ídolo que abre la salida (escape.h), dos poderes que duran un rato (power.h) y el
// plano, que enseña el mapa entero. Y un amigo, que espera ahí a que el jugador lo recoja (friend.h).
enum class ItemKind { Pistol, Shotgun, Ammo, Barrel, Idol, Invisibility, NightVision, Plan, Friend, Medikit, Heart, Armor, Suit, Strength };
inline constexpr int kItemKindCount = 14;
inline bool isWeapon(ItemKind kind) {
	return kind == ItemKind::Pistol || kind == ItemKind::Shotgun;
}
inline bool isPower(ItemKind kind) {
	return (kind >= ItemKind::Invisibility && kind <= ItemKind::Plan) || kind == ItemKind::Suit || kind == ItemKind::Strength;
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
};

struct Hit {
	Vec3 position;	// dónde ha dado
	int target = -1; // a cuál de los blancos, o -1 si a ninguno
	bool isOutside = false; // ha salido por una ventana: no ha dado en nada
	// Las ventanas que ha cruzado: de qué celda salía y hacia dónde.
	struct Crossing {
		int cell;
		int direction;
	};
	std::vector<Crossing> windows = {};
};

// Sigue una bala desde un punto hasta lo primero con lo que choca. `walls` es el laberinto tal como está ahora: una puerta
// cerrada la para, y una ventana no. `aim` mide 1.
Hit traceShot(const Maze& walls, bool gravity, const Vec3& from, const Vec3& aim, const std::vector<Target>& targets, double help = 0);

} // namespace meshmaze
