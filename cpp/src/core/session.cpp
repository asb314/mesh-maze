#include "core/session.h"

#include "core/pilot.h"

#include "core/ambush.h"
#include "core/escape.h"
#include "core/fog.h"
#include "core/fountain.h"
#include "core/gas.h"
#include "core/power.h"
#include "core/search.h"

#include <algorithm>
#include <limits>
#include <numbers>
#include <utility>

namespace meshmaze {

namespace {

constexpr double kPi = std::numbers::pi;
// No se deja mirar recto arriba o abajo: ahí «adelante» deja de tener sentido.
constexpr double kPitchLimit = 1.55;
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
// Lo que abultan los que se pueden matar.
constexpr double kGuardRadius = 0.3;
constexpr double kSpiderRadius = 0.42; // y un jefe
constexpr double kSpiderlingRadius = 0.17;
constexpr double kBarrelRadius = 0.17;
constexpr double kFragileRadius = 0.13;
// Puntos de vida que quita una explosión: a un vigilante lo mata, y a una araña grande casi.
constexpr int kBlastDamage = 6;
constexpr double kShatterReach = 2; // a los que están así de cerca, la armadura los aturde al romperse: suelen venir varios juntos
constexpr double kBlastClose = 0.8; // más cerca que esto, al jugador le quita dos corazones en vez de uno
// A los cazadores se les dice cada poco a dónde ir: a esos pasos por delante del jugador.
constexpr double kCallSeconds = 0.4;
constexpr int kCutSteps = 4;
constexpr double kBurstNear = 4; // a cuántas celdas se oye reventar una bola de fuego
constexpr double kGone = 100;	 // con esta edad, un proyectil desaparece sin que se lo vea reventar
constexpr double kEndless = std::numeric_limits<double>::infinity();
constexpr int kAmbushNoise = 12;	// a cuántos pasos se oye abrirse la pared de una emboscada
constexpr int kBlastNoise = 20;		// a cuántos pasos se oye
constexpr double kBarrelNotice = 4; // desde donde se avisa de lo que hace un barril
constexpr double kTrapNotice = 3;	// y un lanzaclavos
// Lo que pasa entre dos chasquidos cuando no queda munición.
constexpr double kEmptySeconds = 0.4;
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
constexpr double kPlainDoorReach = 0.55; // se abren un poco antes: quien no las conoce no llega a frenar
// Cuánto espera abierta una puerta sin llave cuando ya no hay nadie, y a cuántas celdas la oye el jugador moverse.
constexpr double kDoorWait = 0.7;
constexpr double kDoorEar = 3;
// Cada cuánto miran el camino los exploradores que lo señalan.
constexpr double kGuideSeconds = 0.2;
// Lo que tarda en subir una puerta secreta, y desde dónde queda hueco para pasar por debajo.
constexpr double kSecretSeconds = 1.3;
constexpr double kSecretGap = 0.75;

// Diez segundos de margen, dos por celda del camino, quince por vigilante, que obliga a esperar o a dar
// un rodeo, sesenta por un jefe, que hay que derribarlo, y diez por llave, persona o ídolo, que hay que encontrar. Redondeado
// hacia arriba a múltiplos de cinco.
double targetFor(const Maze& maze, const std::vector<Lock>& locks, const std::vector<GuardPlan>& guards, int idol, const std::vector<int>& people) {
	const std::size_t cells = findWayOut(maze, locks, idol, people).size();
	const std::size_t steps = cells > 0 ? cells - 1 : 0;
	const auto bosses = static_cast<std::size_t>(std::count_if(guards.begin(), guards.end(), [](const GuardPlan& guard) { return guard.kind == GuardKind::Boss; }));
	const std::size_t total = 10 + 2 * steps + 15 * guards.size() + 45 * bosses + 10 * (locks.size() + people.size()) + (idol >= 0 ? 10 : 0);
	return std::ceil(static_cast<double>(total) / 5) * 5;
}

double speedOf(MissileKind kind) {
	return kind == MissileKind::Fireball ? kFireballSpeed : kind == MissileKind::Bottle ? kBottleSpeed : traitsOf(kind == MissileKind::Rocket ? Weapon::Launcher : Weapon::Plasma).speed;
}

} // namespace

Session::Session(const Blueprint& blueprint)
	: m_blueprint(blueprint), m_traits(traitsOf(blueprint.skill)), m_layout(layoutWithoutSecrets(blueprint)), m_roads(m_layout), m_maze(m_layout), m_plannedLights(lightsOf(blueprint)), m_lights(m_plannedLights), m_discovery(m_layout.cellCount()) {
	for (int color = 0; color < kMaxDoors; ++color) {
		const LockPlan& lock = blueprint.locks[color];
		if (lock.hasDoor() && lock.hasKey()) {
			m_locks.push_back({color, lock.cell, lock.direction, lock.keyCell, lock.isLever});
			if (lock.isTimed) {
				setTimer(m_locks.back(), m_layout, blueprint);
			}
			setLink(m_maze, lock.cell, lock.direction, false);
		}
	}
	m_walls = m_maze;
	for (const DoorPlan& door : blueprint.doors) {
		if (door.isSecret) {
			m_secrets.push_back({.cell = door.cell, .direction = door.direction, .isCracked = door.isCracked, .isAmbush = door.isAmbush, .trigger = door.isAmbush ? triggerOf(blueprint, door) : -1});
		} else {
			m_doors.push_back({door.cell, door.direction});
			setLink(m_walls, door.cell, door.direction, false);
		}
	}
	std::replace(m_lights.begin(), m_lights.end(), Light::Flickering, m_flicker);
	closeWater(m_roads, blueprint);
	m_hasHearts = blueprint.takesHearts();
	m_player.hearts = fullHearts();
	if (hasGravity()) {
		for (Maze* maze : {&m_layout, &m_roads, &m_maze, &m_walls}) {
			markLifts(*maze, blueprint);
		}
		for (const int cell : blueprint.lifts) {
			m_lifts.push_back({cell});
		}
	}
	openWindows(m_walls, blueprint);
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
		m_roads.perils = m_layout.perils;
	}
	for (const int cell : blueprint.crystals) {
		m_crystals.push_back({cell});
	}
	m_player.hasFlashlight = blueprint.flashlight < 0;
	m_player.hasMask = startsWithMask(blueprint);
	m_idol = blueprint.idolCell();
	m_targetSeconds = targetFor(m_maze, m_locks, blueprint.guards, m_idol, blueprint.survivorCells());
	m_visited.assign(m_maze.links.size(), false);
	m_crossed.assign(m_maze.links.size(), 0);
	m_visited[m_maze.start] = true;
	m_discovery.enter(m_maze.start);
	const CornerList corners = listTakenCorners(blueprint);
	placeThings(corners);
	placeGuards();
	placeCharacters(corners);
	standAtStart();
	chooseRescue();
}

// Al empezar, y cada vez que lo atrapa un vigilante.
void Session::standAtStart() {
	m_player.cell = m_maze.start;
	m_player.walker = {};
	m_player.walker.position = standIn(m_maze, m_player.cell);
	m_player.position = hasGravity() ? m_player.walker.position : centerOf(m_maze.cellOf(m_player.cell));
	m_player.previous = m_player.position;
	lookAtOpening();
}

void Session::placeAt(const Vec3& position, const Look& look, bool hasLight) {
	Cell cell;
	for (int axis = 0; axis < 3; ++axis) {
		cell[axis] = static_cast<int>(std::floor(position[axis]));
	}
	m_player.cell = m_maze.indexOf(cell);
	m_player.position = m_player.previous = position;
	m_player.look = look;
	m_player.isFlashlightOn = hasLight;
	m_discovery.look(m_walls, hasGravity(), m_player.position, m_player.look, m_lights, m_blueprint, hasLight);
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
			const std::vector<int> fromHome = stepsFrom(m_roads, plan.cell);
			std::copy_if(plan.route.begin(), plan.route.end(), std::back_inserter(zone), [&](int cell) {
				return fromHome[cell] < kUnreachable;
			});
		}
		const std::string seed = "vigilante:" + std::to_string(i) + ":" + m_blueprint.seed;
		m_guards.emplace_back(m_maze, plan.cell, zone, seed, plan.patrol == Patrol::Route, plan.kind, m_blueprint.skill);
		for (int number = 0; number < kBroodSize && plan.kind == GuardKind::Spider; ++number) {
			m_spiderlings.emplace_back(m_roads, plan.cell, number);
		}
	}
}

