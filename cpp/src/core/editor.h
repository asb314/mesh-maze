#pragma once

#include "core/block.h"
#include "core/blueprint.h"
#include "core/flood.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

enum class Tool { Passage, Hatch, Start, Exit, Crystal, Guard, Lock, Material, Prop, Light, Block, Sound, Sign, Trigger, Corner };
inline constexpr int kToolCount = 15;
inline constexpr int kNumberedToolCount = 10; // las que se eligen con un número; las demás, con una letra: B, N, T, E y C

// Con Tool::Hatch: una subida con escalera o con ascensor, los teletransportes, por parejas de un color, el suelo que quema,
// las clases de agua, en el orden de Water, las prensas, las corrientes, los pasadizos bajos, un montacargas, una plataforma que va y viene, lo alto
// de una sala, y una escalera de peldaños.
inline constexpr int kLadderWay = 0;
inline constexpr int kLiftWay = 1;
inline constexpr int kTeleportWay = 2;
inline constexpr int kFireWay = kTeleportWay + kMaxTeleports;
inline constexpr int kWaterWay = kFireWay + 1;
inline constexpr int kCrusherWay = kWaterWay + kWaterCount - 1;
inline constexpr int kCurrentWay = kCrusherWay + 1;
inline constexpr int kLowWay = kCurrentWay + 1;
inline constexpr int kHoistWay = kLowWay + 1;
inline constexpr int kRaftWay = kHoistWay + 1;
inline constexpr int kHallWay = kRaftWay + 1;
inline constexpr int kStairWay = kHallWay + 1;
inline constexpr int kRampWay = kStairWay + 1;
inline constexpr int kRaiseWay = kRampWay + 1; // un suelo elevado: un escalón, dos o tres
inline constexpr int kDropWay = kRaiseWay + kTallestRaise; // y un techo más bajo, lo mismo
inline constexpr int kWayOptionCount = kDropWay + kDeepestDrop;

// Lo que pone Tool::Light: más o menos luz, niebla, gas de un color, la linterna, o una lámpara o un aplique, encendidos, apagados o flojos.
enum class LightOption { Lit, Dim, Dark, Flickering, Fog, GreenGas, YellowGas, VioletGas, Flashlight, Lamp, LampOff, LooseLamp, Sconce, SconceOff, LooseSconce };
inline constexpr int kLightOptionCount = 15;
inline bool isGas(LightOption option) {
	return option >= LightOption::GreenGas && option <= LightOption::VioletGas;
}

// Con Tool::Lock, además de los colores: una puerta sin llave, una secreta, una pared agrietada, una emboscada, una ventana, con
// vidrio o sin él, un muro bajo o un lanzaclavos.
inline constexpr int kNoColor = kMaxDoors;
inline constexpr int kSecretColor = kMaxDoors + 1;
inline constexpr int kCrackColor = kMaxDoors + 2;
inline constexpr int kAmbushColor = kMaxDoors + 3;
inline constexpr int kGlassColor = kMaxDoors + 4;
inline constexpr int kOpeningColor = kMaxDoors + 5;
inline constexpr int kLowWallColor = kMaxDoors + 6;
inline constexpr int kTrapColor = kMaxDoors + 7;
inline constexpr int kLockOptionCount = kMaxDoors + 8;

// Lo que pone Tool::Sound: un sonido en una celda, el ambiente de una zona u otra música en ella (soundscape.h).
enum class SoundOption { Source, Ambience, Music };
inline constexpr int kReaches[] = {4, 8, 16}; // los pasos que se ofrecen

// Con Tool::Corner se tuercen las paredes (bent_wall.h): llevar una esquina con el ratón, hacer redonda una sala o poner varias en fila.
enum class CornerOption { Move, Round, Align };
inline constexpr int kCornerOptionCount = 3;

// Lo que se señala con el ratón: una celda o, cerca de su borde, uno de sus seis lados.
struct Spot {
	int cell = -1;
	int direction = -1; // -1 si es la celda misma
	Vec3 point = {0, 0, 0}; // solo con Tool::Corner: el punto exacto, en celdas

	bool operator==(const Spot&) const = default;
};

// Lo que se señala al mirar desde dentro del nivel: la pared, la puerta, el suelo o el techo que corta la mirada, visto desde su
// celda. Con `cells` a 1, el lado por el que la mirada sale de la celda en la que se está, aunque esté abierto.
Spot spotAhead(const Blueprint& plan, const Vec3& eye, const Vec3& direction, int cells = kMaxCells);

