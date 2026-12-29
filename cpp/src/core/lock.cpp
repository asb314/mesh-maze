#include "core/lock.h"

#include "core/language.h"
#include "core/low_passage.h"
#include "core/raft.h"
#include "core/random.h"
#include "core/weapon.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

// Lo que se tarda en salir de la palanca y cruzar la puerta, y en cada paso. Subir o bajar una escalera cuesta más.
constexpr double kStartSeconds = 3;
constexpr double kStepSeconds = 0.9;
constexpr double kCrusherSeconds = 2; // lo que puede haber que esperar a que suba una prensa
constexpr double kLadderSeconds = 2;
constexpr double kCrouchSeconds = 1; // lo que se tarda de más por un pasadizo bajo
constexpr double kHoistSeconds = 6;	 // y lo que puede haber que esperar a un montacargas
constexpr int kAimCells = 10; // más lejos, una diana casi no se ve

bool isIn(const std::vector<int>& cells, int cell) {
	return std::find(cells.begin(), cells.end(), cell) != cells.end();
}

} // namespace

const char* nameLock(int color) {
	const char* names[] = {tr("violet ●"), tr("orange ▲"), tr("white ■")};
	static_assert(std::size(names) == kMaxDoors);
	return names[color];
}

void setTimer(Lock& lock, const Maze& layout, const Blueprint& blueprint) {
	Maze closed = layout;
	setLink(closed, lock.cell, lock.direction, false);
	const std::vector<int> steps = stepsFrom(closed, lock.keyCell);
	const int beyond = layout.neighborOf(lock.cell, lock.direction);
	const bool isBefore = steps[lock.cell] <= steps[beyond];
	lock.farCell = isBefore ? beyond : lock.cell;
	const std::vector<int> path = findPath(closed, lock.keyCell, isBefore ? lock.cell : beyond);
	lock.openSeconds = kStartSeconds;
	for (std::size_t i = 1; i < path.size(); ++i) {
		const bool isLadder = blueprint.gravity && layout.cellOf(path[i])[1] != layout.cellOf(path[i - 1])[1];
		lock.openSeconds += (isLadder ? kLadderSeconds : kStepSeconds) + (blueprint.crushers[path[i]] ? kCrusherSeconds : 0) + (blueprint.lows[path[i]] || layout.needsCrouch(path[i]) ? kCrouchSeconds : 0) + (blueprint.isInShaft(path[i]) && !blueprint.isInShaft(path[i - 1]) ? kHoistSeconds : 0);
	}
	lock.openSeconds = std::ceil(lock.openSeconds + waitAlong(listRafts(blueprint), path));
}

std::vector<LockPlan> placeLocks(Maze& maze, int count, const std::string& seed) {
	std::vector<LockPlan> locks;
	if (count == 0) {
		return locks;
	}
	// Las puertas se reparten por el camino, de la más cercana al inicio a la más lejana.
	const Maze tree = maze; // como estaba, con todo abierto
	const std::vector<int> path = findPath(tree, tree.start, tree.exit);
	const int last = static_cast<int>(path.size()) - 1;
	for (int i = 0; i < count; ++i) {
		const int step = last * (i + 1) / (count + 1);
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (tree.neighborOf(path[step], direction) == path[step + 1]) {
				locks.push_back({path[step], direction});
				setLink(maze, path[step], direction, false);
			}
		}
	}

	// Cada llave va en el tramo que acaba en su puerta: en un callejón o, si no hay, en cualquier celda.
	Random random("llaves:" + seed);
	for (LockPlan& lock : locks) {
		const std::vector<int> steps = stepsFrom(maze, lock.cell); // solo llega a las celdas de su tramo
		std::vector<int> deadEnds;
		std::vector<int> others;
		for (int cell = 0; cell < maze.cellCount(); ++cell) {
			if (steps[cell] < kUnreachable && cell != maze.start) {
				(tree.linkCount(cell) == 1 ? deadEnds : others).push_back(cell);
			}
		}
		const std::vector<int>& options = deadEnds.empty() ? others : deadEnds;
		lock.keyCell = options.empty() ? maze.start : options[random.below(static_cast<int>(options.size()))];
	}
	return locks;
}

std::vector<int> listAims(const Maze& walls, bool gravity, int cell) {
	std::vector<int> cells = {cell};
	const std::vector<Target> targets = {{middleOf(walls, cell), kTargetRadius}};
	for (const int direction : {East, West, South, North}) {
		int from = walls.neighborOf(cell, direction);
		for (int steps = 1; steps <= kAimCells && from >= 0; ++steps) {
			Vec3 aim = {0, 0, 0};
			aim[axisOf(direction)] = -signOf(direction);
			if (traceShot(walls, gravity, centerOf(walls.cellOf(from)), aim, targets).target < 0) {
				break;
			}
			cells.push_back(from);
			from = walls.neighborOf(from, direction);
		}
	}
	return cells;
}

