#pragma once

#include "core/fog.h"
#include "core/session.h"

#include <algorithm>
#include <cstdio>
#include <sstream>
#include <string>
#include <utility>

namespace meshmaze {

// Un jugador automático para las pruebas: lleva la partida de celda en celda con las mismas
// órdenes que daría una persona (girar, andar, subir y bajar).
class Bot {
public:
	explicit Bot(Session& session) : m_session(session) {}

	bool usesMask = true; // se pone la careta antigás en cuanto hay gas, y antes va a por ella

	// Va hasta la celda por el camino más corto; si es la salida y está cerrada, antes a por el ídolo. Devuelve false si se
	// atasca o lo atrapan.
	bool goTo(int cell) {
		while (m_session.currentCell() != aimOf(cell) && !m_session.isFinished()) {
			const std::vector<int> path = findPath(m_session.maze(), m_session.currentCell(), aimOf(cell));
			if (path.empty()) {
				return true; // no se llega: que lo note quien lo ha pedido
			}
			if (!stepTo(path[1])) {
				return false;
			}
		}
		return true;
	}

	// Un paso a una celda de al lado. False si se atasca o lo atrapan. Si por ahí pasan clavos o hay una prensa o un cable roto,
	// espera antes a que no le den.
	bool stepTo(int next) {
		const bool isGassy = m_session.isInGas() || m_session.now().gases[next] != Gas::None;
		if (usesMask && m_session.hasMask() && m_session.isMaskOn() != isGassy) {
			m_session.toggleMask(); // solo donde hace falta
		}
		const int caught = m_session.timesCaught();
		for (int frame = 0; frame < 1200 && (isNailed(next) || isCrushing(next) || isShocked(next)); ++frame) {
			m_session.step({0.001, 0, false, false}, kFrame);
			if (m_session.timesCaught() != caught) {
				return false;
			}
		}
		return m_session.hasGravity() ? walkOrSwimTo(m_session.currentCell(), next) : flyTo(next);
	}

	// Como goTo, pero esquivando a los vigilantes como quien los ve venir en la malla: da un rodeo si
	// lo hay y, si no, se aparta o espera. Si lo atrapan, vuelve a intentarlo. False si no llega nunca.
	bool sneakTo(int target) {
		const Maze& maze = m_session.maze();
		const double limit = m_session.seconds() + 400;
		double waited = 0;
		// Si ninguno está de ronda, esperar no sirve de nada.
		const std::vector<GuardPlan>& plans = m_session.blueprint().guards;
		const bool isQuiet = std::all_of(plans.begin(), plans.end(), [](const GuardPlan& plan) { return plan.patrol == Patrol::Still; });
		while (m_session.currentCell() != aimOf(target) && !m_session.isFinished()) {
			if (m_session.seconds() > limit) {
				return false;
			}
			const int goal = aimOf(target);
			if (const int lock = timedLockTo(goal); lock >= 0) {
				if (!passTimed(m_session.locks()[lock])) {
					return false;
				}
				continue;
			}
			// A cuántos pasos está cada celda del vigilante más cercano.
			std::vector<int> gap(maze.links.size(), 99);
			for (const Guard& guard : m_session.guards()) {
				if (!guard.isAlive()) {
					continue;
				}
				Maze roads = m_session.layout();
				closeWater(roads, m_session.now()); // en el agua no se meten
				const std::vector<int> steps = stepsFrom(roads, maze.indexAt(guard.position()));
				for (std::size_t i = 0; i < gap.size(); ++i) {
					gap[i] = std::min(gap[i], steps[i]);
				}
			}
			if (goal != maze.exit && !m_session.needsIdol() && !m_session.needsRescue()) {
				gap[maze.exit] = 0; // ni huyendo: ahí se acaba la partida
			}
			const int here = m_session.currentCell();
			// Si lleva mucho esperando se arriesga más: mira solo los próximos pasos y se conforma con que no
			// lo vean, aunque pase cerca. Invisible, solo cuida de no chocarse; y si no queda otra, pasa corriendo por delante.
			const bool isUnseen = m_session.hasPower(Power::Invisibility);
			const bool isRunning = waited > 16;
			const bool isBold = waited > 8 || m_session.air() < 0.4 || isUnseen || (isQuiet && !m_session.isChased());
			if (isBold) {
				for (std::size_t i = 0; i < gap.size(); ++i) {
					gap[i] = gap[i] <= (isUnseen || isRunning ? 0 : 1) || (!isRunning && isSeen(static_cast<int>(i))) ? std::min(gap[i], 2) : std::max(gap[i], 3);
				}
			}
			int next = stepAvoiding(here, goal, gap, isBold ? 3 : 6);
			if (next < 0) {
				next = here;
				// Donde quema, o debajo de una prensa o de un cable roto, no se espera: a donde sea.
				const auto isBad = [&](int cell) { return m_session.now().burning[cell] || m_session.blueprint().crushers[cell] || isByWire(cell); };
				waited += 0.2;
				int safest = isBad(here) ? -1 : gap[here];
				for (int direction = 0; direction < kDirectionCount; ++direction) {
					const int side = maze.hasLink(here, direction) ? maze.neighborOf(here, direction) : here;
					if (side != here && gap[side] > safest && (!isBad(side) || isBad(here))) {
						next = side;
						safest = gap[side];
					}
				}
			}
			if (next != here && (isCrushing(next) || isShocked(next))) {
				m_session.step({0.001, 0, false, false}, kFrame); // mientras sube puede venir alguien: se mira otra vez
				continue;
			}
			if (next == here) {
				for (int frame = 0; frame < 12; ++frame) {
					m_session.step({0.001, 0, false, false}, kFrame); // quieto del todo, el reloj no arrancaría
				}
				waited += 0.1;
				continue;
			}
			const int caught = m_session.timesCaught();
			if (!stepTo(next) && m_session.timesCaught() == caught) {
				return false; // atascado
			}
			if (m_session.timesCaught() != caught) {
				waited = 0;
			}
		}
		return true;
	}

	// Abre la puerta que tiene al lado, si lleva su llave.
	bool openBeside() {
		for (const Lock& lock : m_session.locks()) {
			const int here = m_session.currentCell();
			const int other = m_session.maze().neighborOf(lock.cell, lock.direction);
			if (!lock.isOpen && lock.hasKey && !lock.isLever && (here == lock.cell || here == other)) {
				const Vec3 beyond = centerOf(m_session.maze().cellOf(here == lock.cell ? other : lock.cell));
				face(beyond[0], beyond[2]);
				if (axisOf(lock.direction) == 1) { // una escotilla: volando, se mira hacia ella
					const Vec3 way = beyond - m_session.position();
					m_session.turn(0, std::atan2(way[1], std::hypot(way[0], way[2])) - m_session.look().pitch);
				}
				for (int frame = 0; frame < 120 && !lock.isOpen; ++frame) {
					m_session.step({1, 0, false, false}, kFrame);
				}
				return lock.isOpen;
			}
		}
		return false;
	}