// El editor de niveles, sin ventana ni dibujo: qué hace cada herramienta, deshacer y rehacer. La pantalla
// (app/editor_screen.h) solo traduce el ratón y el teclado a estas órdenes.
class Editor {
public:
	explicit Editor(const Blueprint& blueprint) : m_blueprint(blueprint), m_saved(blueprint) {}

	const Blueprint& blueprint() const { return m_blueprint; }
	// Sube con cada cambio: así se sabe cuándo hay que rehacer lo que se calcula a partir del plano.
	int revision() const { return m_revision; }

	// Herramienta elegida y lo que pone.
	Tool tool = Tool::Passage;
	int way = kLadderWay;				  // lo que pone Tool::Hatch
	Water water() const { return way < kWaterWay || way >= kCrusherWay ? Water::None : static_cast<Water>(way - kWaterWay + 1); } // si es agua, cuál
	bool putsSecretExit = false;		  // con Tool::Exit, pone la secreta
	int lock = 0;						  // color de la puerta o la llave, kNoColor, kSecretColor...
	Material material = Material::Stone;
	CornerOption corner = CornerOption::Move;
	CeilingShape ceiling = CeilingShape::Flat; // con Tool::Material, si no es Flat, pone un techo con forma en vez de una pared
	PropKind prop = PropKind::Barrel;
	LightOption light = LightOption::Dark;
	SoundOption sound = SoundOption::Source;
	Noise noise = Noise::Wind; // de un sonido o de un ambiente
	int reach = kReaches[1];
	bool isRare = false;
	Tune tune = Tune::Silence;
	SignKind signKind = SignKind::Board;
	Cause cause = Cause::Step; // con Tool::Trigger: cuándo salta, y qué pasa
	Effect effect = Effect::Open;
	Noise ringing = Noise::Bell;
	int floodSeconds = kFloodSeconds; // lo que tarda el agua en llenar, o en dejar, cada planta
	Light nextLight = Light::Lit; // la que queda, con Effect::Light
	int triggerCell = -1; // la celda en la que salta, ya elegida, mientras se elige lo que pasa; o -1
	std::optional<ItemKind> item; // con Tool::Crystal, pone un arma o munición en vez de un cristal
	// ¿Lo que pone la herramienta va en un lado de la celda? Si no, da igual a qué lado se señale.
	bool usesSides() const;
	bool putsTeleports() const { return tool == Tool::Hatch && way >= kTeleportWay && way < kFireWay; }
	int guard() const { return m_guard; } // vigilante elegido; si es igual a los que hay, uno nuevo
	std::optional<CharacterKind> character; // con Tool::Guard, pone uno de estos en vez de un vigilante
	void selectGuard(int guard);
	void setGuardKind(GuardKind kind); // al elegido
	void setCleverGuards(bool areClever); // a todos

	// Un trazo: pulsar, arrastrar y soltar. Con `isErasing` (el botón derecho) quita en vez de poner. Todo
	// el trazo se deshace de una vez.
	void press(const Spot& spot, bool isErasing);
	void drag(const Spot& spot);
	void release();
	bool isDrawing() const { return m_isDrawing; }

	// Con Tool::Corner: la esquina más cercana a ese punto, y lo que marca el trazo, la sala que se va a redondear o la línea que las pone en fila.
	std::array<int, 2> cornerNear(const Vec3& point) const;
	std::optional<BlockArea> roundArea() const;
	std::optional<WallLine> guide() const;

	// Con Tool::Block, el ratón elige un trozo de una planta, para copiarlo o vaciarlo. Mientras se pega, el trozo copiado va con
	// el ratón, cada clic lo deja y el botón derecho termina.
	std::optional<BlockArea> selection() const; // vacío si no hay ninguno
	bool copySelection();						// false si no hay ninguno
	void wipeSelection();
	const std::optional<Blueprint>& copiedBlock() const { return m_block; }
	void setCopiedBlock(const std::optional<Blueprint>& block) { m_block = block; } // de otro nivel
	void startPasting();
	void stopPasting() { m_isPasting = false; }
	bool isPasting() const { return tool == Tool::Block && m_isPasting; }
	void turnCopy();
	void mirrorCopy();
	// Lo que ocuparía, con el centro en esa celda, y cómo quedaría el plano.
	BlockArea pasteArea(int cell) const;
	Blueprint pastedAt(int cell) const;

