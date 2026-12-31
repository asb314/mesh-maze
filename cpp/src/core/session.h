#pragma once

#include "core/barrel.h"
#include "core/blueprint.h"
#include "core/bystander.h"
#include "core/cable.h"
#include "core/chalk.h"
#include "core/character.h"
#include "core/cheats.h"
#include "core/crusher.h"
#include "core/discovery.h"
#include "core/door.h"
#include "core/fire.h"
#include "core/friend.h"
#include "core/game_event.h"
#include "core/guard.h"
#include "core/hoist.h"
#include "core/horde.h"
#include "core/level.h"
#include "core/lift.h"
#include "core/lock.h"
#include "core/look.h"
#include "core/maze.h"
#include "core/missile.h"
#include "core/movement.h"
#include "core/outdoors.h"
#include "core/player.h"
#include "core/power.h"
#include "core/raft.h"
#include "core/random.h"
#include "core/secret.h"
#include "core/security_camera.h"
#include "core/smoke.h"
#include "core/spiderling.h"
#include "core/survivor.h"
#include "core/teleport.h"
#include "core/trap.h"
#include "core/versus.h"
#include "core/water.h"
#include "core/weapon.h"
#include "core/window.h"

#include <algorithm>
#include <array>
#include <functional>
#include <optional>
#include <span>
#include <vector>

namespace meshmaze {

// Las tres estrellas de un nivel. Son bits, para guardarlas juntas en un número.
enum Star : unsigned { StarExit = 1, StarCrystals = 2, StarTime = 4 };

// Los retos: cada uno da una medalla. Que no lo vea nadie, que nada le quite un corazón ni lo mande al principio, y no mirar el mapa
// ni pedir una pista. También son bits.
enum Medal : unsigned { MedalUnseen = 1, MedalUnhurt = 2, MedalByHeart = 4 };
inline constexpr int kMedalCount = 3;

struct Crystal {
	int cell = 0;
	bool taken = false;
};

// Algo que se coge del suelo: un arma, munición, el ídolo, un poder...
struct Item {
	ItemKind kind = ItemKind::Pistol;
	int cell = 0;
	Vec3 position; // en medio de su celda o, si estaba dentro de una caja, donde ha caído
	unsigned takenBy = 0; // quién lo ha cogido ya, un bit cada persona (ver Session::hasTaken)
	bool isLoose = false; // estaba dentro de una caja, o la ha soltado o lanzado alguien: en una arena, no vuelve a salir
	bool isSealed = false; // la guarda un coloso: hasta que caiga, no está (horde.h)
	bool isHalf = false;  // munición de un vigilante: media caja
	double returnLeft = 0; // y lo demás, sí: los segundos que faltan

	bool isThrown() const { return isLoose && kind == ItemKind::Knife; }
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
	// `players` es cuántas personas juegan a la vez. Lo normal es que jueguen juntas: la salida es para cuando han llegado todas. Todas contra
	// todas no hay salida, y se gana por puntos (versus.h). Y aguantando oleadas (horde.h), tampoco.
	explicit Session(const Blueprint& plan, int players = 1, const PartyRules& rules = {});
	explicit Session(const Level& level) : Session(createBlueprint(level)) {}

	// Avanza la partida un instante, con lo que hace cada persona. Conviene que `seconds` sea siempre el mismo (ver App::update).
	void stepAll(std::span<const PlayerInput> inputs, double seconds);
	// Lo mismo, moviendo solo a la persona a la que se mira.
	void step(const PlayerInput& input, double seconds);

	// Las personas que juegan. Todo lo que se pregunta a la partida sobre «el jugador», y las órdenes que se le dan, son de aquella a
	// la que se mira: la primera, si no se dice otra cosa. Mirar a otra no cambia nada de lo que pasa.
	int playerCount() const { return static_cast<int>(m_players.size()); }
	const Player& player(int number) const { return m_players[number]; }
	int watched() const { return m_who; }
	void watch(int number) { m_who = number; }
	// La persona a la que se mira se va a mitad de la partida: sigue sin ella. Lo que era de todos se lo queda la más cercana. La primera no
	// se puede ir: es la que ha creado la partida.
	void leave();
	const PartyRules& rules() const { return m_rules; }

	// Lo de un todos contra todos.
	bool isVersus() const { return m_rules.mode == PartyMode::Versus; }
	// Cuáles son las personas, de la que va primera a la última. Con los mismos puntos, antes la que menos ha caído; las que se han ido, al final.
	std::vector<int> standings() const;
	// ¿Van las dos primeras con los mismos puntos? Entonces, al acabarse el tiempo, se sigue.
	bool isTied() const;
	double secondsLeft() const { return std::max(0.0, 60.0 * m_rules.minutes - m_seconds); }
	bool isSuddenDeath() const { return isVersus() && m_rules.minutes > 0 && secondsLeft() <= 0 && !m_finished; }
	const std::vector<Fall>& falls() const { return m_falls; } // las últimas