	// Pasa por las celdas de los disparadores que abren paredes, según va pudiendo llegar a ellas.
	bool openWalls() {
		for (std::size_t i = 0; i < m_session.triggers().size(); ++i) {
			const Trigger& trigger = m_session.triggers()[i];
			const bool isWall = trigger.plan.effect == Effect::Open && isSure(trigger.plan);
			if (!isWall || trigger.isSprung || findPath(m_session.maze(), m_session.currentCell(), trigger.plan.cell).empty()) {
				continue;
			}
			if (!sneakTo(trigger.plan.cell)) {
				return false;
			}
			const auto isItsLever = [&](const Lock& lock) { return lock.isLever && !lock.isOpen && lock.keyCell == m_session.currentCell(); };
			if (std::any_of(m_session.locks().begin(), m_session.locks().end(), isItsLever)) {
				m_session.push();
			}
			for (int frame = 0; frame < 240; ++frame) {
				m_session.step({0.001, 0, false, false}, kFrame); // mientras se levanta
			}
			i = static_cast<std::size_t>(-1); // con esa abierta, a lo mejor se llega a otras
		}
		return true;
	}

	// Coge todas las llaves y abre todas las puertas, en orden.
	bool openDoors() {
		for (const Lock& lock : m_session.locks()) {
			if (!openWalls()) {
				return false;
			}
			// Si lo atrapan de camino a la puerta, vuelve a ir: la llave la conserva.
			while (!lock.isOpen) {
				const int caught = m_session.timesCaught();
				// Se llega por un lado de la puerta; el otro es el de detrás.
				const Maze& maze = m_session.maze();
				const int other = maze.neighborOf(lock.cell, lock.direction);
				const bool isNear = !findPath(maze, m_session.currentCell(), lock.cell).empty();
				const int side = isNear ? lock.cell : other;
				const int beyond = isNear ? other : lock.cell;
				if (lock.isTarget && !lock.hasKey) {
					if (!hitTarget(static_cast<int>(&lock - m_session.locks().data()))) {
						return false;
					}
					continue;
				}
				if (!sneakTo(lock.hasKey ? side : lock.keyCell)) {
					return false;
				}
				if (lock.isTimed()) {
					if (!passTimed(lock)) {
						return false;
					}
					break; // no se queda abierta: basta con haber pasado
				}
				if (lock.isLever) {
					m_session.push(); // si lo han atrapado, no está en la celda y lo vuelve a intentar
					continue;
				}
				if (lock.hasKey && m_session.currentCell() == side) {
					const bool isThrough = m_session.hasGravity() ? walkOrSwimTo(side, beyond) : flyTo(beyond);
					if (!isThrough && m_session.timesCaught() == caught) {
						return false; // atascado
					}
				}
			}
		}
		return openWalls();
	}

	// Le da a una diana: coge antes algo que disparar, si no lo lleva, y va a la celda más cercana desde la que la tiene enfrente. Si no hay
	// nada a mano, la pulsa.
	bool hitTarget(int number) {
		const Lock& lock = m_session.locks()[number];
		for (int tries = 0; tries < 30 && !lock.isOpen; ++tries) {
			const Arms arms = m_session.listArms();
			const std::vector<int> steps = stepsFrom(m_session.maze(), m_session.currentCell());
			const std::vector<int>& cells = arms.isArmed ? lock.aims : arms.cells;
			const auto nearest = std::min_element(cells.begin(), cells.end(), [&](int one, int two) { return steps[one] < steps[two]; });
			const int goal = nearest == cells.end() || steps[*nearest] == kUnreachable ? lock.keyCell : *nearest;
			if (steps[goal] == kUnreachable || !sneakTo(goal)) {
				return false;
			}
			if (m_session.currentCell() != goal || (!arms.isArmed && goal != lock.keyCell)) {
				continue; // acaba de coger el arma, o lo han atrapado
			}
			for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
				if (traitsOf(static_cast<Weapon>(weapon)).needsAmmo() && m_session.hasWeapon(static_cast<Weapon>(weapon)) && m_session.isLoaded(static_cast<Weapon>(weapon))) {
					m_session.takeOut(static_cast<Weapon>(weapon));
				}
			}
			const Vec3& place = m_session.leverPosition(number);
			const int caught = m_session.timesCaught();
			for (int frame = 0; frame < 240 && !lock.isOpen && m_session.timesCaught() == caught; ++frame) {
				face(place[0], place[2]);
				if (m_session.currentCell() == lock.keyCell) {
					m_session.push();
				} else if (frame % 60 == 0 && !m_session.weapon()) {
					m_session.throwThing();
				}
				m_session.step({0.001, 0, false, false, m_session.weapon().has_value()}, kFrame);
			}
		}
		return lock.isOpen;
	}

	// Cruza una puerta con tiempo: por detrás se abre sola; si no, tira antes de la palanca y va derecho, sin mirar a nadie.
	bool passTimed(const Lock& lock) {
		const int beyond = m_session.maze().neighborOf(lock.cell, lock.direction);
		const int front = lock.farCell == beyond ? lock.cell : beyond;
		const bool isBehind = !findPath(m_session.maze(), m_session.currentCell(), lock.farCell).empty() && !lock.isOpen;
		const int side = isBehind ? lock.farCell : front;
		const int other = isBehind ? front : lock.farCell;
		for (int tries = 0; tries < 30; ++tries) {
			const int caught = m_session.timesCaught();
			if (!isBehind && !lock.isOpen) {
				if (!sneakTo(lock.keyCell)) {
					return false;
				}
				m_session.push();
			}
			// Por detrás no hay prisa, y de camino puede haberse cerrado otra.
			const bool isBlocked = findPath(m_session.maze(), m_session.currentCell(), side).empty();
			const bool isThere = (isBehind || isBlocked ? sneakTo(side) : goTo(side)) && m_session.currentCell() == side && (isBehind || lock.isOpen);
			if (isThere && (m_session.hasGravity() ? walkOrSwimTo(side, other) : flyTo(other))) {
				return true;
			}
			if (m_session.timesCaught() == caught && !isThere && !lock.isOpen) {
				return false; // no le ha dado tiempo
			}
		}
		return false;
	}

