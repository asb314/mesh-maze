#pragma once

#include "core/barrel.h"
#include "core/blueprint.h"
#include "core/character.h"
#include "core/cheats.h"
#include "core/crusher.h"
#include "core/discovery.h"
#include "core/door.h"
#include "core/fire.h"
#include "core/friend.h"
#include "core/security_camera.h"
#include "core/survivor.h"
#include "core/guard.h"
#include "core/level.h"
#include "core/lift.h"
#include "core/lock.h"
#include "core/look.h"
#include "core/maze.h"
#include "core/missile.h"
#include "core/movement.h"
#include "core/power.h"
#include "core/secret.h"
#include "core/spiderling.h"
#include "core/teleport.h"
#include "core/trap.h"
#include "core/water.h"
#include "core/weapon.h"
#include "core/window.h"

#include <array>
#include <optional>
#include <vector>

namespace meshmaze {

// Las tres estrellas de un nivel. Son bits, para guardarlas juntas en un número.
enum Star : unsigned { StarExit = 1, StarCrystals = 2, StarTime = 4 };

// Los retos: cada uno da una medalla. Que no lo vea nadie, que nada le quite un corazón ni lo mande al principio, y no mirar el mapa
// ni pedir una pista. También son bits.
enum Medal : unsigned { MedalUnseen = 1, MedalUnhurt = 2, MedalByHeart = 4 };
inline constexpr int kMedalCount = 3;

// Cosas que acaban de pasar. La partida no sabe de sonidos: solo avisa, y la app decide qué suena.
enum class GameEvent {
	Step, Landed, CrystalTaken, ExitReached, GuardAlerted, Caught, KeyTaken, DoorOpened, DoorBlocked, FlashlightTaken, Bitten, SpiderlingLanded,
	DoorMoved, SecretFound, WallPushed, WeaponTaken, AmmoTaken, WeaponChanged, PistolFired, ShotgunFired, GunEmpty, EnemyHurt, EnemyKilled,
	GlassBroken, CrackPushed, Exploded, Blasted, BlownUp, LeverPulled, Teleported, Burned, BurnedUp, LiftMoved,
	IdolTaken, ExitBlocked, EscapeTick, TimeOut, InvisibilityTaken, NightVisionTaken, PlanTaken, PowerEnded,
	AmbushSprung, PropBroken, FireballThrown, FireballBurst, Scorched, ShotDown, FriendJoined, FriendFired,
	MedikitTaken, HeartTaken, ArmorTaken, SuitTaken, StrengthTaken, ItemLeft, ArmorBroken,
	GuardsFighting, GuardStruck, NailsStuck, Nailed, NailedDown, Mauled, BossFallen,
	AxeSwung, AxeStuck, PlasmaFired, RocketFired, Clawed,
	Splashed, Surfaced, Drowning, Drowned, Waded, Poisoned, Dissolved,
	BottlesTaken, BottleThrown, BottleBroken, Drank, DoorTick, LightsChanged, Crushed,
	SurvivorJoined, SurvivorScared, CameraSpotted, CameraAlarm,
	MaskTaken, MaskMoved, GasBreathed, Gassed, Suffocated,
};

// De qué se calienta o se envenena el jugador.
enum class Hazard { Fire, Water, Gas };

// Picaduras de araña que aguanta el jugador: con la última, vuelve al principio. Un barril que explota a su lado le quita
// dos y, algo más lejos, uno. También los quitan los clavos, quedarse donde quema el suelo, en el agua tóxica, en el gas o sin aire bajo el agua y un jefe, dos de cada vez. En el
// inicio se cura; con un botiquín, uno.
inline constexpr int kHearts = 3;
inline constexpr int kMostHearts = kHearts + 1; // con el corazón extra; si lo pierde, no vuelve a salir

struct Crystal {
	int cell = 0;
	bool taken = false;
};

// Algo que se coge del suelo: un arma, munición, el ídolo, un poder...
struct Item {
	ItemKind kind = ItemKind::Pistol;
	int cell = 0;
	Vec3 position; // en medio de su celda o, si estaba dentro de una caja, donde ha caído
	bool taken = false;
};

// Donde acaba de dar una bala: una chispa o, si ha dado a alguien, sangre. También, el polvo de una pared que cae.
struct Impact {
	Vec3 position;
	bool isBlood = false;
	double age = 0; // en segundos
};
inline constexpr double kImpactSeconds = 0.35;
inline constexpr double kFlashSeconds = 0.1; // lo que dura el fogonazo de un disparo
inline constexpr double kDrawSeconds = 0.3;	 // lo que se tarda en sacar otra arma

// Una partida en marcha: el laberinto, el jugador, los cristales, los vigilantes, las arañas, los personajes, las
// puertas y el reloj.
// Es solo lógica: no dibuja ni lee el teclado, y por eso se puede probar sin abrir una ventana.
class Session {
public:
	explicit Session(const Blueprint& blueprint);
	explicit Session(const Level& level) : Session(createBlueprint(level)) {}

