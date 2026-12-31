#include "core/session.h"

#include "core/pilot.h"

#include "core/ambush.h"
#include "core/arena.h"
#include "core/escape.h"
#include "core/flood.h"
#include "core/fog.h"
#include "core/fountain.h"
#include "core/gas.h"
#include "core/hall.h"
#include "core/low_passage.h"
#include "core/low_wall.h"
#include "core/power.h"
#include "core/search.h"
#include "core/trig.h"

#include <algorithm>
#include <limits>
#include <numbers>
#include <numeric>
#include <tuple>
#include <utility>

namespace meshmaze {

namespace {

constexpr double kPi = std::numbers::pi;
// No se deja mirar recto arriba o abajo: ahí «adelante» deja de tener sentido.
// A esta distancia se coge un cristal.
constexpr double kReach = 0.48;
// Y a esta del centro de su celda, en x y en z, lleva un teletransporte: en un pasillo no se puede esquivar.
constexpr double kJumpReach = 0.35;
constexpr double kHintSeconds = 8;
// Lo que frena cada araña pequeña que lleva encima.
constexpr double kClingDrag = 0.08;
// El haz de la linterna que las espanta: hasta estas celdas, y con este ángulo (su coseno) a cada lado.
constexpr int kBeamCells = 4;
constexpr double kBeamCosine = 0.88;
constexpr double kHintPenalty = 15;
// Lo que se suma al reloj por cada celda que haya hasta el inicio, al volver sin andar: lo mismo que cuenta la estrella del reloj (targetFor).
constexpr double kReturnSeconds = 2;
// Lo que abultan los que se pueden matar.
constexpr double kGuardRadius = 0.3;
constexpr double kSpiderRadius = 0.42; // y un jefe
constexpr double kSpiderlingRadius = 0.17;
constexpr double kBarrelRadius = 0.17;
constexpr double kPlayerRadius = 0.2;
// Entre personas, un disparo quita un corazón, o dos si es de los fuertes: desde estos puntos de vida. Luego hay una tregua: si no, una ráfaga
// se los llevaría todos de golpe.
constexpr int kHeavyBlow = 4;
constexpr double kTruceSeconds = 1;
constexpr double kFragileRadius = 0.13;
// Puntos de vida que quita una explosión: a un vigilante lo mata, y a una araña grande casi.
constexpr int kBlastDamage = 6;
constexpr double kShatterReach = 2; // a los que están así de cerca, la armadura los aturde al romperse: suelen venir varios juntos
constexpr double kBlastClose = 0.8; // más cerca que esto, al jugador le quita dos corazones en vez de uno
// A los cazadores se les dice cada poco a dónde ir: a esos pasos por delante del jugador.
constexpr double kCallSeconds = 0.4;
constexpr int kCutSteps = 4;
constexpr double kEarshot = 7; // y a cuántas, lo que hacen los demás
constexpr double kBurstNear = 4; // a cuántas celdas se oye reventar una bola de fuego
constexpr double kGone = 100;	 // con esta edad, un proyectil desaparece sin que se lo vea reventar
constexpr double kEndless = std::numeric_limits<double>::infinity();
constexpr int kAmbushNoise = 12;	// a cuántos pasos se oye abrirse la pared de una emboscada
constexpr int kBlastNoise = 20;		// a cuántos pasos se oye
constexpr double kBarrelNotice = 4; // desde donde se avisa de lo que hace un barril
constexpr double kTrapNotice = 3;	// y un lanzaclavos
// Lo que pasa entre dos chasquidos cuando no queda munición.
constexpr double kEmptySeconds = 0.4;
constexpr double kRestockSeconds = 1; // cada cuánto se mira si hay con qué darle a una diana
// Distancia entre dos ruidos de pasos.
constexpr double kStrideLength = 0.6;

// Lo que tarda en abrirse una puerta. Solo es dibujo: se puede pasar desde el primer momento.
constexpr double kDoorSeconds = 0.5;
constexpr double kPlainDoorSeconds = 0.3; // las que no llevan llave van más ligeras
// A esta distancia se abre, o se nota que falta la llave.
constexpr double kDoorReach = 0.4;
// El vuelo guiado: cuánto más deprisa que volando a mano, desde cuánto antes frena, y lo que tarda en girar y en mirar.
constexpr double kGlideStrength = 1.3;
constexpr double kGlideBrake = 5;
constexpr double kGlideTurn = 10;
constexpr double kGlideLook = 5;
constexpr double kGlideClose = 0.1; // con lo centrado que tiene que estar para darle a una diana
constexpr double kPlainDoorReach = 0.55; // se abren un poco antes: quien no las conoce no llega a frenar
// Cuánto espera abierta una puerta sin llave cuando ya no hay nadie, y a cuántas celdas la oye el jugador moverse.
constexpr double kDoorWait = 0.7;
constexpr double kDoorEar = 3;
// Cada cuánto miran el camino los exploradores que lo señalan.
constexpr double kGuideSeconds = 0.2;
// Lo que tarda en subir una puerta secreta, y desde dónde queda hueco para pasar por debajo.
constexpr double kSecretSeconds = 1.3;
constexpr double kSecretGap = 0.75;
// Lo que tarda en bajar una pared con disparador, cada cuánto mira si encerraría a alguien, y a qué distancia estorba quien no es una persona.
constexpr double kShutterSeconds = 2;
constexpr double kShutterWait = 0.5;
constexpr double kShutterReach = 0.25;

// Diez segundos de margen, dos por celda del camino, quince por vigilante, que obliga a esperar o a dar
// un rodeo, sesenta por un jefe, que hay que derribarlo, ocho por montacargas y una vuelta por plataforma, que hay que esperarlos, y diez por llave, persona o ídolo, que hay que encontrar. Redondeado
// hacia arriba a múltiplos de cinco.
double targetFor(const Maze& maze, const std::vector<int>& way, std::size_t locks, const std::vector<GuardPlan>& guards, int idol, std::size_t people, const std::vector<Raft>& rafts) {
	const std::size_t steps = way.empty() ? 0 : way.size() - 1;
	std::size_t hoists = 0;
	for (std::size_t i = 0; i < steps; ++i) {
		hoists += !maze.isInShaft(way[i]) && maze.isInShaft(way[i + 1]);
	}
	const auto bosses = static_cast<std::size_t>(std::count_if(guards.begin(), guards.end(), [](const GuardPlan& guard) { return guard.kind == GuardKind::Boss; }));
	const auto wait = static_cast<std::size_t>(waitAlong(rafts, way));
	const std::size_t total = 10 + wait + 2 * steps + 15 * guards.size() + 45 * bosses + 8 * hoists + 10 * (locks + people) + (idol >= 0 ? 10 : 0);
	return std::ceil(static_cast<double>(total) / 5) * 5;
}

double speedOf(MissileKind kind) {
	switch (kind) {
	case MissileKind::Fireball:
		return kFireballSpeed;
	case MissileKind::Bottle:
		return kBottleSpeed;
	case MissileKind::Knife:
		return kKnifeSpeed;
	default:
		return traitsOf(kind == MissileKind::Rocket ? Weapon::Launcher : Weapon::Plasma).speed;
	}
}

} // namespace

Session::Session(const Blueprint& plan, int players, const PartyRules& rules)
	: m_rules(rules), m_luck("aparecer:" + std::to_string(rules.round) + ":" + plan.seed), m_blueprint(isHorde() ? planOfHorde(plan) : planToPlay(plan)), m_now(m_blueprint), m_traits(traitsOf(m_blueprint.skill)), m_layout(layoutWithoutSecrets(m_blueprint)), m_roads(m_layout), m_tunnels(m_layout), m_maze(m_layout), m_plannedLights(lightsOf(m_blueprint)), m_lights(m_plannedLights), m_discovery(m_layout.cellCount()) {
	const Blueprint& blueprint = m_blueprint;
	for (int color = 0; color < kMaxDoors; ++color) {
		const LockPlan& lock = blueprint.locks[color];
		if (lock.hasDoor() && lock.hasKey()) {
			m_locks.push_back({color, lock.cell, lock.direction, lock.keyCell, lock.isLever, lock.isTarget});
			if (lock.isTimed) {
				setTimer(m_locks.back(), m_layout, blueprint);
			}
			setLink(m_maze, lock.cell, lock.direction, false);
		}
	}
	m_walls = m_maze;
	for (const DoorPlan& door : blueprint.doors) {
		if (door.isSecret) {
			m_secrets.push_back({.cell = door.cell, .direction = door.direction, .isCracked = door.isCracked, .isAmbush = door.isAmbush, .trigger = door.isAmbush && !findOpener(blueprint, door.cell, door.direction) ? triggerOf(blueprint, door) : -1});
		} else {
			m_doors.push_back({door.cell, door.direction});
			setLink(m_walls, door.cell, door.direction, false);
		}
	}
	std::replace(m_lights.begin(), m_lights.end(), Light::Flickering, m_flicker);
	closeWater(m_roads, blueprint);
	m_skies = m_roads;
	closeLows(m_skies, blueprint);
	closeShafts(m_roads, blueprint);
	m_tunnels = m_roads;
	closeLows(m_roads, blueprint);
	const bool hasWeapons = std::any_of(blueprint.items.begin(), blueprint.items.end(), [](const ItemPlan& item) { return isWeapon(item.kind); });
	m_hasHearts = blueprint.takesHearts() || isArena() || isDescent() || (players > 1 && rules.hasFriendlyFire && hasWeapons);
	m_players.resize(players);
	if (hasGravity()) {
		for (Maze* maze : {&m_layout, &m_roads, &m_tunnels, &m_skies, &m_maze, &m_walls}) {
			markLifts(*maze, blueprint);
			markLows(*maze, blueprint);
			markShafts(*maze, blueprint);
		}
		openHalls(m_skies, blueprint);
		for (const HoistShaft& shaft : listShafts(blueprint)) {
			m_hoists.push_back({shaft.cell, shaft.floors});
			m_walls.platforms.push_back({shaft.cell, platformOf(m_walls, m_hoists.back())});
		}
		for (const int cell : blueprint.lifts) {
			m_lifts.push_back({cell});
		}
		m_rafts = listRafts(blueprint);
	}
	openWindows(m_walls, blueprint);
	m_walls.airs = listAirs(blueprint.layout, blueprint.materials); // con las puertas secretas: detrás también hay sitio
	m_spaces = spacesOf(blueprint.layout, blueprint.materials);
	openTeleports(m_maze, blueprint);
	if (blueprint.hasCurrents()) {
		m_maze.currents = blueprint.currents;
	}
	for (const WindowPlan& window : blueprint.windows) {
		const bool isOutside = m_walls.beyondWindow(window.cell, window.direction) < 0;
		m_windows.push_back({window.cell, window.direction, window.hasGlass ? Window::Glass::Whole : Window::Glass::None, isOutside});
	}
	for (const TrapPlan& trap : blueprint.traps) {
		m_traps.push_back(setTrap(m_layout, trap));
	}
	for (int cell = 0; cell < m_layout.cellCount(); ++cell) {
		if (blueprint.crushers[cell]) {
			m_crushers.push_back(setCrusher(m_layout, cell));
		}
	}
	if (!m_crushers.empty()) {
		m_layout.perils.assign(m_layout.links.size(), Maze::Peril::None);
		m_roads.perils = m_tunnels.perils = m_skies.perils = m_layout.perils;
	}
	for (const int cell : blueprint.crystals) {
		m_crystals.push_back({cell});
	}
	std::fill(m_players.begin(), m_players.end(), newcomer());
	m_idol = blueprint.idolCell();
	for (Lock& lock : m_locks) {
		lock.aims = lock.isTarget ? listAims(m_walls, hasGravity(), lock.keyCell) : std::vector<int>{};
	}
	for (const TriggerPlan& trigger : blueprint.triggers) {
		if (trigger.effect == Effect::Close) {
			m_shutters.push_back({trigger.target, trigger.direction, m_triggers.size()});
		} else if (trigger.effect == Effect::Flood) {
			m_floods.push_back({m_triggers.size(), listFlood(blueprint, trigger.target)});
		} else if (trigger.effect == Effect::Drain) {
			m_drains.push_back({m_triggers.size(), listDrain(blueprint, trigger.target)});
		}
		m_triggers.push_back({trigger});
	}
	m_rises.assign(m_maze.links.size(), 0);
	m_left.assign(m_maze.links.size(), 1);
	m_targetSeconds = targetFor(m_maze, wayOut(), m_locks.size(), blueprint.guards, m_idol, blueprint.survivorCells().size(), m_rafts);
	m_visited.assign(m_maze.links.size(), false);
	m_crossed.assign(m_maze.links.size(), 0);
	if (isArena()) { // el laberinto se conoce desde el principio, y la partida ya ha empezado
		m_discovery.learn(m_layout);
		m_started = true;
	} else {
		m_visited[m_maze.start] = true;
		m_discovery.enter(m_maze.start);
	}
	if (isDescent() && rules.kit->knowsMazes) {
		m_discovery.learn(m_layout);
	}
	m_hasCheated = isDescent() && rules.kit->hasCheated;
	const CornerList corners = listTakenCorners(blueprint);
	placeThings(corners);
	if (isDescent() && rules.kit->hasFriend && !m_friend) {
		m_friend.emplace(layout(), m_maze.start);
		m_friend->join();
	}
	placeGuards();
	placeCharacters(corners);
	if (isArena()) {
		m_spots = listSpots(blueprint);
		isHorde() ? startHorde() : forEach([&] { appear(m_who); });
		return;
	}
	forEach([&] {
		standAtStart();
		chooseRescue();
	});
}

// Con lo que empieza cada persona y, en una arena, también cada vez que vuelve.
Player Session::newcomer() const {
	Player player;
	player.hearts = fullHearts();
	player.hasFlashlight = m_blueprint.flashlight < 0;
	player.hasMask = startsWithMask(m_blueprint);
	if (isArena()) {
		constexpr auto kPistol = static_cast<std::size_t>(Weapon::Pistol);
		player.hasWeapon[kPistol] = true;
		player.ammo[kPistol] = 2 * traitsOf(Weapon::Pistol).loaded;
		player.shield = kShieldSeconds;
	}
	if (const std::optional<Kit>& kit = m_rules.kit) {
		player.hearts = std::min(kit->hearts, mostHearts());
		player.hasArmor = kit->hasArmor;
		player.hasMask = player.hasMask || kit->hasMask;
		player.hasWeapon = kit->hasWeapon;
		player.ammo = kit->ammo;
		player.weapon = kit->weapon;
		player.throwables = kit->throwables;
	}
	return player;
}

void Session::forEach(const std::function<void()>& act) {
	const int watched = m_who;
	for (m_who = 0; m_who < playerCount(); ++m_who) {
		if (!me().isAway()) {
			act();
		}
	}
	m_who = watched;
}

// La primera persona que lo cumple, o -1.
int Session::findPlayer(const std::function<bool()>& test) {
	int found = -1;
	forEach([&] { found = found < 0 && test() ? m_who : found; });
	return found;
}

// La persona que está más cerca de ese punto. Si no queda ninguna en pie, la primera.
int Session::nearestTo(const Vec3& point) const {
	int nearest = -1;
	for (int number = 0; number < playerCount(); ++number) {
		if (!m_players[number].isAway() && (nearest < 0 || length(m_players[number].position - point) < length(m_players[nearest].position - point))) {
			nearest = number;
		}
	}
	return std::max(0, nearest);
}

void Session::tellNear(GameEvent event) {
	for (Player& player : m_players) {
		if (&player == &me() || length(player.position - me().position) < kEarshot) {
			player.events.push_back(event);
		}
	}
}

void Session::tellAll(GameEvent event) {
	for (Player& player : m_players) {
		player.events.push_back(event);
	}
}

void Session::tellOthers(GameEvent event) {
	for (Player& player : m_players) {
		if (&player != &me()) {
			player.events.push_back(event);
			player.newsFrom = m_who;
		}
	}
}

void Session::leave() {
	if (m_who == 0 || me().isGone) {
		return;
	}
	tellOthers(GameEvent::PartnerGone);
	me().isGone = true;
	const int heir = nearestTo(me().position);
	m_friendLeader = m_friendLeader == m_who ? heir : m_friendLeader;
	m_idolBearer = m_idolBearer == m_who ? heir : m_idolBearer;
	std::vector<int>& line = m_players[heir].line;
	line.insert(line.end(), me().line.begin(), me().line.end());
	me().line.clear();
	releaseHunters();
}

void Session::standAt(int cell) {
	me().cell = cell;
	me().walker = {};
	me().peak = kNoPlatform;
	me().walker.position = standIn(m_maze, cell);
	me().position = hasGravity() ? me().walker.position : centerOf(m_maze.cellOf(cell));
	me().previous = me().position;
	lookAtOpening();
}

// Al empezar, y cada vez que lo atrapa un vigilante.
void Session::standAtStart() {
	standAt(m_maze.start);
	if (m_who > 0) { // al lado de la primera, y no en el mismo sitio, si cabe: a la derecha, a la izquierda, detrás...
		constexpr double kApart = 0.24;
		const Basis basis = basisOf({me().look.yaw, 0});
		const Vec3 sides[] = {basis.right * kApart, basis.right * -kApart, basis.forward * -kApart, basis.forward * kApart};
		for (std::size_t i = 0; i < std::size(sides); ++i) {
			const Vec3 beside = me().position + sides[(m_who - 1 + i) % std::size(sides)];
			if (!hitsWall(m_walls, beside, hasGravity() ? kWalkBody : kFlyBody) && !(m_maze.hasLink(me().cell, Down) && isInHatch(beside))) {
				me().position = me().previous = me().walker.position = beside;
				break;
			}
		}
	}
}

void Session::placeAt(const Vec3& position, const Look& look, bool hasLight) {
	me().cell = m_maze.standingAt(position);
	me().position = me().previous = me().walker.position = position;
	me().look = look;
	me().isFlashlightOn = hasLight;
	m_discovery.look(m_walls, hasGravity(), me().position, me().look, m_lights, m_now, hasLight);
}

void Session::placeGuards() {
	for (std::size_t i = 0; i < m_blueprint.guards.size(); ++i) {
		const GuardPlan& plan = m_blueprint.guards[i];
		std::vector<int> zone = {plan.cell};
		if (plan.patrol == Patrol::Random) {
			const std::vector<bool> isInZone = patrolZone(m_blueprint, plan);
			for (int cell = 0; cell < m_maze.cellCount(); ++cell) {
				if (cell != plan.cell && isInZone[cell]) {
					zone.push_back(cell);
				}
			}
		} else if (plan.patrol == Patrol::Route) {
			// A un punto al que no se llega no se puede ir: se lo salta.
			const std::vector<int> fromHome = stepsFrom(roadsOf(plan.kind), plan.cell);
			std::copy_if(plan.route.begin(), plan.route.end(), std::back_inserter(zone), [&](int cell) {
				return fromHome[cell] < kUnreachable;
			});
		}
		const std::string seed = "vigilante:" + std::to_string(i) + ":" + m_blueprint.seed;
		m_preys.push_back(0);
		m_quarries.push_back(-1);
		m_quarryCells.push_back(-1);
		m_haveDropped.push_back(false);
		m_guards.emplace_back(m_maze, plan.cell, zone, seed, plan.patrol == Patrol::Route, plan.kind, m_blueprint.skill, plan.traits);
		for (int number = 0; number < kBroodSize && plan.kind == GuardKind::Spider; ++number) {
			m_spiderlings.emplace_back(m_tunnels, plan.cell, number);
			m_spiderlingPreys.push_back(0);
		}
		if (isAwaited(m_blueprint, plan.cell)) {
			m_guards.back().hide();
			m_haveDropped.back() = true; // no ha caído: aún no ha salido
			for (int daughter = 0; daughter < kBroodSize && plan.kind == GuardKind::Spider; ++daughter) {
				m_spiderlings[m_spiderlings.size() - 1 - daughter].hide();
			}
		}
	}
}

void Session::placeThings(const CornerList& corners) {
	const std::vector<Prop> props = propsOf(m_blueprint);
	m_fragileProps = listFragile(layout(), props, m_blueprint.materials, m_blueprint.land);
	std::copy_if(props.begin(), props.end(), std::back_inserter(m_reflectors), [](const Prop& prop) { return isReflective(prop.kind); });
	std::copy_if(props.begin(), props.end(), std::back_inserter(m_windmills), [](const Prop& prop) { return prop.kind == PropKind::Sails; });
	m_now.props = props; // aunque después cambien el agua o la luz, los objetos son estos
	listLamps();
	for (const Lock& lock : m_locks) {
		m_leverPositions.push_back(lock.isTarget ? middleOf(layout(), lock.keyCell) : standInCorner(layout(), lock.keyCell, corners[lock.keyCell]));
	}
	for (const ItemPlan& item : m_blueprint.items) {
		if (item.kind == ItemKind::Barrel) {
			m_barrels.push_back({item.cell, standInCorner(layout(), item.cell, corners[item.cell])});
		} else if (item.kind == ItemKind::Survivor) {
			m_survivors.emplace_back(layout(), item.cell);
		} else if (item.kind == ItemKind::Bystander) {
			m_bystanders.emplace_back(layout(), item.cell, corners);
		} else if (item.kind == ItemKind::Camera) {
			m_cameras.emplace_back(layout(), item.cell);
		} else if (item.kind == ItemKind::Cable) {
			m_cables.push_back(setCable(m_blueprint, item.cell));
		} else {
			m_items.push_back({item.kind, item.cell, m_maze.middleOf(item.cell)});
			if (item.kind == ItemKind::Fountain) { // algo más cerca de su pared, pero sin que haga falta arrimarse
				const int wall = wallOfFountain(m_blueprint, item.cell);
				m_items.back().position[axisOf(wall)] += 0.2 * signOf(wall);
			}
			if (item.kind == ItemKind::Friend) {
				m_friend.emplace(layout(), item.cell);
			}
		}
	}
}

void Session::placeCharacters(const CornerList& corners) {
	for (const CharacterPlan& plan : charactersOf(m_blueprint)) {
		const std::string seed = "paseo:" + std::to_string(m_characters.size()) + ":" + m_blueprint.seed;
		m_characters.emplace_back(plan, groundOf(m_blueprint, plan), corners, hasGravity(), seed);
	}
}

// Se empieza mirando a un paso y no a una pared. Los horizontales tienen preferencia.
void Session::lookAtOpening() {
	const std::pair<int, Look> options[] = {
		{East, {kPi / 2, 0}},
		{South, {kPi, 0}},
		{West, {-kPi / 2, 0}},
		{North, {0, 0}},
		{Up, {kPi * 0.75, 0.6}}, // hacia la esquina de la trampilla
		{Down, {kPi * 0.75, -0.6}},
	};
	for (const auto& [direction, look] : options) {
		if (m_maze.hasLink(me().cell, direction)) {
			me().look = look;
			return;
		}
	}
}

void Session::turn(double yaw, double pitch) {
	me().look.yaw += yaw;
	me().look.pitch = std::clamp(me().look.pitch + pitch, -kPitchLimit, kPitchLimit);
}

void Session::step(const PlayerInput& input, double seconds) {
	std::vector<PlayerInput> inputs(m_players.size());
	inputs[m_who] = input;
	stepAll(inputs, seconds);
}

// Lo de cada persona va dentro de un forEach. Fuera, lo que toque a «la que se mira» es de la primera: aquí nunca puede depender de a
// quién se esté mirando, porque en red cada ordenador mira a la suya.
void Session::stepAll(std::span<const PlayerInput> inputs, double seconds) {
	for (Player& player : m_players) {
		player.previous = player.position;
		player.previousSink = player.sink;
	}
	if (m_finished) {
		return;
	}
	const int watched = std::exchange(m_who, 0);
	m_hasCheated = m_hasCheated || m_cheats.changeGame();
	stepLights(seconds);
	stepLifts(inputs, seconds);
	stepHoists(inputs, seconds);
	stepRafts();
	forEach([&] {
		me().isAiming = inputs[m_who].aim;
		move(inputs[m_who], seconds);
	});
	// El reloj arranca con el primer movimiento, no mientras se lee el consejo.
	m_started = m_started || m_cheats.has(Cheat::Flight) || std::any_of(inputs.begin(), inputs.end(), [](const PlayerInput& input) { return !input.isIdle(); });
	if (m_started) {
		m_seconds += seconds;
	}
	m_hintLeft = std::max(0.0, m_hintLeft - seconds);
	forEach([&] { touchPlace(seconds); });
	stepTriggers(seconds);
	stepFloods();
	stepEscape(seconds);
	forEach([&] { stepPowers(seconds); });
	touchLocks(seconds);
	touchDoors(seconds);
	raiseSecrets(seconds);
	moveShutters(seconds);
	stepCrushers(seconds);
	std::erase_if(m_chalk, [&](const ChalkMark& mark) { return !hasWallFor(m_walls, hasGravity(), mark); });
	stepCables(seconds);
	forEach([&] {
		if (isArena()) {
			return; // ya lo conocen entero
		}
		m_discovery.look(m_walls, hasGravity(), me().position, me().look, m_lights, m_now, me().isFlashlightOn || isFlashing() || seesInDark());
	});
	stepCharacters(seconds);
	for (Player& player : m_players) {
		player.shotAge += seconds;
		player.drawAge += seconds;
		player.reload = std::max(0.0, player.reload - seconds);
		player.truce = std::max(0.0, player.truce - seconds);
		player.hurtAge += seconds;
		player.mercy = isHorde() ? player.mercy : std::max(0.0, player.mercy - seconds); // en las oleadas, en horde.cpp
		player.downfall.age += seconds;
	}
	for (Impact& impact : m_impacts) {
		impact.age += seconds;
	}
	std::erase_if(m_impacts, [](const Impact& impact) { return impact.age > kImpactSeconds; });
	forEach([&] {
		if (inputs[m_who].fire && !m_finished) {
			shoot();
		}
	});
	if (m_started && !m_finished) {
		stepCameras(seconds);
		callHunters(seconds);
		sendPursuers(seconds);
		stepGuards(seconds);
		stepFriend(seconds);
		stepSurvivors(seconds);
		stepBystanders(seconds);
		stepMissiles(seconds);
		stepSmoke(seconds);
		stepTraps(seconds);
		stepSpiderlings(seconds);
		stepBarrels(seconds);
		dropAmmo();
		restock(seconds);
		if (m_hadBoss && !boss()) {
			tellAll(GameEvent::BossFallen);
		}
		m_hadBoss = boss() != nullptr;
	}
	if (isArena()) {
		stepArena(seconds);
	}
	m_who = watched;
}

// Lleva al jugador, de la manera que toque.
void Session::move(const PlayerInput& input, double seconds) {
	const bool isGliding = m_cheats.has(Cheat::Flight) && input.isIdle(); // con las teclas se lleva a mano
	me().isLost = false;
	if (!isWalking()) {
		me().peak = kNoPlatform; // volando o nadando no cae
	}
	if (isGliding) {
		glide(seconds);
	} else if (m_cheats.has(Cheat::Walls) || m_cheats.has(Cheat::Flight)) {
		fly(input, seconds);
	} else if (isInWater()) {
		swim(input, seconds);
	} else if (hasGravity()) {
		walk(input, seconds);
	} else {
		fly(input, seconds);
	}
	me().glide = isGliding ? me().glide : Vec3{0, 0, 0};
	me().walked += length(me().position - me().previous);
}

// Lo que hay donde está ahora: otra celda, agua, fuego, gas, cosas que coger...
void Session::touchPlace(double seconds) {
	const bool wasInWater = isInWater();
	enterCell(m_maze.standingAt(me().position));
	if (isInWater() != wasInWater) {
		crossSurface();
	}
	me().jumpAge += seconds;
	touchTeleports();
	wade(seconds);
	me().maskShare = std::clamp(me().maskShare + (me().isMaskOn ? seconds : -seconds) / kMaskSeconds, 0.0, 1.0);
	touchFire(seconds);
	breathe(seconds);
	touchThings();
}

void Session::stepGuards(double seconds) {
	std::vector<bool> isCaught(m_players.size(), false);
	forEach([&] { me().hearts = me().cell == m_maze.start && !isArena() && !isDescent() ? std::max(me().hearts, fullHearts()) : me().hearts; });
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		Guard& guard = m_guards[i];
		if (canRise(guard)) {
			guard.rise(m_maze);
		} else if (canStandUp(guard)) {
			guard.standUp();
		}
		if (guard.isFighting() && !m_guards[guard.rival()].isAlive()) {
			guard.makePeace();
		}
		if (guard.isFighting()) {
			guard.grope(false); // al otro lo oye
			duel(i, seconds);
			continue;
		}
		m_who = m_preys[i] = choosePrey(i);
		guard.grope(isBlind(guard));
		if (guard.step(roadsOf(guard), m_walls, hasGravity(), me().position, seconds, sightOf(guard))) {
			tell(GameEvent::GuardAlerted);
			if (isClever(guard)) {
				makeNoise(me().cell, kCallReach, true); // da la voz a los demás
			}
		}
		if (const int trail = guard.takeTrail(); trail >= 0 && isClever(guard)) {
			searchFrom(guard, trail);
		}
		if (guard.takeShot()) {
			throwFireball(static_cast<int>(i), aimFrom(guard.position(), seconds));
		}
		m_wasSeen = m_wasSeen || (guard.isAlive() && guard.isChasing());
		forEach([&] {
			if (isSafe() || !guard.touches(me().position) || breakArmor()) {
				return;
			}
			const GuardKind kind = guard.kind();
			const bool isZombie = kind == GuardKind::Zombie;
			const bool isBiter = isZombie || kind == GuardKind::Spider || kind == GuardKind::Wraith || kind == GuardKind::Flyer;
			const int bite = areBlowsCounted() ? biteOf(kind) : isBiter ? 1 : kind == GuardKind::Boss ? 2 : mostHearts(); // los demás lo atrapan
			if (me().hearts > bite) {
				// Pica y se queda un momento quieta: da tiempo a escapar.
				me().hearts -= bite;
				me().hurtAge = 0;
				me().mercy = areBlowsCounted() || isZombie ? kMercySeconds : 0; // los zombis vienen juntos
				m_wasHurt = true;
				tell(isZombie ? GameEvent::Grabbed : kind == GuardKind::Spider ? GameEvent::Bitten : kind == GuardKind::Wraith ? GameEvent::Clawed : kind == GuardKind::Flyer ? GameEvent::Gnawed : kind == GuardKind::Boss ? GameEvent::Mauled : GameEvent::Struck);
				guard.rest(isZombie ? kZombieRest : kGuardRest);
			} else {
				isCaught[m_who] = true;
			}
		});
	}
	m_who = 0;
	forEach([&] {
		if (isCaught[m_who]) {
			sendToStart(GameEvent::Caught);
		}
	});
}