void Session::placeThings(const CornerList& corners) {
	const std::vector<Prop> props = propsOf(m_blueprint);
	m_fragileProps = listFragile(layout(), props, m_blueprint.materials);
	std::copy_if(props.begin(), props.end(), std::back_inserter(m_reflectors), [](const Prop& prop) { return isReflective(prop.kind); });
	for (const Lock& lock : m_locks) {
		m_leverPositions.push_back(standInCorner(layout(), lock.keyCell, corners[lock.keyCell]));
	}
	for (const ItemPlan& item : m_blueprint.items) {
		if (item.kind == ItemKind::Barrel) {
			m_barrels.push_back({item.cell, standInCorner(layout(), item.cell, corners[item.cell])});
		} else if (item.kind == ItemKind::Survivor) {
			m_survivors.emplace_back(layout(), item.cell);
		} else if (item.kind == ItemKind::Camera) {
			m_cameras.emplace_back(layout(), item.cell);
		} else {
			m_items.push_back({item.kind, item.cell, centerOf(m_maze.cellOf(item.cell))});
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
		if (m_maze.hasLink(m_player.cell, direction)) {
			m_player.look = look;
			return;
		}
	}
}

void Session::turn(double yaw, double pitch) {
	m_player.look.yaw += yaw;
	m_player.look.pitch = std::clamp(m_player.look.pitch + pitch, -kPitchLimit, kPitchLimit);
}

void Session::step(const PlayerInput& input, double seconds) {
	m_player.previous = m_player.position;
	m_player.previousSink = m_player.sink;
	if (m_finished) {
		return;
	}
	m_hasCheated = m_hasCheated || m_cheats.changeGame();
	stepLights(seconds);
	move(input, seconds);
	// El reloj arranca con el primer movimiento, no mientras se lee el consejo.
	m_started = m_started || m_cheats.has(Cheat::Flight) || !input.isIdle();
	if (m_started) {
		m_seconds += seconds;
	}
	m_hintLeft = std::max(0.0, m_hintLeft - seconds);
	const bool wasInWater = isInWater();
	enterCell(m_maze.indexAt(m_player.position));
	if (isInWater() != wasInWater) {
		crossSurface();
	}
	m_player.jumpAge += seconds;
	touchTeleports();
	wade(seconds);
	m_player.maskShare = std::clamp(m_player.maskShare + (m_player.isMaskOn ? seconds : -seconds) / kMaskSeconds, 0.0, 1.0);
	touchFire(seconds);
	breathe(seconds);
	touchThings();
	stepEscape(seconds);
	stepPowers(seconds);
	touchLocks(seconds);
	touchDoors(seconds);
	raiseSecrets(seconds);
	stepCrushers(seconds);
	m_discovery.look(m_walls, hasGravity(), m_player.position, m_player.look, m_lights, m_blueprint, m_player.isFlashlightOn || isFlashing() || hasPower(Power::NightVision));
	stepCharacters(seconds);
	m_player.shotAge += seconds;
	m_player.drawAge += seconds;
	m_player.reload = std::max(0.0, m_player.reload - seconds);
	for (Impact& impact : m_impacts) {
		impact.age += seconds;
	}
	std::erase_if(m_impacts, [](const Impact& impact) { return impact.age > kImpactSeconds; });
	if (input.fire && !m_finished) {
		shoot();
	}
	if (m_started && !m_finished) {
		stepCameras(seconds);
		callHunters(seconds);
		stepGuards(seconds);
		stepFriend(seconds);
		stepSurvivors(seconds);
		stepMissiles(seconds);
		stepTraps(seconds);
		stepSpiderlings(seconds);
		stepBarrels(seconds);
		if (m_hadBoss && !boss()) {
			m_events.push_back(GameEvent::BossFallen);
		}
		m_hadBoss = boss() != nullptr;
	}
}

// Lleva al jugador, de la manera que toque.
void Session::move(const PlayerInput& input, double seconds) {
	const bool isGliding = m_cheats.has(Cheat::Flight) && input.isIdle(); // con las teclas se lleva a mano
	m_player.isLost = false;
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
	m_player.glide = isGliding ? m_player.glide : Vec3{0, 0, 0};
	m_player.walked += length(m_player.position - m_player.previous);
}

void Session::stepGuards(double seconds) {
	bool isCaught = false;
	m_player.hearts = m_player.cell == m_maze.start ? std::max(m_player.hearts, fullHearts()) : m_player.hearts;
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		Guard& guard = m_guards[i];
		if (canRise(guard)) {
			guard.rise(m_maze);
		}
		if (guard.isFighting() && !m_guards[guard.rival()].isAlive()) {
			guard.makePeace();
		}
		if (guard.isFighting()) {
			duel(i, seconds);
			continue;
		}
		if (guard.step(m_roads, m_walls, hasGravity(), m_player.position, seconds, sightFrom(guard.position()))) {
			m_events.push_back(GameEvent::GuardAlerted);
			if (m_blueprint.hasCleverGuards()) {
				makeNoise(m_player.cell, kCallReach); // da la voz a los demás
			}
		}
		if (const int trail = guard.takeTrail(); trail >= 0 && m_blueprint.hasCleverGuards()) {
			searchFrom(guard, trail);
		}
		if (guard.takeShot()) {
			throwFireball(static_cast<int>(i), m_player.position);
		}
		m_wasSeen = m_wasSeen || (guard.isAlive() && guard.isChasing());
		if (isSafe() || !guard.touches(m_player.position)) {
			continue;
		}
		if (breakArmor()) {
			continue;
		}
		const bool isWraith = guard.kind() == GuardKind::Wraith;
		const int bite = isSpider(i) || isWraith ? 1 : guard.kind() == GuardKind::Boss ? 2 : mostHearts(); // los demás lo atrapan
		if (m_player.hearts > bite) {
			// Pica y se queda un momento quieta: da tiempo a escapar.
			m_player.hearts -= bite;
			m_wasHurt = true;
			m_events.push_back(isSpider(i) ? GameEvent::Bitten : isWraith ? GameEvent::Clawed : GameEvent::Mauled);
			guard.rest();
		} else {
			isCaught = true;
		}
	}
	if (isCaught) {
		sendToStart(GameEvent::Caught);
	}
}

// En la dificultad más alta, los que caen se levantan al cabo de un rato en su sitio, si el jugador no está cerca. Si se levantase
// un jefe, se volvería a cerrar la salida.
bool Session::canRise(const Guard& guard) const {
	constexpr double kRiseDistance = 3;
	const bool isDue = m_traits.riseSeconds > 0 && !guard.isAlive() && guard.secondsDead() > m_traits.riseSeconds;
	return isDue && guard.kind() != GuardKind::Boss && length(centerOf(m_maze.cellOf(guard.home())) - m_player.position) > kRiseDistance;
}

// Mientras se pelea con otro, no hace caso al jugador: es la ocasión de pasar.
void Session::duel(std::size_t number, double seconds) {
	Guard& guard = m_guards[number];
	const int rival = guard.rival();
	const Vec3 target = m_guards[rival].position();
	if (guard.duel(m_roads, m_walls, hasGravity(), target, seconds)) {
		m_events.push_back(GameEvent::GuardStruck);
		strike(rival, static_cast<int>(number), guard.kind() == GuardKind::Boss ? 2 : 1);
	}
	if (guard.takeShot()) {
		throwFireball(static_cast<int>(number), target);
	}
}

// Uno le da a otro, a propósito o sin querer: se enfada con él.
void Session::strike(int struck, int striker, int damage) {
	Guard& guard = m_guards[struck];
	const bool isNews = guard.rival() != striker && m_guards[striker].rival() != struck;
	guard.hurt(damage);
	m_impacts.push_back({guard.position(), true});
	if (m_guards[striker].isAlive()) {
		guard.fight(striker);
	}
	if (isNews && guard.isFighting()) {
		m_events.push_back(GameEvent::GuardsFighting);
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
	guard.search(m_roads, pickSpots(m_roads, trail, m_roads.indexAt(guard.position()), taken));
}

// Mientras alguien persigue al jugador, los cazadores van a esperarlo más adelante, por donde se va a la salida o a su llave.
// Si el jugador se aleja de ahí, van a donde está.
void Session::callHunters(double seconds) {
	m_callWait -= seconds;
	if (m_callWait > 0 || !isChased()) {
		return;
	}
	m_callWait = kCallSeconds;
	const std::vector<int> path = findNextPath(m_maze, m_locks, m_player.cell, goal());
	int steps = std::min(kCutSteps, static_cast<int>(path.size()) - 2); // delante de la salida, no encima
	steps -= steps > 0 && m_blueprint.crushers[path[steps]] ? 1 : 0;	 // ni debajo de una prensa
	const int cell = steps < 1 || path[1] == m_player.lastCell ? m_player.cell : path[steps];
	for (Guard& guard : m_guards) {
		if (guard.kind() == GuardKind::Hunter) {
			guard.intercept(m_roads, cell);
		}
	}
}

void Session::throwFireball(int thrower, const Vec3& target) {
	const Vec3 from = m_guards[thrower].position();
	const Vec3 way = target - from;
	const Vec3 direction = way * (1 / std::max(length(way), 1e-6));
	const Vec3 mouth = from + direction * 0.25;
	m_missiles.push_back({.thrower = thrower, .position = mouth, .previous = mouth, .direction = direction});
	m_events.push_back(GameEvent::FireballThrown);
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
	// Sin pared entre ese punto y el jugador. Es para puntos muy cercanos: en su celda o en una de al lado.
	const auto isBeside = [&](const Vec3& point) {
		const int cell = m_walls.indexAt(point);
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (m_walls.neighborOf(cell, direction) == m_player.cell) {
				return m_walls.hasLink(cell, direction) || m_walls.hasWindow(cell, direction);
			}
		}
		return cell == m_player.cell;
	};
	bool isHit = false;
	std::vector<Vec3> blasts; // para el final: si una explosión se lleva al jugador, se borran todos
	for (Missile& missile : m_missiles) {
		missile.previous = missile.position;
		if (!missile.isFlying()) {
			missile.burstAge += seconds;
			continue;
		}
		missile.age += seconds;
		const double advance = speedOf(missile.kind) * seconds;
		std::vector<Target> targets = missile.thrower ? listVictims(m_guards[*missile.thrower].kind()) : listTargets();
		if (!missile.thrower) {
			const std::vector<Target> fragile = listBreakable(missile.position, missile.direction);
			targets.insert(targets.end(), fragile.begin(), fragile.end());
		}
		const Hit hit = traceShot(m_walls, hasGravity(), missile.position, missile.direction, targets);
		breakGlassAlong(hit, missile.position, missile.direction, advance);
		const bool isBursting = length(hit.position - missile.position) <= advance;
		missile.position = isBursting ? hit.position : missile.position + missile.direction * advance;
		// Al jugador no lo mira traceShot, que hace los blancos tan altos como su celda: de una bola se escapa también subiendo.
		if (missile.thrower && !isSafe() && length(missile.position - m_player.position) < kFireballReach && isBeside(missile.position)) {
			isHit = true;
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
				blasts.push_back(missile.position);
			}
		} else if (missile.kind == MissileKind::Bottle) {
			if (hit.isOutside) {
				missile.burstAge = kGone;
			} else {
				smash(missile, hit.target);
			}
		} else if (!missile.thrower) {
			if (const std::optional<GameEvent> event = hurtTarget(hit.target, missile.damage, false)) {
				m_events.push_back(*event);
				m_impacts.push_back({missile.position, true});
			}
		} else if (hit.target >= barrels) {
			strike(hit.target - barrels, *missile.thrower, missile.damage);
		} else if (hit.target >= 0) {
			m_barrels[hit.target].ignite();
		}
		if (hit.target < 0 && !hit.isOutside) {
			breakMirrorAt(missile.position);
		}
		if (missile.kind != MissileKind::Rocket && missile.kind != MissileKind::Bottle && length(missile.position - m_player.position) < kBurstNear) {
			m_events.push_back(GameEvent::FireballBurst);
		}
	}
	std::erase_if(m_missiles, [](const Missile& missile) { return missile.burstAge > (missile.kind == MissileKind::Rocket ? kBlastSeconds : kBurstSeconds); });
	if (isHit && !breakArmor()) {
		loseHearts(1, GameEvent::Scorched, GameEvent::ShotDown);
	}
	for (const Vec3& point : blasts) {
		explode(point);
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
	bool isHit = false;
	for (Volley& volley : m_volleys) {
		isHit = sweep(volley, seconds) || isHit;
	}
	std::erase_if(m_volleys, [](const Volley& volley) { return volley.stuckAge > kStuckSeconds; });
	if (isHit && !breakArmor()) {
		loseHearts(1, GameEvent::Nailed, GameEvent::NailedDown);
	}
}