	// Avanza la partida un instante. Conviene que `seconds` sea siempre el mismo (ver App::update).
	void step(const PlayerInput& input, double seconds);
	// Lo lleva ahí sin jugar: así enseña el editor un nivel por dentro.
	void placeAt(const Vec3& position, const Look& look, bool hasLight);
	void turn(double yaw, double pitch);
	// Enseña el camino a la salida unos segundos, a cambio de sumar tiempo.
	void showHint();
	void noteMap() { m_hasAsked = true; } // ha abierto el mapa
	// Tira de la palanca que haya en su celda. Si no, empuja la pared que tiene enfrente: una puerta secreta se abre.
	void push();
	// Enciende o apaga la linterna, si la tiene.
	void toggleFlashlight();
	// Se pone o se quita la careta, si la tiene.
	void toggleMask();
	// Coge la siguiente de las armas que tenga o, con -1, la anterior. Para disparar, PlayerInput::fire.
	void changeWeapon(int step = 1);
	// Coge esa, si la tiene.
	void takeOut(Weapon weapon);
	// Lanza una botella hacia donde mira, si le queda alguna.
	void throwBottle();
	// Se pueden poner y quitar a media partida.
	void setCheats(const Cheats& cheats);
	// Devuelve lo ocurrido desde la última vez que se llamó.
	std::vector<GameEvent> takeEvents();