// A quién sigue ese vigilante. Mientras persigue a alguien no cambia; si no, a la persona más cercana de las que ve, si ve a alguna.
int Session::choosePrey(std::size_t number) {
	const Guard& guard = m_guards[number];
	if (playerCount() == 1 || guard.isChasing()) {
		return m_preys[number];
	}
	int prey = -1;
	forEach([&] {
		const bool isNearer = prey < 0 || length(me().position - guard.position()) < length(m_players[prey].position - guard.position());
		if (isNearer && guard.canSpot(m_walls, hasGravity(), me().position, sightOf(guard))) {
			prey = m_who;
		}
	});
	return prey >= 0 ? prey : nearestTo(guard.position());
}

// En la dificultad más alta, los que caen se levantan al cabo de un rato en su sitio, si el jugador no está cerca. Si se levantase
// un jefe, se volvería a cerrar la salida.
bool Session::canRise(const Guard& guard) const {
	constexpr double kRiseDistance = 3;
	const bool isDue = m_traits.riseSeconds > 0 && !isHorde() && !guard.isAlive() && !guard.isAway() && guard.secondsDead() > m_traits.riseSeconds;
	const Vec3 home = centerOf(m_maze.cellOf(guard.home()));
	return isDue && guard.kind() != GuardKind::Boss && !isDeep(m_now.waters[guard.home()]) && length(home - m_players[nearestTo(home)].position) > kRiseDistance;
}

// Un zombi al que no han rematado se levanta donde ha caído, si no hay nadie encima de él ni lo tapa el agua.
bool Session::canStandUp(const Guard& guard) const {
	constexpr double kCrowded = 0.7;
	const int cell = m_maze.indexAt(guard.position());
	const bool isDue = guard.isDown() && !isHorde() && guard.secondsDead() > kZombieDown * m_traits.pause;
	return isDue && !isDeep(m_now.waters[cell]) && !m_blueprint.isInShaft(cell) && length(guard.position() - m_players[nearestTo(guard.position())].position) > kCrowded;
}

// Mientras se pelea con otro, no hace caso al jugador: es la ocasión de pasar.
void Session::duel(std::size_t number, double seconds) {
	Guard& guard = m_guards[number];
	const int rival = guard.rival();
	const Vec3 target = m_guards[rival].position();
	if (guard.duel(roadsOf(guard), m_walls, hasGravity(), target, seconds)) {
		tellAll(GameEvent::GuardStruck);
		strike(rival, static_cast<int>(number), guard.kind() == GuardKind::Boss ? 2 : 1);
	}
	if (guard.takeShot()) {
		throwFireball(static_cast<int>(number), target);
	}
}

// Uno le da a otro, a propósito o sin querer: se enfada con él.
void Session::strike(int struck, int striker, int damage) {
	Guard& guard = m_guards[struck];
	if (isInvincible(guard.kind())) {
		m_impacts.push_back({guard.position()});
		return;
	}
	const bool isNews = guard.rival() != striker && m_guards[striker].rival() != struck;
	guard.hurt(damage);
	m_impacts.push_back({guard.position(), true});
	if (m_guards[striker].isAlive()) {
		guard.fight(striker);
	}
	if (isNews && guard.isFighting()) {
		tellAll(GameEvent::GuardsFighting);
	}
}

// Quien cae suelta la munición que llevaba, si en el laberinto sirve de algo. Solo la primera vez: en la dificultad más alta se
// levantan. Las arañas, los espectros, los voladores y los jefes no llevan, y debajo de una prensa no queda nada.
void Session::dropAmmo() {
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		const Guard& guard = m_guards[i];
		if (guard.isAlive() || m_haveDropped[i]) {
			continue;
		}
		m_haveDropped[i] = true;
		fire(Cause::Fall, guard.home());
		if (isHorde()) {
			rewardFall(i);
		}
		const int cell = m_maze.indexAt(guard.position());
		const bool isCarrier = guard.kind() == GuardKind::Plain || guard.kind() == GuardKind::Shooter || guard.kind() == GuardKind::Hunter;
		if (isCarrier && m_blueprint.usesAmmo() && !m_blueprint.crushers[cell]) {
			const Vec3 place = m_maze.middleOf(cell) + (m_maze.isInStair(cell) ? Vec3{0, 0, 0} : Vec3{-0.2, 0, -0.2}); // a su lado, y fuera de la trampilla
			m_items.push_back({.kind = ItemKind::Ammo, .cell = cell, .position = place, .isLoose = true, .isHalf = true});
		}
	}
}

const Guard* Session::boss() const {
	const auto found = std::find_if(m_guards.begin(), m_guards.end(), [](const Guard& guard) { return guard.kind() == GuardKind::Boss && guard.isAlive(); });
	return found == m_guards.end() ? nullptr : &*found;
}

// El que ha perdido ahí al jugador mira por los alrededores, donde no estén mirando ya los demás.
void Session::searchFrom(Guard& guard, int trail) {
	std::vector<int> taken;
	for (const Guard& other : m_guards) {
		const std::vector<int> spots = other.spots();
		taken.insert(taken.end(), spots.begin(), spots.end());
	}
	std::transform(m_crushers.begin(), m_crushers.end(), std::back_inserter(taken), [](const Crusher& crusher) { return crusher.cell; }); // ahí no se para a mirar
	const Maze& roads = roadsOf(guard);
	guard.search(roads, pickSpots(roads, trail, roads.indexAt(guard.position()), taken));
}

// Mientras alguien persigue al jugador, los cazadores van a esperarlo más adelante, por donde se va a la salida o a su llave.
// Si el jugador se aleja de ahí, van a donde está.
void Session::callHunters(double seconds) {
	m_callWait -= seconds;
	const int chased = findPlayer([&] { return isChased(); });
	if (m_callWait > 0 || chased < 0 || isArena()) {
		return;
	}
	m_callWait = kCallSeconds;
	const int watched = std::exchange(m_who, chased);
	const std::vector<int> path = findWay([&](const std::vector<Lock>& locks) { return findNextPath(m_maze, locks, me().cell, goal(), listArms()); });
	int steps = std::min(kCutSteps, static_cast<int>(path.size()) - 2); // delante de la salida, no encima
	steps -= steps > 0 && m_blueprint.crushers[path[steps]] ? 1 : 0;	 // ni debajo de una prensa
	const int cell = steps < 1 || path[1] == me().lastCell ? me().cell : path[steps];
	m_who = watched;
	for (Guard& guard : m_guards) {
		if (guard.kind() == GuardKind::Hunter) {
			guard.intercept(m_roads, cell);
		}
	}
}

// Un perseguidor siempre anda cerca: de ronda, cada poco va hacia donde está la persona más próxima. Si está en el inicio, o donde él no
// cabe, no sabe por dónde anda.
void Session::sendPursuers(double seconds) {
	constexpr double kTrackSeconds = 9;
	m_trackWait += seconds;
	if (m_trackWait < kTrackSeconds || isArena()) {
		return;
	}
	m_trackWait = 0;
	for (Guard& guard : m_guards) {
		const int cell = m_players[nearestTo(guard.position())].cell;
		if (guard.kind() == GuardKind::Pursuer && !guard.isSearching() && cell != m_maze.start) {
			guard.track(m_roads, cell);
		}
	}
}

// Adónde hay que apuntar desde ahí para darle a quien se mira. En Pesadilla, adonde estará cuando llegue la bola si sigue andando igual, sin
// pasar de la pared que tenga delante ni de la celda de al lado: se esquiva cambiando de dirección.
Vec3 Session::aimFrom(const Vec3& from, double seconds) const {
	constexpr double kFromWall = 0.2;
	Vec3 target = me().position;
	if (!m_traits.doLead) {
		return target;
	}
	const Vec3 pace = (target - me().previous) * (1 / seconds);
	const double flight = length(target - from) / kFireballSpeed;
	const int cell = m_walls.indexAt(target);
	const Vec3 middle = m_walls.middleOf(cell);
	for (const int direction : {East, West, Up, Down, South, North}) {
		const int axis = axisOf(direction);
		const double sign = signOf(direction);
		if (pace[axis] * sign <= 0 || (axis == 1 && hasGravity())) {
			continue; // los saltos no cuentan
		}
		const double most = middle[axis] + sign * ((m_walls.hasLink(cell, direction) ? 1.5 : 0.5) - kFromWall);
		const double ahead = target[axis] + pace[axis] * flight;
		target[axis] = sign * std::max(sign * target[axis], std::min(sign * ahead, sign * most));
	}
	return target;
}

void Session::throwFireball(int thrower, const Vec3& target) {
	const Vec3 from = m_guards[thrower].position();
	const Vec3 way = target - from;
	const Vec3 direction = way * (1 / std::max(length(way), 1e-6));
	const Vec3 mouth = from + direction * 0.25;
	m_missiles.push_back({.thrower = thrower, .position = mouth, .previous = mouth, .direction = direction});
	tellAll(GameEvent::FireballThrown);
}

// Vuelan hasta dar en algo. Los vidrios los rompen y siguen; a un barril lo encienden. Una bola de fuego no les hace nada a los de
// la clase del que la lanza; a los demás monstruos les duele, y se pelean.
void Session::stepMissiles(double seconds) {
	const auto listVictims = [&](GuardKind thrower) {
		std::vector<Target> targets;
		for (const Barrel& barrel : m_barrels) {
			targets.push_back({barrel.position, barrel.state == Barrel::State::Whole ? kBarrelRadius : -1});
		}
		for (const Guard& guard : m_guards) {
			targets.push_back({guard.position(), guard.isAlive() && guard.kind() != thrower ? kGuardRadius : -1});
		}
		return targets;
	};
	// Sin pared entre ese punto y la persona a la que se mira. Es para puntos muy cercanos: en su celda o en una de al lado.
	const auto isBeside = [&](const Vec3& point) {
		const int cell = m_walls.indexAt(point);
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (m_walls.neighborOf(cell, direction) == me().cell) {
				return m_walls.hasLink(cell, direction) || m_walls.hasWindow(cell, direction) || m_walls.hasAir(cell, direction);
			}
		}
		return cell == me().cell;
	};
	std::vector<bool> isHit(m_players.size(), false);
	// Para el final: si se llevan a alguien, se borran todos los proyectiles.
	struct Blast {
		Vec3 position;
		int shooter;	 // de quién era el cohete, o la granada
		ItemKind weapon;
	};
	std::vector<Blast> blasts;
	std::vector<std::pair<int, Missile>> partners; // a quién le ha dado otra persona, y con qué
	for (Missile& missile : m_missiles) {
		missile.previous = missile.position;
		if (!missile.isFlying()) {
			missile.burstAge += seconds;
			continue;
		}
		missile.age += seconds;
		if (missile.isLobbed()) {
			if (!stepLobbed(missile, seconds)) {
				continue;
			}
			missile.burstAge = 0;
			if (missile.kind == MissileKind::Grenade) {
				blasts.push_back({missile.position, missile.shooter, ItemKind::Grenades});
			} else if (const int cell = m_walls.indexAt(missile.position); !isDeep(m_now.waters[cell])) { // bajo el agua no hace nada
				m_clouds.push_back({listSmokeCells(m_walls, hasGravity(), cell)});
				tellAll(GameEvent::SmokeReleased);
			}
			continue;
		}
		const double advance = speedOf(missile.kind) * seconds;
		std::vector<Target> targets = missile.thrower ? listVictims(m_guards[*missile.thrower].kind()) : listTargets(missile.shooter);
		if (!missile.thrower) {
			const std::vector<Target> fragile = listBreakable(missile.position, missile.direction);
			targets.insert(targets.end(), fragile.begin(), fragile.end());
		}
		const Hit hit = traceShot(m_walls, hasGravity(), missile.position, missile.direction, targets);
		breakGlassAlong(hit, missile.position, missile.direction, advance);
		const bool isBursting = length(hit.position - missile.position) <= advance;
		missile.position = isBursting ? hit.position : missile.position + missile.direction * advance;
		if (missile.kind == MissileKind::Knife && !hit.isOutside) {
			const int cell = m_walls.indexAt(missile.position);
			missile.lastCell = cell == missile.lastCell || stepsFrom(m_maze, m_players[missile.shooter].cell)[cell] == kUnreachable ? missile.lastCell : cell;
		}
		// Al jugador no lo mira traceShot, que hace los blancos tan altos como su celda: de una bola se escapa también subiendo.
		const int struck = missile.thrower ? findPlayer([&] { return !isSafe() && length(missile.position - me().position) < kFireballReach && isBeside(missile.position); }) : -1;
		if (struck >= 0) {
			isHit[struck] = true;
			missile.burstAge = kGone; // en la cara taparía todo: basta con el destello rojo
			continue;
		}
		if (!isBursting) {
			continue;
		}
		missile.burstAge = 0;
		const int barrels = static_cast<int>(m_barrels.size());
		if (missile.kind == MissileKind::Rocket) {
			if (hit.isOutside) {
				missile.burstAge = kGone; // se ha perdido por una ventana
			} else {
				blasts.push_back({missile.position, missile.shooter, ItemKind::Launcher});
			}
		} else if (missile.kind == MissileKind::Bottle) {
			if (hit.isOutside) {
				missile.burstAge = kGone;
			} else {
				smash(missile, hit.target);
			}
		} else if (!missile.thrower) {
			const bool isKnife = missile.kind == MissileKind::Knife;
			const int partner = playerAt(hit.target);
			const std::optional<GameEvent> event = partner >= 0 ? std::nullopt : hurtTarget(hit.target, missile.damage, isKnife ? traitsOf(Weapon::Knife).surprise : 1, missile.shooter);
			if (partner >= 0) {
				partners.emplace_back(partner, missile);
			}
			if (event) {
				tellAll(*event);
			}
			if (partner >= 0 || event) {
				m_impacts.push_back({missile.position, partner >= 0 || isBleeding(hit.target)});
			}
			if (isKnife) {
				tellAll(partner >= 0 || isBleeding(hit.target) ? GameEvent::KnifeStuck : GameEvent::KnifeLanded);
				dropKnife(missile, hit.isOutside);
			}
		} else if (hit.target >= barrels) {
			strike(hit.target - barrels, *missile.thrower, missile.damage);
		} else if (hit.target >= 0) {
			m_barrels[hit.target].ignite();
		}
		if (hit.target < 0 && !hit.isOutside) {
			breakMirrorAt(missile.position);
		}
		forEach([&] {
			if ((missile.kind == MissileKind::Fireball || missile.kind == MissileKind::Plasma) && length(missile.position - me().position) < kBurstNear) {
				tell(GameEvent::FireballBurst);
			}
		});
	}
	std::erase_if(m_missiles, [](const Missile& missile) { return missile.burstAge > (missile.kind == MissileKind::Rocket || missile.kind == MissileKind::Grenade ? kBlastSeconds : kBurstSeconds); });
	forEach([&] {
		if (isHit[m_who] && !breakArmor()) {
			loseHearts(1, GameEvent::Scorched, GameEvent::ShotDown);
		}
	});
	for (const auto& [partner, missile] : partners) {
		shootPartner(partner, missile.shooter, missile.damage, missile.kind == MissileKind::Knife ? ItemKind::Knife : ItemKind::Plasma);
	}
	for (const Blast& blast : blasts) {
		explode(blast.position, blast.shooter, blast.weapon);
	}
}