	// Lo de aguantar oleadas (horde.h).
	bool isHorde() const { return m_rules.mode == PartyMode::Horde; }
	int wave() const { return m_wave; }				// por cuál va; 0, antes de la primera
	double breakLeft() const { return m_breakLeft; } // segundos hasta la próxima, si no hay ninguna en marcha
	int enemiesLeft() const;						// de esta oleada: los que están y los que faltan por salir
	bool hasHeldOut() const { return m_hasHeldOut; } // ha acabado, y ha aguantado todas
	std::optional<ItemKind> released() const { return m_released; } // el arma que ha dejado libre el último coloso
	bool isDown() const { return me().isDown; }
	// ¿Se ve aún a ese vigilante? Los que caen desaparecen al cabo de un rato.
	bool isInSight(const Guard& guard) const { return !guard.isAway() && (!isHorde() || guard.isAlive() || guard.secondsDead() < kHordeCorpseSeconds); }
	bool isInSight(const Spiderling& spiderling) const { return !spiderling.isAway() && (!isHorde() || spiderling.isAlive() || spiderling.secondsDead() < kHordeCorpseSeconds); }
	// De una manera o de la otra: ni inicio, ni salida, ni camino que buscar. El laberinto se conoce desde el principio, y lo que se coge vuelve.
	bool isArena() const { return isVersus() || isHorde(); }

	// Lo de un descenso (descent.h): un laberinto como los demás, pero con lo que se trae del anterior y sin volver a empezar.
	bool isDescent() const { return m_rules.kit.has_value(); }
	bool hasLost() const { return m_hasLost; } // ha acabado con una caída, y no en la salida

	// ¿Está en la salida, esperando a que lleguen los demás? Ahí no le pasa nada.
	bool isWaiting() const { return playerCount() > 1 && me().isAtExit && !isExitClosed(); }

	// Para enseñarlo en el editor: salen ya los vigilantes que esperan a un disparador.
	void gatherGuards();
	// Lo lleva ahí sin jugar: así enseña el editor un nivel por dentro.
	void placeAt(const Vec3& position, const Look& look, bool hasLight);
	void turn(double yaw, double pitch);
	// Enseña el camino a la salida unos segundos, a cambio de sumar tiempo.
	void showHint();
	void noteMap() { m_hasAsked = true; } // ha abierto el mapa
	// Tira de la palanca que haya en su celda. Si no, empuja la pared que tiene enfrente: una puerta secreta se abre.
	void push();
	// Hace una marca con la tiza en la pared que mira o, si ya hay una ahí, la cambia. No cuenta como un movimiento.
	void markWall();
	const std::vector<ChalkMark>& chalk() const { return m_chalk; }
	// Enciende o apaga la linterna, si la tiene.
	void toggleFlashlight();
	// Se pone o se quita la careta, si la tiene.
	void toggleMask();
	void toggleGoggles();
	// Coge la siguiente de las armas que tenga o, con -1, la anterior. Para disparar, PlayerInput::fire.
	void changeWeapon(int step = 1);
	// Coge esa, si la tiene.
	void takeOut(Weapon weapon);
	// La de cada tecla, de 0 a 4. Las tres primeras valen para dos, como en DOOM: con la primera ya en la mano, o si no la tiene, la segunda.
	Weapon weaponOfKey(int key) const;
	// Lanza hacia donde mira el puñal, si es lo que tiene en la mano; si no, lo que haya elegido de lo que lleva para eso.
	void throwHeld();
	void throwThing();
	// Elige lo siguiente de lo que lleva para lanzar o, con -1, lo anterior.
	void pickThrowable(int step);
	// Se pueden poner y quitar a media partida.
	void setCheats(const Cheats& cheats);
	// Devuelve lo ocurrido desde la última vez que se llamó, lo que le toca a la persona a la que se mira. Lo de las demás se olvida.
	std::vector<GameEvent> takeEvents();