	// El plano del que ha salido. No cambia durante la partida.
	const Blueprint& blueprint() const { return m_blueprint; }
	bool hasGravity() const { return m_blueprint.gravity; }
	// El laberinto por el que se puede ir ahora: una puerta que pide su llave es un paso que falta. Con él se buscan los
	// caminos del jugador, y por eso es el único que lleva los teletransportes.
	const Maze& maze() const { return m_maze; }
	// Contra lo que se choca y lo que tapa la vista: aquí también faltan las puertas sin llave que están cerradas, y están
	// las ventanas.
	const Maze& walls() const { return m_walls; }
	// El mismo, con todas las puertas abiertas menos las secretas que nadie ha empujado aún.
	const Maze& layout() const { return m_layout; }
	// La luz que hay ahora en cada celda, contando las lámparas.
	const std::vector<Light>& lights() const { return m_lights; }
	// Lo mismo, pero en las que parpadea dice eso: Light::Flickering.
	const std::vector<Light>& plannedLights() const { return m_plannedLights; }
	// Cómo están ahora las lámparas que fallan: Lit, Dim o Dark.
	Light flicker() const { return m_flicker; }
	const std::vector<Crystal>& crystals() const { return m_crystals; }
	const std::vector<Guard>& guards() const { return m_guards; }
	bool isSpider(std::size_t guard) const { return m_guards[guard].kind() == GuardKind::Spider; }
	// Las arañas pequeñas, cuatro por cada grande.
	const std::vector<Spiderling>& spiderlings() const { return m_spiderlings; }
	// Cuántas lleva encima el jugador. Cada una lo frena un poco.
	int clingingCount() const;
	// Lo que le queda de vida. Solo importa si hay algo que la quite.
	int hearts() const { return m_hearts; }
	bool hasHearts() const { return m_hasHearts || m_hearts > fullHearts(); }
	// Con los que empieza, según la dificultad, y los que puede llegar a tener.
	int fullHearts() const { return m_traits.hearts; }
	int mostHearts() const { return fullHearts() + 1; }
	// Lleva una armadura: el próximo golpe se lo lleva ella.
	bool hasArmor() const { return m_hasArmor; }
	// Lo que se ha calentado, de 0 a 1, por estar donde quema el suelo, o lo envenenado que está si es por el agua tóxica o el gas.
	// Al llegar a 1 pierde un corazón.
	double heat() const { return m_heat; }
	bool isBurning() const { return m_heat > 0 && m_hazard == Hazard::Fire; }
	bool isPoisoned() const { return m_heat > 0 && m_hazard == Hazard::Water; }
	bool isChoking() const { return m_heat > 0 && m_hazard == Hazard::Gas; }
	// ¿Hay gas donde está, o en una celda de al lado? Y la careta: si la tiene, si la lleva puesta y cuánto, de 0 a 1, mientras se
	// la pone o se la quita.
	bool isInGas() const { return m_blueprint.gases[m_current] != Gas::None && !isInWater(); }
	bool isByGas() const;
	bool hasMask() const { return m_hasMask; }
	bool isMaskOn() const { return m_isMaskOn; }
	double maskShare() const { return m_maskShare; }
	// ¿Está bajo el agua? Y el aire que le queda, de 0 a 1. Sin aire va perdiendo corazones.
	bool isInWater() const { return isDeep(m_blueprint.waters[m_current]); }
	bool isInCurrent() const { return m_blueprint.currents[m_current] >= 0; }
	double air() const { return m_air; }
	// ¿Anda por un estanque, con los pies en el suelo?
	bool isWading() const { return hasGravity() && m_walker.grounded && isShallow(m_blueprint.waters[m_current]) && !m_cheats.has(Cheat::Walls) && !m_cheats.has(Cheat::Flight); }
	const std::vector<Lift>& lifts() const { return m_lifts; }
	// ¿Falta por coger el ídolo? Mientras, la salida está cerrada.
	bool needsIdol() const { return m_idol >= 0 && !m_hasIdol; }
	// Lo lleva: corre la cuenta atrás.
	bool isEscaping() const { return m_hasIdol && !m_finished; }
	double escapeLeft() const { return m_escapeLeft; }
	// El jefe que queda en pie, o nullptr. Mientras, la salida también está cerrada; no para quien vuela con el truco.
	const Guard* boss() const;
	bool isExitClosed() const { return needsRescue() || needsIdol() || (boss() && !m_cheats.has(Cheat::Flight)); }
	// Las personas atrapadas, y cuántas no lo siguen aún. Mientras falte una, la salida también está cerrada.
	const std::vector<Survivor>& survivors() const { return m_survivors; }
	int missingCount() const { return static_cast<int>(m_survivors.size() - m_line.size()); }
	bool needsRescue() const { return missingCount() > 0; }
	// A dónde hay que ir: a por la persona que falte, al ídolo o a la salida.
	int goal() const { return needsRescue() ? m_rescue : needsIdol() ? m_idol : m_maze.exit; }
	// Los segundos que le quedan de un poder, o 0.
	double powerLeft(Power power) const { return m_powerLeft[static_cast<int>(power)]; }
	bool hasPower(Power power) const { return powerLeft(power) > 0; }
	const std::vector<Character>& characters() const { return m_characters; }
	// El amigo que espera en algún sitio o que ya lo acompaña, si lo hay.
	const std::optional<Friend>& companion() const { return m_friend; }
	bool hasCompanion() const { return m_friend && m_friend->isFollowing(); }
	// ¿Hay algún explorador señalándole el camino?
	bool isGuided() const;
	const std::vector<Lock>& locks() const { return m_locks; }
	// La puerta con tiempo que se va a cerrar antes, o nullptr.
	const Lock* closingLock() const;
	// Las puertas sin llave.
	const std::vector<Door>& doors() const { return m_doors; }
	const std::vector<Secret>& secrets() const { return m_secrets; }
	// Los secretos encontrados, y los que hay. Las emboscadas no cuentan: no hay que buscarlas.
	int foundSecrets() const;
	int secretCount() const;
	const std::vector<Window>& windows() const { return m_windows; }
	// Puerta cerrada que el jugador tiene delante sin su llave, o -1.
	int blockingLock() const { return m_blockingLock; }
	// La puerta de la palanca que hay en su celda, haya tirado ya de ella o no; o -1.
	int leverHere() const;
	// La puerta de la última palanca de la que ha tirado, o -1.
	int lastLever() const { return m_lastLever; }
	// Dónde está esa palanca: en una esquina de su celda, a media altura.
	const Vec3& leverPosition(int lock) const { return m_leverPositions[lock]; }
	// Segundos desde el último teletransporte: con ellos se dibuja el destello.
	double secondsSinceJump() const { return m_jumpAge; }
	bool hasFlashlight() const { return m_hasFlashlight; }
	bool isFlashlightOn() const { return m_isFlashlightOn; }
	// Está a oscuras y aún no ha encendido nunca la linterna: conviene decirle cómo.
	bool needsFlashlight() const;
	// Está a oscuras y sin linterna: los vigilantes solo lo descubren si pasan a su lado.
	bool isHidden() const;
	// Invisible, o volando con el truco: no se le ve ni en los espejos.
	bool isUnseen() const { return hasPower(Power::Invisibility) || m_cheats.has(Cheat::Flight); }
	bool isInFog() const { return m_blueprint.isMisty(m_current); }
	const std::vector<Item>& items() const { return m_items; }
	const std::vector<Barrel>& barrels() const { return m_barrels; }
	// Los jarrones, las cajas, los barriles de adorno y los espejos, que también se rompen.
	const std::vector<FragileProp>& fragileProps() const { return m_fragileProps; }
	// Los espejos y los charcos, rotos o no.
	const std::vector<Prop>& reflectors() const { return m_reflectors; }
	// Las bolas de fuego, y lo que lanza el jugador que no da al instante.
	const std::vector<Missile>& missiles() const { return m_missiles; }
	const std::vector<Trap>& traps() const { return m_traps; }
	const std::vector<Volley>& volleys() const { return m_volleys; }
	const std::vector<Crusher>& crushers() const { return m_crushers; }
	// ¿Tiene cerca y a la vista un lanzaclavos?
	bool isByTrap() const;
	bool isByCrusher() const; // y una prensa
	bool isByCamera() const;  // y una cámara de seguridad
	// Las rotas también están: siguen colgando.
	const std::vector<SecurityCamera>& cameras() const { return m_cameras; }
	int reachOf(const SecurityCamera& camera) const; // cuántas celdas tiene ahora delante, sin contar la suya
	// ¿Tiene cerca y a la vista un barril entero, y un arma? Conviene decirle lo que pasa si le da.
	bool isByBarrel() const;
	// La que lleva en la mano; vacío si aún no ha encontrado ninguna.
	std::optional<Weapon> weapon() const;
	bool hasWeapon(Weapon weapon) const { return m_hasWeapon[static_cast<int>(weapon)] || hasEndlessAmmo(); }
	int ammoOf(Weapon weapon) const { return m_ammo[static_cast<int>(weapon)]; }
	bool hasEndlessAmmo() const { return m_cheats.has(Cheat::Ammo); }
	bool isLoaded(Weapon weapon) const { return ammoOf(weapon) > 0 || hasEndlessAmmo() || !traitsOf(weapon).needsAmmo(); }
	int bottles() const { return m_bottles; }
	bool hasBottle() const { return m_bottles > 0 || hasEndlessAmmo(); }
	// Segundos desde el último disparo y desde que ha sacado el arma: con ellos se dibuja lo que hace.
	double secondsSinceShot() const { return m_shotAge; }
	double secondsSinceDraw() const { return m_drawAge; }
	// ¿Lo alumbra ahora el fogonazo de un disparo? Un hacha no lo tiene.
	bool isFlashing() const { return m_shotAge < kFlashSeconds && weapon() && traitsOf(*weapon()).reach == 0; }
	const std::vector<Impact>& impacts() const { return m_impacts; }
	// ¿Le daría a alguien si disparase ahora? El punto de mira se pone rojo.
	bool isOnTarget() const;
	// Vigilantes y arañas grandes que ha matado.
	int killCount() const;