// Avanza una salva, que llena el pasillo de lado a lado. Devuelve si acaba de dar al jugador.
bool Session::sweep(Volley& volley, double seconds) {
	volley.previous = volley.reach;
	if (!volley.isFlying()) {
		volley.stuckAge += seconds;
		return false;
	}
	volley.reach += kNailSpeed * seconds;
	const int axis = axisOf(volley.direction);
	const double ahead = std::abs(centerOf(m_walls.cellOf(volley.cell))[axis] - volley.from[axis]) + 0.5; // hasta el final de esa celda
	if (volley.reach >= ahead) {
		if (m_walls.hasLink(volley.cell, volley.direction)) {
			volley.cell = m_walls.neighborOf(volley.cell, volley.direction);
		} else if (m_walls.hasWindow(volley.cell, volley.direction)) {
			breakGlass(volley.cell, volley.direction);
			const int beyond = m_walls.beyondWindow(volley.cell, volley.direction);
			volley.stuckAge = beyond < 0 ? 2 * kStuckSeconds : -1; // se pierden en el paisaje
			volley.cell = beyond < 0 ? volley.cell : beyond;
		} else {
			volley.reach = ahead;
			volley.stuckAge = 0;
			m_events.push_back(GameEvent::NailsStuck);
		}
	}
	// ¿Está en esa celda, y le acaban de llegar?
	const auto isReached = [&](const Vec3& point, unsigned bit) {
		const double range = std::abs(point[axis] - volley.from[axis]);
		const bool isStruck = m_walls.indexAt(point) == volley.cell && std::abs(range - volley.reach) < kNailReach && (volley.struck & bit) == 0;
		volley.struck |= isStruck ? bit : 0;
		return isStruck;
	};
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		if (m_guards[i].isAlive() && m_guards[i].isChasing() && isReached(m_guards[i].position(), 2u << i)) {
			m_guards[i].hurt(1);
			m_impacts.push_back({m_guards[i].position(), true});
		}
	}
	return !isSafe() && isReached(m_player.position, 1);
}

bool Session::isByTrap() const {
	return std::any_of(m_traps.begin(), m_traps.end(), [&](const Trap& trap) {
		return length(centerOf(m_walls.cellOf(trap.cell)) - m_player.position) < kTrapNotice && canSee(m_walls, hasGravity(), m_player.cell, trap.cell, 4);
	});
}

bool Session::isByCamera() const {
	return std::any_of(m_cameras.begin(), m_cameras.end(), [&](const SecurityCamera& camera) {
		return !camera.isBroken() && length(camera.position() - m_player.position) < kTrapNotice && canSee(m_walls, hasGravity(), m_player.cell, camera.cell(), 4);
	});
}

int Session::reachOf(const SecurityCamera& camera) const {
	int cell = camera.cell();
	int reach = 0;
	while (camera.direction() >= 0 && reach < kGuardSight) {
		cell = m_walls.hasLink(cell, camera.direction()) ? m_walls.neighborOf(cell, camera.direction()) : m_walls.beyondWindow(cell, camera.direction());
		if (cell < 0) {
			break;
		}
		++reach;
	}
	return reach;
}

// ¿Lo tiene delante? Ve lo mismo que un vigilante: menos a oscuras y con niebla, y nada si es invisible o está bajo el agua.
bool Session::isSeenBy(const SecurityCamera& camera) const {
	const int direction = camera.direction();
	if (isSafe() || direction < 0) {
		return false;
	}
	const int axis = axisOf(direction);
	const int ahead = (m_walls.cellOf(m_player.cell)[axis] - m_walls.cellOf(camera.cell())[axis]) * signOf(direction);
	const auto sight = static_cast<int>(std::lround(sightFrom(camera.position()) * traitsOf(m_blueprint.skill).sight));
	return ahead > 0 && canSee(m_walls, hasGravity(), camera.cell(), m_player.cell, sight);
}

void Session::stepCameras(double seconds) {
	for (SecurityCamera& camera : m_cameras) {
		const SecurityCamera::News news = camera.step(isSeenBy(camera), seconds);
		if (news == SecurityCamera::News::Spotted) {
			m_events.push_back(GameEvent::CameraSpotted);
		} else if (news == SecurityCamera::News::Alarm) {
			m_events.push_back(GameEvent::CameraAlarm);
			m_wasSeen = true;
			makeNoise(m_player.cell, m_roads.cellCount()); // se oye en todo el laberinto
		}
	}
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
				pushAside(crusher.cell);
			}
		}
		const double left = crusher.secondsLeft();
		const Maze::Peril peril = left <= 0 ? Maze::Peril::Now : left < kCrusherCaution ? Maze::Peril::Soon : Maze::Peril::None;
		m_layout.perils[crusher.cell] = m_roads.perils[crusher.cell] = peril;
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
		if (guard.isAlive() && isUnder(guard)) {
			guard.hurt(guard.kind() == GuardKind::Boss ? kCrusherDamage : guard.health());
			(guard.isAlive() ? isWound : isKill) = true;
			m_impacts.push_back({guard.position(), true});
		}
	}
	for (Spiderling& spiderling : m_spiderlings) {
		if (spiderling.isAlive() && isUnder(spiderling)) {
			spiderling.die();
			isKill = true;
		}
	}
	if (isKill || isWound) {
		m_events.push_back(isKill ? GameEvent::EnemyKilled : GameEvent::EnemyHurt);
	}
	bool isBlocked = isWound || (m_friend && isUnder(*m_friend)) || std::any_of(m_survivors.begin(), m_survivors.end(), isUnder);
	if (m_player.cell == crusher.cell && !m_cheats.has(Cheat::Walls)) { // quien atraviesa paredes, también la atraviesa a ella
		if (isUntouchable() || breakArmor()) {
			isBlocked = true;
		} else {
			sendToStart(GameEvent::Crushed);
		}
	}
	if (isBlocked) {
		crusher.bounce();
	}
}

// Una prensa acaba de bajar: si el jugador está al lado y asomaba dentro, se queda fuera.
void Session::pushAside(int cell) {
	const Body& body = hasGravity() ? kWalkBody : kFlyBody;
	if (m_cheats.has(Cheat::Walls) || m_player.cell == cell || !hitsWall(m_walls, m_player.position, body)) {
		return;
	}
	const Vec3 center = centerOf(m_walls.cellOf(cell));
	const double reach = 0.501 + body.side;
	for (const int axis : {0, 2}) {
		const double away = m_player.position[axis] - center[axis];
		if (std::abs(away) > 0.5 && std::abs(away) < reach) {
			m_player.position[axis] = center[axis] + (away > 0 ? reach : -reach);
		}
	}
	m_player.walker.position = m_player.position;
}

bool Session::isByCrusher() const {
	return std::any_of(m_crushers.begin(), m_crushers.end(), [&](const Crusher& crusher) {
		return m_layout.areLinked(crusher.cell, m_player.cell) || (length(centerOf(m_walls.cellOf(crusher.cell)) - m_player.position) < kTrapNotice && canSee(m_layout, hasGravity(), m_player.cell, crusher.cell, 4));
	});
}

void Session::sendToStart(GameEvent reason) {
	// De vuelta al principio. Los cristales, lo explorado y el reloj se quedan como estaban.
	++m_timesCaught;
	m_wasHurt = true;
	m_events.push_back(reason);
	m_player.hearts = std::max(m_player.hearts, fullHearts());
	m_player.heat = 0;
	m_player.air = 1;
	m_player.sink = m_player.previousSink = 0;
	m_hasIdol = false; // vuelve a su sitio
	m_missiles.clear();
	for (Item& item : m_items) {
		item.taken = item.taken && item.kind != ItemKind::Idol && item.kind != ItemKind::Bottles;
	}
	m_player.bottles = 0; // y las botellas al suyo: puede que sin ellas no haya forma de pasar
	standAtStart();
	if (hasCompanion()) {
		m_friend->comeTo(layout(), m_player.cell); // vuelve con él
	}
	for (const int index : m_line) { // y las personas que ya ha rescatado
		m_survivors[index].comeTo(layout(), m_player.cell);
	}
	chooseRescue();
	for (Guard& guard : m_guards) {
		guard.reset(m_maze);
	}
	for (Spiderling& spiderling : m_spiderlings) {
		spiderling.reset(m_roads);
	}
}

void Session::stepSpiderlings(double seconds) {
	const Vec3 aim = basisOf({m_player.look.yaw, hasGravity() ? 0 : m_player.look.pitch}).forward; // al andar, se mire al suelo o al frente
	std::size_t next = 0;
	for (std::size_t i = 0; i < m_guards.size(); ++i) {
		for (int number = 0; number < kBroodSize && isSpider(i); ++number) {
			Spiderling& spiderling = m_spiderlings[next++];
			const Vec3 way = spiderling.position() - m_player.position;
			const bool isInBeam = dot(way, aim) > kBeamCosine * length(way) &&
								  canSee(m_walls, false, m_player.cell, m_maze.indexAt(spiderling.position()), kBeamCells);
			const bool isLit = (m_player.isFlashlightOn && (spiderling.isClinging() || isInBeam)) || isInWater(); // el agua también las suelta
			if (spiderling.step({m_roads, m_walls, hasGravity(), m_guards[i].position(), m_player.position, isLit, sightFrom(spiderling.position())}, seconds)) {
				m_events.push_back(GameEvent::SpiderlingLanded);
			}
		}
	}
}