	// El plano del que ha salido. No cambia durante la partida.
	const Blueprint& blueprint() const { return m_blueprint; }
	// Y ese mismo plano como está ahora: si ha subido o ha bajado el agua (flood.h), con la que hay y sin lo que ha apagado; y con las luces y las
	// lámparas como las hayan dejado los disparadores. Lo demás es igual.
	const Blueprint& now() const { return m_now; }
	double waterRise(int cell) const { return m_rises[cell]; } // hasta dónde llega en esa celda la que sube o baja, de 0 a 1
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
	double age() const { return m_age; } // segundos desde que empezó; con ellos van las lámparas que fallan
	const std::vector<int>& looseLamps() const { return m_looseLamps; } // las celdas en las que hay una lámpara floja
	const std::vector<Crystal>& crystals() const { return m_crystals; }
	const std::vector<Guard>& guards() const { return m_guards; }
	bool isSpider(std::size_t guard) const { return m_guards[guard].kind() == GuardKind::Spider; }
	// Por dónde anda un vigilante de esa clase: por un pasadizo bajo solo caben las arañas, y por el hueco de un montacargas, los voladores.
	const Maze& roadsOf(GuardKind kind) const { return kind == GuardKind::Spider ? m_tunnels : kind == GuardKind::Flyer ? m_skies : m_roads; }
	const Maze& roadsOf(const Guard& guard) const { return roadsOf(guard.kind()); }
	// Las arañas pequeñas, cuatro por cada grande.
	const std::vector<Spiderling>& spiderlings() const { return m_spiderlings; }
	// Cuántas lleva encima el jugador. Cada una lo frena un poco.
	int clingingCount() const;
	// Lo que le queda de vida. Solo importa si hay algo que la quite.
	int hearts() const { return me().hearts; }
	bool hasHearts() const { return m_hasHearts || me().hearts > fullHearts(); }
	// Con los que empieza, según la dificultad, y los que puede llegar a tener.
	int fullHearts() const { return isArena() ? kArenaHearts : isDescent() ? m_rules.kit->fullHearts(m_blueprint.skill) : m_traits.hearts; }
	int mostHearts() const { return fullHearts() + 1; }
	bool isBadlyWounded() const { return hasHearts() && me().hearts == 1 && fullHearts() > 1 && !me().isAway(); } // el próximo golpe es el último
	// Lleva una armadura: el próximo golpe se lo lleva ella.
	bool hasArmor() const { return me().hasArmor; }
	// Lo que se ha calentado, de 0 a 1, por estar donde quema el suelo, o lo envenenado que está si es por el agua tóxica o el gas.
	// Al llegar a 1 pierde un corazón.
	double heat() const { return me().heat; }
	bool isBurning() const { return me().heat > 0 && me().hazard == Hazard::Fire; }
	bool isPoisoned() const { return me().heat > 0 && me().hazard == Hazard::Water; }
	bool isChoking() const { return me().heat > 0 && me().hazard == Hazard::Gas; }
	double dizziness() const { return me().dizziness; } // lo que lo ha mareado el gas, de 0 a 1 (gas.h)
	// ¿Hay gas donde está, o en una celda de al lado? Y la careta: si la tiene, si la lleva puesta y cuánto, de 0 a 1, mientras se
	// la pone o se la quita.
	bool isInGas() const { return m_now.gases[me().cell] != Gas::None && !isInWater(); }
	bool isByGas() const;
	bool hasMask() const { return me().hasMask; }
	bool isMaskOn() const { return me().isMaskOn; }
	bool seesInDark() const { return hasPower(Power::NightVision) && me().areGogglesOn; } // lleva puestas las gafas, y les queda batería
	bool isAiming() const { return me().isAiming; }
	double swayOf(Weapon weapon) const; // lo que se desvía ahora mismo
	double maskShare() const { return me().maskShare; }
	// ¿Está bajo el agua? Y el aire que le queda, de 0 a 1. Sin aire va perdiendo corazones.
	bool isInWater() const { return isDeep(m_now.waters[me().cell]); }
	bool isInCurrent() const { return m_now.currents[me().cell] >= 0; }
	double air() const { return me().air; }
	// ¿Anda por un estanque, con los pies en el suelo?
	bool isWading() const { return hasGravity() && me().walker.grounded && isShallow(m_now.waters[me().cell]) && !m_cheats.has(Cheat::Walls) && !m_cheats.has(Cheat::Flight) && !isOnRaft(); }
	const std::vector<Lift>& lifts() const { return m_lifts; }
	const std::vector<Hoist>& hoists() const { return m_hoists; }
	// El montacargas que puede llamar desde donde está: junto a su hueco, si está en otra planta y sin nadie. O -1.
	int hoistHere() const;
	bool isOnHoist() const { return me().isOnHoist; }
	bool isUnderHoist() const; // está debajo de uno que espera para bajar
	const std::vector<Raft>& rafts() const { return m_rafts; }
	bool isOnRaft() const; // va en una plataforma de las que van y vienen, o ha saltado encima de ella
	bool isByRaft() const; // o tiene al lado una celda por la que pasa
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
	int missingCount() const { return static_cast<int>(std::count_if(m_survivors.begin(), m_survivors.end(), [](const Survivor& survivor) { return !survivor.isFollowing(); })); }
	bool needsRescue() const { return missingCount() > 0; }
	// Las personas inocentes, y cuántas siguen vivas.
	const std::vector<Bystander>& bystanders() const { return m_bystanders; }
	int safeCount() const { return static_cast<int>(std::count_if(m_bystanders.begin(), m_bystanders.end(), [](const Bystander& person) { return person.isAlive(); })); }
	bool isByBystander() const; // tiene cerca a una, escondida
	// A dónde hay que ir: a por la persona que falte, al ídolo o a la salida.
	int goal() const { return needsRescue() ? me().rescue : needsIdol() ? m_idol : m_maze.exit; }
	// Los segundos que le quedan de un poder, o 0.
	double powerLeft(Power power) const { return me().powerLeft[static_cast<int>(power)]; }
	bool hasPower(Power power) const { return powerLeft(power) > 0; }
	const std::vector<Character>& characters() const { return m_characters; }
	// El amigo que espera en algún sitio o que ya lo acompaña, si lo hay.
	const std::optional<Friend>& companion() const { return m_friend; }
	bool hasCompanion() const { return m_friend && m_friend->isFollowing() && m_friendLeader == m_who; }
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
	const std::vector<Trigger>& triggers() const { return m_triggers; }
	const std::vector<Shutter>& shutters() const { return m_shutters; }
	// El mensaje que se está leyendo, o nullptr. Lo leen todas las personas.
	const Trigger* message() const;
	bool isOutdoors(int cell) const { return m_spaces[cell] == Space::Open; } // al aire libre (outdoors.h)
	// Puerta cerrada que el jugador tiene delante sin su llave, o -1.
	int blockingLock() const { return me().blockingLock; }
	// La puerta de la palanca que hay en su celda, haya tirado ya de ella o no; o -1.
	int leverHere() const;
	// La puerta de la diana que tiene enfrente, si aún no le ha dado, o -1.
	int targetAhead() const;
	bool hasShotAt(int target) const; // ¿le daría desde donde está, o se interpone el marco de una ventana?
	// Con qué darle: lo que lleva, y lo que queda por el suelo. Sin dianas, nada.
	Arms listArms() const;
	// La puerta de la última palanca de la que ha tirado, o -1.
	int lastLever() const { return m_lastLever; }
	// Dónde está esa palanca: en una esquina de su celda, a media altura. Una diana, en el medio.
	const Vec3& leverPosition(int lock) const { return m_leverPositions[lock]; }
	// Segundos desde el último teletransporte: con ellos se dibuja el destello.
	double secondsSinceJump() const { return me().jumpAge; }
	bool hasFlashlight() const { return me().hasFlashlight; }
	bool isFlashlightOn() const { return me().isFlashlightOn; }
	// Está a oscuras y aún no ha encendido nunca la linterna: conviene decirle cómo.
	bool needsFlashlight() const;
	// Está a oscuras y sin linterna: casi todos los vigilantes solo lo descubren si pasan a su lado.
	bool isHidden() const;
	bool isNightWatched() const; // queda alguno que ve a oscuras: contra él, esconderse así no vale
	// Las celdas que alumbra ese vigilante con su linterna, empezando por la suya. Vacío si no lleva, o si por ahí no hay nada a oscuras.
	std::vector<int> listBeam(const Guard& guard) const;
	// Y las que alumbra desde esa celda, en esa dirección, cualquier linterna.
	std::vector<int> listBeam(int cell, int direction) const;
	// Invisible, o volando con el truco: no se le ve ni en los espejos.
	bool isUnseen() const { return hasPower(Power::Invisibility) || m_cheats.has(Cheat::Flight); }
	bool isInFog() const { return m_now.isMisty(me().cell); }
	// El humo de las bombas (smoke.h): lo espeso que está en cada celda, de 0 a 1. Vacío, si no hay.
	const std::vector<double>& smoke() const { return m_smoke; }
	bool isInSmoke() const { return !m_smoke.empty() && m_smoke[me().cell] >= kOpaqueSmoke; }
	const std::vector<Item>& items() const { return m_items; }
	// ¿Lo ha cogido ya? Casi todo hay para cada persona: lo que coge una, las demás lo siguen teniendo en su sitio.
	bool hasTaken(const Item& item) const { return item.isSealed || (item.takenBy >> m_who & 1) != 0; }
	const std::vector<Barrel>& barrels() const { return m_barrels; }
	// Los jarrones, las cajas, los barriles de adorno y los espejos, que también se rompen.
	const std::vector<FragileProp>& fragileProps() const { return m_fragileProps; }
	// Los espejos y los charcos, rotos o no.
	const std::vector<Prop>& reflectors() const { return m_reflectors; }
	const std::vector<Prop>& windmills() const { return m_windmills; } // las aspas, que giran
	const std::vector<Prop>& torches() const { return m_torches; } // las encendidas
	// Las bolas de fuego, y lo que lanza el jugador que no da al instante.
	const std::vector<Missile>& missiles() const { return m_missiles; }
	const std::vector<Trap>& traps() const { return m_traps; }
	const std::vector<Volley>& volleys() const { return m_volleys; }
	const std::vector<Crusher>& crushers() const { return m_crushers; }
	// ¿Tiene cerca y a la vista un lanzaclavos?
	bool isByTrap() const;
	bool isByCrusher() const; // y una prensa
	bool isByLow() const;	  // ¿Tiene al lado un pasadizo bajo, u otro sitio por el que haya que agacharse?
	bool canCrouch() const;	  // ¿Y sirve ahora para agacharse la tecla de bajar? Nadando, volando, en una escalera o en un ascensor, baja
	bool isByPlatform() const; // ¿Y una tarima, a la que hay que saltar?
	bool isByCamera() const;  // y una cámara de seguridad
	// Las rotas también están: siguen colgando.
	const std::vector<SecurityCamera>& cameras() const { return m_cameras; }
	const std::vector<Cable>& cables() const { return m_cables; }
	bool isByCable() const; // tiene cerca y a la vista un cable roto
	int reachOf(const SecurityCamera& camera) const; // cuántas celdas tiene ahora delante, sin contar la suya
	// ¿Tiene cerca y a la vista un barril entero, y un arma? Conviene decirle lo que pasa si le da.
	bool isByBarrel() const;
	// La que lleva en la mano; vacío si aún no ha encontrado ninguna.
	std::optional<Weapon> weapon() const;
	bool hasWeapon(Weapon weapon) const { return me().hasWeapon[static_cast<int>(weapon)] || hasEndlessAmmo(); }
	int ammoOf(Weapon weapon) const { return me().ammo[static_cast<int>(weapon)]; }
	bool hasEndlessAmmo() const { return m_cheats.has(Cheat::Ammo); }
	bool isLoaded(Weapon weapon) const { return ammoOf(weapon) >= traitsOf(weapon).each || hasEndlessAmmo() || !traitsOf(weapon).needsAmmo(); }
	int countOf(Throwable kind) const { return me().throwables[static_cast<int>(kind)]; }
	bool hasThrowable(Throwable kind) const { return countOf(kind) > 0 || hasEndlessAmmo(); }
	// Lo que lanzaría ahora. Vacío si no lleva nada; el puñal va aparte.
	std::optional<Throwable> throwable() const;
	// Segundos desde el último disparo y desde que ha sacado el arma: con ellos se dibuja lo que hace.
	double secondsSinceShot() const { return me().shotAge; }
	double secondsSinceDraw() const { return me().drawAge; }
	// ¿Lo alumbra ahora el fogonazo de un disparo? Un hacha no lo tiene.
	bool isFlashing() const { return me().shotAge < kFlashSeconds && weapon() && traitsOf(*weapon()).reach == 0; }
	const std::vector<Impact>& impacts() const { return m_impacts; }
	// ¿Le daría a alguien si disparase ahora? El punto de mira se pone rojo.
	bool isOnTarget() const;
	// Vigilantes y arañas grandes que ha matado.
	int killCount() const;