	// Camino que enseña la pista: a la próxima llave, a su puerta o a la salida.
	std::vector<int> hintPath() const;

	// ¿Lo persigue algún vigilante?
	bool isChased() const;
	int timesCaught() const { return m_timesCaught; }
	// ¿Se ha jugado algún momento con trucos? Aunque se quiten, cuenta para toda la partida.
	bool hasCheated() const { return m_hasCheated; }
	// Con el truco del vuelo guiado: no encuentra cómo llegar a la salida.
	bool isLost() const { return m_isLost; }
	bool hasArrow() const { return m_cheats.has(Cheat::Arrow); }

	const Look& look() const { return m_look; }
	const Vec3& position() const { return m_position; }
	// Dónde tiene los ojos: su posición, algo más abajo si anda por un estanque. Es una intermedia entre la del instante anterior
	// (0) y la del actual (1), para dibujar sin tirones.
	Vec3 positionAt(double blend) const { return m_previous + (m_position - m_previous) * blend - Vec3{0, kWadeDepth * (m_previousSink + (m_sink - m_previousSink) * blend), 0}; }
	// Dónde está su cuerpo, para dibujarlo: como en Stance, a media altura de la celda cuando pisa el suelo.
	Vec3 bodyAt(double blend) const { return positionAt(blend) + Vec3{0, hasGravity() ? 0.5 - kWalkBody.below : 0, 0}; }