	// Cambios que no se hacen con el ratón.
	void setPatrol(Patrol patrol); // al vigilante elegido
	// Pasa a la siguiente opción de la herramienta: otra pared, otro objeto, más o menos luz... Con -1, a la anterior.
	void chooseNextOption(int step = 1);
	void setGravity(bool gravity);
	void setHardFalls(bool hardFalls);
	void setLand(Land land);
	void setMusic(Tune music, int song); // la de todo el nivel
	// El cartel que se escribe al pinchar ahí: el que haya o, si no, uno nuevo, sin texto. Vacío, si no cabe ninguno.
	std::optional<SignPlan> signAt(const Spot& spot) const;
	void writeSign(const SignPlan& sign); // lo pone, o cambia el que hubiera; sin texto, lo quita
	// El disparador elegido, con triggerCell y lo que se señala. Con Effect::Open, si no hay una pared que se abra sola, la pone. Devuelve por
	// qué no se puede, o vacío.
	std::string addTrigger(const Spot& spot);
	// Un mensaje que sale en esa celda: el que haya o, si no, uno nuevo, sin texto. Al escribirlo se pone, y sin texto se quita.
	TriggerPlan messageAt(int cell) const;
	void writeMessage(const TriggerPlan& message);
	// Pasa al siguiente tiempo para salir con el ídolo, de unos cuantos; el primero, 0, es el automático.
	void changeEscape();
	// Objetos puestos a mano o repartidos solos. Al pasar a mano se empieza con los que hubiera.
	void setOwnProps(bool isOwn);
	void setOwnCharacters(bool isOwn); // lo mismo con los personajes
	void setTexts(const std::string& name, const std::string& tip);
	// Lo que queda fuera se pierde; el inicio y la salida se meten dentro.
	void resize(const Cell& size);
	// Pasillos nuevos al azar, con todo lo demás en su sitio.
	void shufflePassages(const std::string& seed);
	// Vuelve a empezar con las mismas medidas.
	void clear();

	bool canUndo() const { return !m_undo.empty(); }
	bool canRedo() const { return !m_redo.empty(); }
	// Devuelven una celda de lo que ha cambiado, para enseñarla, o -1.
	int undo();
	int redo();

	bool hasChanges() const { return m_blueprint != m_saved; }
	void markSaved() { m_saved = m_blueprint; }

private:
	void begin();
	void commit();
	int swapWith(std::vector<Blueprint>& from, std::vector<Blueprint>& to);
	void apply(const Spot& spot);
	void bendTo(const Spot& spot);
	int findGuard(int cell) const;
	void applyGuard(int cell);
	int findCharacter(int cell) const;
	void applyCharacter(int cell);
	void applyWay(int cell);
	void applyCurrent(int cell);
	void applyHoist(int cell);
	void applyRaft(int cell);
	void applyStair(int cell);
	void removeStair(int cell); // y la separa de las que tenga al lado
	int findTeleport(int cell) const;
	void applyLock(const Spot& spot);
	void applyWindow(const Spot& spot);
	void applyLowWall(const Spot& spot);
	void applyTrap(const Spot& spot);
	void applyProp(const Spot& spot);
	void applyLight(const Spot& spot);
	void applySound(int cell);
	Prop chosenProp() const;
	int nextVariantOf(const Prop& other) const;
	void setPassage(int cell, int direction, bool isOpen);
	bool makeRoom(int cell);
	void removeThings(int cell);
	void removeDoor(int cell, int direction); // la que haya, con llave o sin ella

	Blueprint m_blueprint;
	Blueprint m_saved; // como está en el fichero
	Blueprint m_before; // como estaba al empezar el trazo
	// Copias enteras del plano. Son pequeñas, y así cualquier cambio se deshace igual.
	std::vector<Blueprint> m_undo;
	std::vector<Blueprint> m_redo;
	int m_revision = 0;

	bool m_isDrawing = false;
	bool m_isErasing = false;
	bool m_hasMoved = false;
	int m_heading = -1; // hacia dónde se acaba de arrastrar, o -1 al pulsar
	bool m_isMovingGuard = false; // el trazo mueve al vigilante elegido, en vez de poner algo
	bool m_isMovingDoor = false;  // mueve una puerta, y no su llave
	Spot m_spot;				  // por dónde va el trazo
	int m_guard = 0;
	int m_movingEnd = -1; // el teletransporte que mueve el trazo: 0, el primero de la pareja; 1, el segundo; -1, pone uno
	int m_movingCharacter = -1; // el personaje que mueve el trazo, o -1 si pone uno
	std::optional<SoundPlan> m_movingSound; // y el sonido sobre el que empezó

	std::optional<BlockArea> m_selection;
	int m_corner = 0; // la celda por la que se empezó a elegir; también, la de la sala que se redondea
	std::array<int, 2> m_grip = {0, 0}; // la esquina que se ha cogido
	Vec3 m_lineStart = {0, 0, 0};		// o dónde empieza la línea que las pone en fila
	std::optional<Blueprint> m_block; // lo copiado
	bool m_isPasting = false;
};

} // namespace meshmaze