	// Camino que enseña la pista: a la próxima llave, a su puerta o a la salida.
	std::vector<int> hintPath() const;
	// Y el de quien ya se lo sabe todo, desde el inicio (ver findWayOut). Vacío si no se puede salir.
	std::vector<int> wayOut() const;
	// Lo que hay que abrir para pasar: las puertas de color y las paredes de los disparadores, que son como puertas con palanca.
	std::vector<Lock> barriers() const;

	// Volver al inicio por gusto, si se ha quedado atascado. Es como caer, pero sin caída; y el reloj se adelanta, para que no sirva de atajo.
	// Solo para quien juega sin compañía: ahí serviría para escapar de los disparos de los demás, porque en el inicio nadie puede herirlo.
	bool canReturn() const;
	double returnPenalty() const; // segundos
	void returnToStart();

	// ¿Lo persigue algún vigilante?
	bool isChased() const;
	int timesCaught() const { return m_timesCaught; }
	// ¿Se ha jugado algún momento con trucos? Aunque se quiten, cuenta para toda la partida.
	bool hasCheated() const { return m_hasCheated; }
	// Con el truco del vuelo guiado: no encuentra cómo llegar a la salida.
	bool isLost() const { return me().isLost; }
	bool hasArrow() const { return m_cheats.has(Cheat::Arrow); }