// A cuántas celdas lo ven donde está. Un fogonazo lo descubre igual que la linterna.
int Session::sightHere() const {
	if (m_cheats.has(Cheat::Flight)) {
		return -1;
	}
	if ((hasPower(Power::Invisibility) && !isFlashing()) || isInWater()) {
		return 0;
	}
	return sightAt(lightHere(), m_player.isFlashlightOn || isFlashing());
}

// Y a cuántas lo ve quien está en ese punto: con niebla en medio, menos.
int Session::sightFrom(const Vec3& position) const {
	const int sight = sightHere();
	return isFogBetween(m_blueprint, m_maze.indexAt(position), m_player.cell) ? std::min(sight, kFogSight) : sight;
}

std::optional<Weapon> Session::weapon() const {
	if (hasWeapon(m_player.weapon)) {
		return m_player.weapon;
	}
	for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
		if (m_player.hasWeapon[weapon]) {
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
		m_player.weapon = weapon;
		m_player.drawAge = 0;
		m_player.reload = std::max(m_player.reload, kDrawSeconds); // cambiar no sirve para disparar antes
		m_events.push_back(GameEvent::WeaponChanged);
	}
}

void Session::shoot() {
	const std::optional<Weapon> held = weapon();
	if (!held || m_player.reload > 0) {
		return;
	}
	const WeaponTraits& traits = traitsOf(*held);
	if (!isLoaded(*held)) {
		// Sin munición saca otra. El lanzacohetes no: de cerca, es peligroso cogerlo sin querer.
		constexpr Weapon kSpares[] = {Weapon::Shotgun, Weapon::Pistol, Weapon::Plasma, Weapon::Axe};
		const auto spare = std::find_if(std::begin(kSpares), std::end(kSpares), [&](Weapon weapon) { return hasWeapon(weapon) && isLoaded(weapon); });
		if (spare != std::end(kSpares)) {
			takeOut(*spare);
		} else {
			m_player.reload = kEmptySeconds;
			m_events.push_back(GameEvent::GunEmpty);
		}
		return;
	}
	m_player.ammo[static_cast<int>(*held)] -= traits.needsAmmo() && !hasEndlessAmmo() ? 1 : 0;
	m_player.reload = traits.seconds;
	m_player.shotAge = 0;
	constexpr GameEvent kShots[] = {GameEvent::PistolFired, GameEvent::ShotgunFired, GameEvent::AxeSwung, GameEvent::PlasmaFired, GameEvent::RocketFired}; // en el orden de Weapon
	static_assert(std::size(kShots) == kWeaponCount);
	m_events.push_back(kShots[static_cast<int>(*held)]);
	if (traits.speed > 0) {
		launch(*held);
	} else if (strikeWith(*held) && traits.reach > 0) {
		m_events.push_back(GameEvent::AxeStuck);
	}
	if (traits.noise > 0) {
		makeNoise(m_player.cell, traits.noise);
	}
}

void Session::launch(Weapon weapon) {
	m_missiles.push_back({
		.kind = weapon == Weapon::Launcher ? MissileKind::Rocket : MissileKind::Plasma,
		.thrower = std::nullopt,
		.damage = damageOf(weapon),
		.position = positionAt(1),
		.previous = positionAt(1),
		.direction = basisOf(m_player.look).forward,
	});
}

void Session::throwBottle() {
	if (m_finished || !hasBottle() || m_player.reload > 0) {
		return;
	}
	m_started = true; // se puede lanzar desde el inicio, sin dar un paso
	m_player.bottles -= hasEndlessAmmo() ? 0 : 1;
	m_player.reload = kThrowSeconds;
	m_missiles.push_back({
		.kind = MissileKind::Bottle,
		.thrower = std::nullopt,
		.damage = 0,
		.position = positionAt(1),
		.previous = positionAt(1),
		.direction = basisOf(m_player.look).forward,
	});
	m_events.push_back(GameEvent::BottleThrown);
}

// Una botella se rompe contra eso (ver hurtTarget). A un barril no lo enciende. Al vigilante que le da no le hace daño, pero
// ya sabe quién ha sido; los demás van a mirar donde ha sonado.
void Session::smash(const Missile& bottle, int target) {
	const int firstBarrel = static_cast<int>(m_guards.size() + m_spiderlings.size());
	if (target < firstBarrel || target >= firstBarrel + static_cast<int>(m_barrels.size())) {
		hurtTarget(target, bottle.damage, false);
	}
	makeNoise(m_walls.indexAt(bottle.position), kBottleNoise);
	m_events.push_back(GameEvent::BottleBroken);
}

// Las armas que dan al instante. Devuelve false si no han dado en nada, ni en una pared.
bool Session::strikeWith(Weapon weapon) {
	const double reach = traitsOf(weapon).reach;
	bool isStuck = false;
	std::optional<GameEvent> worst; // un solo suceso por disparo, aunque den varios perdigones
	for (Hit hit : traceWeapon(weapon)) {
		const Vec3 way = hit.position - positionAt(1);
		isStuck = breakGlassAlong(hit, positionAt(1), way * (1 / std::max(length(way), 1e-6)), reach > 0 ? reach : kEndless) > 0 || isStuck;
		if (hit.isOutside || (reach > 0 && length(way) > reach)) {
			continue;
		}
		isStuck = true;
		if (const std::optional<GameEvent> event = hurtTarget(hit.target, damageOf(weapon), reach > 0)) {
			worst = worst == GameEvent::EnemyKilled ? worst : event;
		}
		const int guards = static_cast<int>(m_guards.size());
		const bool isSpiderling = hit.target >= guards && hit.target < guards + static_cast<int>(m_spiderlings.size());
		if (isSpiderling) {
			hit.position = m_spiderlings[hit.target - guards].position() - Vec3{0, hasGravity() ? 0.4 : 0, 0}; // anda por el suelo
		}
		m_impacts.push_back({hit.position, isSpiderling || (hit.target >= 0 && hit.target < guards)});
		if (hit.target < 0) {
			breakMirrorAt(hit.position);
		}
	}
	if (worst) {
		m_events.push_back(*worst);
	}
	return isStuck;
}

int Session::damageOf(Weapon weapon) const {
	return traitsOf(weapon).damage * (hasPower(Power::Strength) ? kStrength : 1);
}

// El jugador le da a uno de los de listTargets o, detrás de ellos, a uno de los de listBreakable. Si es una criatura, dice si la ha
// matado o solo la ha herido.
std::optional<GameEvent> Session::hurtTarget(int target, int damage, bool isBlow) {
	auto number = static_cast<std::size_t>(target);
	if (target < 0) {
		return std::nullopt;
	}
	if (number < m_guards.size()) {
		Guard& guard = m_guards[number];
		const bool wasAlive = guard.isAlive();
		guard.hurt(damage * (isBlow && guard.isUnready() ? kSurprise : 1));
		return wasAlive && !guard.isAlive() ? GameEvent::EnemyKilled : GameEvent::EnemyHurt;
	}
	number -= m_guards.size();
	if (number < m_spiderlings.size()) {
		m_spiderlings[number].die();
		return GameEvent::EnemyKilled;
	}
	number -= m_spiderlings.size();
	if (number < m_barrels.size()) {
		m_barrels[number].ignite();
	} else if (number -= m_barrels.size(); number < m_fragileProps.size()) {
		breakProp(m_fragileProps[number]);
	} else if (SecurityCamera& camera = m_cameras[number - m_fragileProps.size()]; !camera.isBroken()) {
		camera.smash();
		m_impacts.push_back({camera.position()});
	}
	return std::nullopt;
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
			m_events.push_back(GameEvent::GlassBroken);
		}
	}
}

void Session::breakProp(FragileProp& prop) {
	if (prop.isBroken) {
		return; // otro perdigón del mismo tiro
	}
	prop.isBroken = true;
	m_events.push_back(GameEvent::PropBroken);
	for (int puff = 0; puff < 4; ++puff) {
		const Vec3 place = {0.06 * (puff % 2 ? 1 : -1), -0.1 - 0.09 * puff, 0.06 * (puff / 2 ? 1 : -1)}; // de media altura al suelo
		m_impacts.push_back({prop.position + place, false, -0.03 * puff});
	}
	if (const std::optional<ItemKind> kind = surpriseIn(m_blueprint, prop.prop)) {
		// Cae a medio camino del centro: a la vista y sin meterse en la pared.
		const Vec3 center = centerOf(m_maze.cellOf(prop.prop.cell));
		m_items.push_back({*kind, prop.prop.cell, center + (prop.position - center) * 0.5});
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
			explode(barrel.position);
		}
	}
}