	// Empuja todas las puertas secretas, según va pudiendo llegar a ellas.
	bool openSecrets() {
		while (true) {
			const Maze& maze = m_session.maze();
			int side = -1;
			int direction = East;
			for (const Secret& secret : m_session.secrets()) {
				const int beyond = maze.neighborOf(secret.cell, secret.direction);
				for (const auto& [cell, way] : {std::pair{secret.cell, secret.direction}, {beyond, oppositeOf(secret.direction)}}) {
					if (!secret.isFound && !secret.isCracked && !secret.isAmbush && side < 0 && !findPath(maze, m_session.currentCell(), cell).empty()) {
						side = cell;
						direction = way;
					}
				}
			}
			if (side < 0) {
				const std::vector<Secret>& secrets = m_session.secrets();
				return std::all_of(secrets.begin(), secrets.end(), [](const Secret& secret) { return secret.isFound || secret.isCracked || secret.isAmbush; });
			}
			if (!sneakTo(side)) {
				return false;
			}
			const Vec3 wall = centerOf(maze.cellOf(maze.neighborOf(side, direction))) - centerOf(maze.cellOf(side));
			m_session.turn(std::atan2(wall[0], -wall[2]) - m_session.look().yaw, 0);
			m_session.push();
			for (int frame = 0; frame < 180; ++frame) {
				m_session.step({0.001, 0, false, false}, kFrame);
			}
		}
	}

	// Coge un arma y tira las paredes agrietadas: dispara a un barril de los que tienen al lado.
	bool breakWalls() {
		const std::vector<Secret>& secrets = m_session.secrets();
		for (std::size_t i = 0; i < secrets.size(); ++i) {
			if (!secrets[i].isCracked || secrets[i].isFound) {
				continue;
			}
			for (const Item& item : m_session.items()) {
				if (!m_session.weapon() && isWeapon(item.kind) && !sneakTo(item.cell)) {
					return false;
				}
			}
			const auto isUseful = [&](const Barrel& barrel) {
				const std::vector<int> cells = listBlastCells(m_session.walls(), barrel.cell);
				return barrel.state == Barrel::State::Whole && isInBlast(m_session.walls(), cells, secrets[i].cell, secrets[i].direction);
			};
			const std::vector<Barrel>& barrels = m_session.barrels();
			const auto barrel = std::find_if(barrels.begin(), barrels.end(), isUseful);
			const bool isDone = barrel == barrels.end() ? fireRocketAt(secrets[i]) : shoot(*barrel);
			if (!isDone || !secrets[i].isFound) {
				return false;
			}
		}
		return true;
	}

	// Va a donde lo vea, a dos celdas o más, y le dispara hasta que explota.
	bool shoot(const Barrel& barrel) {
		const Maze& maze = m_session.maze();
		const std::vector<int> steps = stepsFrom(maze, m_session.currentCell());
		int place = -1;
		for (int cell = 0; cell < maze.cellCount(); ++cell) {
			const bool isFar = length(centerOf(maze.cellOf(cell)) - centerOf(maze.cellOf(barrel.cell))) > 1.5;
			if (isFar && steps[cell] < kUnreachable && canSee(maze, m_session.hasGravity(), cell, barrel.cell, 4) && (place < 0 || steps[cell] < steps[place])) {
				place = cell;
			}
		}
		if (place < 0) {
			return false;
		}
		for (int tries = 0; tries < 20 && barrel.state != Barrel::State::Gone; ++tries) {
			if (!sneakTo(place)) {
				return false;
			}
			const Vec3 way = barrel.position - m_session.position();
			m_session.turn(std::atan2(way[0], -way[2]) - m_session.look().yaw, std::atan2(way[1], std::hypot(way[0], way[2])) - m_session.look().pitch);
			m_session.step({.fire = true}, kFrame);
			for (int frame = 0; frame < 60; ++frame) {
				m_session.step({0.001, 0, false, false}, kFrame);
			}
		}
		return barrel.state == Barrel::State::Gone;
	}

	// Desde lejos y en línea recta, le lanza un cohete a una pared agrietada.
	bool fireRocketAt(const Secret& wall) {
		m_session.takeOut(Weapon::Launcher);
		if (m_session.weapon() != Weapon::Launcher || m_session.ammoOf(Weapon::Launcher) == 0) {
			return false;
		}
		const Maze& maze = m_session.maze();
		const int beyond = maze.neighborOf(wall.cell, wall.direction);
		for (auto [cell, direction] : {std::pair{wall.cell, wall.direction}, {beyond, oppositeOf(wall.direction)}}) {
			for (int step = 0; step < 2 && cell >= 0; ++step) { // dos celdas hacia atrás
				cell = maze.hasLink(cell, oppositeOf(direction)) ? maze.neighborOf(cell, oppositeOf(direction)) : -1;
			}
			if (cell < 0 || findPath(maze, m_session.currentCell(), cell).empty()) {
				continue;
			}
			if (!goTo(cell)) {
				return false;
			}
			const Vec3 target = centerOf(maze.cellOf(maze.neighborOf(cell, direction)));
			face(target[0], target[2]);
			for (int frame = 0; frame < 240 && !wall.isFound; ++frame) {
				m_session.step({0, 0, false, false, frame == 60}, kFrame);
			}
			return true;
		}
		return false;
	}

	// Con el lanzacohetes: dispara a quien vea de lejos y, si se le acercan, se mete en el inicio, que es un refugio, hasta que se
	// van. True si no queda ninguno.
	bool bombard(const Cell& place, double limit = 90) {
		const int goal = m_session.maze().indexOf(place);
		const double end = m_session.seconds() + limit;
		while (m_session.seconds() < end) {
			const Guard* nearest = nullptr;
			const auto distanceTo = [&](const Guard& guard) { return length(guard.position() - m_session.position()); };
			bool isAnyLeft = false;
			for (const Guard& guard : m_session.guards()) {
				isAnyLeft = isAnyLeft || guard.isAlive();
				if (guard.isAlive() && canSee(m_session.walls(), m_session.hasGravity(), m_session.currentCell(), m_session.maze().indexAt(guard.position()), 9) && (!nearest || distanceTo(guard) < distanceTo(*nearest))) {
					nearest = &guard;
				}
			}
			if (!isAnyLeft) {
				return true;
			}
			if (nearest && distanceTo(*nearest) > 1.9) {
				face(nearest->position()[0], nearest->position()[2]);
				m_session.step({.fire = true}, kFrame);
			} else if (nearest || (m_session.currentCell() == m_session.maze().start && m_session.isChased())) {
				goTo(m_session.maze().start);
				for (int frame = 0; frame < 300; ++frame) {
					m_session.step({0.001, 0, false, false}, kFrame);
				}
			} else if (m_session.currentCell() != goal) {
				stepTo(findPath(m_session.maze(), m_session.currentCell(), goal)[1]);
			} else {
				m_session.step({0.001, 0, false, false}, kFrame);
			}
		}
		return false;
	}