// Una granada o una bomba de humo da un paso. Devuelve si le toca reventar: a una, a los dos segundos; a la otra, al caer al suelo; y a las
// dos, si dan a alguien.
bool Session::stepLobbed(Missile& missile, double seconds) {
	const bool isWet = isDeep(m_now.waters[m_walls.indexAt(missile.position)]);
	const Bounce bounce = stepLob(m_walls, hasGravity(), isWet, missile, seconds);
	for (const Hit::Crossing& window : bounce.windows) {
		breakGlass(window.cell, window.direction);
	}
	if (bounce.isOutside) {
		missile.burstAge = kGone;
		return false;
	}
	if (bounce.isLoud) {
		tellAll(GameEvent::GrenadeBounced);
	}
	const std::vector<Target> targets = listTargets(missile.shooter);
	const std::size_t firstBarrel = m_guards.size() + m_spiderlings.size();
	for (std::size_t i = 0; i < targets.size(); ++i) {
		const Vec3 way = targets[i].position - missile.position;
		const bool isBarrel = i >= firstBarrel && i < firstBarrel + m_barrels.size(); // en ellos no se para: ya los alcanzará la explosión
		if (!isBarrel && targets[i].radius > 0 && std::hypot(way[0], way[2]) < targets[i].radius && std::abs(way[1]) < 0.5) {
			return true;
		}
	}
	return missile.kind == MissileKind::Grenade ? missile.age >= kGrenadeSeconds : bounce.isOnFloor || missile.age >= kSmokeFuse;
}

// El humo tapa como la niebla: mientras dura, está en el plano de ahora.
void Session::stepSmoke(double seconds) {
	if (m_clouds.empty()) {
		return;
	}
	for (SmokeCloud& cloud : m_clouds) {
		cloud.age += seconds;
	}
	std::erase_if(m_clouds, [](const SmokeCloud& cloud) { return cloud.isGone(); });
	m_smoke.assign(m_clouds.empty() ? 0 : m_maze.cellCount(), 0);
	for (const SmokeCloud& cloud : m_clouds) {
		for (const int cell : cloud.cells) {
			m_smoke[cell] = std::max(m_smoke[cell], isDeep(m_now.waters[cell]) ? 0 : cloud.thickness());
		}
	}
	for (int cell = 0; cell < m_maze.cellCount(); ++cell) {
		m_now.foggy[cell] = (m_blueprint.foggy[cell] && !isDeep(m_now.waters[cell])) || (!m_smoke.empty() && m_smoke[cell] >= kOpaqueSmoke);
	}
}

void Session::stepTraps(double seconds) {
	for (Trap& trap : m_traps) {
		trap.wait -= seconds;
		if (trap.wait <= 0) {
			trap.wait += kTrapPeriod;
			Vec3 from = centerOf(m_walls.cellOf(trap.cell));
			from[axisOf(trap.direction)] -= 0.5 * signOf(trap.direction);
			m_volleys.push_back({.from = from, .direction = trap.direction, .cell = trap.cell});
		}
	}
	std::vector<bool> isHit(m_players.size(), false);
	for (Volley& volley : m_volleys) {
		const unsigned before = volley.struckPlayers;
		sweep(volley, seconds);
		forEach([&] { isHit[m_who] = isHit[m_who] || ((volley.struckPlayers & ~before) >> m_who & 1) != 0; });
	}
	std::erase_if(m_volleys, [](const Volley& volley) { return volley.stuckAge > kStuckSeconds; });
	forEach([&] {
		if (isHit[m_who] && !breakArmor()) {
			loseHearts(1, GameEvent::Nailed, GameEvent::NailedDown);
		}
	});
}

// Avanza una salva, que llena el pasillo de lado a lado, y apunta a quién acaba de dar.
void Session::sweep(Volley& volley, double seconds) {
	volley.previous = volley.reach;
	if (!volley.isFlying()) {
		volley.stuckAge += seconds;
		return;
	}
	volley.reach += kNailSpeed * seconds;
	const int axis = axisOf(volley.direction);
	const double ahead = std::abs(centerOf(m_walls.cellOf(volley.cell))[axis] - volley.from[axis]) + 0.5; // hasta el final de esa celda
	if (volley.reach >= ahead) {
		if (m_walls.hasLink(volley.cell, volley.direction)) {
			volley.cell = m_walls.neighborOf(volley.cell, volley.direction);
		} else if (m_walls.hasWindow(volley.cell, volley.direction) || m_walls.hasAir(volley.cell, volley.direction)) {
			breakGlass(volley.cell, volley.direction);
			const int beyond = m_walls.beyondWindow(volley.cell, volley.direction);
			volley.stuckAge = beyond < 0 ? 2 * kStuckSeconds : -1; // se pierden en el paisaje
			volley.cell = beyond < 0 ? volley.cell : beyond;
		} else {
			volley.reach = ahead;
			volley.stuckAge = 0;
			tellAll(GameEvent::NailsStuck);
		}
	}
	// ¿Está en esa celda, y le acaban de llegar?
	const auto isReached = [&](const Vec3& point, unsigned& struck, std::size_t number) {
		const double range = std::abs(point[axis] - volley.from[axis]);
		const bool isStruck = m_walls.indexAt(point) == volley.cell && std::abs(range - volley.reach) < kNailReach && (struck >> number & 1) == 0;
		struck |= isStruck ? 1u << number : 0;
		return isStruck;
	};
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		if (m_guards[i].isAlive() && m_guards[i].isChasing() && isReached(m_guards[i].position(), volley.struckGuards, i)) {
			m_guards[i].hurt(1);
			m_impacts.push_back({m_guards[i].position(), true});
		}
	}
	forEach([&] {
		if (!isSafe()) {
			isReached(me().position, volley.struckPlayers, m_who);
		}
	});
}

bool Session::isByTrap() const {
	return std::any_of(m_traps.begin(), m_traps.end(), [&](const Trap& trap) {
		return length(centerOf(m_walls.cellOf(trap.cell)) - me().position) < kTrapNotice && canSee(m_walls, hasGravity(), me().cell, trap.cell, 4);
	});
}

bool Session::isByCamera() const {
	return std::any_of(m_cameras.begin(), m_cameras.end(), [&](const SecurityCamera& camera) {
		return !camera.isBroken() && length(camera.position() - me().position) < kTrapNotice && canSee(m_walls, hasGravity(), me().cell, camera.cell(), 4);
	});
}

int Session::reachOf(const SecurityCamera& camera) const {
	return camera.direction() < 0 ? 0 : static_cast<int>(listAhead(m_walls, camera.cell(), camera.direction(), kGuardSight).size());
}

// ¿Lo tiene delante? Ve lo mismo que un vigilante: menos a oscuras y con niebla, y nada si es invisible o está bajo el agua.
bool Session::isSeenBy(const SecurityCamera& camera) const {
	const int direction = camera.direction();
	if (isSafe() || direction < 0) {
		return false;
	}
	const int axis = axisOf(direction);
	const int ahead = (m_walls.cellOf(me().cell)[axis] - m_walls.cellOf(camera.cell())[axis]) * signOf(direction);
	const auto sight = static_cast<int>(std::lround(sightFrom(camera.position()) * traitsOf(m_blueprint.skill).sight));
	return ahead > 0 && canSee(m_walls, hasGravity(), camera.cell(), me().cell, sight);
}

void Session::stepCameras(double seconds) {
	for (SecurityCamera& camera : m_cameras) {
		const int seen = findPlayer([&] { return isSeenBy(camera); });
		const SecurityCamera::News news = camera.step(seen >= 0, seconds);
		m_who = std::max(seen, 0);
		if (news == SecurityCamera::News::Spotted) {
			tell(GameEvent::CameraSpotted);
		} else if (news == SecurityCamera::News::Alarm) {
			tellAll(GameEvent::CameraAlarm);
			m_wasSeen = true;
			makeNoise(me().cell, m_roads.cellCount()); // se oye en todo el laberinto
		}
	}
	m_who = 0;
}

// Los cables rotos. Van desde el principio, aunque nadie se haya movido: así ya se los ve chisporrotear.
void Session::stepCables(double seconds) {
	std::vector<bool> isHit(m_players.size(), false);
	for (Cable& cable : m_cables) {
		cable.step(seconds);
		if (!cable.isLive() || m_finished) {
			continue;
		}
		const auto isReached = [&](int cell) { return std::find(cable.reach.begin(), cable.reach.end(), cell) != cable.reach.end(); };
		for (std::size_t i = 0; i < m_guards.size(); ++i) {
			Guard& guard = m_guards[i];
			if ((cable.struckGuards >> i & 1) == 0 && guard.isAlive() && guard.isChasing() && isReached(m_maze.indexAt(guard.position()))) {
				cable.struckGuards |= 1u << i;
				guard.hurt(1);
				m_impacts.push_back({guard.position(), true});
			}
		}
		forEach([&] {
			// Lejos del cable solo da el agua: quien salta un momento, se libra.
			const bool isTouched = me().cell == cable.cell || (isWading() && isReached(me().cell));
			if ((cable.struckPlayers >> m_who & 1) == 0 && isTouched && !isSafe() && !hasPower(Power::Suit)) {
				cable.struckPlayers |= 1u << m_who;
				isHit[m_who] = true;
			}
		});
	}
	forEach([&] {
		if (isHit[m_who] && !breakArmor()) {
			loseHearts(1, GameEvent::Shocked, GameEvent::Electrocuted);
		}
	});
}

bool Session::isByCable() const {
	return std::any_of(m_cables.begin(), m_cables.end(), [&](const Cable& cable) {
		return length(centerOf(m_walls.cellOf(cable.cell)) - me().position) < kTrapNotice && canSee(m_walls, hasGravity(), me().cell, cable.cell, 4);
	});
}

// Mueve las prensas. Mientras están bajas, su celda queda cerrada: ni se pasa ni se ve a través.
void Session::stepCrushers(double seconds) {
	for (Crusher& crusher : m_crushers) {
		const bool wasLow = crusher.isLow();
		crusher.step(seconds);
		if (crusher.isLow() && !wasLow) {
			crush(crusher);
		}
		if (const bool isLow = crusher.isLow(); isLow != wasLow) {
			for (const int direction : {East, West, South, North}) {
				if (m_layout.hasLink(crusher.cell, direction)) {
					setLink(m_walls, crusher.cell, direction, !isLow);
				}
			}
			if (isLow) {
				forEach([&] { pushAside(crusher.cell); });
			}
		}
		const double left = crusher.secondsLeft();
		const Maze::Peril peril = left <= 0 ? Maze::Peril::Now : left < kCrusherCaution ? Maze::Peril::Soon : Maze::Peril::None;
		m_layout.perils[crusher.cell] = m_roads.perils[crusher.cell] = m_tunnels.perils[crusher.cell] = m_skies.perils[crusher.cell] = peril;
	}
}

// Cae sobre quien esté debajo. Si da con algo más duro que ella, vuelve a subir: un jefe, la armadura, el amigo o el jugador con
// el truco de no hacerse daño.
void Session::crush(Crusher& crusher) {
	const Vec3 center = centerOf(m_walls.cellOf(crusher.cell));
	const auto isUnder = [&](const auto& someone) {
		const Vec3 away = someone.position() - center;
		return std::abs(away[1]) < 0.5 && std::max(std::abs(away[0]), std::abs(away[2])) < 0.5 + kCrusherEdge;
	};
	bool isWound = false;
	bool isKill = false;
	for (Guard& guard : m_guards) {
		if (guard.isAlive() && !isInvincible(guard.kind()) && isUnder(guard)) {
			guard.hurt(guard.kind() == GuardKind::Boss ? kCrusherDamage : guard.health(), true);
			(guard.isAlive() ? isWound : isKill) = true;
			m_impacts.push_back({guard.position(), true});
		} else if (guard.isDown() && isUnder(guard)) {
			guard.finish();
		}
	}
	for (Spiderling& spiderling : m_spiderlings) {
		if (spiderling.isAlive() && isUnder(spiderling)) {
			spiderling.die();
			isKill = true;
		}
	}
	if (isKill || isWound) {
		tellAll(isKill ? GameEvent::EnemyKilled : GameEvent::EnemyHurt);
	}
	for (Bystander& person : m_bystanders) {
		if (person.isAlive() && isUnder(person)) {
			kill(person);
		}
	}
	bool isBlocked = isWound || (m_friend && isUnder(*m_friend)) || std::any_of(m_survivors.begin(), m_survivors.end(), isUnder);
	forEach([&] {
		if (me().cell != crusher.cell || m_cheats.has(Cheat::Walls)) { // quien atraviesa paredes, también la atraviesa a ella
			return;
		}
		if (isUntouchable() || breakArmor()) {
			isBlocked = true;
		} else {
			sendToStart(GameEvent::Crushed);
		}
	});
	if (isBlocked) {
		crusher.bounce();
	}
}

// Una prensa acaba de bajar: si el jugador está al lado y asomaba dentro, se queda fuera.
void Session::pushAside(int cell) {
	const Body body = hasGravity() ? me().walker.body() : kFlyBody;
	if (m_cheats.has(Cheat::Walls) || me().cell == cell || !hitsWall(m_walls, me().position, body)) {
		return;
	}
	const Vec3 center = centerOf(m_walls.cellOf(cell));
	const double reach = 0.501 + body.side;
	for (const int axis : {0, 2}) {
		const double away = me().position[axis] - center[axis];
		if (std::abs(away) > 0.5 && std::abs(away) < reach) {
			me().position[axis] = center[axis] + (away > 0 ? reach : -reach);
		}
	}
	me().walker.position = me().position;
}

bool Session::isByCrusher() const {
	return std::any_of(m_crushers.begin(), m_crushers.end(), [&](const Crusher& crusher) {
		return m_layout.areLinked(crusher.cell, me().cell) || (length(centerOf(m_walls.cellOf(crusher.cell)) - me().position) < kTrapNotice && canSee(m_layout, hasGravity(), me().cell, crusher.cell, 4));
	});
}

bool Session::isByLow() const {
	const auto leadsToLow = [&](int direction) { return m_walls.hasLink(me().cell, direction) && m_walls.needsCrouch(me().cell, m_walls.neighborOf(me().cell, direction)); };
	return isWalking() && !m_walls.needsCrouch(me().cell) && (leadsToLow(East) || leadsToLow(West) || leadsToLow(South) || leadsToLow(North));
}

bool Session::canCrouch() const {
	return isWalking() && !me().isOnHoist && meshmaze::canCrouch(m_walls, me().walker, platformUnder());
}

bool Session::isByPlatform() const {
	const auto leadsUp = [&](int direction) { return m_walls.hasLink(me().cell, direction) && m_walls.raiseAt(m_walls.neighborOf(me().cell, direction)) - m_walls.raiseAt(me().cell) > 1; };
	return isWalking() && (leadsUp(East) || leadsUp(West) || leadsUp(South) || leadsUp(North));
}

bool Session::canReturn() const {
	return playerCount() == 1 && !isArena() && !isDescent() && !m_finished && me().cell != m_maze.start;
}

double Session::returnPenalty() const {
	const int steps = stepsFrom(m_layout, me().cell)[m_maze.start];
	return std::max(kHintPenalty, steps < kUnreachable ? steps * kReturnSeconds : 0);
}

void Session::returnToStart() {
	if (canReturn()) {
		m_seconds += returnPenalty();
		sendToStart(GameEvent::Returned);
	}
}

void Session::sendToStart(GameEvent reason) {
	const bool isFall = reason != GameEvent::TimeOut && reason != GameEvent::Returned; // al acabarse el tiempo vuelven todos, pero nadie cae
	if (isFall) {
		me().downfall = {bodyAt(1), me().look.yaw, 0, !hasGravity() || isInWater(), reason == GameEvent::BlownUp || reason == GameEvent::Crushed};
	}
	me().hurtAge = 1e6;
	// De vuelta al principio, sin mover a los demás. Los cristales, lo explorado y el reloj se quedan como estaban.
	if (isArena()) {
		isHorde() ? dropOut(reason) : fall(reason);
		return;
	}
	if (isDescent() && isFall) { // aquí no se vuelve a empezar
		if (!m_finished) {
			m_finished = m_hasLost = true;
			me().hearts = 0;
			tell(reason);
		}
		return;
	}
	m_timesCaught += reason != GameEvent::Returned;
	m_wasHurt = true;
	tell(reason);
	if (isFall) {
		tellOthers(GameEvent::PartnerCaught);
	}
	me().hearts = isDescent() ? me().hearts : std::max(me().hearts, fullHearts());
	me().heat = 0;
	me().dizziness = 0;
	me().air = 1;
	me().sink = me().previousSink = 0;
	const bool isBearer = m_idolBearer == m_who;
	m_hasIdol = m_hasIdol && !isBearer; // vuelve a su sitio
	for (const Missile& missile : m_missiles) {
		if (missile.kind == MissileKind::Knife && missile.isFlying()) {
			dropKnife(missile, false);
		}
	}
	m_missiles.clear();
	for (Item& item : m_items) {
		if (item.kind == ItemKind::Idol && isBearer) {
			item.takenBy = 0;
		} else if (throwableOf(item.kind) && !isDescent()) {
			item.takenBy &= ~(1u << m_who);
		}
	}
	if (!isDescent()) {
		me().throwables = {}; // y las botellas y las granadas al suyo: puede que sin ellas no haya forma de pasar
	}
	standAtStart();
	if (hasCompanion()) {
		m_friend->comeTo(layout(), me().cell); // vuelve con él
	}
	for (const int index : me().line) { // y las personas que ya ha rescatado
		m_survivors[index].comeTo(layout(), me().cell);
	}
	chooseRescue();
	releaseHunters();
	resetTriggers();
}

// ---------------------------------------------------------------------------------------------
// En una arena (aguantar oleadas, además, en horde.cpp)
// ---------------------------------------------------------------------------------------------

// Un sitio lejos de las personas y, si puede ser, donde no lo vean: de los mejores, uno al azar. `maze` es por dónde se mide y `placed`,
// cuántas están ya en su sitio; de `except` no hace falta alejarse. Cuanto menor sea `leastPart`, entre más se elige, y más cerca pueden estar.
int Session::chooseSpot(const Maze& maze, int placed, double leastPart, int except) {
	struct Spot {
		int cell;
		bool isSeen;
		int steps; // hasta la persona más cercana
	};
	std::vector<Spot> spots;
	for (const int cell : m_spots) {
		spots.push_back({cell, false, kUnreachable});
	}
	for (int number = 0; number < placed; ++number) {
		if (number == except || m_players[number].isAway()) {
			continue;
		}
		const std::vector<int> steps = stepsFrom(maze, m_players[number].cell);
		for (Spot& spot : spots) {
			spot.steps = std::min(spot.steps, steps[spot.cell]);
			spot.isSeen = spot.isSeen || canSee(m_walls, hasGravity(), m_players[number].cell, spot.cell, m_walls.longestSide());
		}
	}
	const auto isCutOff = [](const Spot& spot) { return spot.steps == kUnreachable; };
	if (!std::all_of(spots.begin(), spots.end(), isCutOff)) {
		std::erase_if(spots, isCutOff);
	}
	const auto isBetter = [](const Spot& one, const Spot& other) { return std::tuple(one.isSeen, -one.steps) < std::tuple(other.isSeen, -other.steps); };
	const Spot best = *std::min_element(spots.begin(), spots.end(), isBetter);
	std::erase_if(spots, [&](const Spot& spot) { return spot.isSeen != best.isSeen || spot.steps < leastPart * best.steps; });
	return spots[m_luck.below(static_cast<int>(spots.size()))].cell;
}

// Pone a la persona a la que se mira lejos de las demás. Al empezar se colocan de una en una: `placed` es cuántas están ya.
void Session::appear(int placed) {
	standAt(chooseSpot(m_maze, placed, 0.75, m_who));
}

// O al revés, lo más cerca que se pueda de esa.
void Session::appearBeside(int partner) {
	const std::vector<int> steps = stepsFrom(m_maze, m_players[partner].cell);
	const auto costOf = [&](int cell) {
		const bool isTaken = std::any_of(m_players.begin(), m_players.end(), [&](const Player& player) { return &player != &me() && !player.isAway() && player.cell == cell; });
		return std::pair(isTaken, steps[cell]);
	};
	standAt(*std::min_element(m_spots.begin(), m_spots.end(), [&](int one, int other) { return costOf(one) < costOf(other); }));
}

// La persona a la que se mira cae, y aparece en otro sitio con lo puesto. El punto es para quien la ha herido hace poco; si no ha sido
// nadie, lo pierde ella.
void Session::fall(GameEvent reason) {
	++m_timesCaught;
	const bool isOwnFault = me().blame <= 0;
	const int culprit = isOwnFault ? m_who : me().foe;
	m_players[culprit].points += isOwnFault ? -1 : 1;
	m_falls.push_back({m_who, culprit, me().foeWeapon});
	Player player = newcomer();
	player.points = me().points;
	player.falls = me().falls + 1;
	player.downfall = me().downfall;
	player.events = std::move(me().events);
	player.newsFrom = culprit;
	me() = std::move(player);
	tell(reason);
	if (!isOwnFault) {
		m_players[culprit].events.push_back(GameEvent::PartnerDowned);
		m_players[culprit].newsFrom = m_who;
	}
	appear(playerCount());
}

// Si la persona a la que se mira cae dentro de poco, habrá sido cosa de esa.
void Session::blame(int culprit, ItemKind weapon) {
	if (isVersus() && culprit >= 0 && culprit != m_who) {
		me().foe = culprit;
		me().foeWeapon = weapon;
		me().blame = kBlameSeconds;
	}
}

// Lo que vuelve a salir, y lo de cada manera de jugar.
void Session::stepArena(double seconds) {
	for (Fall& fall : m_falls) {
		fall.age += seconds;
	}
	std::erase_if(m_falls, [](const Fall& fall) { return fall.age > kFallSeconds; });
	for (Player& player : m_players) {
		player.shield = std::max(0.0, player.shield - seconds);
		player.blame = std::max(0.0, player.blame - seconds);
	}
	for (Item& item : m_items) {
		if (item.returnLeft > 0) {
			item.returnLeft = std::max(0.0, item.returnLeft - seconds);
			item.takenBy = item.returnLeft > 0 ? item.takenBy : 0;
		}
	}
	if (m_finished) {
		return;
	}
	if (isHorde()) {
		stepHorde(seconds);
		return;
	}
	const double left = secondsLeft();
	if (left > 0 && left < 10 && std::ceil(left) < std::ceil(left + seconds)) {
		tellAll(GameEvent::EscapeTick);
	}
	stepVersus();
}

