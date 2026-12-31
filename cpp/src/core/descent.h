#pragma once

#include "core/skill.h"
#include "core/throwable.h"
#include "core/weapon.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

class Session;

// El descenso: laberintos al azar, uno debajo de otro y cada vez más difíciles (createDescentLevel, en difficulty.h), con una sola vida, como
// en Spelunky. Los corazones y las armas pasan de un piso al siguiente, y entre uno y otro se elige una mejora de tres. Aquí un vigilante no
// atrapa: quita corazones, como aguantando oleadas (horde.h). Y con el último se acaba todo.

// Con lo que se llega a un piso. Va en la partida (PartyRules::kit), en las grabaciones y en el progreso.
struct Kit {
	int floor = 1;
	int hearts = 3;
	int extraHearts = 0; // los que se han ganado además de los de la dificultad
	int swiftness = 0;	 // cuántas veces se ha elegido correr más
	bool hasArmor = false;
	bool hasMask = false;
	bool hasFriend = false;
	bool knowsMazes = false; // llega con el mapa de cada piso
	bool hasCheated = false; // en algún piso: ya no cuenta para la tabla
	std::array<bool, kWeaponCount> hasWeapon = {};
	std::array<int, kWeaponCount> ammo = {};
	Weapon weapon = Weapon::Pistol; // la que lleva en la mano
	std::array<int, kThrowableCount> throwables = {};
	int points = 0;		// los de los pisos anteriores
	double seconds = 0; // y lo que ha tardado en ellos

	bool operator==(const Kit&) const = default;
	int fullHearts(Skill skill) const;
	double pace() const; // cuántas veces más deprisa se mueve

	std::string toText() const; // en una línea, solo con números
	static std::optional<Kit> fromText(const std::string& text);
};
inline constexpr int kMostExtraHearts = 3;
inline constexpr int kMostSwiftness = 3;

Kit startingKit(Skill skill);
// Lo que se lleva al siguiente quien acaba de salir de un piso.
Kit kitAfter(const Session& session);
// Los que da ese piso, aunque no lo haya acabado: por llegar a la salida, por los cristales, por los vigilantes caídos y por ir deprisa.
int pointsOfFloor(const Session& session);

// Las mejoras.
enum class Boon { Heart, Cure, Armor, Weapon, Ammo, Grenades, Swiftness, Map, Friend, Mask, Treasure };
inline constexpr int kBoonCount = 11;
struct Offer {
	Boon boon = Boon::Cure;
	Weapon weapon = Weapon::Pistol; // cuál, si es un arma

	bool operator==(const Offer&) const = default;
};
inline constexpr std::size_t kOffers = 3;
// Las tres entre las que se elige al llegar a ese piso: distintas, y que sirvan de algo. Con la misma semilla, siempre las mismas.
std::vector<Offer> listOffers(const Kit& kit, Skill skill, const std::string& seed);
void accept(const Offer& offer, Kit& kit, Skill skill);
std::string nameOffer(const Offer& offer);
std::string describeOffer(const Offer& offer, const Kit& kit);

extern const char* const kDescentTip; // el consejo con el que se empieza, en inglés

// Un descenso a medias, como se guarda en el progreso.
struct Descent {
	std::string seed;
	Skill skill = Skill::Normal;
	Kit kit;
	bool isChoosing = false; // ha acabado el piso anterior, y le falta elegir la mejora

	bool operator==(const Descent&) const = default;
};

} // namespace meshmaze