	// Con el hacha: va por esas celdas y pega a quien tenga a mano. En cada una espera, si hace falta, hasta que han caído `kills`.
	struct Chop {
		Cell cell;
		int kills = 0;
	};
	bool chop(const std::vector<Chop>& plan) {
		for (const Chop& stop : plan) {
			const int goal = m_session.maze().indexOf(stop.cell);
			for (int frame = 0; m_session.currentCell() != goal || m_session.killCount() < stop.kills; ++frame) {
				const Guard* near = nullptr;
				for (const Guard& guard : m_session.guards()) {
					const bool isInView = canSee(m_session.walls(), m_session.hasGravity(), m_session.currentCell(), m_session.maze().indexAt(guard.position()), 1);
					near = guard.isAlive() && isInView ? &guard : near;
				}
				if (near) { // se acerca hasta tenerlo a mano
					face(near->position()[0], near->position()[2]);
					const bool isReached = m_session.isOnTarget();
					m_session.step({.forward = isReached ? 0.0 : 1.0, .fire = isReached}, kFrame);
				} else if (m_session.currentCell() == goal) {
					m_session.step({0.001, 0, false, false}, kFrame);
				} else if (!stepTo(findPath(m_session.maze(), m_session.currentCell(), goal)[1])) {
					return false;
				}
				if (m_session.timesCaught() > 0 || frame > 6000) {
					return false;
				}
			}
		}
		return true;
	}

	// Va de una celda a otra sin mirar a los vigilantes: para cuando hay que dejar que lo persigan.
	bool follow(const std::vector<Cell>& cells) {
		return std::all_of(cells.begin(), cells.end(), [this](const Cell& cell) {
			const int goal = m_session.maze().indexOf(cell);
			return goTo(goal) && m_session.currentCell() == goal;
		});
	}

	// Lanza una botella hacia el centro de esa celda, desde donde está. False si no tiene o si no se rompe.
	bool throwTo(const Cell& cell) {
		const int left = m_session.countOf(Throwable::Bottle);
		const Vec3 target = centerOf(m_session.maze().cellOf(m_session.maze().indexOf(cell)));
		const Vec3 way = target - m_session.position();
		m_session.turn(std::atan2(way[0], -way[2]) - m_session.look().yaw, -m_session.look().pitch);
		m_session.throwThing();
		const auto isFlying = [this] { return std::any_of(m_session.missiles().begin(), m_session.missiles().end(), [](const Missile& missile) { return missile.isFlying(); }); };
		for (int frame = 0; frame < 240 && isFlying(); ++frame) {
			m_session.step({0.001, 0, false, false}, kFrame);
		}
		return m_session.countOf(Throwable::Bottle) == left - 1 && !m_session.missiles().empty() && !isFlying();
	}

	// Sigue un recorrido escrito: las celdas por las que pasa, `wait` para esperar medio segundo, `open` para abrir la puerta de al
	// lado, `pull` para tirar de la palanca que tenga delante y `throw`, con una celda detrás, para lanzar hacia ella una botella, y
	// `fire` para un disparo a la diana que tenga enfrente o, si no, a quien vea más cerca.
	// False si algo no sale o si lo atrapan.
	bool play(const std::string& steps) {
		std::istringstream words(steps);
		const auto readCell = [](const std::string& word, Cell& cell) { return std::sscanf(word.c_str(), "%d,%d,%d", &cell[0], &cell[1], &cell[2]) == 3; };
		for (std::string word; words >> word;) {
			Cell cell;
			if (word == "wait") {
				for (int frame = 0; frame < 60; ++frame) {
					m_session.step({0.001, 0, false, false}, kFrame);
				}
			} else if (word == "open") {
				if (!openBeside() && !openDoors()) {
					return false;
				}
			} else if (word == "pull") {
				m_session.push();
				m_session.step({0.001, 0, false, false}, kFrame);
			} else if (word == "fire") {
				if (!fire()) {
					return false;
				}
			} else if (word == "throw") {
				if (!(words >> word) || !readCell(word, cell) || !throwTo(cell)) {
					return false;
				}
			} else if (!readCell(word, cell) || !goTo(m_session.maze().indexOf(cell))) {
				return false;
			}
		}
		return m_session.timesCaught() == 0;
	}

	// Un disparo a la diana que tenga enfrente o, si no, al vigilante más cercano de los que ve. False si no hay a quién.
	bool fire() {
		const int target = m_session.targetAhead();
		std::optional<Vec3> aim;
		if (target >= 0) {
			aim = m_session.leverPosition(target);
		}
		for (const Guard& guard : m_session.guards()) {
			const bool isInView = target < 0 && guard.isAlive() && canSee(m_session.walls(), m_session.hasGravity(), m_session.currentCell(), m_session.maze().indexAt(guard.position()), 9);
			if (isInView && (!aim || length(guard.position() - m_session.position()) < length(*aim - m_session.position()))) {
				aim = guard.position();
			}
		}
		if (!aim || !m_session.weapon()) {
			return false;
		}
		const Vec3 way = *aim - m_session.position();
		face((*aim)[0], (*aim)[2]);
		m_session.turn(0, std::atan2(way[1], std::hypot(way[0], way[2])));
		m_session.step({0.001, 0, false, false, true}, kFrame);
		for (int frame = 0; frame < 50; ++frame) {
			m_session.step({0.001, 0, false, false}, kFrame);
		}
		return true;
	}

	// Va por esas celdas y, en cada una, dispara a quien vea hasta que no quede nadie a la vista. True si no queda ninguno.
	bool fight(const std::vector<Cell>& cells) {
		for (const Cell& cell : cells) {
			if (!goTo(m_session.maze().indexOf(cell))) {
				return false;
			}
			for (int quiet = 0; quiet < 90; ++quiet) {
				const Guard* nearest = nullptr;
				for (const Guard& guard : m_session.guards()) {
					const bool isInView = guard.isAlive() && canSee(m_session.walls(), m_session.hasGravity(), m_session.currentCell(), m_session.maze().indexAt(guard.position()), 10);
					if (isInView && (!nearest || length(guard.position() - m_session.position()) < length(nearest->position() - m_session.position()))) {
						nearest = &guard;
					}
				}
				if (nearest) {
					face(nearest->position()[0], nearest->position()[2]);
					quiet = 0;
				}
				m_session.step({.fire = nearest != nullptr}, kFrame);
				if (m_session.timesCaught() > 0 || m_session.seconds() > 120) {
					return false;
				}
			}
		}
		return std::none_of(m_session.guards().begin(), m_session.guards().end(), [](const Guard& guard) { return guard.isAlive(); });
	}

	// Se deja ver en esa celda hasta que un tirador le lanza una bola, y se aparta a la otra: así le da a quien esté en medio.
	// True si acaban peleándose los dos.
	bool provoke(const Cell& place, const Cell& cover) {
		const auto areFighting = [&] { return std::count_if(m_session.guards().begin(), m_session.guards().end(), [](const Guard& guard) { return guard.isFighting(); }) > 1; };
		if (!follow({place})) {
			return false;
		}
		for (int frame = 0; frame < 480 && m_session.missiles().empty(); ++frame) {
			m_session.step({0.001, 0, false, false}, kFrame);
		}
		if (!follow({cover})) {
			return false;
		}
		for (int frame = 0; frame < 480 && !areFighting(); ++frame) {
			m_session.step({0.001, 0, false, false}, kFrame);
		}
		return areFighting();
	}