// Cuántas personas siguen en la partida.
int Session::presentCount() const {
	return static_cast<int>(std::count_if(m_players.begin(), m_players.end(), [](const Player& player) { return !player.isGone; }));
}

// ¿Ha ganado alguien ya?
void Session::stepVersus() {
	const bool isTimeOver = m_rules.minutes > 0 && secondsLeft() <= 0 && !isTied();
	if (m_players[standings().front()].points >= m_rules.goal || isTimeOver || (playerCount() > 1 && presentCount() < 2)) {
		m_finished = true;
		tellAll(GameEvent::MatchOver);
	}
}

std::vector<int> Session::standings() const {
	std::vector<int> order(m_players.size());
	std::iota(order.begin(), order.end(), 0);
	const auto rankOf = [&](int number) { return std::tuple(m_players[number].isGone, -m_players[number].points, m_players[number].falls); };
	std::stable_sort(order.begin(), order.end(), [&](int one, int other) { return rankOf(one) < rankOf(other); });
	return order;
}

bool Session::isTied() const {
	const std::vector<int> order = standings();
	return order.size() > 1 && !m_players[order[1]].isGone && m_players[order[0]].points == m_players[order[1]].points;
}

// Los que iban a por él, a su sitio.
void Session::releaseHunters() {
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		if (m_preys[i] == m_who) {
			m_guards[i].reset(m_maze);
		}
	}
	releaseSpiderlings();
}

void Session::releaseSpiderlings() {
	for (std::size_t i = 0; i < m_spiderlings.size(); ++i) {
		if (m_spiderlingPreys[i] == m_who) {
			m_spiderlings[i].reset(m_tunnels);
		}
	}
}

// La primera de las pequeñas de esa araña; las demás van detrás.
std::size_t Session::firstDaughterOf(std::size_t spider) const {
	std::size_t mothers = 0;
	for (std::size_t i = 0; i < spider; ++i) {
		mothers += isSpider(i) ? 1 : 0;
	}
	return mothers * kBroodSize;
}

void Session::stepSpiderlings(double seconds) {
	std::size_t next = 0;
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		for (int number = 0; number < kBroodSize && isSpider(i); ++number) {
			Spiderling& spiderling = m_spiderlings[next];
			int& prey = m_spiderlingPreys[next++];
			prey = m_who = spiderling.isClinging() ? prey : nearestTo(spiderling.position());
			const Vec3 aim = basisOf({me().look.yaw, hasGravity() ? 0 : me().look.pitch}).forward; // al andar, se mire al suelo o al frente
			const Vec3 way = spiderling.position() - me().position;
			const bool isInBeam = dot(way, aim) > kBeamCosine * length(way) &&
								  canSee(m_walls, false, me().cell, m_maze.indexAt(spiderling.position()), kBeamCells);
			const bool isLit = (me().isFlashlightOn && (spiderling.isClinging() || isInBeam)) || isInWater(); // el agua también las suelta
			if (spiderling.step({m_tunnels, m_walls, hasGravity(), m_guards[i].position(), me().position, isLit, sightFrom(spiderling.position())}, seconds)) {
				tell(GameEvent::SpiderlingLanded);
			}
		}
	}
	m_who = 0;
}

// A cuántas celdas lo ven donde está. Un fogonazo lo descubre igual que la linterna. `seesInDark`: para quien lo busca, como a plena luz.
int Session::sightHere(bool seesInDark) const {
	if (m_cheats.has(Cheat::Flight) || isWaiting()) {
		return -1;
	}
	if ((hasPower(Power::Invisibility) && !isFlashing()) || isInWater()) {
		return 0;
	}
	const int sight = seesInDark ? kGuardSight : sightAt(lightHere(), me().isFlashlightOn || isFlashing());
	return isCrouched() ? (sight + 1) / 2 : sight; // agachado, desde la mitad de lejos
}

// Y a cuántas lo ve quien está en ese punto: con niebla en medio, menos; y agachado detrás de un muro bajo, a ninguna.
int Session::sightFrom(const Vec3& position, bool seesInDark) const {
	constexpr double kOverhead = 0.7; // una cámara, desde el techo, sí mira por encima
	if (isCrouched() && position[1] - std::floor(position[1]) - m_layout.raiseUnder(position) < kOverhead && isBehindLowWall(m_layout, m_layout.indexAt(position), me().cell)) {
		return -1;
	}
	const int sight = sightHere(seesInDark);
	return isFogBetween(m_now, m_maze.indexAt(position), me().cell) ? std::min(sight, kFogSight) : sight;
}

// Y a cuántas, ese vigilante: algunos ven a oscuras, y otros, lo que alumbran con su linterna.
int Session::sightOf(const Guard& guard) const {
	const std::vector<int> beam = listBeam(guard);
	const bool isLit = std::find(beam.begin(), beam.end(), me().cell) != beam.end();
	return sightFrom(guard.position(), isLit || guard.eyes() == Eyes::Night);
}

std::vector<int> Session::listBeam(const Guard& guard) const {
	if (guard.eyes() != Eyes::Flashlight || !guard.isAlive()) {
		return {};
	}
	return listBeam(m_maze.indexAt(guard.position()), guard.facing());
}

std::vector<int> Session::listBeam(int cell, int direction) const {
	std::vector<int> beam = listAhead(m_walls, cell, direction, kGuardSight);
	beam.insert(beam.begin(), cell);
	const bool isNeeded = std::any_of(beam.begin(), beam.end(), [&](int lit) { return m_lights[lit] != Light::Lit; });
	return isNeeded ? beam : std::vector<int>{};
}

// ¿Está a oscuras y no ve por dónde va? Si persigue a alguien con la linterna encendida, esa luz lo guía. En ese momento le toca a su presa.
bool Session::isBlind(const Guard& guard) const {
	return guard.eyes() == Eyes::Plain && m_lights[m_maze.indexAt(guard.position())] == Light::Dark && !(guard.isChasing() && me().isFlashlightOn);
}

bool Session::isNightWatched() const {
	return std::any_of(m_guards.begin(), m_guards.end(), [](const Guard& guard) { return guard.isAlive() && guard.eyes() == Eyes::Night; });
}

std::optional<Weapon> Session::weapon() const {
	if (hasWeapon(me().weapon)) {
		return me().weapon;
	}
	for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
		if (me().hasWeapon[weapon]) {
			return static_cast<Weapon>(weapon);
		}
	}
	return std::nullopt;
}

void Session::changeWeapon(int step) {
	const std::optional<Weapon> held = weapon();
	if (!held) {
		return;
	}
	int next = static_cast<int>(*held);
	do {
		next = (next + step + kWeaponCount) % kWeaponCount;
	} while (!hasWeapon(static_cast<Weapon>(next)));
	takeOut(static_cast<Weapon>(next));
}

void Session::takeOut(Weapon weapon) {
	if (hasWeapon(weapon) && weapon != this->weapon() && !m_finished) {
		me().weapon = weapon;
		me().drawAge = 0;
		me().isKnifeAway = false;
		me().reload = std::max(me().reload, kDrawSeconds); // cambiar no sirve para disparar antes
		tell(GameEvent::WeaponChanged);
	}
}

Weapon Session::weaponOfKey(int key) const {
	constexpr Weapon kPairs[][2] = {{Weapon::Pistol, Weapon::Pistols}, {Weapon::Shotgun, Weapon::DoubleShotgun}, {Weapon::Axe, Weapon::Knife}, {Weapon::Plasma, Weapon::Rifle}};
	if (key >= static_cast<int>(std::size(kPairs))) {
		return static_cast<Weapon>(key);
	}
	const auto [first, second] = kPairs[key];
	return hasWeapon(second) && (!hasWeapon(first) || weapon() == first) ? second : first;
}

void Session::shoot() {
	const std::optional<Weapon> held = weapon();
	if (!held || me().reload > 0) {
		return;
	}
	const WeaponTraits& traits = traitsOf(*held);
	if (!isLoaded(*held)) {
		// Sin munición saca otra. El lanzacohetes no: de cerca, es peligroso cogerlo sin querer.
		constexpr Weapon kSpares[] = {Weapon::Shotgun, Weapon::DoubleShotgun, Weapon::Pistols, Weapon::Pistol, Weapon::Plasma, Weapon::Rifle, Weapon::Axe, Weapon::Knife};
		const auto spare = std::find_if(std::begin(kSpares), std::end(kSpares), [&](Weapon weapon) { return hasWeapon(weapon) && isLoaded(weapon); });
		if (spare != std::end(kSpares)) {
			takeOut(*spare);
		} else {
			me().reload = kEmptySeconds;
			tell(GameEvent::GunEmpty);
		}
		return;
	}
	me().ammo[static_cast<int>(*held)] -= traits.needsAmmo() && !hasEndlessAmmo() ? traits.each : 0;
	me().shield = 0; // a salvo no se dispara
	me().reload = traits.seconds;
	me().shotAge = 0;
	me().isKnifeAway = false;
	constexpr GameEvent kShots[] = {GameEvent::PistolFired, GameEvent::ShotgunFired, GameEvent::AxeSwung, GameEvent::PlasmaFired, GameEvent::RocketFired, GameEvent::PistolFired, GameEvent::AxeSwung, GameEvent::DoubleShotgunFired, GameEvent::RifleFired}; // en el orden de Weapon
	static_assert(std::size(kShots) == kWeaponCount);
	tellNear(kShots[static_cast<int>(*held)]);
	if (traits.speed > 0) {
		launch(*held);
	} else if (strikeWith(*held) && traits.reach > 0) {
		tell(GameEvent::AxeStuck);
	}
	me().isLeftNext = traits.sway > 0 && !me().isLeftNext;
	if (traits.noise > 0) {
		makeNoise(me().cell, traits.noise);
	}
}

void Session::launch(Weapon weapon) {
	m_missiles.push_back({
		.kind = weapon == Weapon::Launcher ? MissileKind::Rocket : MissileKind::Plasma,
		.thrower = std::nullopt,
		.shooter = m_who,
		.damage = damageOf(weapon),
		.position = positionAt(1),
		.previous = positionAt(1),
		.direction = basisOf(me().look).forward,
	});
}

void Session::throwHeld() {
	weapon() == Weapon::Knife ? throwKnife() : throwThing();
}

// Se queda sin él hasta que vaya a recogerlo, y saca otra arma, si la tiene. No hace ruido.
void Session::throwKnife() {
	if (m_finished || me().reload > 0) {
		return;
	}
	m_started = true;
	me().shield = 0;
	me().hasWeapon[static_cast<int>(Weapon::Knife)] = false;
	me().weapon = weapon().value_or(Weapon::Knife);
	me().drawAge = 0;
	me().reload = kThrowSeconds;
	me().isKnifeAway = true;
	m_missiles.push_back({
		.kind = MissileKind::Knife,
		.thrower = std::nullopt,
		.shooter = m_who,
		.damage = kKnifeDamage * (hasPower(Power::Strength) ? kStrength : 1),
		.lastCell = me().cell,
		.position = positionAt(1),
		.previous = positionAt(1),
		.direction = basisOf(me().look).forward,
	});
	tell(GameEvent::BottleThrown);
}

// Cae al suelo donde ha dado, algo hacia el medio de la celda, para que no quede dentro de una pared. En el aire de una sala alta, en unos
// peldaños o en el hueco de un montacargas sigue cayendo. Y si ha ido a parar adonde no se puede ir, cae en lo último de su camino a donde sí.
void Session::dropKnife(const Missile& knife, bool isOutside) {
	const auto findFloor = [&](int cell) {
		for (int below = m_walls.neighborOf(cell, Down); hasGravity() && below >= 0; below = m_walls.neighborOf(cell, Down)) {
			if (!m_walls.hasAir(cell, Down) && !(m_walls.hasLink(cell, Down) && m_walls.opensWide(below))) {
				break;
			}
			cell = below;
		}
		return cell;
	};
	const int struck = isOutside ? -1 : findFloor(m_walls.indexAt(knife.position));
	const bool isWithinReach = struck >= 0 && stepsFrom(m_maze, m_players[knife.shooter].cell)[struck] < kUnreachable;
	const int cell = isWithinReach ? struck : findFloor(knife.lastCell);
	Vec3 place = m_layout.middleOf(cell);
	if (isWithinReach && !m_layout.isInStair(cell)) {
		place[0] += (knife.position[0] - place[0]) / 2;
		place[2] += (knife.position[2] - place[2]) / 2;
	}
	if (hasGravity() && m_layout.hasLink(cell, Down) && !m_layout.isInStair(cell) && isInHatch(place)) {
		place = m_layout.middleOf(cell) + Vec3{-0.2, 0, -0.2}; // al lado de la trampilla
	}
	const Item item = {.kind = ItemKind::Knife, .cell = cell, .position = place, .isLoose = true};
	// En vez de juntar uno por cada vez que se lanza, se usa el sitio de otro que ya se recogió. En una arena vuelven a salir puñales, así
	// que si ya hay uno tirado por persona, desaparece el primero.
	const bool isFull = isArena() && std::count_if(m_items.begin(), m_items.end(), [](const Item& other) { return other.isThrown(); }) >= playerCount();
	auto old = std::find_if(m_items.begin(), m_items.end(), [](const Item& other) { return other.isThrown() && other.takenBy != 0; });
	old = old == m_items.end() && isFull ? std::find_if(m_items.begin(), m_items.end(), [](const Item& other) { return other.isThrown(); }) : old;
	old == m_items.end() ? m_items.push_back(item) : void(*old = item);
}

std::optional<Throwable> Session::throwable() const {
	for (int step = 0; step < kThrowableCount; ++step) { // si se le ha acabado la que eligió, la siguiente
		const auto kind = static_cast<Throwable>((static_cast<int>(me().throwable) + step) % kThrowableCount);
		if (hasThrowable(kind)) {
			return kind;
		}
	}
	return std::nullopt;
}

void Session::pickThrowable(int step) {
	const std::optional<Throwable> held = throwable();
	if (!held || m_finished) {
		return;
	}
	int next = static_cast<int>(*held);
	do {
		next = (next + step + kThrowableCount) % kThrowableCount;
	} while (!hasThrowable(static_cast<Throwable>(next)));
	me().throwable = static_cast<Throwable>(next);
	if (me().throwable != *held) {
		tell(GameEvent::ThrowableChanged);
	}
}

void Session::throwThing() {
	const std::optional<Throwable> kind = throwable();
	if (m_finished || !kind || me().reload > 0) {
		return;
	}
	m_started = true; // se puede lanzar desde el inicio, sin dar un paso
	me().throwables[static_cast<int>(*kind)] -= hasEndlessAmmo() ? 0 : 1;
	me().reload = kThrowSeconds;
	me().shield = *kind == Throwable::Grenade ? 0 : me().shield; // a salvo no se ataca
	const Vec3 forward = basisOf(me().look).forward;
	m_missiles.push_back({
		.kind = missileOf(*kind),
		.thrower = std::nullopt,
		.shooter = m_who,
		.damage = 0,
		.position = positionAt(1),
		.previous = positionAt(1),
		.direction = forward,
		.velocity = lobTowards(forward, hasGravity()),
	});
	tell(GameEvent::BottleThrown);
}

// Una botella se rompe contra eso (ver hurtTarget). A un barril no lo enciende. Al vigilante que le da no le hace daño, pero
// ya sabe quién ha sido; los demás van a mirar donde ha sonado.
void Session::smash(const Missile& bottle, int target) {
	const int firstBarrel = static_cast<int>(m_guards.size() + m_spiderlings.size());
	if (target < firstBarrel || target >= firstBarrel + static_cast<int>(m_barrels.size())) {
		hurtTarget(target, bottle.damage, 1, bottle.shooter);
	}
	makeNoise(m_walls.indexAt(bottle.position), kBottleNoise);
	tellAll(GameEvent::BottleBroken);
}

// Las armas que dan al instante. Devuelve false si no han dado en nada, ni en una pared.
bool Session::strikeWith(Weapon weapon) {
	const double reach = traitsOf(weapon).reach;
	bool isStuck = false;
	std::optional<GameEvent> worst; // un solo suceso por disparo, aunque den varios perdigones
	std::vector<int> wounds(m_players.size(), 0); // y lo que se llevan las demás personas, junto
	const std::vector<Hit> hits = traceWeapon(weapon);
	for (Hit hit : hits) {
		const Vec3 way = hit.position - positionAt(1);
		isStuck = breakGlassAlong(hit, positionAt(1), way * (1 / std::max(length(way), 1e-6)), reach > 0 ? reach : kEndless) > 0 || isStuck;
		if (hit.isOutside || (reach > 0 && length(way) > reach)) {
			continue;
		}
		isStuck = true;
		const auto pellets = std::count_if(hits.begin(), hits.end(), [&](const Hit& other) { return other.target == hit.target; });
		const bool isHeavy = pellets * damageOf(weapon) >= kFinishingBlow; // cuentan todos los perdigones que le han dado
		if (const std::optional<GameEvent> event = hurtTarget(hit.target, damageOf(weapon), traitsOf(weapon).surprise, m_who, isHeavy)) {
			worst = worst == GameEvent::EnemyKilled ? worst : event;
		}
		const int guards = static_cast<int>(m_guards.size());
		const bool isSpiderling = hit.target >= guards && hit.target < guards + static_cast<int>(m_spiderlings.size());
		if (isSpiderling) {
			hit.position = m_spiderlings[hit.target - guards].position() - Vec3{0, hasGravity() ? 0.4 : 0, 0}; // anda por el suelo
		}
		const int partner = playerAt(hit.target);
		if (partner >= 0) {
			wounds[partner] += damageOf(weapon);
		}
		m_impacts.push_back({hit.position, partner >= 0 || isBleeding(hit.target)});
		if (hit.target < 0) {
			breakMirrorAt(hit.position);
		}
	}
	if (const int downed = findDowned(weapon); !worst && downed >= 0) {
		m_guards[downed].finish();
		m_impacts.push_back({m_guards[downed].position() - Vec3{0, hasGravity() ? 0.35 : 0, 0}, true});
		worst = GameEvent::EnemyKilled;
		isStuck = true;
	}
	if (worst) {
		tell(*worst);
	}
	for (int number = 0; number < playerCount(); ++number) {
		if (wounds[number] > 0) {
			shootPartner(number, m_who, wounds[number], itemOf(weapon));
		}
	}
	return isStuck;
}

// El zombi derribado que tiene delante, al alcance de un hacha o de un puñal: se lo puede rematar en el suelo. O -1.
int Session::findDowned(Weapon weapon) const {
	constexpr double kStoop = 0.25;	  // se agacha un poco: llega más lejos que a uno de pie
	constexpr double kNarrowest = 0.6; // el coseno de lo que puede estar a un lado
	const double reach = traitsOf(weapon).reach;
	const Vec3 ahead = basisOf({me().look.yaw, 0}).forward;
	const auto isWithin = [&](const Guard& guard) {
		const int cell = m_walls.indexAt(guard.position());
		const Vec3 way = guard.position() - me().position;
		const double distance = std::hypot(way[0], way[2]);
		const bool isBeside = cell == me().cell || (m_walls.areLinked(me().cell, cell) && m_walls.cellOf(cell)[1] == m_walls.cellOf(me().cell)[1]);
		return guard.isDown() && isBeside && distance < reach + kStoop && dot(way, ahead) >= kNarrowest * distance;
	};
	const auto found = reach > 0 ? std::find_if(m_guards.begin(), m_guards.end(), isWithin) : m_guards.end();
	return found == m_guards.end() ? -1 : static_cast<int>(found - m_guards.begin());
}

// Una persona le ha dado a otra.
void Session::shootPartner(int number, int shooter, int damage, ItemKind weapon) {
	const int watched = std::exchange(m_who, number);
	if (me().truce <= 0) {
		me().truce = isVersus() ? kVersusTruce : kTruceSeconds;
		me().newsFrom = shooter;
		blame(shooter, weapon);
		const int timesCaught = m_timesCaught;
		if (!breakArmor()) {
			const int hearts = isVersus() ? std::min(kDeadliestShot, 1 + damage / 2) : damage >= kHeavyBlow ? 2 : 1;
			loseHearts(hearts, GameEvent::HurtByPartner, GameEvent::DownedByPartner);
		}
		if (const bool isDowned = m_timesCaught > timesCaught; !isDowned || !isVersus()) { // si no, ya lo ha dicho fall()
			m_players[shooter].events.push_back(isDowned ? GameEvent::PartnerDowned : GameEvent::PartnerHurt);
			m_players[shooter].newsFrom = number;
		}
	}
	m_who = watched;
}

int Session::damageOf(Weapon weapon) const {
	return traitsOf(weapon).damage * (hasPower(Power::Strength) ? kStrength : 1);
}

// Esa persona le da a uno de los de listTargets o, detrás de ellos, a uno de los de listBreakable. Si es una criatura, dice si la ha
// matado o solo la ha herido.
std::optional<GameEvent> Session::hurtTarget(int target, int damage, int surprise, int shooter, bool isHeavy) {
	auto number = static_cast<std::size_t>(target);
	if (target < 0) {
		return std::nullopt;
	}
	if (number < m_guards.size()) {
		Guard& guard = m_guards[number];
		const bool wasAlive = guard.isAlive();
		guard.hurt(damage * (guard.isUnready() ? surprise : 1), isHeavy);
		noteWound(number, shooter);
		return isInvincible(guard.kind()) ? GameEvent::EnemyUnharmed : wasAlive && !guard.isAlive() ? GameEvent::EnemyKilled : GameEvent::EnemyHurt;
	}
	number -= m_guards.size();
	if (number < m_spiderlings.size()) {
		m_spiderlings[number].die();
		return GameEvent::EnemyKilled;
	}
	number -= m_spiderlings.size();
	if (number < m_barrels.size()) {
		m_barrels[number].ignite(shooter);
	} else if (number -= m_barrels.size(); number < m_players.size()) {
		return std::nullopt; // eso va aparte (shootPartner)
	} else if (number -= m_players.size(); number < m_fragileProps.size()) {
		breakProp(m_fragileProps[number]);
	} else if (number -= m_fragileProps.size(); number < m_cameras.size()) {
		if (SecurityCamera& camera = m_cameras[number]; !camera.isBroken()) {
			camera.smash();
			m_impacts.push_back({camera.position()});
		}
	} else if (number -= m_cameras.size(); !m_locks[number].isOpen) {
		m_impacts.push_back({m_leverPositions[number]});
		pullLever(static_cast<int>(number));
	}
	return std::nullopt;
}

