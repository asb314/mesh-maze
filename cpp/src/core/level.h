#pragma once

#include "core/light.h"
#include "core/skill.h"

#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

// Mixed no es un material más: parte el laberinto en zonas, cada una del suyo (ver decor.h).
// El orden se guarda en el progreso: los nuevos, al final.
// Los seis últimos son habitaciones, como las de un hotel: cada una trae su pared, su suelo y su techo.
enum class Material { Plain, Brick, Stone, Metal, Wood, Tile, Mixed, Castle, Field, OpenAir, Hotel, Marble, Kitchen, Pool, Garage, Gym };
inline constexpr int kMaterialCount = 16;
// Los que se pueden pedir para un laberinto entero al azar: los demás son para pintar zonas al aire libre (outdoors.h) o habitaciones.
inline constexpr int kWallChoiceCount = static_cast<int>(Material::Castle) + 1;
// Y los que puede llevar una celda.
inline constexpr Material kCellMaterials[] = {
	Material::Plain, Material::Brick, Material::Stone, Material::Metal, Material::Wood, Material::Tile, Material::Castle,
	Material::Hotel, Material::Marble, Material::Kitchen, Material::Pool, Material::Garage, Material::Gym, Material::Field, Material::OpenAir,
};
inline bool isRoom(Material material) { return material >= Material::Hotel; }
Material facadeOf(Material material); // de qué se ve por fuera: las habitaciones, de ladrillo; lo demás, de lo mismo
const char* nameMaterial(Material material); // en el idioma del jugador

// Cómo es el campo, y el paisaje de alrededor: con él cambian la hierba, los setos y los árboles. La nieve lo cubre todo. En el
// espacio, el campo es el suelo de la Luna y, si no lo hay, no hay nada debajo: se está en órbita.
enum class Land { Meadow, Coast, Farm, Jungle, Snow, Space }; // los números son los de shaders.h
inline constexpr int kLandCount = 6;
const char* nameLand(Land land); // en el idioma del jugador

// Los que admite un laberinto al azar, contando las arañas.
inline constexpr int kMaxGuards = 3;
// Y los de un nivel dibujado, contando los que solo están en algunas dificultades: del 1 al 9 en el plano, y los que caben en el sombreador de
// paredes (kMaxRedLights).
inline constexpr int kMaxPlacedGuards = 9;
// Una por color (palette.h).
inline constexpr int kMaxDoors = 3;
// De las que no llevan llave, las que se pueden pedir. Dibujando el nivel, todas las que se quiera.
inline constexpr int kMaxPlainDoors = 12;
inline constexpr int kMaxSecrets = 5; // y de las secretas
inline constexpr int kMaxTeleports = 3; // parejas, una por color (palette.h)
// Los que se pueden pedir en un laberinto al azar. En el editor no hay tope.
inline constexpr int kMaxFires = 9;
inline constexpr int kMaxLifts = 5;
inline constexpr int kMaxHoists = 3;
inline constexpr int kMaxRafts = 3;
inline constexpr int kMaxPowers = 3;
inline constexpr int kMaxSupplies = 6;
inline constexpr int kMaxPools = 4;
inline constexpr int kMaxBottles = 4;
inline constexpr int kMaxGrenades = 4;
inline constexpr int kMaxPonds = 4;
inline constexpr int kMaxFountains = 4;
inline constexpr int kMaxFogs = 5;
inline constexpr int kMaxTraps = 5;
inline constexpr int kMaxCrushers = 5;
inline constexpr int kMaxSurvivors = 3;
inline constexpr int kMaxBystanders = 4;
inline constexpr int kMaxCameras = 4;
inline constexpr int kMaxCables = 5;
inline constexpr int kMaxGases = 4;
inline constexpr int kMaxLows = 5;
inline constexpr int kMaxBends = 2; // un poco torcidas, o mucho
inline constexpr int kMaxHeights = 2; // lo mismo, con los suelos y los techos
inline constexpr int kMostWeapons = 3; // ver Level::weapons

// Los vigilantes que van al azar no hacen la ronda tan cerca del inicio.
inline constexpr int kSafeSteps = 4;