	int currentCell() const { return m_current; }
	bool hasVisited(int cell) const { return m_visited[cell]; }
	// Lo que ha visto del laberinto, además de lo que ha pisado: es lo que sale en el mapa.
	const Discovery& discovery() const { return m_discovery; }
	// ¿Ha pasado ya el jugador de esa celda a la vecina, o al revés?
	bool hasCrossed(int cell, int direction) const { return (m_crossed[cell] >> direction & 1) != 0; }

	double walked() const { return m_walked; } // celdas recorridas: mueve el arma al andar
	double seconds() const { return m_seconds; }
	// Por debajo de este tiempo se gana la estrella del reloj.
	double targetSeconds() const { return m_targetSeconds; }
	int takenCount() const;
	bool isHintVisible() const { return m_hintLeft > 0 || m_cheats.has(Cheat::Hint); }
	bool isFinished() const { return m_finished; }
	bool hasTakenSecretExit() const { return m_finished && m_current == m_blueprint.secretExit; }
	// Estrellas ganadas: suma de Star. Es 0 hasta que se llega a la salida. Con trucos solo
	// se gana esa: los cristales y el tiempo ya no tendrían mérito.
	unsigned stars() const;
	// Los retos de este laberinto: donde no hay vigilantes, que no lo vean no tiene mérito. Suma de Medal.
	unsigned challenges() const;
	// Los que aún no ha perdido y, al terminar, los que ha ganado. Con trucos, ninguno.
	unsigned medals() const;

private:
	void placeGuards();
	void placeThings(const CornerList& corners);
	void placeCharacters(const CornerList& corners);
	void standAtStart();
	void leaveWalls();
	void lookAtOpening();
	void walk(const PlayerInput& input, double seconds);
	bool rideLifts(const PlayerInput& input, double seconds);
	void fly(const PlayerInput& input, double seconds);
	void swim(const PlayerInput& input, double seconds);
	void crossSurface();
	void glide(double seconds);
	void enterCell(int cell);
	void visit(int cell);
	void touchTeleports();
	void touchFire(double seconds);
	void wade(double seconds);
	void stepLights(double seconds);
	void stepCrushers(double seconds);
	void crush(Crusher& crusher);
	void pushAside(int cell);
	void breathe(double seconds);
	void take(Item& item);
	bool isNeeded(ItemKind kind) const;
	void takeIdol();
	void stepEscape(double seconds);
	void stepPowers(double seconds);
	void loseHearts(int count, GameEvent reason, GameEvent lastReason);
	bool breakArmor();
	void touchThings();
	void touchLocks(double seconds);
	void openLock(Lock& lock);
	void runTimer(Lock& lock, double seconds);
	bool opensFromHere(const Lock& lock) const;
	void touchDoors(double seconds);
	bool isInDoorway(int cell, int direction) const;
	void raiseSecrets(double seconds);
	void spring(int cell);
	void stepGuards(double seconds);
	void callHunters(double seconds);
	void searchFrom(Guard& guard, int trail);
	bool canRise(const Guard& guard) const;
	void duel(std::size_t number, double seconds);
	void strike(int struck, int striker, int damage);
	void throwFireball(int thrower, const Vec3& target);
	void stepMissiles(double seconds);
	void stepTraps(double seconds);
	bool sweep(Volley& volley, double seconds);
	void stepCameras(double seconds);
	bool isSeenBy(const SecurityCamera& camera) const;
	void stepSpiderlings(double seconds);
	void sendToStart(GameEvent reason);
	bool isUntouchable() const { return m_cheats.has(Cheat::God) || m_cheats.has(Cheat::Flight); }
	bool isSafe() const { return m_current == m_maze.start || isUntouchable(); }
	void shoot();
	void launch(Weapon weapon);
	void smash(const Missile& bottle, int target);
	bool strikeWith(Weapon weapon);
	std::optional<GameEvent> hurtTarget(int target, int damage, bool isBlow);
	int damageOf(Weapon weapon) const;
	std::vector<Hit> traceWeapon(Weapon weapon) const;
	std::vector<Target> listTargets() const;
	std::vector<Target> listBreakable(const Vec3& from, const Vec3& aim) const;
	int breakGlassAlong(const Hit& hit, const Vec3& from, const Vec3& aim, double range);
	void breakGlass(int cell, int direction);
	void breakProp(FragileProp& prop);
	void breakMirrorAt(const Vec3& point);
	void stepBarrels(double seconds);
	void explode(const Vec3& position);
	void breakWall(Secret& secret);
	void openSecret(const Secret& secret);
	void makeNoise(int cell, int reach);
	int sightHere() const;
	int sightFrom(const Vec3& position) const;
	double pace() const;
	void stepCharacters(double seconds);
	void stepFriend(double seconds);
	void stepSurvivors(double seconds);
	std::vector<int> listMissing() const;
	void chooseRescue();
	Light lightHere() const { return m_lights[m_current]; }