// ¿Es una criatura a la que se puede herir? Un perseguidor solo echa chispas.
bool Session::isBleeding(int target) const {
	const int guards = static_cast<int>(m_guards.size());
	return target >= 0 && target < guards + static_cast<int>(m_spiderlings.size()) && (target >= guards || !isInvincible(m_guards[target].kind()));
}

// Qué persona es ese blanco, o -1 si no lo es.
int Session::playerAt(int target) const {
	const int number = target - static_cast<int>(m_guards.size() + m_spiderlings.size() + m_barrels.size());
	return number >= 0 && number < playerCount() ? number : -1;
}

// ¿Puede darle una persona a otra? Jugando juntas, en el inicio y en la salida, no: ahí es donde se espera.
bool Session::canShoot(int shooter, int number) const {
	const Player& player = m_players[number];
	const bool isWaitingThere = (player.cell == m_maze.start && !isArena()) || (player.isAtExit && !isExitClosed());
	const bool isSpared = player.shield > 0 || (!isVersus() && (!m_rules.hasFriendlyFire || isWaitingThere));
	return number != shooter && !player.isAway() && !isSpared && !isUntouchable();
}

// Rompe los vidrios que cruza antes de llegar a esa distancia. Devuelve cuántas ventanas ha cruzado.
int Session::breakGlassAlong(const Hit& hit, const Vec3& from, const Vec3& aim, double range) {
	int count = 0;
	for (const Hit::Crossing& crossing : hit.windows) {
		const int axis = axisOf(crossing.direction);
		const double plane = centerOf(m_walls.cellOf(crossing.cell))[axis] + 0.5 * signOf(crossing.direction);
		if ((plane - from[axis]) / aim[axis] <= range) {
			breakGlass(crossing.cell, crossing.direction);
			++count;
		}
	}
	return count;
}

void Session::breakGlass(int cell, int direction) {
	const WindowPlan place = windowAt(m_layout, cell, direction);
	for (Window& window : m_windows) {
		if (window.cell == place.cell && window.direction == place.direction && window.glass == Window::Glass::Whole) {
			window.glass = Window::Glass::Broken;
			tellAll(GameEvent::GlassBroken);
		}
	}
}

void Session::breakProp(FragileProp& prop) {
	if (prop.isBroken) {
		return; // otro perdigón del mismo tiro
	}
	prop.isBroken = true;
	tellAll(GameEvent::PropBroken);
	for (int puff = 0; puff < 4; ++puff) {
		const Vec3 place = {0.06 * (puff % 2 ? 1 : -1), -0.1 - 0.09 * puff, 0.06 * (puff / 2 ? 1 : -1)}; // de media altura al suelo
		m_impacts.push_back({prop.position + place, false, -0.03 * puff});
	}
	if (const std::optional<ItemKind> kind = surpriseIn(m_blueprint, prop.prop)) {
		// Cae a medio camino del centro: a la vista y sin meterse en la pared.
		const Vec3 center = m_maze.middleOf(prop.prop.cell);
		m_items.push_back({.kind = *kind, .cell = prop.prop.cell, .position = center + (prop.position - center) * 0.5, .isLoose = true});
	}
}

// Si un tiro acaba en un espejo, lo rompe. A los demás adornos basta con acercarse; un espejo es plano, y hay que darle.
void Session::breakMirrorAt(const Vec3& point) {
	for (FragileProp& fragile : m_fragileProps) {
		if (fragile.prop.kind == PropKind::Mirror && isOnMirror(layout(), fragile.prop, point)) {
			breakProp(fragile);
		}
	}
}

// Los barriles que arden acaban por explotar, y cada uno puede encender a otros.
void Session::stepBarrels(double seconds) {
	for (Barrel& barrel : m_barrels) {
		barrel.seconds += seconds;
		if (barrel.state == Barrel::State::Burning && barrel.seconds >= kFuseSeconds) {
			barrel.state = Barrel::State::Gone;
			barrel.seconds = 0;
			explode(barrel.position, barrel.culprit, ItemKind::Barrel);
		} else if (isArena() && barrel.state == Barrel::State::Gone && barrel.seconds >= kBarrelReturn) {
			barrel.state = Barrel::State::Whole;
		}
	}
}

// Un barril, un cohete o una granada, en ese punto. Primero caen las paredes agrietadas y los vidrios que tenga cerca. Después se ve a quién
// alcanza, también al otro lado de lo que acaba de caer. Sin fuego amigo, un cohete o una granada solo hieren a quien los ha lanzado; un barril, a
// cualquiera. `culprit` es de quién es la culpa, o -1.
void Session::explode(const Vec3& position, int culprit, ItemKind weapon) {
	tellAll(GameEvent::Exploded);
	const int cell = m_walls.indexAt(position);
	const std::vector<int> nearby = listBlastCells(m_walls, cell);
	for (Secret& secret : m_secrets) {
		if (secret.isCracked && !secret.isFound && isInBlast(m_walls, nearby, secret.cell, secret.direction)) {
			breakWall(secret);
		}
	}
	for (const int beside : nearby) {
		for (const int direction : {East, West, South, North}) {
			breakGlass(beside, direction);
		}
	}

	const std::vector<int> cells = listBlastCells(m_walls, cell);
	const auto isInside = [&](int place) { return std::find(cells.begin(), cells.end(), place) != cells.end(); };
	const auto isReached = [&](const Vec3& point) { return length(point - position) < kBlastReach && isInside(m_walls.indexAt(point)); };
	bool isWound = false;
	bool isKill = false;
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		if (Guard& guard = m_guards[i]; guard.isAlive() && isReached(guard.position())) {
			guard.hurt(kBlastDamage);
			noteWound(i, culprit);
			if (!isInvincible(guard.kind())) {
				(guard.isAlive() ? isWound : isKill) = true;
			}
		} else if (guard.isDown() && isReached(guard.position())) {
			guard.finish();
		}
	}
	for (Spiderling& spiderling : m_spiderlings) {
		if (spiderling.isAlive() && isReached(spiderling.position())) {
			spiderling.die();
			isKill = true;
		}
	}
	if (isKill || isWound) {
		tellAll(isKill ? GameEvent::EnemyKilled : GameEvent::EnemyHurt);
	}
	for (Bystander& person : m_bystanders) {
		if (person.isAlive() && isReached(person.position())) {
			kill(person);
		}
	}
	for (FragileProp& prop : m_fragileProps) {
		if (isReached(prop.position)) {
			breakProp(prop);
		}
	}
	for (SecurityCamera& camera : m_cameras) {
		if (isInside(camera.cell())) {
			camera.smash();
		}
	}
	for (std::size_t i = 0; i < m_locks.size(); ++i) {
		if (m_locks[i].isTarget && !m_locks[i].isOpen && isInside(m_locks[i].keyCell)) {
			pullLever(static_cast<int>(i));
		}
	}
	for (Barrel& other : m_barrels) {
		if (isInside(other.cell)) { // al de al lado, siempre: esté en la esquina que esté
			other.ignite(culprit);
		}
	}
	makeNoise(cell, kBlastNoise);
	forEach([&] {
		const bool isSpared = !isVersus() && !m_rules.hasFriendlyFire && weapon != ItemKind::Barrel && culprit != m_who;
		if (isSpared || isSafe() || !isReached(me().position)) {
			return;
		}
		blame(culprit, weapon);
		if (!breakArmor()) {
			loseHearts((length(me().position - position) < kBlastClose ? 2 : 1) + (isVersus() ? 1 : 0), GameEvent::Blasted, GameEvent::BlownUp);
		}
	});
}

// Con el último, vuelve al principio.
void Session::loseHearts(int count, GameEvent reason, GameEvent lastReason) {
	me().hearts -= count;
	me().hurtAge = 0;
	m_wasHurt = true;
	if (me().hearts > 0) {
		tell(reason);
	} else {
		sendToStart(lastReason);
	}
}

// La armadura se lleva el golpe en su lugar, si la tiene. Al romperse aturde a los que están al lado: da tiempo a escapar.
bool Session::breakArmor() {
	if (!me().hasArmor) {
		return false;
	}
	me().hasArmor = false;
	for (Guard& guard : m_guards) {
		if (guard.isAlive() && length(guard.position() - me().position) < kShatterReach) {
			guard.rest();
		}
	}
	tell(GameEvent::ArmorBroken);
	return true;
}

// Una pared agrietada cae de golpe, entre una nube de polvo.
void Session::breakWall(Secret& secret) {
	secret.isFound = true;
	secret.openness = 1;
	openSecret(secret);
	tellAll(GameEvent::SecretFound);
	const int axis = axisOf(secret.direction);
	for (int puff = 0; puff < 12; ++puff) {
		Vec3 point = centerOf(m_layout.cellOf(secret.cell));
		point[axis] += signOf(secret.direction) * 0.5;
		point[1] += 0.28 * (puff % 4) - 0.4;
		point[2 - axis] += 0.35 * (puff / 4 - 1) + 0.1 * (puff % 2);
		m_impacts.push_back({point, false, -0.03 * (puff * 5 % 12)}); // unas motas salen algo después que otras
	}
}

// Donde estaba la pared, ahora hay un paso, y para siempre.
void Session::openSecret(const Secret& secret) {
	setPassage(secret.cell, secret.direction, true);
}

// Abre o cierra ese paso para todo el mundo.
void Session::setPassage(int cell, int direction, bool isOpen) {
	for (Maze* maze : {&m_layout, &m_maze, &m_walls}) {
		setLink(*maze, cell, direction, isOpen);
	}
	layRoad(cell, direction);
	for (Character& character : m_characters) {
		character.setPassage(cell, direction, isOpen);
	}
}

// ¿Por ese paso pueden ir los vigilantes, las arañas y los voladores? Según lo que haya a los dos lados.
void Session::layRoad(int cell, int direction) {
	const int beyond = m_layout.neighborOf(cell, direction);
	const bool isDry = m_layout.hasLink(cell, direction) && !isDeep(m_now.waters[cell]) && !isDeep(m_now.waters[beyond]);
	const bool isByShaft = m_layout.isInShaft(cell) || m_layout.isInShaft(beyond);
	const bool isLow = m_layout.isLow(cell) || m_layout.isLow(beyond);
	setLink(m_tunnels, cell, direction, isDry && !isByShaft);
	setLink(m_roads, cell, direction, isDry && !isByShaft && !isLow);
	setLink(m_skies, cell, direction, isDry && !isLow);
}

bool Session::isByBarrel() const {
	return weapon().has_value() && std::any_of(m_barrels.begin(), m_barrels.end(), [&](const Barrel& barrel) {
		return barrel.state == Barrel::State::Whole && length(barrel.position - me().position) < kBarrelNotice && canSee(m_walls, hasGravity(), me().cell, barrel.cell, 4);
	});
}

// A quién puede dar esa persona: los vigilantes, las arañas pequeñas, los barriles y las demás personas, en ese orden.
std::vector<Target> Session::listTargets(int shooter) const {
	constexpr double kNobody = -1; // con este radio no se le puede dar: a los muertos y a las que lleva encima
	std::vector<Target> targets;
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		targets.push_back({m_guards[i].position(), !m_guards[i].isAlive() ? kNobody : isSpider(i) || m_guards[i].kind() == GuardKind::Boss ? kSpiderRadius : kGuardRadius});
	}
	for (const Spiderling& spiderling : m_spiderlings) {
		targets.push_back({spiderling.position(), spiderling.isAlive() && !spiderling.isClinging() ? kSpiderlingRadius : kNobody});
	}
	for (const Barrel& barrel : m_barrels) {
		targets.push_back({barrel.position, barrel.state == Barrel::State::Whole ? kBarrelRadius : kNobody});
	}
	for (int number = 0; number < playerCount(); ++number) {
		targets.push_back({m_players[number].position, canShoot(shooter, number) ? kPlayerRadius : kNobody, true});
	}
	return targets;
}

// Y los adornos que se rompen, las cámaras y las dianas. No cuentan los que quedan detrás: el jugador puede tener uno pegado a la espalda. Tampoco los
// espejos, que van aparte (breakMirrorAt), ni las palancas, que no son dianas.
std::vector<Target> Session::listBreakable(const Vec3& from, const Vec3& aim) const {
	std::vector<Target> fragile;
	for (const FragileProp& prop : m_fragileProps) {
		const bool isOut = prop.isBroken || prop.prop.kind == PropKind::Mirror || dot(prop.position - from, aim) <= 0;
		fragile.push_back({prop.position, isOut ? -1 : kFragileRadius});
	}
	for (const SecurityCamera& camera : m_cameras) {
		const bool isOut = camera.isBroken() || dot(camera.position() - from, aim) <= 0;
		fragile.push_back({camera.position(), isOut ? -1 : kCameraRadius});
	}
	for (std::size_t i = 0; i < m_locks.size(); ++i) {
		const bool isOut = !m_locks[i].isTarget || m_locks[i].isOpen || dot(m_leverPositions[i] - from, aim) <= 0;
		fragile.push_back({m_leverPositions[i], isOut ? -1 : kTargetRadius});
	}
	return fragile;
}

// Dónde daría cada bala si disparase ahora.
double Session::swayOf(Weapon weapon) const {
	const WeaponTraits& traits = traitsOf(weapon);
	return traits.hasScope && me().isAiming ? 0 : traits.sway;
}

std::vector<Hit> Session::traceWeapon(Weapon weapon) const {
	const Vec3 eye = positionAt(1);
	const std::vector<Target> targets = listTargets(m_who);
	// Los adornos van aparte: ni paran una bala que iba a dar a alguien, ni se les perdona la puntería.
	const std::vector<Target> fragile = listBreakable(eye, basisOf(me().look).forward);
	const WeaponTraits& traits = traitsOf(weapon);
	std::vector<Hit> hits;
	for (int pellet = 0; pellet < traits.pellets; ++pellet) {
		// En abanico, siempre el mismo: a los lados y, un poco, arriba y abajo.
		const double side = pellet - (traits.pellets - 1) / 2.0;
		const double rise = traits.pellets > 1 ? 0.25 * (pellet * 5 % traits.pellets - traits.pellets / 2) : 0;
		const double sway = me().isLeftNext ? -swayOf(weapon) : swayOf(weapon);
		const Vec3 aim = basisOf({me().look.yaw + side * traits.spread + sway, me().look.pitch + rise * traits.spread}).forward;
		hits.push_back(traceShot(m_walls, hasGravity(), eye, aim, targets, traits.help));
		if (hits.back().target < 0) {
			Hit hit = traceShot(m_walls, hasGravity(), eye, aim, fragile);
			hit.target += hit.target < 0 ? 0 : static_cast<int>(targets.size()); // detrás de los demás
			hits.back() = hit;
		}
	}
	return hits;
}

bool Session::isOnTarget() const {
	const std::optional<Weapon> held = weapon();
	if (!held) {
		return false;
	}
	const std::vector<Hit> hits = traceWeapon(*held);
	const auto count = static_cast<int>(m_guards.size() + m_spiderlings.size() + m_barrels.size()); // ni los adornos ni, si juegan juntas, las demás personas cuentan
	const int cameras = count + playerCount() + static_cast<int>(m_fragileProps.size());
	const double reach = traitsOf(*held).reach;
	return findDowned(*held) >= 0 || std::any_of(hits.begin(), hits.end(), [&](const Hit& hit) {
		if (const int person = playerAt(hit.target); isVersus() && person >= 0) {
			const bool isInvisible = m_players[person].powerLeft[static_cast<int>(Power::Invisibility)] > 0;
			return !isInvisible && (reach == 0 || length(hit.position - me().position) <= reach);
		}
		if (hit.target >= 0 && hit.target < static_cast<int>(m_guards.size()) && m_guards[hit.target].isUnseen()) {
			return false; // la mira no delata a un espectro
		}
		return ((hit.target >= 0 && hit.target < count) || hit.target >= cameras) && (reach == 0 || length(hit.position - me().position) <= reach);
	});
}

// Van a mirar los vigilantes que estén a esos pasos de la celda, o menos; en Pesadilla, también algunos de más lejos. Las puertas no paran
// el ruido. Con `isCall` es la voz de uno de ellos, que solo atienden los astutos.
void Session::makeNoise(int cell, int reach, bool isCall) {
	if (isHorde()) {
		return; // ya saben dónde está cada persona
	}
	const double heard = isCall ? reach : reach * m_traits.hearing;
	const std::vector<int> steps = stepsFrom(m_roads, cell);
	const std::vector<int> throughTunnels = stepsFrom(m_tunnels, cell);
	const std::vector<int> throughSkies = stepsFrom(m_skies, cell);
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		const GuardKind kind = m_guards[i].kind();
		const std::vector<int>& away = kind == GuardKind::Spider ? throughTunnels : kind == GuardKind::Flyer ? throughSkies : steps;
		const double ears = kind == GuardKind::Zombie && !isCall ? kZombieEars : 1;
		if (away[m_roads.indexAt(m_guards[i].position())] <= heard * ears && (!isCall || isClever(m_guards[i]))) {
			m_guards[i].hear(roadsOf(m_guards[i]), cell);
		}
	}
}

void Session::addAmmo(Weapon weapon, int count) {
	int& ammo = me().ammo[static_cast<int>(weapon)];
	ammo += count;
	if (isArena()) {
		ammo = std::min(ammo, kMostLoads * traitsOf(weapon).loaded);
	}
}

// Con cuál de los vigilantes hay que contar cuando caiga para dar los puntos (horde.h).
void Session::noteWound(std::size_t guard, int shooter) {
	if (isHorde() && shooter >= 0) {
		m_wounders[guard] = shooter;
	}
}

int Session::killCount() const {
	return isHorde() ? m_kills : static_cast<int>(std::count_if(m_guards.begin(), m_guards.end(), [](const Guard& guard) { return !guard.isAlive() && !guard.isAway(); }));
}

int Session::clingingCount() const {
	int count = 0;
	for (std::size_t i = 0; i < m_spiderlings.size(); ++i) {
		count += m_spiderlings[i].isClinging() && m_spiderlingPreys[i] == m_who;
	}
	return count;
}

// A qué parte de su velocidad normal va el jugador.
double Session::pace() const {
	return (isDescent() ? m_rules.kit->pace() : 1) * (isUntouchable() ? 1 : std::max(0.6, 1 - kClingDrag * clingingCount()));
}

void Session::stepCharacters(double seconds) {
	m_guideWait = m_guideWait <= 0 ? kGuideSeconds : m_guideWait - seconds;
	for (Character& character : m_characters) {
		if (isDeep(m_now.waters[character.cell()])) {
			continue; // el agua se lo ha llevado, hasta que baje
		}
		m_who = nearestTo(character.position());
		character.step(m_walls, me().position, seconds);
		if (character.isMeeting() && character.kind() == CharacterKind::Explorer && (m_guideWait <= 0 || !character.pointing())) {
			// Señala lo mismo que la pista, pero solo el primer paso. Se mira cada poco, porque cambia al coger una llave; en cada
			// instante sería mucho trabajo.
			const std::vector<int> path = findWay([&](const std::vector<Lock>& locks) { return findNextPath(m_maze, locks, character.cell(), goal(), listArms()); });
			if (path.size() > 1) {
				character.pointAt(centerOf(m_maze.cellOf(path[1])) - centerOf(m_maze.cellOf(path[0])));
			}
		}
	}
	m_who = 0;
}

// El amigo solo dispara a quien persigue al jugador, y de todos los que ve, al que está más cerca de él.
void Session::stepFriend(double seconds) {
	if (!m_friend) {
		return;
	}
	m_who = m_friend->isFollowing() ? m_friendLeader : nearestTo(m_friend->position());
	const int cell = layout().indexAt(m_friend->position());
	const auto distanceTo = [&](const Guard& guard) { return length(guard.position() - me().position); };
	Guard* nearest = nullptr;
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		Guard& guard = m_guards[i];
		const bool isThreat = guard.isAlive() && !isInvincible(guard.kind()) && guard.isChasing() && m_preys[i] == m_who && canSee(m_walls, hasGravity(), cell, layout().indexAt(guard.position()), kFriendSight);
		if (isThreat && (!nearest || distanceTo(guard) < distanceTo(*nearest))) {
			nearest = &guard;
		}
	}
	const std::optional<Vec3> threat = nearest ? std::optional(nearest->position()) : std::nullopt;
	if (m_friend->step({layout(), hasGravity(), me().position, me().lastCell, threat}, seconds)) {
		nearest->hurt(0);
		nearest->rest(kStunSeconds);
		m_impacts.push_back({nearest->position()});
		tellNear(GameEvent::FriendFired);
	}
	m_who = 0;
}

// Van en fila: cada una sigue a la de delante, y la primera, al jugador que la encontró o a su amigo.
void Session::stepSurvivors(double seconds) {
	bool isNews = false;
	forEach([&] {
		for (std::size_t i = 0; i < m_survivors.size(); ++i) {
			Survivor& survivor = m_survivors[i];
			if (!survivor.isFollowing() && layout().indexAt(survivor.position()) == me().cell) {
				survivor.join();
				me().line.push_back(static_cast<int>(i));
				spring(survivor.home());
				tellAll(GameEvent::SurvivorJoined);
				isNews = true;
			}
		}
	});
	for (Survivor& survivor : m_survivors) {
		if (!survivor.isFollowing()) {
			const Player& nearest = m_players[nearestTo(survivor.position())];
			survivor.step({layout(), hasGravity(), nearest.position, nearest.position, nearest.lastCell}, seconds);
		}
	}
	forEach([&] {
		Vec3 leader = hasCompanion() ? m_friend->position() : me().position;
		for (const int index : me().line) {
			m_survivors[index].step({layout(), hasGravity(), me().position, leader, me().lastCell}, seconds);
			leader = m_survivors[index].position();
		}
	});
	for (Survivor& survivor : m_survivors) {
		const bool isTouched = std::any_of(m_guards.begin(), m_guards.end(), [&](const Guard& guard) { return guard.touches(survivor.position()); });
		if (isTouched && survivor.canBeScared() && !isUntouchable()) {
			survivor.scare();
			tellAll(GameEvent::SurvivorScared);
			isNews = true;
		}
	}
	if (isNews) {
		forEach([&] {
			std::erase_if(me().line, [&](int index) { return !m_survivors[index].isFollowing(); });
			chooseRescue();
		});
	}
}

// Un vigilante que no va a por el jugador persigue a la persona inocente que ve. Quien se deja ver, o hace ruido, se lo lleva de allí.
void Session::stepBystanders(double seconds) {
	for (std::size_t i = 0; i < m_guards.size() && !m_bystanders.empty(); ++i) {
		hunt(i);
	}
	for (std::size_t i = 0; i < m_bystanders.size(); ++i) {
		Bystander& person = m_bystanders[i];
		if (person.isAlive() && isDeep(m_now.waters[person.cell()])) {
			kill(person); // el agua ha subido hasta ahí
		}
		const bool isHunted = std::find(m_quarries.begin(), m_quarries.end(), static_cast<int>(i)) != m_quarries.end();
		if (person.isAlive() && (isHunted || person.isFleeing()) && person.needsPlan()) {
			warn(person);
		}
		person.step(hasGravity(), m_players[nearestTo(person.position())].position, seconds);
	}
}