// Las reglas y el aspecto de un laberinto. De aquí sale todo lo demás.
struct Level {
	std::string id;	  // nombre interno con el que se guarda el progreso: no cambiarlo
	std::string name; // el que ve el jugador; está en inglés y al enseñarlo pasa por tr (language.h)
	std::string tip;  // consejo que sale al empezar, igual; {up}, {map}... son teclas (ver game/gamepad.cpp)
	int size = 5;
	std::string seed = "";
	bool gravity = false;
	bool longCorridors = false;
	Material material = Material::Brick;
	int crystals = 3;
	int guards = 0; // vigilantes; con alguno, el laberinto tiene además caminos alternativos
	int doors = 0;	// puertas de color en el camino a la salida, cada una con su llave
	Lighting lighting = Lighting::Everywhere;
	int spiders = 0; // arañas grandes; con los vigilantes, no más de kMaxGuards
	int plainDoors = 0; // puertas sin llave, repartidas por todo el laberinto
	int secrets = 0;	// puertas secretas: atajos que hay que descubrir
	int weapons = 0;	// armas que se encuentran: 1, una pistola; 2, también una escopeta; 3, todas. Con ellas, munición y barriles que explotan
	bool hasWindows = true;
	int levers = 0; // cuántas de las puertas de color se abren con una palanca, y no con su llave
	int teleports = 0; // parejas de teletransportes: atajos entre dos callejones
	int fires = 0; // celdas en las que quema el suelo
	int lifts = 0; // ascensores, en lugar de escaleras; solo con gravedad
	bool hasIdol = false; // hay que coger el ídolo y salir corriendo (escape.h)
	int powers = 0;		  // los que hay por el suelo (power.h)
	int ambushes = 0;	  // vigilantes que esperan detrás de una pared (ambush.h); cuentan para kMaxGuards
	int shooters = 0;	  // cuántos de los `guards` disparan...
	int hunters = 0;	  // ...y cuántos cortan el paso (guard.h)
	int fogs = 0;		  // bancos de niebla (fog.h)
	bool hardFalls = false;	   // caer desde muy alto hace daño
	bool cleverGuards = false; // trabajan en equipo (search.h)
	bool hasFriend = false;	   // alguien espera al jugador para acompañarlo (friend.h)
	int supplies = 0;		   // botiquines, armadura... (power.h)
	int traps = 0;			   // lanzaclavos (trap.h)
	int pools = 0;			   // rincones inundados (water.h)
	int bottles = 0;		   // sitios con botellas que lanzar (missile.h)
	int ponds = 0;			   // estanques; solo con gravedad (water.h)
	int toxicPonds = 0;		   // y estanques de agua tóxica, igual
	int fountains = 0;		   // fuentes de las que beber (fountain.h)
	int timedLevers = 0;	   // cuántas de las palancas abren su puerta solo un rato (lock.h)
	int crushers = 0;		   // prensas (crusher.h)
	int currents = 0;		   // cuántos de los rincones inundados tienen corriente (water.h)
	int survivors = 0;		   // personas atrapadas, a las que hay que sacar (survivor.h)
	int cameras = 0;		   // cámaras de seguridad (security_camera.h)
	int gases = 0;			   // nubes de gas tóxico (gas.h)
	int cables = 0;			   // cables rotos (cable.h)
	int lows = 0;			   // pasadizos bajos; solo con gravedad (low_passage.h)
	int bends = 0;			   // cuánto se tuercen las paredes (bent_wall.h)
	int heights = 0;		   // y cuánto suben los suelos y bajan los techos (cell_height.h). Con gravedad
	int hoists = 0;			   // y montacargas (hoist.h)
	int rafts = 0;			   // y plataformas que van y vienen, sobre fuego o agua tóxica (raft.h)
	int flyers = 0;			   // cuántos de los `guards` vuelan (guard.h)
	int grenades = 0;		   // sitios con granadas o con bombas de humo (throwable.h)
	int bystanders = 0;		   // personas inocentes, escondidas (bystander.h)
	int targets = 0;		   // cuántas puertas se abren disparando a una diana, además de las que llevan palanca (lock.h)
	// Si está hecho a mano, su dibujo (handmade_levels.h). Entonces solo cuentan el nombre y el consejo.
	const char* drawing = nullptr;
	// Si es un nivel oculto, el `id` de aquel cuya salida secreta lleva hasta él.
	const char* hiddenBehind = nullptr;
	// Desde qué dificultad no hay forma de pasar sin que lo vean: ahí ese reto no sale (ver Medal, en session.h).
	std::optional<Skill> exposedFrom = {};
	// ¿Habla el consejo de los vigilantes? De paseo no los hay, y sale otro.
	bool isTipOnGuards = false;

	bool isHidden() const { return hiddenBehind != nullptr; }
	bool canHide(Skill skill) const { return !exposedFrom || skill < *exposedFrom; }
};

// El consejo que sale de paseo, en lugar de los que hablan de vigilantes.
extern const char* const kStrollTip;

// Los niveles del juego, en orden. Para añadir uno basta con añadir una línea en level.cpp. Los generados
// presentan lo nuevo, y los hechos a mano que van detrás le dan una vuelta. Los ocultos van al final.
const std::vector<Level>& campaignLevels();

// Qué nivel va después de ese, o -1 si no hay más. Por la salida secreta se va al oculto, y de este, al que seguía a aquel.
int levelAfter(int levelIndex, bool byTheSecretExit);

// En el juego van por niveles de diez laberintos, como los episodios de DOOM, que tenían nueve mapas. Cada elemento de
// campaignLevels es uno de esos laberintos.
inline constexpr int kMazesPerChapter = 10;
inline int chapterOf(int levelIndex) { // desde 0
	return levelIndex / kMazesPerChapter;
}

// Cómo se llama: «N3L06» es el sexto laberinto del tercer nivel. En inglés, «L3M06».
std::string numberOf(int levelIndex);

} // namespace meshmaze