	// Juega el laberinto entero: a por los vigilantes, todos los cristales y, con quien haya que rescatar, a la salida. False si no lo
	// consigue, que no siempre quiere decir que no se pueda: hay laberintos que piden una idea que no tiene.
	bool playAll() {
		for (int i = 0; i < 2; ++i) { // al abrir puertas aparecen más
			hunt(120);
			settle();
			if (!openDoors()) {
				return false;
			}
		}
		if (!openSecrets() || !breakWalls()) {
			return false;
		}
		for (const Crystal& crystal : m_session.crystals()) {
			if (!crystal.taken && !sneakTo(crystal.cell)) {
				return false;
			}
		}
		return leave();
	}

	// Va a la salida, antes a por quien haya que rescatar. Si se asusta alguien por el camino, a por esa persona otra vez.
	bool leave() {
		for (int i = 0; i < 20 && m_session.needsRescue(); ++i) {
			if (!sneakTo(m_session.goal())) {
				return false;
			}
		}
		return sneakTo(m_session.maze().exit);
	}

	// Después de disparar puede quedarse en cualquier sitio de la celda: vuelve a la esquina de la que salen los demás pasos.
	void settle() {
		if (m_session.hasGravity() && m_session.walker().grounded) {
			const Vec3 corner = cornerOf(m_session.currentCell());
			walkToPoint(corner[0], corner[2]);
		}
	}

	// La esquina donde siempre hay suelo. Con las paredes torcidas puede no caber en ella, y se pone donde lo haría el juego.
	Vec3 cornerOf(int cell) const {
		const Maze& maze = m_session.maze();
		return maze.isBentCell(cell) ? standIn(m_session.walls(), cell) : Vec3{maze.cellOf(cell)[0] + 0.2, 0, maze.cellOf(cell)[2] + 0.2};
	}

	// Va a por los que queden, sin esconderse: coge armas y munición y dispara a quien ve, moviéndose a los lados. Si lo atrapan,
	// vuelve. True si no queda ninguno a su alcance: los que hay detrás de una puerta cerrada, no.
	bool hunt(double limit = 200) {
		const double end = m_session.seconds() + limit;
		bool isSettled = false;
		while (m_session.seconds() < end) {
			const Maze& maze = m_session.maze();
			const std::vector<int> steps = stepsFrom(maze, m_session.currentCell());
			const Guard* nearest = nullptr;
			for (const Guard& guard : m_session.guards()) {
				const bool isWithinReach = steps[maze.indexAt(guard.position())] >= 0 && steps[maze.indexAt(guard.position())] < maze.cellCount();
				if (guard.isAlive() && isWithinReach && (!nearest || length(guard.position() - m_session.position()) < length(nearest->position() - m_session.position()))) {
					nearest = &guard;
				}
			}
			if (!nearest) {
				return true;
			}
			const int there = maze.indexAt(nearest->position());
			const bool isArmed = m_session.weapon() && m_session.ammoOf(*m_session.weapon()) > 0;
			if (isArmed && m_session.currentCell() != maze.start && canSee(m_session.walls(), m_session.hasGravity(), m_session.currentCell(), there, 9)) {
				face(nearest->position()[0], nearest->position()[2]);
				m_session.step({0, std::fmod(m_session.seconds(), 1.6) < 0.8 ? 1.0 : -1.0, false, false, true}, kFrame);
				continue;
			}
			// Lo más cercano que le sirva: con munición, el enemigo; sin ella, lo que haya por el suelo.
			int goal = isArmed ? there : -1;
			for (const Item& item : m_session.items()) {
				const bool isUseful = isWeapon(item.kind) || (item.kind == ItemKind::Ammo && m_session.weapon()) || ((item.kind == ItemKind::Medikit || item.kind == ItemKind::Fountain) && m_session.hearts() < 2);
				if (!m_session.hasTaken(item) && isUseful && (goal < 0 || steps[item.cell] < steps[goal])) {
					goal = item.cell;
				}
			}
			const std::vector<int> path = goal < 0 ? std::vector<int>{} : findPath(maze, m_session.currentCell(), goal);
			if (path.size() == 1) {
				settle(); // está en esta celda, pero a desmano o recién caída
				m_session.step({0.001, 0, false, false}, kFrame);
			}
			if (path.size() < 2) {
				if (goal >= 0 && !std::exchange(isSettled, true)) {
					continue;
				}
				return false; // sin munición
			}
			isSettled = false;
			const int caught = m_session.timesCaught();
			if (!stepTo(path[1]) && m_session.timesCaught() == caught) {
				settle(); // al disparar se ha quedado contra una esquina
				if (!stepTo(path[1]) && m_session.timesCaught() == caught) {
					return false;
				}
			}
		}
		return false;
	}

	// Coge las armas una a una y, cada vez, derriba a quien salga.
	bool joust() {
		const std::vector<Item> items = m_session.items(); // una copia: quien cae suelta munición, y la lista crece
		for (const Item& item : items) {
			if (isWeapon(item.kind) && !(goTo(item.cell) && hunt())) {
				return false;
			}
		}
		return true;
	}

private:
	static constexpr double kFrame = 1.0 / 120;

	// La primera puerta con tiempo cerrada que hay que cruzar para ir a esa celda, o -1.
	int timedLockTo(int goal) const {
		const std::vector<Lock>& locks = m_session.locks();
		if (std::none_of(locks.begin(), locks.end(), [](const Lock& lock) { return lock.isTimed(); }) || !findPath(m_session.maze(), m_session.currentCell(), goal).empty()) {
			return -1;
		}
		Maze open = m_session.maze();
		for (const Lock& lock : locks) {
			setLink(open, lock.cell, lock.direction, lock.isOpen || lock.isTimed());
		}
		const std::vector<int> path = findPath(open, m_session.currentCell(), goal);
		for (std::size_t step = 1; step < path.size(); ++step) {
			const auto found = std::find_if(locks.begin(), locks.end(), [&](const Lock& lock) { return !lock.isOpen && open.joins(lock.cell, lock.direction, path[step - 1], path[step]); });
			if (found != locks.end()) {
				return static_cast<int>(found - locks.begin());
			}
		}
		return -1;
	}

	// ¿Hay ahí una prensa que está abajo, o que va a caer antes de que le dé tiempo a cruzarla?
	bool isCrushing(int next) const {
		return m_session.layout().perilOf(next) != Maze::Peril::None;
	}

	// ¿Llega hasta esa celda la descarga de algún cable roto?
	bool isByWire(int cell) const {
		return std::any_of(m_session.cables().begin(), m_session.cables().end(), [&](const Cable& cable) { return isReached(cable, cell); });
	}

	static bool isReached(const Cable& cable, int cell) { return std::find(cable.reach.begin(), cable.reach.end(), cell) != cable.reach.end(); }

