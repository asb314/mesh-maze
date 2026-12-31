#pragma once

#include "core/level.h"
#include "core/light.h"
#include "core/maze.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace meshmaze {

// Los objetos que adornan el laberinto. Como el resto de la decoración (decor.h), sirven de referencia: «he pasado
// por el cuadro del barco» se recuerda mejor que un pasillo de ladrillo. Solo cambian algo las lámparas y los
// apliques encendidos, que alumbran los sitios a oscuras (ver lightsOf, en blueprint.h).
enum class PropKind { Barrel, Crate, Plant, Vine, Vase, Shelf, Picture, Mirror, Puddle, Drain, Outlet, Tree, Bush, Banner, SuitOfArmor, Tombstone, Hay, Statue, Snowman, Mast, Prow, Sails, Bed,
	Sofa, Cabinet, Curtain, Cooker, Rack, // muebles pegados a la pared; una cortina puede ir en una ventana
	Rug, Marking,						  // por el suelo: una alfombra y las rayas de una pista o de un garaje
	Barrier,							  // en un muro bajo, en vez de él: una red, un mostrador o una fila de butacas
	Car, Furniture, Machine,			  // llenan su celda (fillsCell)
	Lamp, Sconce };
inline constexpr int kPropKindCount = 36;
inline constexpr int kLampKindCount = 2; // las lámparas, que van las últimas
const char* nameProp(PropKind kind); // en el idioma del jugador

// Lo que sobresalen de la pared, como mucho. Es menos de lo que se acercan a ella los ojos del jugador: así no hace
// falta que choque con ellos, porque nunca se mete dentro de uno.
inline constexpr double kPropDepth = 0.17;

// Los cuadros: tantos dibujos, cada uno con tantos marcos (render/prop_maker.cpp). En Prop::variant van juntos:
// dibujo + kPictureCount × marco.
inline constexpr int kPictureCount = 8;
inline constexpr int kFrameCount = 3;

// Los espejos: tantas formas, cada una con dos marcos. En Prop::variant van juntos: forma + kMirrorShapes × marco. Y el último,
// kWallMirror, ocupa la pared entera: solo lo hay donde alguien lo pone.
inline constexpr int kMirrorShapes = 3;
inline constexpr int kWallMirror = 2 * kMirrorShapes;
struct MirrorShape { // su cristal, en celdas
	double halfWidth;
	double halfHeight;
	double middle; // a qué altura está su centro
	bool isOval = false;
};
MirrorShape mirrorShapeOf(int variant);

// Las lámparas del techo y los apliques de la pared: tantos modelos, encendidos, apagados o flojos, que parpadean (loosePowerAt, en
// light.h). En Prop::variant van juntos: modelo, más kLampModels si está apagada, o el doble si está floja.
inline constexpr int kLampModels = 3;
inline constexpr double kSconceHeight = 0.7; // a qué altura van los apliques; también en shaders.h
inline constexpr double kLampDrop = 0.11;	 // lo que baja del techo una lámpara: nadie llega ahí con los ojos
inline constexpr double kSailsHeight = 0.55; // el eje de las aspas de un molino, y lo que se separan de la pared
inline constexpr double kSailsOut = 0.2;
inline constexpr double kTorchOut = 0.075;	 // en un castillo son antorchas: lo que se separa de la pared la llama

struct Prop {
	PropKind kind = PropKind::Barrel;
	int cell = 0;
	int wall = East; // la pared de la celda en la que se apoya, el techo (Up) o el suelo (Down); en cada una cabe uno
	int variant = 0; // cuál de los de su clase: de 0 a countVariants() - 1

	bool operator==(const Prop&) const = default;
};

int countVariants(PropKind kind);
// Los árboles: dos robles, dos pinos, un ciprés, otro roble en otoño, uno seco y una palmera.
inline constexpr int kSlimTree = 4; // el ciprés: el único que cabe junto a una pared
inline constexpr int kAutumnOak = 5;
inline constexpr int kDeadTree = 6;
inline constexpr int kPalm = 7;
inline constexpr int kBoulder = 8; // no es un árbol, sino una peña: lo que hay en su sitio en la Luna
inline constexpr int kTreeCount = 9;
// Los muebles: escritorio, armario, mueble bar, casillero de llaves, taquillas y botellero. Los de los cuartos son los primeros.
inline constexpr int kRoomCabinets = 3;
// Los de cocina: fogones con campana, fregadero, cámara, dos mesas de trabajo, más fogones y, para una lavandería, lavadoras.
inline constexpr int kKitchenUnits = 6;
int treeFor(Land land, int variant); // el que crece en ese paisaje en lugar del que saldría en un prado

// En las zonas de metal, y en cualquiera de una nave, los barriles son bidones, y las cajas, de chapa.
bool hasMetalCrates(Material material, Land land);

// ¿Se rompe de un tiro o con una explosión? Los jarrones y los espejos, siempre; los barriles y las cajas, solo si son de madera.
bool isFragile(PropKind kind, Material material, Land land);

