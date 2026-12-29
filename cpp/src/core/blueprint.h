#pragma once

#include "core/character.h"
#include "core/guard.h"
#include "core/level.h"
#include "core/light.h"
#include "core/maze.h"
#include "core/prop.h"
#include "core/sign.h"
#include "core/skill.h"
#include "core/soundscape.h"
#include "core/trigger.h"
#include "core/weapon.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

// Medidas que admite un plano. Con una sola planta es un laberinto en 2D.
inline constexpr int kMinSide = 2;	 // a lo ancho y al fondo
inline constexpr int kMaxSide = 24;
inline constexpr int kMaxFloors = 12;
inline constexpr int kMaxCells = 2000; // en total
// Y sus textos, en letras: los de otra persona pueden traer cualquier cosa.
inline constexpr int kLongestLevelName = 60;
inline constexpr int kLongestTip = 200;
inline constexpr int kLongestSeed = 100;

// Qué hace un vigilante mientras no ve a nadie.
enum class Patrol {
	Random, // pasea al azar cerca de su sitio
	Still,	// se queda quieto
	Route,	// recorre unos puntos, en orden, y vuelve a empezar
};

struct GuardPlan {
	int cell = 0; // su sitio: donde empieza y a donde vuelve
	Patrol patrol = Patrol::Random;
	std::vector<int> route = {}; // las celdas de la ronda, sin contar su sitio
	GuardKind kind = GuardKind::Plain;
	GuardTraits traits = {}; // en qué no es como los de su clase
	Presence presence = Presence::Always; // en qué dificultades está

	bool operator==(const GuardPlan&) const = default;
};

// Una puerta y su llave. A medio hacer puede faltar una de las dos: entonces su celda es -1.
struct LockPlan {
	int cell = -1; // la puerta tapa el paso de esta celda a su vecina en esa dirección
	int direction = East;
	int keyCell = -1;
	bool isLever = false; // en vez de una llave hay una palanca: al tirar de ella, la puerta se abre desde lejos
	bool isTimed = false; // y al rato se vuelve a cerrar (ver setTimer, en lock.h)
	bool isTarget = false; // o, en vez de tirar de ella, se le dispara: es una diana. También es una palanca, y no lleva tiempo

	bool hasDoor() const { return cell >= 0; }
	bool hasKey() const { return keyCell >= 0; }
	// ¿Está la puerta en ese lado de esa celda? Vale desde cualquiera de las dos que separa.
	bool isAt(const Maze& maze, int fromCell, int fromDirection) const;
	void removeKey(); // o la palanca
	bool operator==(const LockPlan&) const = default;
};

// Una puerta sin llave: tapa el paso de esta celda a su vecina en esa dirección, que es East, Up o South (doorAt).
struct DoorPlan {
	int cell = 0;
	int direction = East;
	bool isSecret = false; // parece una pared hasta que la empujan (secret.h); nunca en un suelo o un techo
	bool isCracked = false; // de las secretas, la que no se empuja: es una pared agrietada, y la tira una explosión (barrel.h)
	bool isAmbush = false;	// y esta se abre sola, cuando el jugador coge lo que tiene más cerca (ambush.h)

	bool operator==(const DoorPlan&) const = default;
};

// La que tapa ese paso, dicha siempre igual: se vea desde el lado que se vea.
DoorPlan doorAt(const Maze& maze, int cell, int direction, bool isSecret = false, bool isCracked = false, bool isAmbush = false);

// Una ventana en esa pared (window.h). Nunca en un suelo o un techo.
struct WindowPlan {
	int cell = 0;
	int direction = East;
	bool hasGlass = true; // si no, es solo el hueco

	bool operator==(const WindowPlan&) const = default;
};

// Como doorAt. En las paredes de fuera no hay otro lado desde el que decirla: ahí vale cualquier dirección.
WindowPlan windowAt(const Maze& maze, int cell, int direction, bool hasGlass = true);