	const Look& look() const { return me().look; }
	const Vec3& position() const { return me().position; }
	const Walker& walker() const { return me().walker; }
	bool isCrouched() const { return hasGravity() && me().walker.crouch > 0.5; }
	// Dónde tiene los ojos (ver Player::positionAt).
	Vec3 positionAt(double blend) const { return me().positionAt(blend); }
	// Dónde está su cuerpo, para dibujarlo: como en Stance, a media altura de la celda cuando pisa el suelo.
	Vec3 bodyAt(double blend) const { return bodyAt(m_who, blend); }
	Vec3 bodyAt(int number, double blend) const { return m_players[number].positionAt(blend) + Vec3{0, hasGravity() ? 0.5 - m_players[number].walker.body().below : 0, 0}; }

	int currentCell() const { return me().cell; }
	bool hasVisited(int cell) const { return m_visited[cell]; }
	// Lo que ha visto del laberinto, además de lo que ha pisado: es lo que sale en el mapa.
	const Discovery& discovery() const { return m_discovery; }
	// ¿Ha pasado ya el jugador de esa celda a la vecina, o al revés?
	bool hasCrossed(int cell, int direction) const { return (m_crossed[cell] >> direction & 1) != 0; }

	double walked() const { return me().walked; } // celdas recorridas: mueve el arma al andar
	double seconds() const { return m_seconds; }
	// Por debajo de este tiempo se gana la estrella del reloj.
	double targetSeconds() const { return m_targetSeconds; }
	int takenCount() const;
	bool isHintVisible() const { return m_hintLeft > 0 || m_cheats.has(Cheat::Hint); }
	bool isFinished() const { return m_finished; }
	bool hasTakenSecretExit() const { return m_finished && me().cell == m_blueprint.secretExit; }
	// Estrellas ganadas: suma de Star. Es 0 hasta que se llega a la salida. Con trucos solo
	// se gana esa: los cristales y el tiempo ya no tendrían mérito.
	unsigned stars() const;
	// Los retos de este laberinto: donde no hay vigilantes, que no lo vean no tiene mérito. Suma de Medal.
	unsigned challenges() const;
	// Los que aún no ha perdido y, al terminar, los que ha ganado. Con trucos, ninguno.
	unsigned medals() const;

private:
	Player& me() { return m_players[m_who]; }
	const Player& me() const { return m_players[m_who]; }
	// Hace eso con cada persona, como si fuera a la que se mira.
	void forEach(const std::function<void()>& act);
	int findPlayer(const std::function<bool()>& test);
	int nearestTo(const Vec3& point) const;
	// Avisa de algo a la persona a la que se mira, también a las que estén cerca de ella, o a todas.
	void tell(GameEvent event) { me().events.push_back(event); }
	void tellNear(GameEvent event);
	void tellAll(GameEvent event);
	void tellOthers(GameEvent event); // a las demás, de ella