bool canHitFromAfar(ItemKind kind) {
	const std::optional<Weapon> weapon = weaponOf(kind);
	return kind == ItemKind::Bottles || kind == ItemKind::Grenades || kind == ItemKind::Knife || (weapon && traitsOf(*weapon).needsAmmo());
}

Arms armsOf(const Blueprint& blueprint) {
	Arms arms;
	for (const ItemPlan& item : blueprint.items) {
		if (canHitFromAfar(item.kind)) {
			arms.cells.push_back(item.cell);
		}
	}
	return arms;
}

// Una búsqueda en anchura, como la de maze.cpp, pero cada parada es una celda y, además, qué puertas se pueden abrir ya: al
// pasar por una llave o una palanca se suma la suya, y la de una diana, al tenerla enfrente con algo que dispararle. Así sale el camino más corto contando los rodeos a por las llaves. Y como
// es el más corto, no cambia de idea a medio camino: a cada paso queda uno menos.
std::vector<int> findNextPath(const Maze& maze, const std::vector<Lock>& locks, int from, int goal, const Arms& arms) {
	struct Stop {
		int cell;
		int previous;	  // desde qué parada se llega; -1 en la primera
		unsigned keys;	  // un bit por puerta que ya se puede abrir y, detrás, otro si se lleva algo que disparar
		bool isWalkingIn; // ver searchFrom: a quien entra andando en un teletransporte se lo lleva
	};
	const auto hasBit = [](unsigned keys, std::size_t lock) { return (keys >> lock & 1) != 0; };
	// La puerta cerrada que hay entre dos celdas vecinas, o locks.size().
	const auto doorBetween = [&](int one, int other) {
		const auto door = std::find_if(locks.begin(), locks.end(), [&](const Lock& lock) { return !lock.closes && lock.pool.empty() && !lock.isOpen && maze.joins(lock.cell, lock.direction, one, other); });
		return static_cast<std::size_t>(door - locks.begin());
	};
	// ¿Ha bajado ya la pared que había que bajar entre las dos?
	const auto isShut = [&](int one, int other, unsigned keys) {
		for (std::size_t i = 0; i < locks.size(); ++i) {
			if (locks[i].closes && hasBit(keys, i) && maze.joins(locks[i].cell, locks[i].direction, one, other)) {
				return true;
			}
		}
		return false;
	};
	// Las celdas de las que alguien puede sacar el agua. De cada una, un bit por cada uno que la saca.
	std::vector<unsigned> drains(maze.links.size(), 0);
	for (std::size_t i = 0; i < locks.size(); ++i) {
		for (const int cell : locks[i].pool) {
			drains[cell] |= 1u << i;
		}
	}
	const auto isFlooded = [&](int cell, unsigned keys) { return drains[cell] != 0 && (drains[cell] & keys) == 0; };
	const std::size_t armed = locks.size();
	unsigned held = arms.isArmed ? 1u << armed : 0;
	for (std::size_t i = 0; i < locks.size(); ++i) {
		held |= locks[i].hasKey || locks[i].isOpen ? 1u << i : 0;
	}

	std::vector<Stop> stops;
	std::vector<bool> isReached((maze.links.size() * 2) << (locks.size() + 1), false);
	const auto reach = [&](int cell, int previous, unsigned keys, bool isWalkingIn) {
		keys |= isIn(arms.cells, cell) ? 1u << armed : 0;
		for (std::size_t i = 0; i < locks.size(); ++i) {
			keys |= locks[i].keyCell == cell || (hasBit(keys, armed) && isIn(locks[i].aims, cell)) ? 1u << i : 0;
		}
		const std::size_t way = ((static_cast<std::size_t>(cell) * 2 + (isWalkingIn && maze.jumpFrom(cell) >= 0 ? 1 : 0)) << (locks.size() + 1)) + keys;
		if (!isReached[way]) {
			isReached[way] = true;
			stops.push_back({cell, previous, keys, isWalkingIn});
		}
	};
	reach(from, -1, held, false);
	int last = 0;
	for (; last < static_cast<int>(stops.size()) && stops[last].cell != goal; ++last) {
		const Stop stop = stops[last]; // una copia: la lista crece
		if (const int beyond = maze.jumpFrom(stop.cell); beyond >= 0 && stop.isWalkingIn) {
			reach(beyond, last, stop.keys, false);
			continue;
		}
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			const int next = maze.neighborOf(stop.cell, direction);
			if (next >= 0 && isFlooded(next, stop.keys) && !isFlooded(stop.cell, stop.keys)) {
				continue;
			}
			const std::size_t door = next < 0 || maze.hasLink(stop.cell, direction) ? locks.size() : doorBetween(stop.cell, next);
			if (maze.hasLink(stop.cell, direction) ? !isShut(stop.cell, next, stop.keys) : door < locks.size() && (hasBit(stop.keys, door) || locks[door].farCell == stop.cell)) {
				reach(next, last, stop.keys, true);
			}
		}
	}
	if (last == static_cast<int>(stops.size())) {
		return {}; // no hay forma de llegar
	}

	// Solo se quiere el camino hasta lo próximo. Se mira de atrás adelante: una llave cuenta si más allá se cruza su puerta. Y algo que
	// disparar, si más allá se le da desde lejos a una diana que cuenta.
	std::vector<int> path;
	std::size_t end = 0; // cuántas celdas sobran, contando desde el final
	unsigned needed = 0;
	for (int at = last; at >= 0; at = stops[at].previous) {
		const int previous = stops[at].previous;
		const unsigned before = previous < 0 ? held : stops[previous].keys;
		const unsigned gained = stops[at].keys & ~before & needed;
		end = gained != 0 ? path.size() : end; // aquí se coge una llave que hace falta
		for (std::size_t i = 0; i < locks.size(); ++i) {
			needed |= hasBit(gained, i) && locks[i].keyCell != stops[at].cell ? 1u << armed : 0;
		}
		if (const unsigned drained = drains[stops[at].cell] & before; previous >= 0 && isFlooded(stops[at].cell, held)) {
			needed |= drained & (~drained + 1); // aquí se entra sin agua: hace falta quien la haya sacado, uno cualquiera
		}
		path.push_back(stops[at].cell);
		if (previous >= 0 && maze.jumpFrom(stops[previous].cell) != stops[at].cell) {
			const std::size_t door = doorBetween(stops[previous].cell, stops[at].cell);
			if (door < locks.size()) {
				const bool isFree = locks[door].farCell == stops[previous].cell; // desde ese lado se abre sola
				needed |= isFree ? 0 : 1u << door;
				end = isFree || hasBit(held, door) ? path.size() - 1 : end; // y aquí, el otro lado de una puerta que ya se puede abrir
			}
		}
	}
	path.erase(path.begin(), path.begin() + static_cast<std::ptrdiff_t>(end));
	std::reverse(path.begin(), path.end());
	return path;
}