// Un lanzaclavos (trap.h): está en esa celda y dispara en esa dirección, así que sale de la pared contraria.
struct TrapPlan {
	int cell = 0;
	int direction = East; // nunca hacia arriba o hacia abajo

	bool operator==(const TrapPlan&) const = default;
};

// Dos celdas unidas: quien entra en una sale por la otra, y al revés. A medio hacer puede faltar una: entonces es -1.
struct TeleportPlan {
	int one = -1;
	int other = -1;

	bool isWhole() const { return one >= 0 && other >= 0; }
	void remove(int cell); // el que haya en esa celda
	bool operator==(const TeleportPlan&) const = default;
};

// Una plataforma que va y viene entre dos celdas (raft.h).
struct RaftPlan {
	int cell = 0;
	int end = 0;

	bool operator==(const RaftPlan&) const = default;
};

// El agua de una celda (water.h): hasta el techo o, en un estanque, hasta la rodilla. Y puede ser tóxica.
enum class Water : std::uint8_t { None, Deep, Pond, ToxicPond, ToxicDeep }; // en el orden de sus letras, en blueprint_text.cpp
inline constexpr int kWaterCount = 5;
inline bool isDeep(Water water) { return water == Water::Deep || water == Water::ToxicDeep; }
inline bool isShallow(Water water) { return water == Water::Pond || water == Water::ToxicPond; }
inline bool isToxic(Water water) { return water == Water::ToxicPond || water == Water::ToxicDeep; }

// El gas tóxico de una celda (gas.h): de qué color es.
enum class Gas : std::uint8_t { None, Green, Yellow, Violet }; // en el orden de sus letras, en blueprint_text.cpp
inline constexpr int kGasCount = 4;

// Cómo es el techo de una celda por debajo (ceiling_shape.h). Solo es adorno.
enum class CeilingShape : std::uint8_t { Flat, Beams, Arches, Vault }; // en el orden de sus letras, en blueprint_text.cpp
inline constexpr int kCeilingShapeCount = 4;