// Un barril o un cohete, en ese punto. Primero caen las paredes agrietadas y los vidrios que tenga cerca. Después se ve a quién
// alcanza, también al otro lado de lo que acaba de caer.
void Session::explode(const Vec3& position) {
	m_events.push_back(GameEvent::Exploded);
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
	for (Guard& guard : m_guards) {
		if (guard.isAlive() && isReached(guard.position())) {
			guard.hurt(kBlastDamage);
			(guard.isAlive() ? isWound : isKill) = true;
		}
	}
	for (Spiderling& spiderling : m_spiderlings) {
		if (spiderling.isAlive() && isReached(spiderling.position())) {
			spiderling.die();
			isKill = true;
		}
	}
	if (isKill || isWound) {
		m_events.push_back(isKill ? GameEvent::EnemyKilled : GameEvent::EnemyHurt);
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
	for (Barrel& other : m_barrels) {
		if (isInside(other.cell)) { // al de al lado, siempre: esté en la esquina que esté
			other.ignite();
		}
	}
	makeNoise(cell, kBlastNoise);
	if (!isSafe() && isReached(m_player.position) && !breakArmor()) {
		loseHearts(length(m_player.position - position) < kBlastClose ? 2 : 1, GameEvent::Blasted, GameEvent::BlownUp);
	}
}

// Con el último, vuelve al principio.
void Session::loseHearts(int count, GameEvent reason, GameEvent lastReason) {
	m_player.hearts -= count;
	m_wasHurt = true;
	if (m_player.hearts > 0) {
		m_events.push_back(reason);
	} else {
		sendToStart(lastReason);
	}
}

// La armadura se lleva el golpe en su lugar, si la tiene. Al romperse aturde a los que están al lado: da tiempo a escapar.
bool Session::breakArmor() {
	if (!m_player.hasArmor) {
		return false;
	}
	m_player.hasArmor = false;
	for (Guard& guard : m_guards) {
		if (guard.isAlive() && length(guard.position() - m_player.position) < kShatterReach) {
			guard.rest();
		}
	}
	m_events.push_back(GameEvent::ArmorBroken);
	return true;
}

// Una pared agrietada cae de golpe, entre una nube de polvo.
void Session::breakWall(Secret& secret) {
	secret.isFound = true;
	secret.openness = 1;
	openSecret(secret);
	m_events.push_back(GameEvent::SecretFound);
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
	for (Maze* maze : {&m_layout, &m_maze, &m_walls}) {
		setLink(*maze, secret.cell, secret.direction, true);
	}
	const bool isWet = isDeep(m_blueprint.waters[secret.cell]) || isDeep(m_blueprint.waters[m_layout.neighborOf(secret.cell, secret.direction)]);
	setLink(m_roads, secret.cell, secret.direction, !isWet);
}

bool Session::isByBarrel() const {
	return weapon().has_value() && std::any_of(m_barrels.begin(), m_barrels.end(), [&](const Barrel& barrel) {
		return barrel.state == Barrel::State::Whole && length(barrel.position - m_player.position) < kBarrelNotice && canSee(m_walls, hasGravity(), m_player.cell, barrel.cell, 4);
	});
}

// A quién puede dar el jugador: los vigilantes, las arañas pequeñas y los barriles, en ese orden.
std::vector<Target> Session::listTargets() const {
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
	return targets;
}

// Y los adornos que se rompen y, detrás, las cámaras. No cuentan los que quedan detrás: el jugador puede tener uno pegado a la espalda. Tampoco los
// espejos, que van aparte (breakMirrorAt).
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
	return fragile;
}