	// ¿Le daría la descarga si entrase ahora en esa celda? Entra cuando le da tiempo a salir por el otro lado.
	bool isShocked(int next) const {
		return std::any_of(m_session.cables().begin(), m_session.cables().end(), [&](const Cable& cable) {
			const double need = std::min(0.5 + 0.7 * static_cast<double>(cable.reach.size()), kCableRest + kCableWarning - 0.2);
			return isReached(cable, next) && !isReached(cable, m_session.currentCell()) && cable.secondsLeft() < need;
		});
	}

	// ¿Le darían los clavos si entrase ahora en esa celda? Para que le dé tiempo a llegar a una por la que no pasen, entra cuando
	// acaban de pasar.
	bool isNailed(int next) const {
		const Maze& maze = m_session.walls();
		const int here = m_session.currentCell();
		for (const Trap& trap : m_session.traps()) {
			const std::vector<int> line = listTrapLine(maze, trap.cell, trap.direction);
			const auto placeOf = [&](int cell) { return static_cast<int>(std::find(line.begin(), line.end(), cell) - line.begin()); };
			const int count = static_cast<int>(line.size());
			if (placeOf(next) == count || placeOf(here) < count) {
				continue; // no pasan por ahí, o ya está en medio: a correr
			}
			double left = trap.wait + placeOf(next) / kNailSpeed; // lo que tardan en llegar a esa celda
			for (const Volley& volley : m_session.volleys()) {
				if (volley.isFlying() && volley.direction == trap.direction && placeOf(volley.cell) < count && volley.reach < placeOf(next) + 1) {
					left = std::min(left, (placeOf(next) - volley.reach) / kNailSpeed);
				}
			}
			if (left < kTrapPeriod - 0.5) {
				return true;
			}
		}
		return false;
	}

	int aimOf(int cell) const {
		if (const int mask = findMask(); mask >= 0) {
			return mask;
		}
		return cell == m_session.maze().exit ? m_session.goal() : cell;
	}

	// La careta que hay que coger antes de nada, si hace falta y se llega a ella; o -1.
	int findMask() const {
		if (!usesMask || m_session.hasMask() || !m_session.now().hasGas()) {
			return -1;
		}
		for (const Item& item : m_session.items()) {
			if (item.kind == ItemKind::Mask && !m_session.hasTaken(item) && !findPath(m_session.maze(), m_session.currentCell(), item.cell).empty()) {
				return item.cell;
			}
		}
		return -1;
	}

	bool isSeen(int cell) const {
		if (m_session.hasPower(Power::Invisibility)) {
			return false;
		}
		const Maze& maze = m_session.maze();
		const int clear = sightAt(m_session.blueprint().lights[cell], m_session.isFlashlightOn());
		for (const Guard& guard : m_session.guards()) {
			const int base = isFogBetween(m_session.now(), maze.indexAt(guard.position()), cell) ? std::min(clear, kFogSight) : clear;
			const auto sight = static_cast<int>(std::lround(base * traitsOf(m_session.blueprint().skill).sight));
			if (guard.isAlive() && (canSee(maze, m_session.hasGravity(), maze.indexAt(guard.position()), cell, sight) ||
									canSee(m_session.walls(), m_session.hasGravity(), maze.indexAt(guard.position()), cell, sight))) { // por una ventana
				return true;
			}
		}
		return false;
	}

	// Primer paso del camino más corto que no se acerca a menos de tres celdas de un vigilante; -1 si no
	// hay. Solo cuentan los `ahead` próximos pasos: más allá, ya se habrá movido.
	int stepAvoiding(int from, int goal, const std::vector<int>& gap, int ahead) const {
		const Maze& maze = m_session.maze();
		// Cada celda, dos veces: entrando en ella andando o, desde `count`, apareciendo por un teletransporte.
		const int count = maze.cellCount();
		std::vector<int> first(2 * maze.links.size(), -1);
		std::vector<int> steps(2 * maze.links.size(), 0);
		std::vector<int> queue = {from + count};
		for (std::size_t i = 0; i < queue.size(); ++i) {
			const int place = queue[i];
			const auto reach = [&](int next) {
				if (first[next] < 0) {
					first[next] = i == 0 ? next : first[place];
					steps[next] = steps[place] + 1;
					queue.push_back(next);
				}
			};
			const int cell = place % count;
			if (const int beyond = maze.jumpFrom(cell); beyond >= 0 && place < count) {
				reach(beyond + count);
				continue;
			}
			for (int direction = 0; direction < kDirectionCount; ++direction) {
				const int next = maze.neighborOf(cell, direction);
				if (!maze.hasLink(cell, direction)) {
					continue;
				}
				if (next == maze.exit && goal != maze.exit && !m_session.needsIdol() && !m_session.needsRescue()) {
					continue; // por ahí no se pasa: se acabaría la partida
				}
				if (steps[place] + 1 > ahead || gap[next] >= 3) {
					reach(next);
				}
			}
		}
		return first[goal];
	}

	// Repite `play` hasta que `isDone` se cumpla, o hasta que se lo lleve un teletransporte. Diez segundos sin lograrlo es un
	// atasco.
	template <typename Play, typename Done>
	bool repeat(Play play, Done isDone, int frames = 1200) {
		const int caught = m_session.timesCaught();
		for (int frame = 0; frame < frames; ++frame) {
			if (m_session.timesCaught() != caught) {
				return false;
			}
			if (isDone() || m_hasJumped || m_session.isFinished()) {
				return true;
			}
			m_session.step(play(), kFrame);
			m_hasJumped = m_session.secondsSinceJump() == 0;
		}
		return false;
	}

	// Mira hacia un punto (solo en horizontal) y devuelve a qué distancia está.
	double face(double x, double z) {
		const double dx = x - m_session.position()[0];
		const double dz = z - m_session.position()[2];
		m_session.turn(std::atan2(dx, -dz) - m_session.look().yaw, -m_session.look().pitch);
		return std::hypot(dx, dz);
	}

	// Si la corriente lo tiene contra una esquina, se pone en medio de su celda y lo intenta otra vez.
	bool flyTo(int cell) {
		const int caught = m_session.timesCaught();
		const auto isStuck = [&] { return m_session.timesCaught() == caught && m_session.isInCurrent(); };
		return flyToCenter(cell, m_session.isInCurrent() ? 240 : 1200) || (isStuck() && flyToCenter(m_session.currentCell()) && flyToCenter(cell));
	}

	bool flyToCenter(int cell, int frames = 1200) {
		const Vec3 target = centerOf(m_session.maze().cellOf(cell));
		m_hasJumped = false;
		return repeat(
			[&] {
				PlayerInput input;
				const double rise = target[1] - m_session.position()[1];
				input.forward = face(target[0], target[2]) > 0.03 ? 1 : 0;
				input.up = rise > 0.03;
				input.down = rise < -0.03;
				return input;
			},
			[&] { return length(target - m_session.position()) < 0.06; },
			frames
		);
	}

	bool walkOrSwimTo(int from, int to) {
		const std::vector<Water>& waters = m_session.now().waters;
		return isDeep(waters[from]) || isDeep(waters[to]) ? swimTo(from, to) : walkTo(from, to);
	}