// El plano de un nivel: todo lo que hay y dónde está, antes de empezar a jugar. De aquí sale una partida
// (Session), venga de una receta (Level), de un fichero (blueprint_text.h) o del editor (editor.h).
struct Blueprint {
	std::string name;
	std::string author; // quién lo ha hecho, o vacío si no se sabe
	std::string tip;  // consejo que sale al empezar
	std::string seed; // decide los detalles de las paredes y los paseos al azar
	bool gravity = false;
	Land land = Land::Meadow; // cómo es el campo, y el paisaje que se ve por las ventanas
	Maze layout; // con todas las puertas abiertas; lleva también el inicio y la salida
	std::vector<Material> materials; // de qué es cada celda
	std::vector<Light> lights;		 // y cuánta luz tiene
	std::vector<bool> burning;		 // en cuáles quema el suelo (fire.h)
	std::vector<bool> foggy;		 // y en cuáles hay niebla (fog.h)
	std::vector<Gas> gases;			 // y en cuáles gas tóxico, y de qué color (gas.h)
	std::vector<Water> waters;		 // y en cuáles agua, y de qué clase (water.h)
	std::vector<int> currents;		 // hacia dónde lleva ahí la corriente (la dirección), o -1 si está quieta (water.h)
	std::vector<bool> crushers;		 // y en cuáles el techo es una prensa (crusher.h)
	std::vector<bool> lows;			 // o tan bajo que hay que ir agachado (low_passage.h)
	std::vector<CeilingShape> ceilings; // y cómo es el de las demás: liso, con vigas, con arcos o una bóveda (ceiling_shape.h)
	std::vector<int> lifts;			 // de cuáles se sube en ascensor, y no por una escalera (lift.h)
	std::vector<int> hoists;		 // y en montacargas, por el hueco de la celda entera (hoist.h)
	std::vector<RaftPlan> rafts;	 // las plataformas que van y vienen (raft.h)
	int secretExit = -1;			 // la otra salida, escondida, o -1 si no la hay; en la campaña lleva a un nivel oculto (level.h)
	int flashlight = -1;			 // dónde está la linterna, o -1 si se lleva desde el principio
	std::optional<std::vector<Prop>> props; // los objetos, si se han puesto a mano (ver propsOf)
	std::vector<int> crystals;
	std::array<LockPlan, kMaxDoors> locks; // una por color, en el orden de palette.h
	std::vector<DoorPlan> doors;		   // las que no llevan llave, también las secretas
	std::vector<WindowPlan> windows;
	std::vector<TrapPlan> traps;
	std::array<TeleportPlan, kMaxTeleports> teleports; // uno por color, como las puertas (teleport.h)
	std::vector<GuardPlan> guards;
	bool hardFalls = false;		 // caer desde muy alto hace daño (ver Session::land)
	bool cleverGuards = false;	 // se avisan unos a otros y buscan al jugador si lo pierden (search.h)
	Skill skill = Skill::Normal; // la dificultad con la que se juega
	std::vector<ItemPlan> items; // lo que hay por el suelo: armas, munición, barriles que explotan, poderes...
	int escapeSeconds = 0;		 // los que hay para salir después de coger el ídolo; 0, según lo lejos que esté (escape.h)
	std::optional<std::vector<CharacterPlan>> characters; // los personajes, igual que los objetos (ver charactersOf)
	Tune music = Tune::Usual;	 // la música del nivel (soundscape.h)
	int song = 0;				 // cuál de las de su estilo, de 1 a kSongCount; 0, la que salga con la semilla
	std::vector<Tune> tunes;	 // y la de cada celda; Usual, la del nivel
	std::vector<Noise> ambiences; // el sonido que hay por todas partes en esa celda
	std::vector<SoundPlan> sounds; // y los que vienen de un sitio, uno por celda como mucho
	std::vector<SignPlan> signs;   // los carteles, uno por pared como mucho
	std::vector<TriggerPlan> triggers; // lo que pasa cuando pasa algo (trigger.h)

	// ¿Hay más de un material?
	bool hasZones() const;
	// ¿Hay algún sitio a oscuras?
	bool hasDark() const; // siempre, o cuando fallan las lámparas
	// ¿Tapa alguna puerta, con llave o sin ella, ese lado de esa celda?
	bool hasDoor(int cell, int direction) const;
	// La que no lleva llave y tapa ese lado de esa celda, o nullptr.
	const DoorPlan* findDoor(int cell, int direction) const;
	bool hasSecrets() const;
	// La ventana de ese lado de esa celda, o nullptr.
	const WindowPlan* findWindow(int cell, int direction) const;
	// El lanzaclavos que sale de la pared de ese lado de esa celda, hacia dentro o hacia la de detrás; o nullptr.
	const TrapPlan* findTrap(int cell, int direction) const;
	bool hasGuard(GuardKind kind) const;
	// ¿Son astutos los vigilantes, por el plano o por la dificultad?
	bool hasCleverGuards() const { return cleverGuards || traitsOf(skill).areClever; } // los que no son de otra manera
	bool isClever(Wits wits) const { return traitsOf(skill).areClever || wits == Wits::Clever || (wits == Wits::Usual && cleverGuards); }
	// ¿Se encuentra algún arma?
	bool hasWeapons() const;
	bool usesAmmo() const; // y alguna es de fuego
	bool hasItem(ItemKind kind) const;
	// ¿Hay algo que quite corazones? Un vigilante normal, no: al que toca lo atrapa.
	bool takesHearts() const;
	int idolCell() const; // dónde está el ídolo, o -1 si no lo hay
	std::vector<int> survivorCells() const; // y las personas atrapadas
	int bystanderCount() const;				 // las inocentes
	bool hasTeleport(int cell) const;
	bool hasLift(int cell) const;
	bool hasHoist(int cell) const;
	bool isInShaft(int cell) const; // por ahí pasa un montacargas; también la de arriba del todo
	bool hasFires() const;
	bool hasFog() const;
	bool hasGas() const;
	bool isMisty(int cell) const { return foggy[cell] || gases[cell] != Gas::None; } // con niebla o con gas, no se ve de lejos
	bool hasWater() const;
	bool hasDeepWater() const;
	bool hasFlood() const; // algún disparador hace subir el agua (flood.h)
	bool movesWater() const; // o la hace subir o bajar
	bool hasToxicWater() const;
	bool hasCurrents() const;
	bool hasCrushers() const;
	bool hasLows() const;
	bool hasTunes() const; // ¿pide otra música alguna celda?
	bool hasAmbiences() const;
	Tune tuneAt(int cell) const { return tunes[cell] == Tune::Usual ? music : tunes[cell]; }
	// ¿Hay algo en medio de esa celda? El inicio, la salida, un cristal, una llave, la linterna, un arma...
	bool isTaken(int cell) const;
	bool operator==(const Blueprint&) const = default;
};