	void placeGuards();
	void placeThings(const CornerList& corners);
	void placeCharacters(const CornerList& corners);
	Player newcomer() const;
	void standAt(int cell);
	void standAtStart();
	int chooseSpot(const Maze& maze, int placed, double leastPart, int except = -1);
	void appear(int placed);
	void fall(GameEvent reason);
	void blame(int culprit, ItemKind weapon);
	void stepArena(double seconds);
	int presentCount() const;
	void stepVersus();
	void leaveWalls();
	void lookAtOpening();
	void move(const PlayerInput& input, double seconds);
	bool isWalking() const;
	double platformUnder() const;
	void walk(const PlayerInput& input, double seconds);
	void land(double drop);
	void stepLifts(std::span<const PlayerInput> inputs, double seconds);
	void stepHoists(std::span<const PlayerInput> inputs, double seconds);
	void blockShaft(const Hoist& hoist);
	void stepRafts();
	void fly(const PlayerInput& input, double seconds);
	void swim(const PlayerInput& input, double seconds);
	void crossSurface();
	void glide(double seconds);
	void enterCell(int cell);
	void visit(int cell);
	void touchPlace(double seconds);
	void touchTeleports();
	void touchFire(double seconds);
	void wade(double seconds);
	void stepLights(double seconds);
	void setLights();
	void listLamps();
	void switchLights(const TriggerPlan& plan);
	void stepCrushers(double seconds);
	void stepCables(double seconds);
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
	void pullLever(int number);
	void restock(double seconds);
	void runTimer(Lock& lock, double seconds);
	bool opensFromHere(const Lock& lock) const;
	void touchDoors(double seconds);
	bool isInDoorway(int cell, int direction);
	bool isAnyoneAt(int cell, int direction, double reach) const;
	void raiseSecrets(double seconds);
	void spring(int cell);
	void fire(Cause cause, int cell);
	void stepTriggers(double seconds);
	void bringOut(std::size_t number);
	void resetTriggers();
	void moveShutters(double seconds);
	bool hasWayWithout(const Shutter& shutter);
	void stepFloods();
	std::vector<int> findWay(const std::function<std::vector<int>(const std::vector<Lock>&)>& find) const;
	void stepGuards(double seconds);
	void callHunters(double seconds);
	void sendPursuers(double seconds);
	int choosePrey(std::size_t number);
	void searchFrom(Guard& guard, int trail);
	void dropAmmo();
	bool canRise(const Guard& guard) const;
	bool canStandUp(const Guard& guard) const;
	void duel(std::size_t number, double seconds);
	void strike(int struck, int striker, int damage);
	void throwFireball(int thrower, const Vec3& target);
	Vec3 aimFrom(const Vec3& from, double seconds) const;
	void stepMissiles(double seconds);
	bool stepLobbed(Missile& missile, double seconds);
	void stepSmoke(double seconds);
	void stepTraps(double seconds);
	void sweep(Volley& volley, double seconds);
	void stepCameras(double seconds);
	bool isSeenBy(const SecurityCamera& camera) const;
	void stepSpiderlings(double seconds);
	void sendToStart(GameEvent reason);
	void releaseHunters();
	void releaseSpiderlings();
	// Estas, en horde.cpp.
	void startHorde();
	void stepHorde(double seconds);
	void startWave();
	void endWave();
	void sendEnemies(double seconds);
	void bringIn(std::size_t number);
	void seekPeople(double seconds);
	void rewardFall(std::size_t number);
	void noteWound(std::size_t guard, int shooter);
	void addAmmo(Weapon weapon, int count);
	void releaseWeapon();
	void dropOut(GameEvent reason);
	void appearBeside(int partner);
	std::size_t firstDaughterOf(std::size_t spider) const;
	bool areBlowsCounted() const { return isHorde() || isDescent(); } // un vigilante quita corazones; si no, atrapa a la primera
	bool isUntouchable() const { return m_cheats.has(Cheat::God) || m_cheats.has(Cheat::Flight); }
	bool isSafe() const { return (!isArena() && me().cell == m_maze.start) || me().shield > 0 || me().mercy > 0 || isUntouchable() || isWaiting(); }
	void shoot();
	void launch(Weapon weapon);
	void smash(const Missile& bottle, int target);
	void throwKnife();
	void dropKnife(const Missile& knife, bool isOutside);
	bool strikeWith(Weapon weapon);
	std::optional<GameEvent> hurtTarget(int target, int damage, int surprise, int shooter, bool isHeavy = false);
	int findDowned(Weapon weapon) const;
	int playerAt(int target) const;
	bool canShoot(int shooter, int number) const;
	void shootPartner(int number, int shooter, int damage, ItemKind weapon);
	int damageOf(Weapon weapon) const;
	std::vector<Hit> traceWeapon(Weapon weapon) const;
	std::vector<Target> listTargets(int shooter) const;
	std::vector<Target> listBreakable(const Vec3& from, const Vec3& aim) const;
	int breakGlassAlong(const Hit& hit, const Vec3& from, const Vec3& aim, double range);
	void breakGlass(int cell, int direction);
	void breakProp(FragileProp& prop);
	void breakMirrorAt(const Vec3& point);
	void stepBarrels(double seconds);
	void explode(const Vec3& position, int culprit, ItemKind weapon);
	void breakWall(Secret& secret);
	void openSecret(const Secret& secret);
	void setPassage(int cell, int direction, bool isOpen);
	void layRoad(int cell, int direction);
	void makeNoise(int cell, int reach, bool isCall = false);
	int sightHere(bool seesInDark) const;
	int sightFrom(const Vec3& position, bool seesInDark = false) const;
	bool isBlind(const Guard& guard) const;
	int sightOf(const Guard& guard) const;
	bool isClever(const Guard& guard) const { return m_blueprint.isClever(guard.wits()); }
	bool isBleeding(int target) const;
	double pace() const;
	void stepCharacters(double seconds);
	void stepFriend(double seconds);
	void stepSurvivors(double seconds);
	std::vector<int> listMissing() const;
	void stepBystanders(double seconds);
	void hunt(std::size_t number);
	int sightOf(const Guard& guard, const Bystander& person) const;
	void warn(Bystander& person);
	void kill(Bystander& person);
	void chooseRescue();
	Light lightHere() const { return m_lights[me().cell]; }