// Dónde daría cada bala si disparase ahora.
std::vector<Hit> Session::traceWeapon(Weapon weapon) const {
	const Vec3 eye = positionAt(1);
	const std::vector<Target> targets = listTargets();
	// Los adornos van aparte: ni paran una bala que iba a dar a alguien, ni se les perdona la puntería.
	const std::vector<Target> fragile = listBreakable(eye, basisOf(m_player.look).forward);
	const WeaponTraits& traits = traitsOf(weapon);
	std::vector<Hit> hits;
	for (int pellet = 0; pellet < traits.pellets; ++pellet) {
		// En abanico, siempre el mismo: a los lados y, un poco, arriba y abajo.
		const double side = pellet - (traits.pellets - 1) / 2.0;
		const double rise = traits.pellets > 1 ? 0.25 * (pellet * 5 % traits.pellets - traits.pellets / 2) : 0;
		const Vec3 aim = basisOf({m_player.look.yaw + side * traits.spread, m_player.look.pitch + rise * traits.spread}).forward;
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
	const auto count = static_cast<int>(m_guards.size() + m_spiderlings.size() + m_barrels.size()); // los adornos no cuentan
	const int cameras = count + static_cast<int>(m_fragileProps.size());
	const double reach = traitsOf(*held).reach;
	return std::any_of(hits.begin(), hits.end(), [&](const Hit& hit) {
		if (hit.target >= 0 && hit.target < static_cast<int>(m_guards.size()) && m_guards[hit.target].isUnseen()) {
			return false; // la mira no delata a un espectro
		}
		return ((hit.target >= 0 && hit.target < count) || hit.target >= cameras) && (reach == 0 || length(hit.position - m_player.position) <= reach);
	});
}

// Van a mirar los vigilantes que estén a esos pasos de la celda, o menos. Las puertas no paran el ruido.
void Session::makeNoise(int cell, int reach) {
	const std::vector<int> steps = stepsFrom(m_roads, cell);
	for (Guard& guard : m_guards) {
		if (steps[m_roads.indexAt(guard.position())] <= reach) {
			guard.hear(m_roads, cell);
		}
	}
}

int Session::killCount() const {
	return static_cast<int>(std::count_if(m_guards.begin(), m_guards.end(), [](const Guard& guard) { return !guard.isAlive(); }));
}

int Session::clingingCount() const {
	return static_cast<int>(std::count_if(m_spiderlings.begin(), m_spiderlings.end(), [](const Spiderling& spiderling) { return spiderling.isClinging(); }));
}

// A qué parte de su velocidad normal va el jugador.
double Session::pace() const {
	return isUntouchable() ? 1 : std::max(0.6, 1 - kClingDrag * clingingCount());
}

void Session::stepCharacters(double seconds) {
	m_guideWait = m_guideWait <= 0 ? kGuideSeconds : m_guideWait - seconds;
	for (Character& character : m_characters) {
		character.step(m_walls, m_player.position, seconds);
		if (character.isMeeting() && character.kind() == CharacterKind::Explorer && (m_guideWait <= 0 || !character.pointing())) {
			// Señala lo mismo que la pista, pero solo el primer paso. Se mira cada poco, porque cambia al coger una llave; en cada
			// instante sería mucho trabajo.
			const std::vector<int> path = findNextPath(m_maze, m_locks, character.cell(), goal());
			if (path.size() > 1) {
				character.pointAt(centerOf(m_maze.cellOf(path[1])) - centerOf(m_maze.cellOf(path[0])));
			}
		}
	}
}

// El amigo solo dispara a quien persigue al jugador, y de todos los que ve, al que está más cerca de él.
void Session::stepFriend(double seconds) {
	if (!m_friend) {
		return;
	}
	const int cell = layout().indexAt(m_friend->position());
	const auto distanceTo = [&](const Guard& guard) { return length(guard.position() - m_player.position); };
	Guard* nearest = nullptr;
	for (Guard& guard : m_guards) {
		const bool isThreat = guard.isAlive() && guard.isChasing() && canSee(m_walls, hasGravity(), cell, layout().indexAt(guard.position()), kFriendSight);
		if (isThreat && (!nearest || distanceTo(guard) < distanceTo(*nearest))) {
			nearest = &guard;
		}
	}
	const std::optional<Vec3> threat = nearest ? std::optional(nearest->position()) : std::nullopt;
	if (m_friend->step({layout(), hasGravity(), m_player.position, m_player.lastCell, threat}, seconds)) {
		nearest->hurt(0);
		nearest->rest(kStunSeconds);
		m_impacts.push_back({nearest->position()});
		m_events.push_back(GameEvent::FriendFired);
	}
}

// Van en fila: cada una sigue a la de delante, y la primera, al jugador o a su amigo.
void Session::stepSurvivors(double seconds) {
	bool isNews = false;
	for (std::size_t i = 0; i < m_survivors.size(); ++i) {
		Survivor& survivor = m_survivors[i];
		if (!survivor.isFollowing() && layout().indexAt(survivor.position()) == m_player.cell) {
			survivor.join();
			m_line.push_back(static_cast<int>(i));
			spring(survivor.home());
			m_events.push_back(GameEvent::SurvivorJoined);
			isNews = true;
		}
	}
	for (Survivor& survivor : m_survivors) {
		if (!survivor.isFollowing()) {
			survivor.step({layout(), hasGravity(), m_player.position, m_player.position, m_player.lastCell}, seconds);
		}
	}
	Vec3 leader = hasCompanion() ? m_friend->position() : m_player.position;
	for (const int index : m_line) {
		m_survivors[index].step({layout(), hasGravity(), m_player.position, leader, m_player.lastCell}, seconds);
		leader = m_survivors[index].position();
	}
	for (Survivor& survivor : m_survivors) {
		const bool isTouched = std::any_of(m_guards.begin(), m_guards.end(), [&](const Guard& guard) { return guard.touches(survivor.position()); });
		if (isTouched && survivor.canBeScared() && !isUntouchable()) {
			survivor.scare();
			m_events.push_back(GameEvent::SurvivorScared);
			isNews = true;
		}
	}
	if (isNews) {
		std::erase_if(m_line, [&](int index) { return !m_survivors[index].isFollowing(); });
		chooseRescue();
	}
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
	m_rescue = findNearest(m_maze, m_locks, m_player.cell, listMissing());
}

bool Session::isGuided() const {
	return std::any_of(m_characters.begin(), m_characters.end(), [](const Character& character) { return character.pointing().has_value(); });
}

bool Session::isChased() const {
	return std::any_of(m_guards.begin(), m_guards.end(), [](const Guard& guard) { return guard.isChasing(); });
}

void Session::walk(const PlayerInput& input, double seconds) {
	// Al andar solo cuenta hacia dónde se mira en horizontal.
	const Basis basis = basisOf({m_player.look.yaw, 0});
	Vec3 direction = basis.forward * input.forward + basis.right * input.right;
	const double size = length(direction);
	if (size > 1) {
		direction = direction * (1 / size); // en diagonal no se corre más
	}

	const bool isCarried = rideLifts(input, seconds);
	const Walker before = m_player.walker;
	double platform = kNoPlatform;
	for (const Lift& lift : m_lifts) {
		const double height = platformOf(m_walls, lift);
		if (isInShaft(m_walls, lift, before.position) && height < before.position[1]) {
			platform = std::max(platform, height);
		}
	}
	const double speed = pace() * (1 - (1 - kWadePace) * m_player.sink); // el agua frena
	m_player.walker = stepWalk(m_walls, before, speed * direction[0], speed * direction[2], input.up && !isCarried, input.down, seconds, platform);
	m_player.position = m_player.walker.position;

	// Ruidos: un paso cada cierta distancia, tanto por el suelo como por la escalera.
	if (m_player.walker.grounded && !before.grounded && before.fallSpeed < -1) {
		const bool isWet = isShallow(m_blueprint.waters[m_maze.indexAt(m_player.position)]);
		m_events.push_back(isWet ? GameEvent::Splashed : GameEvent::Landed);
		if (isWet) {
			makeNoise(m_maze.indexAt(m_player.position), kPlungeNoise);
		}
	}
	if (m_player.walker.grounded || m_player.walker.climbing) {
		m_player.stepDistance += length(m_player.position - before.position);
	}
	if (m_player.stepDistance > kStrideLength) {
		m_player.stepDistance = 0;
		m_events.push_back(isWading() ? GameEvent::Waded : GameEvent::Step);
		if (isWading()) {
			makeNoise(m_player.cell, kWadeNoise);
		}
	}
}

// Mueve los ascensores, con el jugador encima si va en uno. Devuelve si lo está llevando: entonces la tecla de subir es para
// el ascensor, y no salta.
bool Session::rideLifts(const PlayerInput& input, double seconds) {
	if (m_player.callCell != m_player.cell && !m_lifts.empty()) {
		m_player.callCell = m_player.cell;
		const std::vector<int> steps = stepsFrom(m_maze, m_player.cell);
		m_player.liftCalls.clear();
		for (const Lift& lift : m_lifts) {
			const int below = steps[lift.cell];
			const int above = steps[m_maze.neighborOf(lift.cell, Up)];
			m_player.liftCalls.push_back(std::min(below, above) > kLiftCallSteps ? 0 : above < below ? 1 : -1);
		}
	}
	bool isCarried = false;
	for (std::size_t i = 0; i < m_lifts.size(); ++i) {
		Lift& lift = m_lifts[i];
		const bool wasMoving = lift.isMoving();
		stepLift(lift, m_walls, m_player.walker, m_player.liftCalls[i], input.up, input.down, seconds);
		isCarried = isCarried || (lift.isMoving() && isAboard(m_walls, lift, m_player.walker.position));
		if (lift.isMoving() && !wasMoving) {
			m_events.push_back(GameEvent::LiftMoved); // solo salen con alguien cerca: siempre se oye
		}
	}
	return isCarried;
}

void Session::fly(const PlayerInput& input, double seconds) {
	const Basis basis = basisOf(m_player.look);
	// Subir y bajar va con la vertical del laberinto, no con la de la mirada.
	const Vec3 vertical = {0, static_cast<double>(input.up) - static_cast<double>(input.down), 0};
	const Vec3 direction = basis.forward * input.forward + basis.right * input.right + vertical;
	const double push = std::min(1.0, std::hypot(input.forward, input.right));
	const double strength = input.up || input.down ? 1 : push;
	m_player.position = stepFlight(m_walls, m_player.position, direction, pace() * strength, seconds, m_cheats.has(Cheat::Walls));
}

// Bajo el agua se va hacia donde se mire, como volando. Las trampillas son estrechas: si choca con el techo o el suelo y hay una,
// se arrima a ella. Y a medio pasar no podría moverse hacia los lados: si no sigue hacia arriba o hacia abajo, vuelve a su celda, o
// va con la corriente, si la hay.
void Session::swim(const PlayerInput& input, double seconds) {
	const Basis basis = basisOf(m_player.look);
	Vec3 direction = basis.forward * input.forward + basis.right * input.right + Vec3{0, static_cast<double>(input.up) - static_cast<double>(input.down), 0};
	double strength = kSwimPace * pace() * (input.up || input.down ? 1 : std::min(1.0, std::hypot(input.forward, input.right)));
	const double height = m_player.position[1] - std::floor(m_player.position[1]);
	const bool isHalfway = height < kSwimBody.below || height > 1 - kSwimBody.above;
	if (hasGravity() && isHalfway && std::abs(direction[1]) <= 0.3) {
		const int current = m_blueprint.currents[m_player.cell];
		direction[1] = current >= 0 && axisOf(current) == 1 ? signOf(current) : height < 0.5 ? 1 : -1;
		strength = kSwimPace * pace();
	}
	const Vec3 from = m_player.position;
	const Body& swimBody = hasGravity() ? kSwimBody : kFlyBody;
	m_player.position = stepFlight(m_walls, from, direction, strength, seconds, false, swimBody);
	const int way = direction[1] > 0 ? Up : Down;
	// La corriente lo separa un poco del techo, así que ahí choca aunque algo se mueva.
	const double rise = kFlySpeed * strength * seconds * std::abs(direction[1]) / std::max(length(direction), 1e-6);
	const bool isStopped = std::abs(m_player.position[1] - from[1]) <= (isInCurrent() ? 0.9 * rise : 0);
	if (hasGravity() && std::abs(direction[1]) > 0.3 && isStopped && m_walls.hasLink(m_player.cell, way)) {
		const Cell cell = m_maze.cellOf(m_player.cell);
		const Vec3 aside = {cell[0] + kHatchCenter - from[0], 0, cell[2] + kHatchCenter - from[2]};
		m_player.position = stepFlight(m_walls, from, aside, std::min(strength, length(aside) / seconds), seconds, false, swimBody);
	}
	m_player.position = stepFlight(m_walls, m_player.position, pushAt(m_blueprint, m_player.position), kCurrentPace, seconds, false, swimBody);
	m_player.walker = {};
	m_player.walker.position = m_player.position;
}

// Acaba de entrar en el agua o de salir. Andando ocupa más a lo alto que nadando: si no cabe, sube un poco. Y si sale por una
// trampilla, se agarra a la escalera.
void Session::crossSurface() {
	m_events.push_back(isInWater() ? GameEvent::Splashed : GameEvent::Surfaced);
	const Body& body = !hasGravity() ? kFlyBody : isInWater() ? kSwimBody : kWalkBody;
	if (hitsWall(m_walls, m_player.position, body)) {
		const double floor = m_maze.cellOf(m_player.cell)[1];
		m_player.position[1] = std::clamp(m_player.position[1], floor + body.below + 0.01, floor + 1 - body.above - 0.01);
	}
	m_player.walker = {};
	m_player.walker.position = m_player.position;
	m_player.walker.climbing = !isInWater() && isOnLadder(m_walls, m_player.position);
}

// El aire se gasta bajo el agua y se recupera fuera. Cuando se acaba, cada poco pierde un corazón. Con el traje no hace falta.
void Session::breathe(double seconds) {
	if (!isInWater() || isUntouchable() || hasPower(Power::Suit)) {
		m_player.air = std::min(1.0, m_player.air + seconds / kGaspSeconds);
		m_player.choke = 0;
		return;
	}
	m_player.air = std::max(0.0, m_player.air - seconds / kAirSeconds);
	m_player.choke = m_player.air > 0 ? 0 : m_player.choke + seconds;
	if (m_player.choke >= kDrownSeconds) {
		m_player.choke = 0;
		loseHearts(1, GameEvent::Drowning, GameEvent::Drowned);
	}
}

// El vuelo guiado: va hacia donde diga steer, sin frenazos, y mira hacia donde va.
void Session::glide(double seconds) {
	const Steering steering = steer(*this, hintPath());
	m_player.isLost = steering.isLost;
	if (steering.pullsLever) {
		push();
	}
	const Vec3 way = steering.target - m_player.position;
	const Vec3 wanted = way * (std::min(1.0, length(way) * kGlideBrake) / std::max(length(way), 1e-6));
	m_player.glide = m_player.glide + (wanted - m_player.glide) * std::min(1.0, seconds * kGlideTurn);
	m_player.position = stepFlight(m_walls, m_player.position, m_player.glide, length(m_player.glide) * kGlideStrength, seconds, false);

	const Vec3 sight = steering.sight - m_player.position;
	const double ahead = std::hypot(sight[0], sight[2]);
	const double pitch = std::clamp(std::atan2(sight[1], std::max(ahead, 0.5)), -0.8, 0.8);
	const double part = std::min(1.0, seconds * kGlideLook);
	if (ahead > 0.3) { // si va derecho arriba o abajo, no hace falta girarse
		m_player.look.yaw += std::remainder(std::atan2(sight[0], -sight[2]) - m_player.look.yaw, 2 * kPi) * part;
	}
	m_player.look.pitch += (pitch - m_player.look.pitch) * part;
}

// Apunta por dónde se ha pasado; lo usan el mapa y las teclas encendidas.
void Session::enterCell(int cell) {
	if (cell == m_player.cell) {
		return;
	}
	// Casi siempre son dos celdas vecinas, pero por una esquina se pueden cruzar dos pasos a la vez.
	// Atravesando paredes no hay camino que buscar: se va derecho.
	const std::vector<int> path = m_cheats.has(Cheat::Walls) ? std::vector<int>{m_player.cell, cell} : findPath(m_walls, m_player.cell, cell);
	for (std::size_t i = 1; i < path.size(); ++i) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (m_maze.hasLink(path[i - 1], direction) && m_maze.neighborOf(path[i - 1], direction) == path[i]) {
				m_crossed[path[i - 1]] |= static_cast<std::uint8_t>(1 << direction);
				m_crossed[path[i]] |= static_cast<std::uint8_t>(1 << oppositeOf(direction));
			}
		}
		visit(path[i]);
	}
	visit(cell);
	m_player.lastCell = path.size() > 1 ? path[path.size() - 2] : m_player.cell;
	m_player.cell = cell;
}

void Session::visit(int cell) {
	m_visited[cell] = true;
	m_discovery.enter(cell);
}

// Quien llega al medio de un teletransporte sale por el otro, mirando hacia donde se puede ir. Para volver tiene que salir
// antes de la celda. Los vigilantes no los usan: así se les da esquinazo.
void Session::touchTeleports() {
	m_player.arrival = m_player.arrival == m_player.cell ? m_player.arrival : -1;
	const int beyond = m_maze.jumpFrom(m_player.cell);
	const Vec3 aside = m_player.position - centerOf(m_maze.cellOf(m_player.cell));
	if (beyond < 0 || m_player.arrival >= 0 || std::max(std::abs(aside[0]), std::abs(aside[2])) > kJumpReach) {
		return;
	}
	// Al andar conserva la altura, que puede venir cayendo; pero entero dentro de la celda, o se quedaría en el techo.
	const double height = hasGravity() ? std::clamp(aside[1], kWalkBody.below - 0.5, 0.5 - kWalkBody.above) : 0;
	m_player.position = centerOf(m_maze.cellOf(beyond)) + Vec3{0, height, 0};
	m_player.previous = m_player.position; // sin camino en medio
	m_player.walker.position = m_player.position;
	m_player.walker.climbing = false;
	visit(beyond);
	m_player.cell = beyond;
	m_player.arrival = beyond;
	m_player.jumpAge = 0;
	lookAtOpening();
	m_events.push_back(GameEvent::Teleported);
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
		m_events.push_back(GameEvent::LightsChanged);
	}
}