// Un mueble grande llena su celda: nadie puede entrar en ella. Va en una sin ningún paso y con algún muro bajo (low_wall.h) alrededor, que deja de
// dibujarse: se ve el mueble, y es él quien no deja pasar. Prop::wall es a lo que da la espalda.
bool fillsCell(PropKind kind);
// ¿Hay algo en lugar de ese muro bajo? Un mueble grande a alguno de los lados, o algo que va en él (PropKind::Barrier).
bool replacesLowWall(const std::vector<Prop>& props, const Maze& layout, int cell, int direction);

// Las rayas del suelo (PropKind::Marking) tienen su dirección en el modelo: el que les toca al girar o reflejar su trozo de plano. `directions` dice
// hacia dónde queda cada una.
int turnMarking(int variant, const std::array<int, kDirectionCount>& directions);

bool isLamp(PropKind kind); // una lámpara o un aplique
bool isLit(const Prop& prop); // y además encendido, aunque parpadee
bool isLoose(const Prop& prop); // que parpadea
// Enciende, o apaga, las lámparas de esas celdas.
void switchLamps(std::vector<Prop>& props, const std::vector<int>& cells, bool areLit);
bool isTorch(const Prop& prop, Material building); // en un edificio de ese material (ver materialUnder): los apliques encendidos de un castillo

bool isReflective(PropKind kind); // un espejo o un charco: se dibujan con su reflejo (render/reflection.h)

// Los que se ven desde el otro lado de su pared, que tiene que dar al aire: la proa de un barco y las aspas de un molino.
bool isOutward(PropKind kind);

// Las lámparas van siempre en el techo, y las alcantarillas, los charcos, las lápidas y los mástiles, en el suelo: esa «pared». Los demás
// eligen, y es -1.
int fixedWallOf(PropKind kind);

// ¿Se puede poner ahí? Hace falta la pared y, según la clase, el suelo en el que se apoya o el techo del que cuelga. `airs` son los
// lados que dan al aire libre (listAirs, en outdoors.h): de ellos no se cuelga nada.
bool fitsHeight(const Maze& layout, const Prop& prop); // ¿cabe entre el suelo y el techo, si han subido o bajado?
bool fitsProp(const Maze& layout, const Prop& prop, const std::vector<std::uint8_t>& airs = {});

// En qué punto de su pared va, contando desde su centro (+ hacia +x o +z): sus esquinas quedan a ±0,5, si no está torcida. Cada pared tiene su esquina:
// así los objetos de una celda no se pisan.
double placeAlong(const Maze& layout, const Prop& prop);

// Uno de los que se rompen, en una partida.
struct FragileProp {
	Prop prop;
	Vec3 position; // a media altura de su celda
	bool isBroken = false;
};
// ¿Está ese punto en el cristal del espejo? Vale también si está un poco por delante, que es donde acaban los tiros.
bool isOnMirror(const Maze& layout, const Prop& mirror, const Vec3& point);
std::vector<FragileProp> listFragile(const Maze& layout, const std::vector<Prop>& props, const std::vector<Material>& cells, Land land);

// Reparte los objetos: cada material tiene los suyos, y hay más donde hacen más falta para orientarse, en los cruces
// y en los callejones sin salida. Una misma semilla los pone siempre en los mismos sitios.
std::vector<Prop> placeProps(const Maze& layout, const std::vector<Material>& cells, const std::string& seed);

// Añade a los de placeProps la instalación: lámparas, apliques, alcantarillas y desagües. Va aparte para que los
// demás objetos de cada nivel sigan donde estaban. Donde no hay luz, las lámparas están apagadas: por eso no la hay.
void placeFixtures(
	std::vector<Prop>& props,
	const Maze& layout,
	const std::vector<Material>& cells,
	const std::vector<Light>& lights,
	const std::string& seed
);

// Y los reflejos: cambia algunos cuadros por espejos y, si hay gravedad, deja charcos en el suelo, sobre todo debajo de los
// desagües. También va aparte, y detrás de los demás, por lo mismo.
void placeReflections(std::vector<Prop>& props, const Maze& layout, const std::vector<Material>& cells, bool gravity, const std::string& seed);

// Afloja algunas de las lámparas encendidas. Va detrás de todo lo demás, por lo mismo. Donde fallan todas a la vez, ninguna: no se
// distinguiría.
void loosenLamps(std::vector<Prop>& props, const std::vector<Light>& lights, const std::string& seed);

// Lo que brilla en las caras de cada panel: el resplandor de una lámpara encendida, el suelo que quema o un estanque tóxico.
enum class Glow { None, Lamp, Fire, Toxic, ToxicWall, FailingLamp }; // también en shaders.h; el agua tóxica da luz a las paredes que tiene al lado
struct PanelGlow {
	Glow low = Glow::None; // la cara que da a la celda de menor coordenada
	Glow high = Glow::None; // la otra
};
std::vector<PanelGlow> findGlows(const Maze& layout, const std::vector<Panel>& panels, const std::vector<Prop>& props, const std::vector<bool>& burning, const std::vector<bool>& toxic, const std::vector<Light>& lights);

} // namespace meshmaze