int findNearest(Maze maze, const std::vector<Lock>& locks, int from, const std::vector<int>& people) {
	for (const Lock& lock : locks) {
		if (!lock.closes && lock.pool.empty()) {
			setLink(maze, lock.cell, lock.direction, true);
		}
	}
	const std::vector<int> steps = stepsFrom(maze, from);
	const auto nearest = std::min_element(people.begin(), people.end(), [&](int one, int other) { return steps[one] < steps[other]; });
	return nearest == people.end() ? -1 : *nearest;
}

std::vector<int> findWayOut(Maze maze, std::vector<Lock> locks, int idol, std::vector<int> people, Arms arms) {
	std::vector<int> way = {maze.start};
	const auto chooseGoal = [&] { return !people.empty() ? findNearest(maze, locks, way.back(), people) : idol >= 0 ? idol : maze.exit; };
	int goal = chooseGoal();
	while (way.back() != goal) {
		const std::vector<int> path = findNextPath(maze, locks, way.back(), goal, arms);
		if (path.empty()) {
			return {};
		}
		way.insert(way.end(), path.begin() + 1, path.end());
		const int cell = way.back();
		arms.isArmed = arms.isArmed || std::any_of(path.begin(), path.end(), [&](int step) { return isIn(arms.cells, step); });
		for (Lock& lock : locks) {
			lock.hasKey = lock.hasKey || std::find(path.begin(), path.end(), lock.keyCell) != path.end() || (arms.isArmed && isIn(lock.aims, cell));
			if (lock.closes && lock.hasKey) {
				setLink(maze, lock.cell, lock.direction, false);
			} else if (!lock.closes && lock.pool.empty() && !lock.isOpen && lock.hasKey && (lock.isLever || cell == lock.cell || cell == maze.neighborOf(lock.cell, lock.direction))) {
				lock.isOpen = true;
				setLink(maze, lock.cell, lock.direction, true);
			}
		}
		const bool isJoined = std::erase_if(people, [&](int person) { return std::find(path.begin(), path.end(), person) != path.end(); }) > 0;
		if (cell == goal || isJoined) {
			idol = cell == idol && people.empty() ? -1 : idol;
			goal = chooseGoal();
		}
	}
	return way;
}

} // namespace meshmaze