// Lo que hace ese vigilante con ellas.
void Session::hunt(std::size_t number) {
	constexpr double kGrabReach = 0.6; // más que al jugador: está en un rincón, y el vigilante va por el medio
	Guard& guard = m_guards[number];
	int& quarry = m_quarries[number];
	const bool isBusy = !guard.isAlive() || guard.isResting() || guard.isFighting() || guard.isChasing();
	if (isBusy || (quarry >= 0 && (!m_bystanders[quarry].isAlive() || !guard.isSearching()))) {
		quarry = -1; // ha caído, la ha perdido o tiene otra cosa que hacer
	}
	if (isBusy) {
		return;
	}
	const auto isInView = [&](const Bystander& person) { return person.isAlive() && guard.canSpot(m_walls, hasGravity(), person.position(), sightOf(guard, person)); };
	int seen = quarry >= 0 && isInView(m_bystanders[quarry]) ? quarry : -1;
	for (std::size_t i = 0; i < m_bystanders.size() && quarry < 0; ++i) {
		const bool isNearer = seen < 0 || length(m_bystanders[i].position() - guard.position()) < length(m_bystanders[seen].position() - guard.position());
		seen = isNearer && isInView(m_bystanders[i]) ? static_cast<int>(i) : seen;
	}
	if (seen < 0) {
		return;
	}
	Bystander& person = m_bystanders[seen];
	const int cell = person.cell();
	if (cell == m_maze.indexAt(guard.position()) && length(person.position() - guard.position()) < kGrabReach) {
		kill(person);
		guard.rest();
	} else if (quarry < 0) {
		guard.hear(roadsOf(guard), cell); // se para un momento, y va
		quarry = guard.isSearching() ? seen : -1;
		m_quarryCells[number] = cell;
		if (quarry >= 0) {
			tellAll(GameEvent::BystanderSeen);
		}
	} else if (cell != m_quarryCells[number]) {
		guard.seek(roadsOf(guard), cell);
		m_quarryCells[number] = cell;
	}
}

// A cuántas celdas la ve: como al jugador, pero escondida en su rincón es más difícil, y a oscuras no la ve ni quien pasa al lado.
int Session::sightOf(const Guard& guard, const Bystander& person) const {
	const int there = m_maze.indexAt(guard.position());
	const int cell = person.cell();
	if (person.isCrouched() && there != cell && isBehindLowWall(m_layout, there, cell)) {
		return -1;
	}
	const std::vector<int> beam = listBeam(guard);
	const bool isLit = guard.eyes() == Eyes::Night || std::find(beam.begin(), beam.end(), cell) != beam.end();
	const int sight = isLit ? kGuardSight : sightAt(m_lights[cell], false);
	const int reach = person.isCrouched() ? sight / 2 : sight;
	return isFogBetween(m_now, there, cell) ? std::min(reach, kFogSight) : reach;
}

// Le dice por dónde puede huir. Cabe por los pasadizos bajos, pero no abre las puertas de color ni pasa por el fuego o el gas.
void Session::warn(Bystander& person) {
	Maze roads = m_tunnels;
	for (const Lock& lock : m_locks) {
		if (!lock.isOpen) {
			setLink(roads, lock.cell, lock.direction, false);
		}
	}
	std::vector<int> dangers(roads.links.size(), kUnreachable);
	for (const Guard& guard : m_guards) {
		if (guard.isAlive() && !guard.isResting()) {
			const std::vector<int> steps = stepsFrom(roadsOf(guard), m_maze.indexAt(guard.position()));
			std::transform(steps.begin(), steps.end(), dangers.begin(), dangers.begin(), [](int step, int danger) { return std::min(step, danger); });
		}
	}
	dangers[m_maze.start] = kUnreachable; // ahí no entran
	for (int cell = 0; cell < roads.cellCount(); ++cell) {
		if (m_now.burning[cell] || m_now.gases[cell] != Gas::None) {
			for (int direction = 0; direction < kDirectionCount; ++direction) {
				if (roads.hasLink(cell, direction)) {
					setLink(roads, cell, direction, false);
				}
			}
		}
		const bool isPassing = cell == m_maze.exit || m_blueprint.crushers[cell] || m_blueprint.isInShaft(cell) || roads.isInStair(cell); // para pasar, no para quedarse
		dangers[cell] = isPassing ? 0 : dangers[cell];
	}
	person.flee(roads, dangers);
}

void Session::kill(Bystander& person) {
	person.die();
	m_impacts.push_back({person.position(), true});
	tellAll(GameEvent::BystanderKilled);
}

bool Session::isByBystander() const {
	return std::any_of(m_bystanders.begin(), m_bystanders.end(), [&](const Bystander& person) {
		return person.isAlive() && !person.isFleeing() && length(person.position() - me().position) < kTrapNotice && canSee(m_walls, hasGravity(), me().cell, person.cell(), 3);
	});
}

std::vector<int> Session::listMissing() const {
	std::vector<int> cells;
	for (const Survivor& survivor : m_survivors) {
		if (!survivor.isFollowing()) {
			cells.push_back(layout().indexAt(survivor.position()));
		}
	}
	return cells;
}

// La más cercana. No cambia mientras va hacia ella, aunque pase cerca de otra: si no, podría ir y venir sin parar.
void Session::chooseRescue() {
	me().rescue = findNearest(m_maze, barriers(), me().cell, listMissing());
}

bool Session::isGuided() const {
	return std::any_of(m_characters.begin(), m_characters.end(), [](const Character& character) { return character.pointing().has_value(); });
}

bool Session::isChased() const {
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		if (m_guards[i].isChasing() && m_preys[i] == m_who) {
			return true;
		}
	}
	return false;
}

// La altura del ascensor que tenga debajo. En su hueco no hay más suelo.
double Session::platformUnder() const {
	double platform = kNoPlatform;
	for (const Lift& lift : m_lifts) {
		const double height = platformOf(m_walls, lift);
		if (isInShaft(m_walls, lift, me().walker.position) && height < me().walker.position[1]) {
			platform = std::max(platform, height);
		}
	}
	return platform;
}

void Session::walk(const PlayerInput& input, double seconds) {
	// Al andar solo cuenta hacia dónde se mira en horizontal.
	const Basis basis = basisOf({me().look.yaw, 0});
	Vec3 direction = basis.forward * input.forward + basis.right * input.right;
	const double size = length(direction);
	if (size > 1) {
		direction = direction * (1 / size); // en diagonal no se corre más
	}

	const Walker before = me().walker;
	const double speed = pace() * (1 - (1 - kWadePace) * me().sink); // el agua frena
	me().walker = stepWalk(m_walls, before, speed * direction[0], speed * direction[2], input.up && !me().isCarried && !me().isOnHoist, input.down && !me().isOnHoist, seconds, platformUnder());
	me().position = me().walker.position;
	const double feet = me().walker.feet();
	me().peak = before.grounded || before.climbing ? before.feet() : std::max(me().peak, feet);

	// Ruidos: un paso cada cierta distancia, tanto por el suelo como por la escalera.
	if (me().walker.grounded && !before.grounded && before.fallSpeed < -1) {
		const bool isWet = isShallow(m_now.waters[m_maze.indexAt(me().position)]) && !isOnRaft();
		tell(isWet ? GameEvent::Splashed : GameEvent::Landed);
		if (isWet) {
			makeNoise(m_maze.indexAt(me().position), kPlungeNoise);
		}
	}
	if (me().walker.grounded || me().walker.climbing) {
		me().stepDistance += length(me().position - before.position);
	}
	if (me().stepDistance > kStrideLength) {
		me().stepDistance = 0;
		tell(isWading() ? GameEvent::Waded : GameEvent::Step);
		if (isWading() && !isCrouched()) { // agachado, sin chapotear
			makeNoise(me().cell, kWadeNoise);
		}
	}
	if (me().walker.grounded && !before.grounded) {
		land(me().peak - feet);
	}
}

// Lo que duele una caída de tantas celdas, donde duelen: tres plantas, un corazón; cuatro, dos; y cinco, todos. El agua la amortigua.
void Session::land(double drop) {
	const int floors = static_cast<int>(drop + 0.1); // la plataforma de un montacargas puede estar algo más alta que el suelo
	if (!m_blueprint.hardFalls || floors < 3 || isSafe() || isShallow(m_now.waters[m_maze.indexAt(me().position)])) {
		return;
	}
	loseHearts(floors < 5 ? floors - 2 : me().hearts, GameEvent::FallHurt, GameEvent::FallEnded);
}

// ¿Anda con gravedad? Volando o nadando, un ascensor es un paso como los demás.
bool Session::isWalking() const {
	return hasGravity() && !isInWater() && !m_cheats.has(Cheat::Walls) && !m_cheats.has(Cheat::Flight);
}

// Mueve los ascensores, con quienes vayan encima.
void Session::stepLifts(std::span<const PlayerInput> inputs, double seconds) {
	if (m_lifts.empty()) {
		return;
	}
	std::vector<int> walkers; // qué personas andan
	forEach([&] {
		me().isCarried = false;
		if (!isWalking()) {
			return;
		}
		walkers.push_back(m_who);
		if (me().callCell == me().cell) {
			return;
		}
		me().callCell = me().cell;
		const std::vector<int> steps = stepsFrom(m_maze, me().cell);
		me().liftCalls.clear();
		for (const Lift& lift : m_lifts) {
			const int below = steps[lift.cell];
			const int above = steps[m_maze.neighborOf(lift.cell, Up)];
			me().liftCalls.push_back(std::min(below, above) > kLiftCallSteps ? 0 : above < below ? 1 : -1);
		}
	});
	for (std::size_t i = 0; i < m_lifts.size() && !walkers.empty(); ++i) {
		Lift& lift = m_lifts[i];
		const bool wasMoving = lift.isMoving();
		std::vector<LiftUser> users;
		for (const int number : walkers) {
			Player& player = m_players[number];
			users.push_back({player.walker, player.liftCalls[i], inputs[number].up, inputs[number].down});
		}
		stepLift(lift, m_walls, users, seconds);
		for (const int number : walkers) {
			Player& player = m_players[number];
			player.isCarried = player.isCarried || (lift.isMoving() && isAboard(m_walls, lift, player.walker));
		}
		if (lift.isMoving() && !wasMoving) {
			tellAll(GameEvent::LiftMoved); // solo salen con alguien cerca
		}
	}
}

void Session::stepHoists(std::span<const PlayerInput> inputs, double seconds) {
	std::vector<HoistUser> users;
	forEach([&] {
		me().isOnHoist = false;
		if (isWalking()) {
			users.push_back({me().walker, inputs[m_who].up, inputs[m_who].down});
		}
	});
	for (std::size_t i = 0; i < m_hoists.size(); ++i) {
		const bool wasMoving = m_hoists[i].isMoving();
		stepHoist(m_hoists[i], m_walls, m_walls.platforms[i], users, seconds);
		blockShaft(m_hoists[i]);
		forEach([&] { me().isOnHoist = me().isOnHoist || (isWalking() && isAboard(m_walls, m_hoists[i], me().walker)); });
		if (m_hoists[i].isMoving() && !wasMoving) {
			forEach([&] { // solo quien lo tiene cerca
				if (length(me().position - centerOf(m_layout.cellOf(m_hoists[i].cell)) - Vec3{0, m_hoists[i].height, 0}) < kDoorEar) {
					tell(GameEvent::LiftMoved);
				}
			});
		}
	}
}

// Los voladores no atraviesan la plataforma: el paso entre dos plantas está cerrado mientras ella anda por ahí.
void Session::blockShaft(const Hoist& hoist) {
	int cell = hoist.cell;
	for (int floor = 1; floor <= hoist.floors; ++floor) {
		setLink(m_skies, cell, Up, std::abs(hoist.height - floor) >= 0.5);
		cell = m_skies.neighborOf(cell, Up);
	}
}

// Mueve las plataformas que van y vienen, con quienes lleven encima.
void Session::stepRafts() {
	for (Raft& raft : m_rafts) {
		const Vec3 next = raft.centerAt(m_age);
		raft.isMoving = next != raft.center;
		forEach([&] {
			if (raft.isMoving && isWalking() && isAboard(raft, me().walker)) {
				me().walker.position = moveBody(m_walls, me().walker.position, next - raft.center, me().walker.body());
			}
		});
		raft.center = next;
	}
}

bool Session::isOnRaft() const {
	return isWalking() && std::any_of(m_rafts.begin(), m_rafts.end(), [&](const Raft& raft) { return isAboard(raft, me().walker); });
}

bool Session::isByRaft() const {
	return isWalking() && std::any_of(m_rafts.begin(), m_rafts.end(), [&](const Raft& raft) {
		const auto leadsToRaft = [&](int direction) { return m_walls.hasLink(me().cell, direction) && raft.passes(m_walls.neighborOf(me().cell, direction)); };
		return !raft.passes(me().cell) && (leadsToRaft(East) || leadsToRaft(West) || leadsToRaft(South) || leadsToRaft(North));
	});
}

bool Session::isUnderHoist() const {
	return std::any_of(m_hoists.begin(), m_hoists.end(), [&](const Hoist& hoist) {
		const Cell bottom = m_layout.cellOf(hoist.cell);
		const Cell here = m_layout.cellOf(me().cell);
		return hoist.isBlocked && here[0] == bottom[0] && here[2] == bottom[2];
	});
}

int Session::hoistHere() const {
	if (!isWalking() || me().isOnHoist) {
		return -1;
	}
	const Cell here = m_layout.cellOf(me().cell);
	for (int i = 0; i < static_cast<int>(m_hoists.size()); ++i) {
		const Cell bottom = m_layout.cellOf(m_hoists[i].cell);
		const int floor = here[1] - bottom[1];
		if (floor < 0 || floor > m_hoists[i].floors || floor == m_hoists[i].target) {
			continue;
		}
		const int shaft = m_layout.indexOf({bottom[0], here[1], bottom[2]});
		const bool isBeside = shaft == me().cell || m_walls.areLinked(me().cell, shaft);
		const bool isTaken = std::any_of(m_players.begin(), m_players.end(), [&](const Player& player) { return !player.isAway() && isAboard(m_walls, m_hoists[i], player.walker); });
		if (isBeside && !isTaken) {
			return i;
		}
	}
	return -1;
}

void Session::fly(const PlayerInput& input, double seconds) {
	const Basis basis = basisOf(me().look);
	// Subir y bajar va con la vertical del laberinto, no con la de la mirada.
	const Vec3 vertical = {0, static_cast<double>(input.up) - static_cast<double>(input.down), 0};
	const Vec3 direction = basis.forward * input.forward + basis.right * input.right + vertical;
	const double push = std::min(1.0, lengthOf(input.forward, input.right));
	const double strength = input.up || input.down ? 1 : push;
	me().position = stepFlight(m_walls, me().position, direction, pace() * strength, seconds, m_cheats.has(Cheat::Walls));
}

// Bajo el agua se va hacia donde se mire, como volando. Las trampillas son estrechas: si choca con el techo o el suelo y hay una,
// se arrima a ella. Y a medio pasar no podría moverse hacia los lados: si no sigue hacia arriba o hacia abajo, vuelve a su celda, o
// va con la corriente, si la hay.
void Session::swim(const PlayerInput& input, double seconds) {
	const Basis basis = basisOf(me().look);
	Vec3 direction = basis.forward * input.forward + basis.right * input.right + Vec3{0, static_cast<double>(input.up) - static_cast<double>(input.down), 0};
	double strength = kSwimPace * pace() * (input.up || input.down ? 1 : std::min(1.0, lengthOf(input.forward, input.right)));
	const double height = me().position[1] - std::floor(me().position[1]);
	const bool isHalfway = height < kSwimBody.below || height > 1 - kSwimBody.above;
	if (hasGravity() && isHalfway && std::abs(direction[1]) <= 0.3) {
		const int current = m_now.currents[me().cell];
		direction[1] = current >= 0 && axisOf(current) == 1 ? signOf(current) : height < 0.5 ? 1 : -1;
		strength = kSwimPace * pace();
	}
	const Vec3 from = me().position;
	const Body& swimBody = hasGravity() ? kSwimBody : kFlyBody;
	me().position = stepFlight(m_walls, from, direction, strength, seconds, false, swimBody);
	const int way = direction[1] > 0 ? Up : Down;
	// La corriente lo separa un poco del techo, así que ahí choca aunque algo se mueva.
	const double rise = kFlySpeed * strength * seconds * std::abs(direction[1]) / std::max(length(direction), 1e-6);
	const bool isStopped = std::abs(me().position[1] - from[1]) <= (isInCurrent() ? 0.9 * rise : 0);
	if (hasGravity() && std::abs(direction[1]) > 0.3 && isStopped && m_walls.hasLink(me().cell, way)) {
		const Cell cell = m_maze.cellOf(me().cell);
		const Vec3 aside = {cell[0] + kHatchCenter - from[0], 0, cell[2] + kHatchCenter - from[2]};
		me().position = stepFlight(m_walls, from, aside, std::min(strength, length(aside) / seconds), seconds, false, swimBody);
	}
	me().position = stepFlight(m_walls, me().position, pushAt(m_now, me().position), kCurrentPace, seconds, false, swimBody);
	me().walker = {};
	me().walker.position = me().position;
}

// Acaba de entrar en el agua o de salir. Andando ocupa más a lo alto que nadando: si no cabe, sube un poco. Y si sale por una
// trampilla, se agarra a la escalera.
void Session::crossSurface() {
	tell(isInWater() ? GameEvent::Splashed : GameEvent::Surfaced);
	const Body body = !hasGravity() ? kFlyBody : isInWater() ? kSwimBody : walkerAt(m_walls, me().position).body();
	if (hitsWall(m_walls, me().position, body)) {
		const double floor = m_maze.cellOf(me().cell)[1];
		me().position[1] = std::clamp(me().position[1], floor + body.below + 0.01, floor + 1 - body.above - 0.01);
	}
	me().walker = isInWater() ? Walker{.position = me().position} : walkerAt(m_walls, me().position);
	me().walker.climbing = !isInWater() && isOnLadder(m_walls, me().walker);
}

// El aire se gasta bajo el agua y se recupera fuera. Cuando se acaba, cada poco pierde un corazón. Con el traje no hace falta.
void Session::breathe(double seconds) {
	if (!isInWater() || isUntouchable() || hasPower(Power::Suit)) {
		me().air = std::min(1.0, me().air + seconds / kGaspSeconds);
		me().choke = 0;
		return;
	}
	me().air = std::max(0.0, me().air - seconds / kAirSeconds);
	me().choke = me().air > 0 ? 0 : me().choke + seconds;
	if (me().choke >= kDrownSeconds) {
		me().choke = 0;
		loseHearts(1, GameEvent::Drowning, GameEvent::Drowned);
	}
}

// El vuelo guiado: va hacia donde diga steer, sin frenazos, y mira hacia donde va.
void Session::glide(double seconds) {
	const Steering steering = steer(*this, hintPath());
	me().isLost = steering.isLost;
	if (steering.pullsLever) {
		push();
	}
	const Vec3 way = steering.target - me().position;
	if (steering.shotAt >= 0 && length(way) < kGlideClose) {
		m_impacts.push_back({m_leverPositions[steering.shotAt]});
		pullLever(steering.shotAt);
	}
	const Vec3 wanted = way * (std::min(1.0, length(way) * kGlideBrake) / std::max(length(way), 1e-6));
	me().glide = me().glide + (wanted - me().glide) * std::min(1.0, seconds * kGlideTurn);
	me().position = stepFlight(m_walls, me().position, me().glide, length(me().glide) * kGlideStrength, seconds, false);

	const Vec3 sight = steering.sight - me().position;
	const double ahead = lengthOf(sight[0], sight[2]);
	const double pitch = std::clamp(angleOf(sight[1], std::max(ahead, 0.5)), -0.8, 0.8);
	const double part = std::min(1.0, seconds * kGlideLook);
	if (ahead > 0.3) { // si va derecho arriba o abajo, no hace falta girarse
		me().look.yaw += std::remainder(angleOf(sight[0], -sight[2]) - me().look.yaw, 2 * kPi) * part;
	}
	me().look.pitch += (pitch - me().look.pitch) * part;
}

// Apunta por dónde se ha pasado; lo usan el mapa y las teclas encendidas.
void Session::enterCell(int cell) {
	if (cell == me().cell) {
		return;
	}
	// Casi siempre son dos celdas vecinas, pero por una esquina se pueden cruzar dos pasos a la vez.
	// Atravesando paredes no hay camino que buscar: se va derecho.
	const std::vector<int> path = m_cheats.has(Cheat::Walls) ? std::vector<int>{me().cell, cell} : findPath(m_walls, me().cell, cell);
	for (std::size_t i = 1; i < path.size(); ++i) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (!isArena() && m_maze.hasLink(path[i - 1], direction) && m_maze.neighborOf(path[i - 1], direction) == path[i]) {
				m_crossed[path[i - 1]] |= static_cast<std::uint8_t>(1 << direction);
				m_crossed[path[i]] |= static_cast<std::uint8_t>(1 << oppositeOf(direction));
			}
		}
		visit(path[i]);
	}
	visit(cell);
	me().lastCell = path.size() > 1 ? path[path.size() - 2] : me().cell;
	me().cell = cell;
}

void Session::visit(int cell) {
	if (isArena()) {
		return; // en el mapa, diría por dónde han pasado las demás
	}
	m_visited[cell] = true;
	m_discovery.enter(cell);
	fire(Cause::Step, cell);
}

// Quien llega al medio de un teletransporte sale por el otro, mirando hacia donde se puede ir. Para volver tiene que salir
// antes de la celda. Los vigilantes no los usan: así se les da esquinazo.
void Session::touchTeleports() {
	me().arrival = me().arrival == me().cell ? me().arrival : -1;
	const int beyond = m_maze.jumpFrom(me().cell);
	const Vec3 aside = me().position - centerOf(m_maze.cellOf(me().cell));
	if (beyond < 0 || me().arrival >= 0 || std::max(std::abs(aside[0]), std::abs(aside[2])) > kJumpReach) {
		return;
	}
	// Al andar conserva la altura, que puede venir cayendo; pero entero dentro de la celda, o se quedaría en el techo.
	const double height = hasGravity() ? std::clamp(aside[1], me().walker.body().below - 0.5, 0.5 - kWalkBody.above) : 0;
	me().position = centerOf(m_maze.cellOf(beyond)) + Vec3{0, height, 0};
	me().previous = me().position; // sin camino en medio
	me().walker.position = me().position;
	me().walker.climbing = false;
	me().peak = kNoPlatform;
	visit(beyond);
	me().cell = beyond;
	me().arrival = beyond;
	me().jumpAge = 0;
	lookAtOpening();
	tell(GameEvent::Teleported);
}