// Al entrar en un estanque se hunde poco a poco, y al salir, igual.
void Session::wade(double seconds) {
	const double change = seconds / kWadeSeconds;
	m_player.sink = std::clamp(isWading() ? m_player.sink + change : m_player.sink - change, 0.0, 1.0);
}

// Se calienta donde quema el suelo, si lo pisa, y se envenena en el agua tóxica y, sin careta, en el gas. En lo demás se enfría.
void Session::touchFire(double seconds) {
	const auto isCarried = [&](const Lift& lift) { return isAboard(m_walls, lift, m_player.position); };
	const bool isTouching = !hasGravity() || m_cheats.has(Cheat::Walls) || (m_player.walker.grounded && std::none_of(m_lifts.begin(), m_lifts.end(), isCarried));
	const bool isInPoison = isToxic(m_blueprint.waters[m_player.cell]) && (isInWater() || isWading());
	const bool isOnFire = m_blueprint.burning[m_player.cell] && isTouching;
	const bool isInBadAir = isInGas() && !m_player.isMaskOn;
	if ((!isInPoison && !isOnFire && !isInBadAir) || isSafe() || hasPower(Power::Suit)) {
		m_player.heat = std::max(0.0, m_player.heat - seconds / kCoolSeconds);
		return;
	}
	if (isInBadAir && !isChoking()) {
		m_events.push_back(GameEvent::GasBreathed);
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
	m_player.hazard = isInBadAir ? Hazard::Gas : isInPoison ? Hazard::Water : Hazard::Fire;
	const Effect& effect = kEffects[static_cast<int>(m_player.hazard)];
	m_player.heat += seconds / effect.seconds;
	if (m_player.heat >= 1) {
		m_player.heat = 0;
		loseHearts(1, effect.hurt, effect.end);
	}
}

bool Session::isByGas() const {
	const auto hasGas = [&](int cell) { return m_blueprint.gases[cell] != Gas::None; };
	bool isNear = hasGas(m_player.cell);
	for (int direction = 0; direction < kDirectionCount; ++direction) {
		isNear = isNear || (m_walls.hasLink(m_player.cell, direction) && hasGas(m_walls.neighborOf(m_player.cell, direction)));
	}
	return isNear;
}

void Session::toggleMask() {
	if (m_player.hasMask && !m_finished) {
		m_player.isMaskOn = !m_player.isMaskOn;
		m_events.push_back(GameEvent::MaskMoved);
	}
}

void Session::touchThings() {
	for (Crystal& crystal : m_crystals) {
		if (!crystal.taken && length(m_player.position - centerOf(m_maze.cellOf(crystal.cell))) < kReach) {
			crystal.taken = true;
			m_events.push_back(GameEvent::CrystalTaken);
			spring(crystal.cell);
		}
	}
	if (!m_player.hasFlashlight && length(m_player.position - centerOf(m_maze.cellOf(m_blueprint.flashlight))) < kReach) {
		m_player.hasFlashlight = true;
		m_player.isFlashlightOn = true; // se estrena encendida: así se ve para qué sirve
		m_events.push_back(GameEvent::FlashlightTaken);
		spring(m_blueprint.flashlight);
	}
	int left = -1;
	for (std::size_t i = 0; i < m_items.size(); ++i) {
		if (m_items[i].taken || length(m_player.position - m_items[i].position) >= kReach) {
			continue;
		}
		if (isNeeded(m_items[i].kind)) {
			take(m_items[i]);
		} else {
			left = static_cast<int>(i);
		}
	}
	if (left >= 0 && left != m_player.leftItem) {
		m_events.push_back(GameEvent::ItemLeft); // solo al llegar
	}
	m_player.leftItem = left;
	const bool isAtExit = m_player.cell == m_maze.exit || m_player.cell == m_blueprint.secretExit;
	if (isAtExit && !isExitClosed()) {
		m_finished = true;
		m_events.push_back(GameEvent::ExitReached);
	} else if (isAtExit && !m_player.isAtClosedExit) {
		m_events.push_back(GameEvent::ExitBlocked); // solo al llegar
	}
	m_player.isAtClosedExit = isAtExit;
}

// Lo que no le serviría se queda en su sitio, para cuando le haga falta.
bool Session::isNeeded(ItemKind kind) const {
	switch (kind) {
	case ItemKind::Medikit:
	case ItemKind::Fountain:
		return m_player.hearts < fullHearts();
	case ItemKind::Heart:
		return m_player.hearts < mostHearts();
	case ItemKind::Armor:
		return !m_player.hasArmor;
	case ItemKind::Mask:
		return !m_player.hasMask;
	default:
		return true;
	}
}

void Session::take(Item& item) {
	item.taken = true;
	spring(item.cell);
	const auto start = [&](Power power, GameEvent event) {
		m_player.powerLeft[static_cast<int>(power)] = kPowerSeconds[static_cast<int>(power)];
		m_events.push_back(event);
	};
	switch (item.kind) {
	case ItemKind::Pistol:
	case ItemKind::Shotgun:
	case ItemKind::Axe:
	case ItemKind::Plasma:
	case ItemKind::Launcher: {
		// La que se encuentra por primera vez se saca enseguida. Una repetida solo es munición.
		const Weapon weapon = *weaponOf(item.kind);
		const int index = static_cast<int>(weapon);
		const bool isNew = !m_player.hasWeapon[index];
		m_player.weapon = isNew ? weapon : m_player.weapon;
		m_player.drawAge = isNew ? 0 : m_player.drawAge;
		m_player.hasWeapon[index] = true;
		m_player.ammo[index] += traitsOf(weapon).loaded;
		m_events.push_back(isNew ? GameEvent::WeaponTaken : GameEvent::AmmoTaken);
		break;
	}
	case ItemKind::Ammo:
		for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
			m_player.ammo[weapon] += traitsOf(static_cast<Weapon>(weapon)).box;
		}
		m_events.push_back(GameEvent::AmmoTaken);
		break;
	case ItemKind::Barrel: // van aparte, en m_barrels, en m_survivors y en m_cameras
	case ItemKind::Survivor:
	case ItemKind::Camera:
		break;
	case ItemKind::Idol:
		takeIdol();
		break;
	case ItemKind::Invisibility:
		start(Power::Invisibility, GameEvent::InvisibilityTaken);
		break;
	case ItemKind::NightVision:
		start(Power::NightVision, GameEvent::NightVisionTaken);
		break;
	case ItemKind::Plan:
		m_discovery.learn(m_layout);
		m_events.push_back(GameEvent::PlanTaken);
		break;
	case ItemKind::Friend:
		m_friend->join();
		m_events.push_back(GameEvent::FriendJoined);
		break;
	case ItemKind::Medikit:
		++m_player.hearts;
		m_events.push_back(GameEvent::MedikitTaken);
		break;
	case ItemKind::Heart: // los llena todos y pone uno más
		m_player.hearts = mostHearts();
		m_events.push_back(GameEvent::HeartTaken);
		break;
	case ItemKind::Armor:
		m_player.hasArmor = true;
		m_events.push_back(GameEvent::ArmorTaken);
		break;
	case ItemKind::Suit:
		start(Power::Suit, GameEvent::SuitTaken);
		break;
	case ItemKind::Strength:
		start(Power::Strength, GameEvent::StrengthTaken);
		break;
	case ItemKind::Bottles:
		m_player.bottles += kBottlesFound;
		m_events.push_back(GameEvent::BottlesTaken);
		break;
	case ItemKind::Fountain:
		++m_player.hearts;
		m_events.push_back(GameEvent::Drank);
		break;
	case ItemKind::Mask:
		m_player.hasMask = true;
		m_events.push_back(GameEvent::MaskTaken);
		break;
	}
}

void Session::takeIdol() {
	m_hasIdol = true;
	Maze fromHere = m_maze;
	fromHere.start = m_idol;
	const std::vector<int> path = findWayOut(fromHere, m_locks, -1, listMissing());
	const auto crushers = std::count_if(path.begin(), path.end(), [&](int cell) { return m_blueprint.crushers[cell]; });
	m_escapeLeft = m_blueprint.escapeSeconds > 0 ? m_blueprint.escapeSeconds : secondsToEscape(static_cast<int>(path.size())) + 2.0 * static_cast<double>(crushers); // puede que haya que esperarlas
	m_events.push_back(GameEvent::IdolTaken);
}

// La cuenta atrás. Los últimos diez segundos suenan uno a uno.
void Session::stepEscape(double seconds) {
	if (!isEscaping() || isUntouchable()) {
		return;
	}
	const double before = m_escapeLeft;
	m_escapeLeft -= seconds;
	if (m_escapeLeft <= 0) {
		sendToStart(GameEvent::TimeOut);
	} else if (m_escapeLeft < 10 && std::ceil(m_escapeLeft) < std::ceil(before)) {
		m_events.push_back(GameEvent::EscapeTick);
	}
}

void Session::stepPowers(double seconds) {
	for (double& left : m_player.powerLeft) {
		if (left > 0) {
			left = std::max(0.0, left - seconds);
			if (left == 0) {
				m_events.push_back(GameEvent::PowerEnded);
			}
		}
	}
}