	// Por un pasadizo bajo inundado, pegado al suelo: si no, se choca con lo alto de la boca.
	bool diveTo(int cell) {
		const Vec3 target = centerOf(m_session.maze().cellOf(cell)) - Vec3{0, 0.27, 0};
		return repeat(
			[&] {
				PlayerInput input;
				const double rise = target[1] - m_session.position()[1];
				input.up = rise > 0.03;
				input.down = rise < -0.03;
				input.forward = !input.up && !input.down && face(target[0], target[2]) > 0.03 ? 1 : 0;
				return input;
			},
			[&] { return length(target - m_session.position()) < 0.06; }
		);
	}

	// Para cambiar de piso se pone antes a la altura de la trampilla: es estrecha.
	bool swimTo(int from, int to) {
		const Cell before = m_session.maze().cellOf(from);
		const Cell cell = m_session.maze().cellOf(to);
		const bool isUp = cell[1] > before[1];
		m_hasJumped = false;
		if (cell[1] != before[1] && !(walkToPoint(cell[0] + kHatchCenter, cell[2] + kHatchCenter) &&
									  repeat([&] { return PlayerInput{0, 0, isUp, !isUp}; }, [&] { return m_session.currentCell() == to && (m_session.isInWater() || feet() >= cell[1]); }))) {
			return false;
		}
		if (isDeep(m_session.now().waters[to])) {
			return m_session.walls().isLow(from) || m_session.walls().isLow(to) ? diveTo(to) : flyTo(to);
		}
		return walkAcross(from, to, false);
	}

	// Hasta la esquina de una celda, desde la de al lado o desde la trampilla por la que ha llegado. Primero un eje y luego el otro, para rodearla.
	// Si alguna está torcida, por el medio del paso: del todo, si no hay trampilla, o por la orilla, si la hay.
	bool walkAcross(int from, int to, bool up) {
		const Maze& maze = m_session.maze();
		const Vec3 corner = cornerOf(to);
		Vec3 turn = {corner[0], 0, m_session.position()[2]};
		if ((maze.isBentCell(from) || maze.isBentCell(to)) && maze.cellOf(from)[1] == maze.cellOf(to)[1]) {
			const Vec3 start = cornerOf(from);
			for (const int axis : {0, 2}) {
				const int low = std::min(maze.cellOf(from)[axis], maze.cellOf(to)[axis]);
				turn[axis] = maze.cellOf(from)[axis] == maze.cellOf(to)[axis] ? std::min(start[axis], corner[axis]) : low + 1.0;
			}
		}
		return walkToPoint(turn[0], turn[2], up) && walkToPoint(corner[0], corner[2], up);
	}

	double feet() const { return m_session.walker().feet(); }

	bool walkToPoint(double x, double z, bool up = false) {
		return repeat(
			[&] {
				PlayerInput input;
				input.forward = std::min(1.0, face(x, z) / 0.03);
				input.up = up;
				input.down = m_isCrouching;
				return input;
			},
			[&] { return std::hypot(x - m_session.position()[0], z - m_session.position()[2]) < (m_session.isInCurrent() ? 0.04 : 0.01); } // la corriente lo aparta
		);
	}

	bool walkTo(int from, int to) {
		const Cell before = m_session.maze().cellOf(from);
		const Cell cell = m_session.maze().cellOf(to);
		m_hasJumped = false;
		m_isCrouching = m_session.walls().isLow(from) || m_session.walls().isLow(to);
		if (m_session.walls().isInShaft(from) || m_session.walls().isInShaft(to)) {
			return rideTo(from, to);
		}
		if (m_session.walls().isInStair(from) || m_session.walls().isInStair(to)) {
			return climbTo(from, to);
		}
		if (!catchRaft(from, to)) {
			return false;
		}
		if (m_session.currentCell() == to) {
			return true;
		}
		if (cell[1] > before[1]) {
			const bool ok = walkToPoint(cell[0] + kHatchCenter, cell[2] + kHatchCenter, true) &&
							repeat([] { return PlayerInput{0, 0, true, false}; }, [&] { return feet() >= cell[1]; });
			if (!ok) {
				return false;
			}
		} else if (cell[1] < before[1]) {
			// Se pone sobre la trampilla, cae y se agarra a la altura del suelo, por si hay otra debajo.
			const bool ok = repeat(
								[&] {
									PlayerInput input;
									input.forward = std::min(0.7, face(cell[0] + kHatchCenter, cell[2] + kHatchCenter) * 10);
									return input;
								},
								[&] { return feet() < cell[1] + 0.4; }
							) &&
							repeat(
								[&] { return PlayerInput{0, 0, feet() < cell[1], feet() > cell[1] + 0.02}; },
								[&] { return feet() >= cell[1] && feet() <= cell[1] + 0.03; }
							);
			if (!ok) {
				return false;
			}
		}
		const bool isHigh = m_session.walls().raiseAt(to) - m_session.walls().raiseAt(from) > 1; // a una tarima, saltando
		return walkAcross(from, to, isHigh);
	}

	// Por unos peldaños, andando. Antes de dejarlos se pone en la esquina a la que va, y al entrar no se pone en medio hasta estar en ellos: en la
	// celda de al lado puede haber una trampilla.
	bool climbTo(int from, int to) {
		const Maze& maze = m_session.walls();
		const int axis = axisOf(maze.flightAt(maze.isInStair(from) ? from : to));
		Vec3 goal = standIn(maze, to);
		if (!maze.isInStair(to)) {
			goal = centerOf(maze.cellOf(to)) + Vec3{-0.3, 0, -0.3};
		}
		const Vec3 here = m_session.position();
		const bool isLeaving = !maze.isInStair(to);
		const Vec3 turn = (axis == 0) == isLeaving ? Vec3{here[0], 0, goal[2]} : Vec3{goal[0], 0, here[2]};
		return walkToPoint(turn[0], turn[2]) && walkToPoint(goal[0], goal[2]) && m_session.currentCell() == to;
	}

	// Con las plataformas que van y vienen: para subir espera a que llegue y se pone en medio, encima va quieto, y para bajar
	// espera a tener delante la celda a la que va. False si se atasca o lo atrapan.
	bool catchRaft(int from, int to) {
		const auto wait = [] { return PlayerInput{0.001, 0, false, false}; };
		for (const Raft& raft : m_session.rafts()) {
			const bool isRiding = raft.passes(from) && isAboard(raft, m_session.walker());
			const int frames = static_cast<int>(2 * raft.secondsPerTurn() / kFrame);
			const auto isAt = [&](int cell) { // y le da tiempo a dar el paso
				const Vec3 place = centerOf(m_session.maze().cellOf(cell));
				const auto gapOf = [&](const Vec3& center) { return std::hypot(center[0] - place[0], center[2] - place[2]); };
				const bool isEnd = cell == raft.row.front() || cell == raft.row.back();
				return gapOf(raft.center) < 0.15 && (!isEnd || gapOf(raft.centerAt(m_session.age() + 0.8)) < 0.15);
			};
			if (isRiding && raft.passes(to)) {
				return repeat(wait, [&] { return m_session.currentCell() == to; }, frames);
			}
			if (isRiding && !repeat(wait, [&] { return isAt(from); }, frames)) {
				return false;
			}
			if (raft.passes(to) && !raft.passes(from)) {
				const auto board = [&] { return PlayerInput{std::min(1.0, face(raft.center[0], raft.center[2]) / 0.03), 0, false, false}; };
				return repeat(wait, [&] { return isAt(to); }, frames) && repeat(board, [&] { return face(raft.center[0], raft.center[2]) < 0.05; });
			}
		}
		return true;
	}