// Las lámparas que fallan.
void Session::stepLights(double seconds) {
	m_age += seconds;
	if (flickerAt(m_age) == m_flicker) {
		return;
	}
	m_flicker = flickerAt(m_age);
	bool hasAny = false;
	for (int cell = 0; cell < m_maze.cellCount(); ++cell) {
		if (m_plannedLights[cell] == Light::Flickering) {
			m_lights[cell] = m_flicker;
			hasAny = true;
		}
	}
	if (hasAny) {
		tellAll(GameEvent::LightsChanged);
	}
}

// Las celdas con lámparas flojas y las antorchas, de los objetos que hay ahora.
void Session::listLamps() {
	m_looseLamps.clear();
	m_torches.clear();
	for (const Prop& prop : *m_now.props) {
		if (isLoose(prop) && std::find(m_looseLamps.begin(), m_looseLamps.end(), prop.cell) == m_looseLamps.end()) {
			m_looseLamps.push_back(prop.cell);
		}
		if (isTorch(prop, materialUnder(layout(), m_blueprint.materials, prop.cell))) {
			m_torches.push_back(prop);
		}
	}
}

// La luz de cada celda, del plano como está ahora.
void Session::setLights() {
	m_plannedLights = lightsOf(m_now);
	m_lights = m_plannedLights;
	std::replace(m_lights.begin(), m_lights.end(), Light::Flickering, m_flicker);
}

// Cambia la luz de un sitio, y sus lámparas con ella.
void Session::switchLights(const TriggerPlan& plan) {
	const std::vector<int> cells = listRelit(m_blueprint, plan.target);
	for (const int cell : cells) {
		m_now.lights[cell] = plan.light;
	}
	switchLamps(*m_now.props, cells, plan.light == Light::Lit || plan.light == Light::Flickering);
	listLamps();
	setLights();
	tellAll(GameEvent::LightsSwitched);
}

// Al entrar en un estanque se hunde poco a poco, y al salir, igual.
void Session::wade(double seconds) {
	const double change = seconds / kWadeSeconds;
	me().sink = std::clamp(isWading() ? me().sink + change : me().sink - change, 0.0, 1.0);
}

// Se calienta donde quema el suelo, si lo pisa, y se envenena en el agua tóxica y, sin careta, en el gas. En lo demás se enfría.
void Session::touchFire(double seconds) {
	const auto isCarried = [&](const Lift& lift) { return isAboard(m_walls, lift, me().walker); };
	const bool isTouching = !hasGravity() || m_cheats.has(Cheat::Walls) || (me().walker.grounded && std::none_of(m_lifts.begin(), m_lifts.end(), isCarried) && !isOnRaft());
	const bool isInPoison = isToxic(m_now.waters[me().cell]) && (isInWater() || isWading());
	const bool isOnFire = m_now.burning[me().cell] && isTouching;
	const bool isProtected = isSafe() || hasPower(Power::Suit);
	const bool isInBadAir = isInGas() && !me().isMaskOn;
	me().dizziness = std::clamp(me().dizziness + (isInBadAir && !isProtected ? seconds / kGasSeconds : -seconds / kDizzySeconds), 0.0, 1.0);
	if ((!isInPoison && !isOnFire && !isInBadAir) || isProtected) {
		me().heat = std::max(0.0, me().heat - seconds / kCoolSeconds);
		return;
	}
	if (isInBadAir && !isChoking()) {
		tell(GameEvent::GasBreathed);
	}
	struct Effect {
		double seconds; // lo que se aguanta
		GameEvent hurt;
		GameEvent end;
	};
	static constexpr Effect kEffects[] = { // en el orden de Hazard
		{kHeatSeconds, GameEvent::Burned, GameEvent::BurnedUp},
		{kToxicSeconds, GameEvent::Poisoned, GameEvent::Dissolved},
		{kGasSeconds, GameEvent::Gassed, GameEvent::Suffocated},
	};
	me().hazard = isInBadAir ? Hazard::Gas : isInPoison ? Hazard::Water : Hazard::Fire;
	const Effect& effect = kEffects[static_cast<int>(me().hazard)];
	me().heat += seconds / effect.seconds;
	if (me().heat >= 1) {
		me().heat = 0;
		loseHearts(1, effect.hurt, effect.end);
	}
}

bool Session::isByGas() const {
	const auto hasGas = [&](int cell) { return m_now.gases[cell] != Gas::None; };
	bool isNear = hasGas(me().cell);
	for (int direction = 0; direction < kDirectionCount; ++direction) {
		isNear = isNear || (m_walls.hasLink(me().cell, direction) && hasGas(m_walls.neighborOf(me().cell, direction)));
	}
	return isNear;
}

void Session::toggleGoggles() {
	if (hasPower(Power::NightVision) && !m_finished) {
		me().areGogglesOn = !me().areGogglesOn;
		tell(GameEvent::GogglesMoved);
	}
}

void Session::toggleMask() {
	if (me().hasMask && !m_finished) {
		me().isMaskOn = !me().isMaskOn;
		tell(GameEvent::MaskMoved);
	}
}

void Session::touchThings() {
	for (Crystal& crystal : m_crystals) {
		if (!crystal.taken && length(me().position - middleOf(m_maze, crystal.cell)) < kReach) {
			crystal.taken = true;
			tellAll(GameEvent::CrystalTaken);
			spring(crystal.cell);
		}
	}
	if (!me().hasFlashlight && length(me().position - m_maze.middleOf(m_blueprint.flashlight)) < kReach) {
		me().hasFlashlight = true;
		me().isFlashlightOn = true; // se estrena encendida: así se ve para qué sirve
		tell(GameEvent::FlashlightTaken);
		spring(m_blueprint.flashlight);
	}
	int left = -1;
	for (std::size_t i = 0; i < m_items.size(); ++i) {
		if (hasTaken(m_items[i]) || length(me().position - m_items[i].position) >= kReach) {
			continue;
		}
		if (isNeeded(m_items[i].kind)) {
			take(m_items[i]);
		} else if (m_items[i].kind != ItemKind::Knife) { // de un segundo puñal no hace falta avisar
			left = static_cast<int>(i);
		}
	}
	if (left >= 0 && left != me().leftItem) {
		tell(GameEvent::ItemLeft); // solo al llegar
	}
	me().leftItem = left;
	if (isArena()) {
		return; // no hay salida
	}
	const bool wasAtExit = me().isAtExit;
	me().isAtExit = me().cell == m_maze.exit || me().cell == m_blueprint.secretExit;
	if (!me().isAtExit) {
		return;
	}
	const bool areAllHere = std::all_of(m_players.begin(), m_players.end(), [&](const Player& player) { return player.isGone || player.cell == me().cell; });
	if (!isExitClosed() && areAllHere) {
		m_finished = true;
		tellAll(GameEvent::ExitReached);
	} else if (!wasAtExit) { // solo al llegar
		tell(isExitClosed() ? GameEvent::ExitBlocked : GameEvent::ExitWaiting);
		if (!isExitClosed()) {
			tellOthers(GameEvent::PartnerAtExit);
		}
	}
}

// Lo que no le serviría se queda en su sitio, para cuando le haga falta.
bool Session::isNeeded(ItemKind kind) const {
	switch (kind) {
	case ItemKind::Medikit:
	case ItemKind::Fountain:
		return me().hearts < fullHearts();
	case ItemKind::Heart:
		return me().hearts < mostHearts();
	case ItemKind::Armor:
		return !me().hasArmor;
	case ItemKind::Mask:
		return !me().hasMask;
	case ItemKind::Knife:
		return !hasWeapon(Weapon::Knife);
	default:
		return true;
	}
}

void Session::take(Item& item) {
	const bool isShared = item.kind == ItemKind::Idol || item.kind == ItemKind::Friend || item.kind == ItemKind::Plan || item.isThrown(); // de estos solo hay uno
	item.takenBy |= isShared || isVersus() ? ~0u : 1u << m_who;
	item.returnLeft = isArena() && !item.isLoose ? secondsToReturn(item.kind) : 0;
	if (!item.isHalf && !item.isThrown()) { // lo que suelta un vigilante, o lo que se ha lanzado, no es lo que esperaba una emboscada
		spring(item.cell);
	}
	const auto start = [&](Power power, GameEvent event) {
		me().powerLeft[static_cast<int>(power)] = kPowerSeconds[static_cast<int>(power)];
		tell(event);
	};
	switch (item.kind) {
	case ItemKind::Pistol:
	case ItemKind::Shotgun:
	case ItemKind::Axe:
	case ItemKind::Plasma:
	case ItemKind::Launcher:
	case ItemKind::Pistols:
	case ItemKind::Knife:
	case ItemKind::DoubleShotgun:
	case ItemKind::Rifle: {
		// La que se encuentra por primera vez se saca enseguida. Una repetida solo es munición. Y el puñal que se recoge del suelo, si
		// mientras tanto no se ha usado otra.
		const Weapon weapon = *weaponOf(item.kind);
		const int index = static_cast<int>(weapon);
		const bool isNew = !me().hasWeapon[index];
		const bool isDrawn = isNew && (!item.isThrown() || me().isKnifeAway || !this->weapon());
		me().weapon = isDrawn ? weapon : me().weapon;
		me().drawAge = isDrawn ? 0 : me().drawAge;
		me().hasWeapon[index] = true;
		addAmmo(weapon, traitsOf(weapon).loaded);
		tell(item.isThrown() ? GameEvent::WeaponChanged : isNew ? GameEvent::WeaponTaken : GameEvent::AmmoTaken);
		break;
	}
	case ItemKind::Ammo:
		for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
			const int box = traitsOf(static_cast<Weapon>(weapon)).box;
			addAmmo(static_cast<Weapon>(weapon), item.isHalf ? (box + 1) / 2 : box);
		}
		tell(GameEvent::AmmoTaken);
		break;
	case ItemKind::Barrel: // van aparte: m_barrels, m_survivors, m_bystanders, m_cameras y m_cables
	case ItemKind::Survivor:
	case ItemKind::Bystander:
	case ItemKind::Camera:
	case ItemKind::Cable:
		break;
	case ItemKind::Idol:
		takeIdol();
		break;
	case ItemKind::Invisibility:
		start(Power::Invisibility, GameEvent::InvisibilityTaken);
		break;
	case ItemKind::NightVision:
		start(Power::NightVision, GameEvent::NightVisionTaken);
		me().areGogglesOn = true;
		break;
	case ItemKind::Plan:
		m_discovery.learn(m_layout);
		tellAll(GameEvent::PlanTaken);
		break;
	case ItemKind::Friend:
		m_friend->join();
		m_friendLeader = m_who;
		tell(GameEvent::FriendJoined);
		break;
	case ItemKind::Medikit:
		me().hearts = std::min(fullHearts(), me().hearts + (isArena() ? 2 : 1));
		tell(GameEvent::MedikitTaken);
		break;
	case ItemKind::Heart: // los llena todos y pone uno más
		me().hearts = mostHearts();
		tell(GameEvent::HeartTaken);
		break;
	case ItemKind::Armor:
		me().hasArmor = true;
		tell(GameEvent::ArmorTaken);
		break;
	case ItemKind::Suit:
		start(Power::Suit, GameEvent::SuitTaken);
		break;
	case ItemKind::Strength:
		start(Power::Strength, GameEvent::StrengthTaken);
		break;
	case ItemKind::Bottles:
	case ItemKind::Grenades:
	case ItemKind::SmokeBombs: {
		constexpr GameEvent kEvents[] = {GameEvent::BottlesTaken, GameEvent::GrenadesTaken, GameEvent::SmokeBombsTaken}; // en el orden de Throwable
		const Throwable kind = *throwableOf(item.kind);
		int& count = me().throwables[static_cast<int>(kind)];
		me().throwable = throwable().value_or(kind); // lo que tenía elegido no cambia
		count += kThrowablesFound;
		count = isArena() ? std::min(count, kMostThrowables) : count;
		tell(kEvents[static_cast<int>(kind)]);
		break;
	}
	case ItemKind::Fountain:
		++me().hearts;
		tell(GameEvent::Drank);
		break;
	case ItemKind::Mask:
		me().hasMask = true;
		tell(GameEvent::MaskTaken);
		break;
	}
}

void Session::takeIdol() {
	m_hasIdol = true;
	m_idolBearer = m_who;
	Maze fromHere = m_maze;
	fromHere.start = m_idol;
	const std::vector<int> path = findWay([&](const std::vector<Lock>& locks) { return findWayOut(fromHere, locks, -1, listMissing(), listArms()); });
	const auto slowCells = std::count_if(path.begin(), path.end(), [&](int cell) { return m_blueprint.crushers[cell] || m_layout.needsCrouch(cell) || m_layout.isInShaft(cell); });
	m_escapeLeft = m_blueprint.escapeSeconds > 0 ? m_blueprint.escapeSeconds : secondsToEscape(static_cast<int>(path.size())) + 2.0 * static_cast<double>(slowCells) + std::ceil(waitAlong(m_rafts, path)); // a una prensa o a un montacargas puede que haya que esperarlos, y agachado se va despacio
	tellAll(GameEvent::IdolTaken);
}

// La cuenta atrás. Los últimos diez segundos suenan uno a uno.
void Session::stepEscape(double seconds) {
	if (!isEscaping() || isUntouchable()) {
		return;
	}
	const double before = m_escapeLeft;
	m_escapeLeft -= seconds;
	if (m_escapeLeft <= 0) {
		forEach([&] { sendToStart(GameEvent::TimeOut); });
	} else if (m_escapeLeft < 10 && std::ceil(m_escapeLeft) < std::ceil(before)) {
		tellAll(GameEvent::EscapeTick);
	}
}

void Session::stepPowers(double seconds) {
	for (int power = 0; power < kPowerCount; ++power) {
		double& left = me().powerLeft[power];
		if (left > 0 && (static_cast<Power>(power) != Power::NightVision || me().areGogglesOn)) {
			left = std::max(0.0, left - seconds);
			if (left == 0) {
				tell(GameEvent::PowerEnded);
			}
		}
	}
}

// Coge las llaves y abre las puertas que tenga al lado.
void Session::touchLocks(double seconds) {
	std::vector<int> blocking(m_players.size(), -1);
	for (std::size_t i = 0; i < m_locks.size(); ++i) {
		Lock& lock = m_locks[i];
		forEach([&] {
			const bool isAtKey = !lock.isLever && length(me().position - middleOf(m_maze, lock.keyCell)) < kReach;
			if (!lock.hasKey && (isAtKey || m_cheats.has(Cheat::Keys))) {
				lock.hasKey = true;
				tellAll(GameEvent::KeyTaken);
				if (isAtKey) {
					spring(lock.keyCell);
				}
			}
		});
		if (lock.isTimed() && lock.isOpen) {
			runTimer(lock, seconds);
		}
		lock.openness = std::clamp(lock.openness + (lock.isOpen ? seconds : -seconds) / kDoorSeconds, 0.0, 1.0);
		forEach([&] {
			if (lock.isOpen || !isAtDoor(m_maze, lock.cell, lock.direction, hasGravity(), me().position, kDoorReach)) {
				return;
			}
			if (lock.hasKey || opensFromHere(lock)) {
				openLock(lock);
				tellAll(GameEvent::DoorOpened);
			} else if (m_started && blocking[m_who] < 0 && !m_cheats.has(Cheat::Walls)) {
				blocking[m_who] = static_cast<int>(i); // si hay varias, la primera: su llave es la que toca
			}
		});
	}
	forEach([&] {
		if (blocking[m_who] >= 0 && me().blockingLock < 0) {
			tell(GameEvent::DoorBlocked); // solo al llegar, no todo el rato
		}
		me().blockingLock = blocking[m_who];
	});
}

void Session::openLock(Lock& lock) {
	lock.isOpen = true;
	lock.closeLeft = lock.hasKey ? lock.openSeconds : kDoorWait;
	setLink(m_maze, lock.cell, lock.direction, true);
	setLink(m_walls, lock.cell, lock.direction, true);
}

// ¿Se abre sola, sin palanca? Por detrás, sí. Y también si ya no hay forma de volver a la palanca.
bool Session::opensFromHere(const Lock& lock) const {
	return lock.isTimed() && (me().cell == lock.farCell || (lock.hasClosed && findPath(m_maze, me().cell, lock.keyCell).empty()));
}

// Cuenta lo que le queda abierta a una puerta con tiempo, y la cierra. Entonces la palanca vuelve a su sitio.
void Session::runTimer(Lock& lock, double seconds) {
	const double before = lock.closeLeft;
	lock.closeLeft -= seconds;
	if (lock.closeLeft > 0) {
		if (lock.isCounting() && std::ceil(lock.closeLeft) < std::ceil(before)) {
			tellAll(GameEvent::DoorTick);
		}
		return;
	}
	const bool isBehind = findPlayer([&] { return opensFromHere(lock) && isAtDoor(m_maze, lock.cell, lock.direction, hasGravity(), me().position, kDoorReach); }) >= 0;
	if (isBehind || isInDoorway(lock.cell, lock.direction)) {
		lock.closeLeft = kDoorWait;
		lock.hasKey = false; // ya ha llegado: deja de contar
		return;
	}
	lock.isOpen = false;
	lock.hasClosed = true;
	lock.hasKey = m_cheats.has(Cheat::Keys);
	setLink(m_maze, lock.cell, lock.direction, false);
	setLink(m_walls, lock.cell, lock.direction, false);
}

const Lock* Session::closingLock() const {
	const Lock* first = nullptr;
	for (const Lock& lock : m_locks) {
		first = lock.isCounting() && (!first || lock.closeLeft < first->closeLeft) ? &lock : first;
	}
	return first;
}

int Session::leverHere() const {
	const auto found = std::find_if(m_locks.begin(), m_locks.end(), [&](const Lock& lock) { return lock.isLever && lock.keyCell == me().cell; });
	return found == m_locks.end() ? -1 : static_cast<int>(found - m_locks.begin());
}

int Session::targetAhead() const {
	const auto found = std::find_if(m_locks.begin(), m_locks.end(), [&](const Lock& lock) { return !lock.isOpen && std::find(lock.aims.begin(), lock.aims.end(), me().cell) != lock.aims.end(); });
	return found == m_locks.end() ? -1 : static_cast<int>(found - m_locks.begin());
}

bool Session::hasShotAt(int target) const {
	const Vec3 way = m_leverPositions[target] - me().position;
	return traceShot(m_walls, hasGravity(), me().position, way * (1 / length(way)), {{m_leverPositions[target], kTargetRadius}}).target >= 0;
}

Arms Session::listArms() const {
	Arms arms;
	if (std::none_of(m_locks.begin(), m_locks.end(), [](const Lock& lock) { return lock.isTarget && !lock.isOpen; })) {
		return arms;
	}
	bool hasGun = false;
	arms.isArmed = m_cheats.has(Cheat::Flight) || hasThrowable(Throwable::Bottle) || hasThrowable(Throwable::Grenade); // el vuelo guiado no necesita nada
	for (int number = 0; number < kWeaponCount; ++number) {
		const auto weapon = static_cast<Weapon>(number);
		if (hasWeapon(weapon) && canHitFromAfar(itemOf(weapon))) {
			hasGun = hasGun || traitsOf(weapon).needsAmmo();
			arms.isArmed = arms.isArmed || isLoaded(weapon);
		}
	}
	for (const Item& item : m_items) {
		if (!hasTaken(item) && (canHitFromAfar(item.kind) || (hasGun && item.kind == ItemKind::Ammo))) {
			arms.cells.push_back(item.cell);
		}
	}
	return arms;
}

// Mientras quede una diana, tiene que haber con qué darle. Si nadie lleva nada que disparar y no queda nada a mano, vuelve a salir algo
// de lo que ya se ha cogido: munición, si alguien tiene un arma, o lo primero que sirva.
void Session::restock(double seconds) {
	m_restockWait -= seconds;
	if (m_restockWait > 0) {
		return;
	}
	m_restockWait = kRestockSeconds;
	const bool isNeeded = std::any_of(m_locks.begin(), m_locks.end(), [](const Lock& lock) { return lock.isTarget && !lock.isOpen && !lock.hasKey; });
	if (!isNeeded || findPlayer([&] {
			const Arms arms = listArms();
			const std::vector<int> steps = stepsFrom(m_maze, me().cell);
			return arms.isArmed || std::any_of(arms.cells.begin(), arms.cells.end(), [&](int cell) { return steps[cell] < kUnreachable; });
		}) >= 0) {
		return;
	}
	const auto hasGunNow = [&] {
		for (int number = 0; number < kWeaponCount; ++number) {
			if (me().hasWeapon[number] && traitsOf(static_cast<Weapon>(number)).needsAmmo()) {
				return true;
			}
		}
		return false;
	};
	const bool hasGun = findPlayer(hasGunNow) >= 0;
	const auto findTaken = [&](auto isUseful) { return std::find_if(m_items.begin(), m_items.end(), [&](const Item& item) { return item.takenBy != 0 && isUseful(item.kind); }); };
	auto back = findTaken([&](ItemKind kind) { return hasGun && kind == ItemKind::Ammo; });
	back = back == m_items.end() ? findTaken(canHitFromAfar) : back;
	if (back != m_items.end()) {
		back->takenBy = 0;
		tellAll(GameEvent::ArmsBack);
	}
}

// ¿Pillaría esa puerta a alguien al cerrarse? A la vuelta de la esquina ya no está a su lado, pero puede que aún la toque.
bool Session::isInDoorway(int cell, int direction) {
	Maze closed = m_walls;
	setLink(closed, cell, direction, false);
	return findPlayer([&] { return hitsWall(closed, me().position, hasGravity() ? me().walker.body() : kFlyBody); }) >= 0;
}

// ¿Hay alguien, sin contar a las personas, así de cerca de esa puerta?
bool Session::isAnyoneAt(int cell, int direction, double reach) const {
	const auto isNear = [&](const auto& someone) { return isAtDoor(m_maze, cell, direction, hasGravity(), someone.position(), reach); };
	const auto isAliveNear = [&](const auto& someone) { return someone.isAlive() && isNear(someone); };
	return std::any_of(m_guards.begin(), m_guards.end(), isAliveNear) || std::any_of(m_spiderlings.begin(), m_spiderlings.end(), isAliveNear) || std::any_of(m_characters.begin(), m_characters.end(), isNear) ||
		   (m_friend && isNear(*m_friend)) || std::any_of(m_survivors.begin(), m_survivors.end(), isNear) || std::any_of(m_bystanders.begin(), m_bystanders.end(), isAliveNear);
}