	Blueprint m_blueprint;
	SkillTraits m_traits;
	Maze m_layout;
	Maze m_roads; // el mismo sin los pasos al agua: por donde van los vigilantes
	Maze m_maze;
	Maze m_walls;
	std::vector<Light> m_plannedLights;
	std::vector<Light> m_lights;
	Light m_flicker = Light::Lit;
	double m_age = 0; // segundos desde que empezó, también antes de que eche a andar
	std::vector<Lock> m_locks;
	std::vector<Door> m_doors;
	std::vector<Secret> m_secrets;
	std::vector<Window> m_windows;
	std::vector<Vec3> m_leverPositions; // una por puerta de color, aunque no lleve palanca
	int m_blockingLock = -1;
	int m_arrival = -1; // la celda en la que ha aparecido, mientras no salga de ella
	double m_jumpAge = 1e6;
	int m_lastLever = -1;
	double m_guideWait = 0; // lo que falta para que los exploradores vuelvan a mirar el camino
	std::vector<Lift> m_lifts;
	std::vector<int> m_liftCalls; // desde qué planta llama a cada uno (ver stepLift), estando en m_callCell
	int m_callCell = -1;
	bool m_hasHearts = false; // hay algo que los quita
	double m_heat = 0;
	Hazard m_hazard = Hazard::Fire; // lo último que lo ha calentado
	bool m_hasMask = false;
	bool m_isMaskOn = false;
	double m_maskShare = 0;
	double m_sink = 0;		   // lo hundido que está en un estanque, de 0 a 1
	double m_previousSink = 0;
	double m_air = 1;
	int m_bottles = 0;
	double m_choke = 0; // segundos que lleva sin aire desde el último corazón perdido
	double m_callWait = 0; // lo que falta para volver a avisar a los cazadores
	int m_lastCell = -1;   // en qué celda estaba el jugador antes que en esta
	int m_idol = -1; // la celda en la que está, o -1 si no lo hay
	bool m_hasIdol = false;
	double m_escapeLeft = 0;
	bool m_hadBoss = false; // había alguno en pie
	bool m_isAtClosedExit = false;
	std::array<double, kPowerCount> m_powerLeft = {};
	std::vector<Crystal> m_crystals;
	std::vector<Guard> m_guards;
	std::vector<Spiderling> m_spiderlings; // seguidas las de cada madre, en el orden de m_guards
	int m_hearts;
	bool m_hasArmor = false;
	std::vector<Character> m_characters;
	std::optional<Friend> m_friend;
	std::vector<Survivor> m_survivors;
	std::vector<int> m_line; // los que lo siguen (su sitio en m_survivors), del primero de la fila al último
	int m_rescue = -1;		 // la celda de la próxima persona a por la que ir
	int m_timesCaught = 0;
	bool m_wasSeen = false; // y esto, para los retos
	bool m_wasHurt = false;
	bool m_hasAsked = false; // el mapa o una pista
	bool m_hasFlashlight = true;
	bool m_isFlashlightOn = false;
	bool m_hasUsedFlashlight = false;