// Sigue la receta de un nivel: genera el laberinto y reparte todo lo demás.
Blueprint createBlueprint(const Level& level);

// El plano tal como se juega con su dificultad: sin los vigilantes que no están en ella. Si no queda ninguno, como de paseo, tampoco está lo que
// solo sirve contra ellos ni, si no hay quien quite corazones, lo que los da. Lo demás es igual. Lo pide Session, y hacerlo dos veces no cambia nada.
Blueprint planToPlay(Blueprint blueprint);

// Un plano vacío de esas medidas: todo paredes, con el inicio en una esquina y la salida en la contraria.
Blueprint createEmptyBlueprint(const Cell& size);

// El laberinto tal como parece: con una pared en cada puerta secreta. Es el que cuenta para casi todo, porque nadie sabe
// que están ahí.
Maze layoutWithoutSecrets(const Blueprint& blueprint);

// ¿No hay en esa celda nada que necesite el suelo, el techo o el aire? Un cristal o una llave, que flotan en medio, no cuentan. Los
// vigilantes los mira quien lo pregunta.
bool isClear(const Blueprint& blueprint, int cell);
bool isSwept(const Blueprint& blueprint, int cell); // ¿vuelan clavos por ella?

// Los objetos del nivel: los puestos a mano o, si no, los que reparten placeProps y placeFixtures.
std::vector<Prop> propsOf(const Blueprint& blueprint);

// Las esquinas en las que ya hay algo: un objeto o, con gravedad, la escalera y la trampilla.
CornerList listTakenCorners(const Blueprint& blueprint);

// La luz que hay de verdad en cada celda. En un sitio sin luz, una lámpara encendida la da en su celda y deja en
// penumbra las de al lado, un suelo que quema da algo y por una ventana que da afuera entra la de la luna. Donde ya la había, no cambia nada.
std::vector<Light> lightsOf(const Blueprint& blueprint);

// Los personajes del nivel: los puestos a mano o, si no, unos cuantos repartidos según la semilla.
std::vector<CharacterPlan> charactersOf(const Blueprint& blueprint);

// ¿Puede haber un personaje en esa celda? Le estorba lo que va en medio (el inicio, la salida, un cristal...) y, con
// gravedad, la trampilla de bajar: se quedaría sin suelo.
bool fitsCharacter(const Blueprint& blueprint, int cell);

// El laberinto, solo con los pasos por los que se mueve un personaje: cerca de su sitio, sin cruzar puertas y, con
// gravedad, sin cambiar de planta.
Maze groundOf(const Blueprint& blueprint, const CharacterPlan& character);

// Entre qué celdas pasea un vigilante que va al azar: las cercanas a su sitio, pero no tanto al inicio.
std::vector<bool> patrolZone(const Blueprint& blueprint, const GuardPlan& guard);

// ¿Se admiten esas medidas?
bool isValidSize(const Cell& size);

} // namespace meshmaze