	PartyRules m_rules;
	Random m_luck; // en una arena, para elegir dónde se aparece; en lo demás, nada depende de la suerte
	Blueprint m_blueprint;
	Blueprint m_now;
	SkillTraits m_traits;
	Maze m_layout;
	Maze m_roads;	// el mismo sin los pasos al agua ni los pasadizos bajos: por donde van los vigilantes
	Maze m_tunnels; // y con los pasadizos: por donde van las arañas
	Maze m_skies;	// o con los huecos de los montacargas: por donde van los voladores
	Maze m_maze;
	Maze m_walls;
	std::vector<Light> m_plannedLights;
	std::vector<int> m_looseLamps;
	std::vector<Light> m_lights;
	Light m_flicker = Light::Lit;
	double m_age = 0; // segundos desde que empezó, también antes de que eche a andar
	std::vector<ChalkMark> m_chalk;
	std::vector<Player> m_players;
	int m_who = 0; // a cuál se mira
	std::vector<int> m_spots; // en qué celdas se puede aparecer, en una arena
	std::vector<Fall> m_falls;
	int m_wave = 0;
	double m_breakLeft = 0;
	std::vector<GuardKind> m_queue; // los que faltan por salir
	double m_comeWait = 0;			// lo que falta para que salga el siguiente
	double m_seekWait = 0;			// y para que vuelvan a fijarse en dónde está la gente
	std::vector<int> m_wounders;	// quién ha sido la última persona que ha herido a cada uno, o -1
	int m_kills = 0;
	bool m_hasHeldOut = false;
	std::optional<ItemKind> m_released;
	std::vector<Lock> m_locks;
	std::vector<Door> m_doors;
	std::vector<Secret> m_secrets;
	std::vector<Trigger> m_triggers;
	std::vector<Shutter> m_shutters;
	struct FloodPool {
		std::size_t trigger;				  // cuál la mueve
		std::vector<std::vector<int>> floors; // ver listFlood y listDrain
	};
	std::vector<FloodPool> m_floods; // la que sube
	std::vector<FloodPool> m_drains; // y la que baja
	std::vector<double> m_rises; // hasta dónde llega en cada celda la que se ha movido, de 0 a 1; o 0
	std::vector<double> m_left; // y cuánto queda de la del principio, si la había
	std::vector<Window> m_windows;
	std::vector<Space> m_spaces;
	std::vector<Vec3> m_leverPositions; // una por puerta de color, aunque no lleve palanca
	int m_lastLever = -1;
	double m_restockWait = 0; // lo que falta para volver a mirar si hay con qué darle a una diana
	double m_guideWait = 0; // lo que falta para que los exploradores vuelvan a mirar el camino
	std::vector<Lift> m_lifts;
	std::vector<Hoist> m_hoists; // sus plataformas, en el mismo orden, en m_walls.platforms
	std::vector<Raft> m_rafts;
	bool m_hasHearts = false; // hay algo que quita corazones
	double m_callWait = 0;	  // lo que falta para volver a avisar a los cazadores
	double m_trackWait = 0;	  // y para que los perseguidores vuelvan a acercarse
	int m_idol = -1; // la celda en la que está, o -1 si no lo hay
	bool m_hasIdol = false;
	int m_idolBearer = 0; // quién lo lleva
	double m_escapeLeft = 0;
	bool m_hadBoss = false; // había alguno en pie
	std::vector<Crystal> m_crystals;
	std::vector<Guard> m_guards;
	std::vector<int> m_preys; // a qué persona persigue cada uno, o a cuál tiene más a mano
	std::vector<bool> m_haveDropped; // los que ya han caído alguna vez
	std::vector<Spiderling> m_spiderlings; // seguidas las de cada madre, en el orden de m_guards
	std::vector<int> m_spiderlingPreys;
	std::vector<Character> m_characters;
	std::optional<Friend> m_friend;
	int m_friendLeader = 0; // a quién acompaña
	std::vector<Survivor> m_survivors;
	std::vector<Bystander> m_bystanders;
	std::vector<int> m_quarries; // a cuál de ellas persigue cada vigilante, o -1, y en qué celda la ha visto por última vez
	std::vector<int> m_quarryCells;
	int m_timesCaught = 0;
	bool m_wasSeen = false; // y esto, para los retos
	bool m_wasHurt = false;
	bool m_hasAsked = false; // el mapa o una pista

	std::vector<Item> m_items;
	std::vector<Barrel> m_barrels;
	std::vector<FragileProp> m_fragileProps;
	std::vector<Prop> m_reflectors;
	std::vector<Prop> m_windmills;
	std::vector<Prop> m_torches;
	std::vector<Missile> m_missiles;
	std::vector<SmokeCloud> m_clouds;
	std::vector<double> m_smoke;
	std::vector<Trap> m_traps;
	std::vector<Volley> m_volleys;
	std::vector<Crusher> m_crushers;
	std::vector<SecurityCamera> m_cameras;
	std::vector<Cable> m_cables;
	std::vector<Impact> m_impacts;

	Cheats m_cheats;
	bool m_hasCheated = false;

	std::vector<bool> m_visited;
	Discovery m_discovery;
	std::vector<std::uint8_t> m_crossed; // un bit por dirección, como Maze::links

	double m_seconds = 0;
	double m_targetSeconds = 0;
	double m_hintLeft = 0;
	bool m_started = false;
	bool m_finished = false;
	bool m_hasLost = false;
};

} // namespace meshmaze