	std::vector<Item> m_items;
	int m_leftItem = -1; // cuál tiene a mano y no le hace falta
	std::vector<Barrel> m_barrels;
	std::vector<FragileProp> m_fragileProps;
	std::vector<Prop> m_reflectors;
	std::vector<Missile> m_missiles;
	std::vector<Trap> m_traps;
	std::vector<Volley> m_volleys;
	std::vector<Crusher> m_crushers;
	std::vector<SecurityCamera> m_cameras;
	std::array<bool, kWeaponCount> m_hasWeapon = {};
	std::array<int, kWeaponCount> m_ammo = {};
	Weapon m_weapon = Weapon::Pistol; // la última que eligió
	double m_reload = 0;			  // segundos hasta que pueda volver a disparar
	double m_shotAge = 1e6;
	double m_drawAge = 1e6;
	std::vector<Impact> m_impacts;

	Cheats m_cheats;
	bool m_hasCheated = false;
	std::vector<GameEvent> m_events;

	Look m_look;
	Vec3 m_position = {0, 0, 0};
	Vec3 m_previous = {0, 0, 0};
	Walker m_walker; // solo se usa con gravedad
	Vec3 m_glide = {0, 0, 0}; // hacia dónde lo lleva el vuelo guiado, y con cuánta fuerza
	bool m_isLost = false;
	double m_stepDistance = 0;
	double m_walked = 0;

	int m_current = 0;
	std::vector<bool> m_visited;
	Discovery m_discovery;
	std::vector<std::uint8_t> m_crossed; // un bit por dirección, como Maze::links

	double m_seconds = 0;
	double m_targetSeconds = 0;
	double m_hintLeft = 0;
	bool m_started = false;
	bool m_finished = false;
};

} // namespace meshmaze