// Coge las llaves y abre las puertas que tenga al lado.
void Session::touchLocks(double seconds) {
	int blocking = -1;
	for (std::size_t i = 0; i < m_locks.size(); ++i) {
		Lock& lock = m_locks[i];
		const bool isAtKey = !lock.isLever && length(m_player.position - centerOf(m_maze.cellOf(lock.keyCell))) < kReach;
		if (!lock.hasKey && (isAtKey || m_cheats.has(Cheat::Keys))) {
			lock.hasKey = true;
			m_events.push_back(GameEvent::KeyTaken);
			if (isAtKey) {
				spring(lock.keyCell);
			}
		}
		if (lock.isTimed() && lock.isOpen) {
			runTimer(lock, seconds);
		}
		lock.openness = std::clamp(lock.openness + (lock.isOpen ? seconds : -seconds) / kDoorSeconds, 0.0, 1.0);
		if (!lock.isOpen && isAtDoor(m_maze, lock.cell, lock.direction, hasGravity(), m_player.position, kDoorReach)) {
			if (lock.hasKey || opensFromHere(lock)) {
				openLock(lock);
				m_events.push_back(GameEvent::DoorOpened);
			} else if (m_started && blocking < 0 && !m_cheats.has(Cheat::Walls)) {
				blocking = static_cast<int>(i); // si hay varias, la primera: su llave es la que toca
			}
		}
	}
	if (blocking >= 0 && m_player.blockingLock < 0) {
		m_events.push_back(GameEvent::DoorBlocked); // solo al llegar, no todo el rato
	}
	m_player.blockingLock = blocking;
}

void Session::openLock(Lock& lock) {
	lock.isOpen = true;
	lock.closeLeft = lock.hasKey ? lock.openSeconds : kDoorWait;
	setLink(m_maze, lock.cell, lock.direction, true);
	setLink(m_walls, lock.cell, lock.direction, true);
}

// ¿Se abre sola, sin palanca? Por detrás, sí. Y también si ya no hay forma de volver a la palanca.
bool Session::opensFromHere(const Lock& lock) const {
	return lock.isTimed() && (m_player.cell == lock.farCell || (lock.hasClosed && findPath(m_maze, m_player.cell, lock.keyCell).empty()));
}

// Cuenta lo que le queda abierta a una puerta con tiempo, y la cierra. Entonces la palanca vuelve a su sitio.
void Session::runTimer(Lock& lock, double seconds) {
	const double before = lock.closeLeft;
	lock.closeLeft -= seconds;
	if (lock.closeLeft > 0) {
		if (lock.isCounting() && std::ceil(lock.closeLeft) < std::ceil(before)) {
			m_events.push_back(GameEvent::DoorTick);
		}
		return;
	}
	const bool isBehind = opensFromHere(lock) && isAtDoor(m_maze, lock.cell, lock.direction, hasGravity(), m_player.position, kDoorReach);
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
	const auto found = std::find_if(m_locks.begin(), m_locks.end(), [&](const Lock& lock) { return lock.isLever && lock.keyCell == m_player.cell; });
	return found == m_locks.end() ? -1 : static_cast<int>(found - m_locks.begin());
}

// ¿Lo pillaría esa puerta al cerrarse? A la vuelta de la esquina ya no está a su lado, pero puede que aún la toque.
bool Session::isInDoorway(int cell, int direction) const {
	Maze closed = m_walls;
	setLink(closed, cell, direction, false);
	return hitsWall(closed, m_player.position, hasGravity() ? kWalkBody : kFlyBody);
}

// Las puertas sin llave se abren a quien se acerque: el jugador, un vigilante, un robot... Así, una que se mueve sola
// avisa de que viene alguien.
void Session::touchDoors(double seconds) {
	for (Door& door : m_doors) {
		const auto isNear = [&](const auto& someone) {
			return isAtDoor(m_maze, door.cell, door.direction, hasGravity(), someone.position(), kPlainDoorReach);
		};
		const auto isAliveNear = [&](const auto& someone) { return someone.isAlive() && isNear(someone); };
		const bool isPushed = isNear(*this) || std::any_of(m_guards.begin(), m_guards.end(), isAliveNear) ||
							  std::any_of(m_spiderlings.begin(), m_spiderlings.end(), isAliveNear) || std::any_of(m_characters.begin(), m_characters.end(), isNear) || (m_friend && isNear(*m_friend)) ||
							  std::any_of(m_survivors.begin(), m_survivors.end(), isNear);
		door.wait = isPushed ? kDoorWait : door.wait - seconds;
		if (door.isOpen && door.wait <= 0 && isInDoorway(door.cell, door.direction)) {
			door.wait = kDoorWait;
		}
		if (door.isOpen != (door.wait > 0)) {
			door.isOpen = !door.isOpen;
			setLink(m_walls, door.cell, door.direction, door.isOpen);
			if (door.isOpen && m_started && length(m_player.position - centerOf(m_maze.cellOf(door.cell))) < kDoorEar) {
				m_events.push_back(GameEvent::DoorMoved);
			}
		}
		door.openness = std::clamp(door.openness + (door.isOpen ? seconds : -seconds) / kPlainDoorSeconds, 0.0, 1.0);
	}
}

void Session::push() {
	if (m_finished) {
		return;
	}
	if (const int lever = leverHere(); lever >= 0 && (!m_locks[lever].isOpen || m_locks[lever].isTimed())) {
		m_started = true; // puede estar al lado del inicio
		m_locks[lever].hasKey = true;
		m_lastLever = lever;
		openLock(m_locks[lever]);
		m_events.push_back(GameEvent::LeverPulled);
		spring(m_locks[lever].keyCell);
		return;
	}
	// La primera pared de su celda a la que se llega yendo recto hacia donde mira. Mire arriba o abajo, da igual.
	const Vec3 aim = basisOf({m_player.look.yaw, 0}).forward;
	const Cell cell = m_maze.cellOf(m_player.cell);
	double nearest = std::numeric_limits<double>::infinity();
	int direction = East;
	for (const int axis : {0, 2}) {
		const double plane = cell[axis] + (aim[axis] > 0 ? 1 : 0);
		const double range = std::abs(aim[axis]) < 1e-9 ? nearest : (plane - m_player.position[axis]) / aim[axis];
		if (range < nearest) {
			nearest = range;
			direction = axis * 2 + (aim[axis] > 0 ? 0 : 1);
		}
	}
	if (m_layout.hasLink(m_player.cell, direction)) {
		return; // ahí no hay pared, sino un paso o una puerta
	}
	const auto found = std::find_if(m_secrets.begin(), m_secrets.end(), [&](const Secret& secret) {
		return m_layout.joins(secret.cell, secret.direction, m_player.cell, m_layout.neighborOf(m_player.cell, direction));
	});
	if (found == m_secrets.end() || found->isAmbush) {
		m_events.push_back(GameEvent::WallPushed);
	} else if (found->isCracked) {
		m_events.push_back(GameEvent::CrackPushed);
	} else if (!found->isFound) {
		found->isFound = true;
		m_events.push_back(GameEvent::SecretFound);
	}
}

// El jugador ha cogido lo que hay en esa celda: se abren las paredes que lo esperaban.
void Session::spring(int cell) {
	for (Secret& secret : m_secrets) {
		if (secret.isAmbush && !secret.isFound && secret.trigger == cell) {
			secret.isFound = true;
			m_events.push_back(GameEvent::AmbushSprung);
		}
	}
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
				const int away = stepsFrom(m_roads, m_player.cell)[secret.cell];
				makeNoise(m_player.cell, away < kUnreachable ? std::max(kAmbushNoise, away + 1) : kAmbushNoise);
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
	std::vector<int> path = findNextPath(m_maze, m_locks, m_player.cell, goal());
	// Si está entrando en un teletransporte, puede que lo mejor sea seguir y que se lo lleve.
	if (const int beyond = m_maze.jumpFrom(m_player.cell); beyond >= 0 && m_player.arrival != m_player.cell) {
		std::vector<int> onward = findNextPath(m_maze, m_locks, beyond, goal());
		if (!onward.empty() && onward.size() < path.size()) {
			onward.insert(onward.begin(), m_player.cell);
			return onward;
		}
	}
	return path;
}

void Session::showHint() {
	if (m_finished || isHintVisible()) {
		return;
	}
	m_hintLeft = kHintSeconds;
	m_hasAsked = true;
	m_seconds += kHintPenalty;
	m_started = true;
}

void Session::toggleFlashlight() {
	if (m_player.hasFlashlight && !m_finished) {
		m_player.isFlashlightOn = !m_player.isFlashlightOn;
		m_player.hasUsedFlashlight = true;
	}
}

bool Session::needsFlashlight() const {
	return m_player.hasFlashlight && !m_player.isFlashlightOn && !m_player.hasUsedFlashlight && m_plannedLights[currentCell()] == Light::Dark;
}

bool Session::isHidden() const {
	const bool isInDark = !m_player.isFlashlightOn && !isFlashing() && lightHere() == Light::Dark;
	return killCount() < static_cast<int>(m_guards.size()) && (isInDark || isInFog() || isInWater());
}

void Session::setCheats(const Cheats& cheats) {
	const auto isLeaving = [&](Cheat cheat) { return m_cheats.has(cheat) && !cheats.has(cheat); };
	const bool isLanding = isLeaving(Cheat::Walls) || isLeaving(Cheat::Flight);
	m_cheats = cheats;
	if (isLanding) {
		leaveWalls();
	}
}

// Al dejar de volar, vuelve a pesar. Y al dejar de atravesar paredes puede estar dentro de una: se le pone donde quepa, en la
// misma celda. Si es una celda sin pasos, no podría salir: vuelve al inicio.
void Session::leaveWalls() {
	const bool isShutIn = m_maze.links[m_player.cell] == 0;
	if (isShutIn) {
		m_player.cell = m_maze.start;
	}
	if (isShutIn || hitsWall(m_walls, m_player.position, hasGravity() ? kWalkBody : kFlyBody)) {
		m_player.position = hasGravity() ? standIn(m_maze, m_player.cell) : centerOf(m_maze.cellOf(m_player.cell));
		m_player.previous = m_player.position;
	}
	m_player.walker = {};
	m_player.walker.position = m_player.position;
}

std::vector<GameEvent> Session::takeEvents() {
	return std::exchange(m_events, {});
}

int Session::takenCount() const {
	return static_cast<int>(std::count_if(m_crystals.begin(), m_crystals.end(), [](const Crystal& crystal) {
		return crystal.taken;
	}));
}

unsigned Session::stars() const {
	if (!m_finished) {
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