	// Por el hueco de un montacargas: lo llama, espera a que llegue, se pone en medio y lo manda.
	bool rideTo(int from, int to) {
		const Maze& walls = m_session.walls();
		const Cell before = walls.cellOf(from);
		const Cell cell = walls.cellOf(to);
		const auto wait = [] { return PlayerInput{0.001, 0, false, false}; };
		const auto isAt = [&](int place) {
			const double floor = walls.cellOf(place)[1];
			return walls.platformBetween(place, floor - 1e-6, floor + 1e-6) != nullptr;
		};
		if (!walls.isInShaft(from)) {
			if (m_session.hoistHere() >= 0) {
				m_session.push();
			}
			return repeat(wait, [&] { return isAt(to); }) && walkToPoint(cell[0] + 0.5, cell[2] + 0.5);
		}
		if (cell[1] != before[1] && m_session.isOnHoist()) {
			const bool isUp = cell[1] > before[1];
			return repeat([&] { return PlayerInput{0, 0, isUp, !isUp}; }, [&] { return isAt(to); });
		}
		int way = to;
		for (const int direction : {East, West, South, North}) { // si ha caído dentro, sale a llamarlo
			way = cell[1] != before[1] && walls.hasLink(from, direction) ? walls.neighborOf(from, direction) : way;
		}
		const Cell beyond = walls.cellOf(way);
		const bool hasFloor = !walls.hasLink(from, Down);
		return repeat(wait, [&] { return hasFloor || isAt(from); }) && walkToPoint(beyond[0] + 0.5, before[2] + 0.5) && walkToPoint(beyond[0] + (walls.hasLink(way, Down) || walls.hasLift(way) ? 0.2 : 0.5), beyond[2] + 0.5);
	}

	Session& m_session;
	bool m_hasJumped = false; // en este paso
	bool m_isCrouching = false; // va por un pasadizo bajo
};

// Cómo se pasa «Los centinelas» (h05), que no se dejan esquivar: hay que hacer que lo sigan y dar la vuelta.
inline const std::vector<Cell> kSentriesPlan = {
	{3, 0, 4}, {5, 0, 6}, {2, 0, 4}, {2, 0, 0}, // el primer cristal, y a la esquina de enfrente
	{7, 0, 0}, {2, 0, 0}, {2, 0, 4}, {7, 0, 4}, {7, 0, 2}, {9, 1, 2}, {7, 1, 2}, // lo ve, da la vuelta y pasa
	{9, 1, 1}, {7, 1, 0}, {7, 1, 4}, {1, 1, 5}, {7, 1, 4}, {7, 1, 0}, // los otros dos cristales
	{2, 1, 0}, {7, 1, 0}, {7, 1, 4}, {2, 1, 4}, {2, 1, 2}, // y con el segundo, lo mismo, hasta la llave
	{2, 1, 0}, {7, 1, 0}, {7, 1, 4}, {4, 1, 4}, // sigue la vuelta, con él detrás, hasta la puerta
};

// «Buena compañía» (h27): recoge al amigo y, en cada tramo, sigue recto. Entre uno y otro, a un cuarto, a que recargue.
inline const std::vector<Cell> kCompanyPlan = {
	{2, 0, 0}, {2, 0, 1}, {2, 0, 0}, {10, 0, 0}, {10, 0, 1}, {8, 0, 1}, {10, 0, 1},
	{0, 0, 2}, {0, 0, 3}, {2, 0, 3}, {0, 0, 3}, {0, 0, 4}, {10, 0, 4}, {10, 0, 5}, {8, 0, 5}, {10, 0, 5}, {10, 0, 6}, {1, 0, 6},
};

// «El horno» (h28): el corazón, el traje y, sin parar, los cristales del fondo.
inline const std::vector<Cell> kFurnacePlan = {{0, 0, 0}, {1, 0, 3}, {1, 0, 4}, {4, 0, 3}, {7, 0, 4}};

// «La carga» (h29): la armadura, la pistola y el cristal de abajo; lo último, la fuerza, y a la sala.
inline const std::vector<Cell> kChargePlan = {{0, 0, 0}, {1, 0, 2}, {0, 0, 4}};
inline const std::vector<Cell> kChargeRooms = {{3, 0, 2}, {5, 0, 2}, {6, 0, 2}};

// «La galería» (h30): de hueco en hueco, cada vez que acaban de pasar los clavos.
inline const std::vector<Cell> kGalleryPlan = {{2, 0, 0}, {4, 0, 0}, {6, 0, 0}, {8, 0, 0}, {9, 0, 2}, {6, 0, 2}, {3, 0, 2}, {1, 0, 4}};

// «El leñador» (h33): por dónde va, y cuántos tienen que haber caído antes de seguir. Al de la ronda lo espera en la esquina.
inline const std::vector<Bot::Chop> kWoodcutterPlan = {{{5, 0, 0}, 1}, {{4, 0, 2}, 2}, {{0, 0, 3}, 3}};
// «La demolición» (h34): el camino largo, de hueco en hueco, y desde dónde dispara a los del fuerte.
inline const std::vector<Cell> kDemolitionPlan = {{2, 0, 1}, {4, 0, 1}, {6, 0, 1}, {8, 0, 1}, {10, 0, 1}};
inline constexpr Cell kDemolitionPlace = {1, 0, 3};

// «Malos vecinos» (h31): dónde se deja ver, y dónde se aparta.
inline constexpr Cell kNeighborsPlace = {2, 0, 1};
inline constexpr Cell kNeighborsCover = {2, 0, 0};

// Y «La alarma» (h26): se deja ver en el cruce y, mientras lo buscan por allí, da la vuelta por abajo hasta la salida.
inline const std::vector<Cell> kAlarmPlan = {
	{0, 0, 0}, {3, 0, 0}, {3, 0, 2}, {3, 0, 0}, {5, 0, 0}, {5, 0, 3}, // dos cristales; con el segundo, lo ven
	{5, 0, 6}, {7, 0, 6}, {7, 0, 5}, {7, 0, 6}, {10, 0, 6}, {10, 0, 3}, {9, 0, 3},
};

} // namespace meshmaze