// Las puertas sin llave se abren a quien se acerque: el jugador, un vigilante, un robot... Así, una que se mueve sola
// avisa de que viene alguien.
void Session::touchDoors(double seconds) {
	for (Door& door : m_doors) {
		const auto isPlayerNear = [&](const Player& player) { return !player.isAway() && isAtDoor(m_maze, door.cell, door.direction, hasGravity(), player.position, kPlainDoorReach); };
		const bool isPushed = std::any_of(m_players.begin(), m_players.end(), isPlayerNear) || isAnyoneAt(door.cell, door.direction, kPlainDoorReach);
		door.wait = isPushed ? kDoorWait : door.wait - seconds;
		if (door.isOpen && door.wait <= 0 && isInDoorway(door.cell, door.direction)) {
			door.wait = kDoorWait;
		}
		if (door.isOpen != (door.wait > 0)) {
			door.isOpen = !door.isOpen;
			setLink(m_walls, door.cell, door.direction, door.isOpen);
			forEach([&] {
				if (door.isOpen && m_started && length(me().position - centerOf(m_maze.cellOf(door.cell))) < kDoorEar) {
					tell(GameEvent::DoorMoved);
				}
			});
		}
		door.openness = std::clamp(door.openness + (door.isOpen ? seconds : -seconds) / kPlainDoorSeconds, 0.0, 1.0);
	}
}

// Tira de una palanca, o le da a una diana.
void Session::pullLever(int number) {
	m_started = true; // puede estar al lado del inicio
	m_locks[number].hasKey = true;
	m_lastLever = number;
	openLock(m_locks[number]);
	tellAll(GameEvent::LeverPulled);
	spring(m_locks[number].keyCell);
}

void Session::markWall() {
	if (m_finished || me().isAway()) {
		return;
	}
	std::optional<ChalkMark> mark = aimChalk(m_walls, hasGravity(), positionAt(1), me().look);
	if (!mark) {
		tell(GameEvent::ChalkMissed);
		return;
	}
	mark->owner = m_who;
	mark->madeAt = m_age;
	const bool isErased = putChalk(m_chalk, *mark) == ChalkChange::Erased;
	tell(isErased ? GameEvent::ChalkErased : GameEvent::Chalked);
	if (!isErased && !isVersus()) {
		tellOthers(GameEvent::PartnerChalked);
	}
}

void Session::push() {
	if (m_finished) {
		return;
	}
	if (const int lever = leverHere(); lever >= 0 && (!m_locks[lever].isOpen || m_locks[lever].isTimed())) {
		pullLever(lever);
		return;
	}
	if (const int hoist = hoistHere(); hoist >= 0) {
		m_started = true;
		m_hoists[hoist].target = m_layout.cellOf(me().cell)[1] - m_layout.cellOf(m_hoists[hoist].cell)[1];
		tell(GameEvent::HoistCalled);
		return;
	}
	// La primera pared de su celda a la que se llega yendo recto hacia donde mira. Mire arriba o abajo, da igual.
	const Vec3 aim = basisOf({me().look.yaw, 0}).forward;
	double nearest = std::numeric_limits<double>::infinity();
	int direction = East;
	for (const int side : kSideWays) {
		if (const double range = m_maze.reachTo(me().cell, side, me().position, aim); range < nearest) {
			nearest = range;
			direction = side;
		}
	}
	if (m_layout.hasLink(me().cell, direction)) {
		return; // ahí no hay pared, sino un paso o una puerta
	}
	const auto found = std::find_if(m_secrets.begin(), m_secrets.end(), [&](const Secret& secret) {
		return m_layout.joins(secret.cell, secret.direction, me().cell, m_layout.neighborOf(me().cell, direction));
	});
	if (found == m_secrets.end() || found->isAmbush) {
		tell(GameEvent::WallPushed);
	} else if (found->isCracked) {
		tell(GameEvent::CrackPushed);
	} else if (!found->isFound) {
		found->isFound = true;
		tellAll(GameEvent::SecretFound);
	}
}

// El jugador ha cogido lo que hay en esa celda: se abren las paredes que lo esperaban.
void Session::spring(int cell) {
	for (Secret& secret : m_secrets) {
		if (secret.isAmbush && !secret.isFound && secret.trigger == cell) {
			secret.isFound = true;
			secret.finder = m_who;
			tellAll(GameEvent::AmbushSprung);
		}
	}
	fire(Cause::Take, cell);
}

// Saltan los disparadores que esperaban eso en esa celda. Lo que se oye y lo que se lee sale de ellos mismos (hearNoises, message), y los
// vigilantes salen en stepTriggers.
void Session::fire(Cause cause, int cell) {
	for (Trigger& trigger : m_triggers) {
		const TriggerPlan& plan = trigger.plan;
		if (trigger.isSprung || plan.cause != cause || plan.cell != cell) {
			continue;
		}
		trigger.isSprung = true;
		if (plan.effect == Effect::Close || plan.effect == Effect::Flood) {
			tellAll(plan.effect == Effect::Close ? GameEvent::WallClosing : GameEvent::FloodStarted);
		} else if (plan.effect == Effect::Drain) {
			for (FloodPool& drain : m_drains) { // las plantas que ya había vaciado otro no cuentan
				if (&m_triggers[drain.trigger] == &trigger) {
					std::erase_if(drain.floors, [&](const std::vector<int>& floor) { return std::all_of(floor.begin(), floor.end(), [&](int wet) { return m_left[wet] <= 0; }); });
				}
			}
			tellAll(GameEvent::DrainStarted);
		} else if (plan.effect == Effect::Light) {
			switchLights(plan);
		}
		for (Secret& secret : m_secrets) {
			if (plan.effect == Effect::Open && !secret.isFound && secret.cell == plan.target && secret.direction == plan.direction) {
				secret.isFound = true;
				secret.finder = nearestTo(centerOf(m_maze.cellOf(cell)));
				tellAll(GameEvent::WallOpened);
			}
		}
	}
}

void Session::stepTriggers(double seconds) {
	if (m_started) { // en el inicio se está sin haber entrado
		forEach([&] {
			if (me().cell == m_maze.start) {
				fire(Cause::Step, me().cell);
			}
		});
	}
	for (Trigger& trigger : m_triggers) {
		trigger.age += trigger.isSprung ? seconds : 0;
		if (!trigger.isSprung || trigger.plan.effect != Effect::Appear) {
			continue;
		}
		for (std::size_t i = 0; i < m_guards.size(); ++i) {
			constexpr double kElbowRoom = 0.9; // no sale encima de nadie: espera a que se aparte
			const Vec3 place = centerOf(m_maze.cellOf(m_guards[i].home()));
			if (m_guards[i].isAway() && m_guards[i].home() == trigger.plan.target && !isDeep(m_now.waters[m_guards[i].home()]) && length(place - m_players[nearestTo(place)].position) > kElbowRoom) {
				bringOut(i);
			}
		}
	}
}

// Alguien ha vuelto al inicio: lo que le cortaba el paso, como al principio. Las paredes que han bajado suben, el agua se va, y sus
// disparadores vuelven a esperar.
void Session::resetTriggers() {
	for (Trigger& trigger : m_triggers) {
		if (trigger.plan.effect == Effect::Close || trigger.plan.effect == Effect::Flood) {
			trigger = {trigger.plan};
		}
	}
	stepFloods();
}

// Bajan las paredes que han cerrado los disparadores, y suben las que ya no.
void Session::moveShutters(double seconds) {
	for (Shutter& shutter : m_shutters) {
		if (!m_triggers[shutter.trigger].isSprung) {
			shutter.openness = std::min(1.0, shutter.openness + seconds / kSecretSeconds);
			if (shutter.isShut && shutter.openness >= kSecretGap) {
				shutter.isShut = false;
				setPassage(shutter.cell, shutter.direction, true);
			}
			continue;
		}
		const double lower = std::max(0.0, shutter.openness - seconds / kShutterSeconds);
		shutter.wait -= seconds;
		if (shutter.isShut || lower > kSecretGap) {
			shutter.openness = lower;
		} else if (shutter.wait <= 0 && !isInDoorway(shutter.cell, shutter.direction) && !isAnyoneAt(shutter.cell, shutter.direction, kShutterReach)) {
			if (hasWayWithout(shutter)) {
				shutter.isShut = true;
				setPassage(shutter.cell, shutter.direction, false);
			} else {
				shutter.wait = kShutterWait;
			}
		}
	}
}

// ¿Podrían salir todos si se cierra ese paso? Sin contar con que bajen las demás: también esperarán.
bool Session::hasWayWithout(const Shutter& shutter) {
	Maze closed = m_maze;
	setLink(closed, shutter.cell, shutter.direction, false);
	std::vector<Lock> locks = barriers();
	std::erase_if(locks, [](const Lock& lock) { return lock.closes; });
	return findPlayer([&] {
		closed.start = me().cell;
		return findWayOut(closed, locks, needsIdol() ? m_idol : -1, listMissing(), listArms()).empty();
	}) < 0;
}

// Sube el agua, o se va. A quien pilla dentro se lo lleva, menos a las personas y al amigo, que nadan.
void Session::stepFloods() {
	if (m_floods.empty() && m_drains.empty()) {
		return;
	}
	std::vector<double> left(m_rises.size(), 1);
	for (const FloodPool& drain : m_drains) {
		const Trigger& trigger = m_triggers[drain.trigger];
		for (std::size_t floor = 0; floor < drain.floors.size() && trigger.isSprung; ++floor) {
			for (const int cell : drain.floors[floor]) {
				left[cell] = std::min(left[cell], 1 - riseAt(trigger.age, trigger.plan.seconds, static_cast<int>(floor)));
			}
		}
	}
	std::vector<double> rises(m_rises.size(), 0);
	for (const FloodPool& flood : m_floods) {
		const Trigger& trigger = m_triggers[flood.trigger];
		for (std::size_t floor = 0; floor < flood.floors.size() && trigger.isSprung; ++floor) {
			for (const int cell : flood.floors[floor]) {
				rises[cell] = std::max(rises[cell], riseAt(trigger.age, trigger.plan.seconds, static_cast<int>(floor)));
			}
		}
	}
	std::vector<double> levels = rises;
	for (std::size_t cell = 0; cell < levels.size(); ++cell) {
		levels[cell] = left[cell] < 1 && isDeep(m_blueprint.waters[cell]) ? std::max(rises[cell], left[cell]) : rises[cell];
	}
	if (levels == m_rises && left == m_left) {
		return;
	}
	m_rises = levels;
	m_left = left;
	std::vector<bool> wasInWater;
	for (const Player& player : m_players) {
		wasInWater.push_back(isDeep(m_now.waters[player.cell]));
	}
	bool hasChanged = false;
	for (int cell = 0; cell < m_maze.cellCount(); ++cell) {
		const Water water = waterAfter(m_blueprint, cell, rises[cell], left[cell]);
		if (water == m_now.waters[cell]) {
			continue;
		}
		hasChanged = true;
		m_now.waters[cell] = water;
		m_now.burning[cell] = m_blueprint.burning[cell] && m_rises[cell] == 0;
		m_now.foggy[cell] = m_blueprint.foggy[cell] && !isDeep(water);
		m_now.gases[cell] = isDeep(water) ? Gas::None : m_blueprint.gases[cell];
		m_now.currents[cell] = isDeep(water) ? m_blueprint.currents[cell] : -1;
	}
	if (!hasChanged) {
		return;
	}
	if (!m_maze.currents.empty()) {
		m_maze.currents = m_now.currents;
	}
	if (m_blueprint.hasFires() || m_blueprint.hasToxicWater()) { // brillan
		setLights();
	}
	for (int cell = 0; cell < m_maze.cellCount(); ++cell) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (m_layout.hasLink(cell, direction)) {
				layRoad(cell, direction);
			}
		}
	}
	tellAll(GameEvent::WaterMoved);
	forEach([&] {
		if (isInWater() != wasInWater[m_who]) {
			crossSurface();
		}
	});
	const auto isUnder = [&](const Vec3& place) { return m_rises[m_maze.indexAt(place)] > 0 && isDeep(m_now.waters[m_maze.indexAt(place)]); };
	bool isKill = false;
	for (Guard& guard : m_guards) {
		if (guard.isAlive() && !isInvincible(guard.kind()) && isUnder(guard.position())) {
			guard.hurt(guard.health(), true);
			isKill = true;
		}
	}
	for (Spiderling& spiderling : m_spiderlings) {
		if (spiderling.isAlive() && isUnder(spiderling.position())) {
			spiderling.die();
		}
	}
	if (isKill) {
		tellAll(GameEvent::EnemyKilled);
	}
}

// El que esperaba a un disparador sale en su sitio, y va hacia la persona más cercana.
void Session::bringOut(std::size_t number) {
	Guard& guard = m_guards[number];
	guard.rise(m_maze);
	m_haveDropped[number] = false;
	m_preys[number] = nearestTo(guard.position());
	for (int daughter = 0; daughter < kBroodSize && isSpider(number); ++daughter) {
		m_spiderlings[firstDaughterOf(number) + daughter].comeAt(m_tunnels, guard.home());
	}
	guard.hear(roadsOf(guard), m_players[m_preys[number]].cell);
	m_impacts.push_back({guard.position()});
	tellAll(GameEvent::GuardCame);
}

void Session::gatherGuards() {
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		if (m_guards[i].isAway()) {
			m_guards[i].rise(m_maze);
			for (int daughter = 0; daughter < kBroodSize && isSpider(i); ++daughter) {
				m_spiderlings[firstDaughterOf(i) + daughter].comeAt(m_tunnels, m_guards[i].home());
			}
		}
	}
}

// El último que ha saltado, si aún no ha dado tiempo a leerlo.
const Trigger* Session::message() const {
	const Trigger* latest = nullptr;
	for (const Trigger& trigger : m_triggers) {
		const bool isShown = trigger.isSprung && trigger.plan.effect == Effect::Say && trigger.age < messageSeconds(trigger.plan.text);
		latest = isShown && (!latest || trigger.age < latest->age) ? &trigger : latest;
	}
	return latest;
}

// Las puertas de color y, como si lo fueran, las paredes que mueve un disparador y el agua que saca: su llave es la celda en la que salta. No
// están las que dependen de que caiga un vigilante, si no ha caído ya.
std::vector<Lock> Session::barriers() const {
	std::vector<Lock> barriers = m_locks;
	for (const Trigger& trigger : m_triggers) {
		const TriggerPlan& plan = trigger.plan;
		const bool closes = plan.effect == Effect::Close;
		if (movesWall(plan.effect) && (trigger.isSprung || isSure(plan)) && m_layout.hasLink(plan.target, plan.direction) == closes) {
			Lock wall;
			wall.cell = plan.target;
			wall.direction = plan.direction;
			wall.keyCell = plan.cell;
			wall.isLever = true; // se mueve desde lejos
			wall.hasKey = trigger.isSprung;
			wall.closes = closes;
			barriers.push_back(wall);
		}
	}
	for (const FloodPool& drain : m_drains) {
		const Trigger& trigger = m_triggers[drain.trigger];
		if (trigger.isSprung || isSure(trigger.plan)) {
			Lock water;
			water.keyCell = trigger.plan.cell;
			water.hasKey = trigger.isSprung;
			for (const std::vector<int>& floor : drain.floors) {
				std::copy_if(floor.begin(), floor.end(), std::back_inserter(water.pool), [&](int cell) { return isDeep(m_blueprint.waters[cell]); });
			}
			barriers.push_back(water);
		}
	}
	return barriers;
}

// Un camino, buscado con `find`: contando con las puertas de color y con las paredes que van a bajar y, si así no lo hay, también con las que
// se abren. Lo normal es que esas no hagan falta, y con cada una se tarda más. Como último intento, sin las que bajan: no encierran a nadie.
// Donde se puede sacar el agua, nadar es lo último: puede que no dé tiempo.
std::vector<int> Session::findWay(const std::function<std::vector<int>(const std::vector<Lock>&)>& find) const {
	const std::vector<Lock> all = barriers();
	const bool hasShutters = std::any_of(all.begin(), all.end(), [](const Lock& lock) { return lock.closes; });
	std::vector<int> way;
	for (const bool isDry : {true, false}) {
		const auto findWith = [&](bool hasOpeners, bool isShut) {
			std::vector<Lock> locks = m_locks;
			std::copy_if(all.begin() + static_cast<std::ptrdiff_t>(m_locks.size()), all.end(), std::back_inserter(locks), [&](const Lock& wall) { return !wall.pool.empty() ? isDry : wall.closes ? isShut : hasOpeners; });
			return find(locks);
		};
		way = findWith(false, true);
		way = way.empty() && all.size() > m_locks.size() ? findWith(true, true) : way;
		way = way.empty() && hasShutters ? findWith(true, false) : way;
		if (!way.empty() || m_drains.empty()) {
			break;
		}
	}
	return way;
}

std::vector<int> Session::wayOut() const {
	return findWay([&](const std::vector<Lock>& locks) { return findWayOut(m_maze, locks, m_idol, m_blueprint.survivorCells(), armsOf(m_blueprint)); });
}

// Suben las que se han empujado. Cuando ya se cabe por debajo, son un paso más.
void Session::raiseSecrets(double seconds) {
	for (Secret& secret : m_secrets) {
		if (!secret.isFound) {
			continue;
		}
		secret.openness = std::min(1.0, secret.openness + seconds / kSecretSeconds);
		if (secret.openness >= kSecretGap && !m_layout.hasLink(secret.cell, secret.direction)) {
			openSecret(secret);
			if (secret.isAmbush) {
				// Sale a por él, por lejos que estuviera lo que ha cogido.
				const int cell = m_players[secret.finder].cell;
				const int away = stepsFrom(m_roads, cell)[secret.cell];
				makeNoise(cell, away < kUnreachable ? std::max(kAmbushNoise, away + 1) : kAmbushNoise);
			}
		}
	}
}

int Session::foundSecrets() const {
	return static_cast<int>(std::count_if(m_secrets.begin(), m_secrets.end(), [](const Secret& secret) { return secret.isFound && !secret.isAmbush; }));
}

int Session::secretCount() const {
	return static_cast<int>(std::count_if(m_secrets.begin(), m_secrets.end(), [](const Secret& secret) { return !secret.isAmbush; }));
}

std::vector<int> Session::hintPath() const {
	if (isArena()) {
		return {}; // no hay a dónde ir
	}
	const Arms arms = listArms();
	std::vector<int> path = findWay([&](const std::vector<Lock>& locks) { return findNextPath(m_maze, locks, me().cell, goal(), arms); });
	// Si está entrando en un teletransporte, puede que lo mejor sea seguir y que se lo lleve.
	if (const int beyond = m_maze.jumpFrom(me().cell); beyond >= 0 && me().arrival != me().cell) {
		std::vector<int> onward = findWay([&](const std::vector<Lock>& locks) { return findNextPath(m_maze, locks, beyond, goal(), arms); });
		if (!onward.empty() && onward.size() < path.size()) {
			onward.insert(onward.begin(), me().cell);
			return onward;
		}
	}
	return path;
}

void Session::showHint() {
	if (m_finished || isHintVisible() || isArena()) {
		return;
	}
	m_hintLeft = kHintSeconds;
	m_hasAsked = true;
	m_seconds += kHintPenalty;
	m_started = true;
}

void Session::toggleFlashlight() {
	if (me().hasFlashlight && !m_finished) {
		me().isFlashlightOn = !me().isFlashlightOn;
		me().hasUsedFlashlight = true;
	}
}

bool Session::needsFlashlight() const {
	return me().hasFlashlight && !me().isFlashlightOn && !me().hasUsedFlashlight && !seesInDark() && m_plannedLights[currentCell()] == Light::Dark;
}

bool Session::isHidden() const {
	const bool isLitUp = std::any_of(m_guards.begin(), m_guards.end(), [&](const Guard& guard) { // con su linterna
		const std::vector<int> beam = listBeam(guard);
		return std::find(beam.begin(), beam.end(), me().cell) != beam.end();
	});
	const bool isInDark = !me().isFlashlightOn && !isFlashing() && !isLitUp && lightHere() == Light::Dark;
	const bool hasSeekers = isHorde() ? enemiesLeft() > 0 : killCount() < static_cast<int>(m_guards.size());
	return hasSeekers && (isInDark || isInFog() || isInWater());
}

void Session::setCheats(const Cheats& cheats) {
	const auto isLeaving = [&](Cheat cheat) { return m_cheats.has(cheat) && !cheats.has(cheat); };
	const bool isLanding = isLeaving(Cheat::Walls) || isLeaving(Cheat::Flight);
	m_cheats = cheats;
	if (isLanding) {
		forEach([&] { leaveWalls(); });
	}
}

// Al dejar de volar, vuelve a pesar. Y al dejar de atravesar paredes puede estar dentro de una: se le pone donde quepa, en la
// misma celda. Si es una celda sin pasos, no podría salir: vuelve al inicio.
void Session::leaveWalls() {
	const bool isShutIn = m_maze.links[me().cell] == 0;
	if (isShutIn) {
		me().cell = m_maze.start;
	}
	if (isShutIn || hitsWall(m_walls, me().position, hasGravity() ? walkerAt(m_walls, me().position).body() : kFlyBody)) {
		me().position = hasGravity() ? standIn(m_maze, me().cell) : centerOf(m_maze.cellOf(me().cell));
		me().previous = me().position;
	}
	me().walker = walkerAt(m_walls, me().position);
}

std::vector<GameEvent> Session::takeEvents() {
	std::vector<GameEvent> events = std::move(me().events);
	for (Player& player : m_players) {
		player.events.clear();
	}
	return events;
}

int Session::takenCount() const {
	return static_cast<int>(std::count_if(m_crystals.begin(), m_crystals.end(), [](const Crystal& crystal) {
		return crystal.taken;
	}));
}

unsigned Session::stars() const {
	if (!m_finished || isArena()) { // allí no hay salida
		return 0;
	}
	unsigned stars = StarExit;
	if (m_hasCheated) {
		return stars;
	}
	if (takenCount() == static_cast<int>(m_crystals.size())) {
		stars |= StarCrystals;
	}
	if (m_seconds <= m_targetSeconds) {
		stars |= StarTime;
	}
	return stars;
}

unsigned Session::challenges() const {
	if (isArena()) {
		return 0;
	}
	const bool hasGuards = !m_guards.empty();
	unsigned challenges = MedalByHeart;
	if (hasGuards && !m_blueprint.hasGuard(GuardKind::Boss)) { // a un jefe hay que derribarlo para salir, y se entera
		challenges |= MedalUnseen;
	}
	if (hasGuards || m_hasHearts || m_idol >= 0 || !m_crushers.empty()) {
		challenges |= MedalUnhurt;
	}
	return challenges;
}

unsigned Session::medals() const {
	const unsigned lost = (m_wasSeen ? MedalUnseen : 0U) | (m_wasHurt ? MedalUnhurt : 0U) | (m_hasAsked ? MedalByHeart : 0U);
	return m_hasCheated ? 0 : challenges() & ~lost;
}

} // namespace meshmaze
