// Lógica pura del laberinto: ni DOM ni WebGL, para poder probarla con node --test.
// Script clásico (no módulo ES) a propósito: los módulos no cargan desde file://.
const Maze = (() => {
	// Bit i de `links[celda]` = hay paso en la dirección i. La opuesta de i es i ^ 1.
	const DIRECTIONS = [
		{ axis: 0, sign: 1 },
		{ axis: 0, sign: -1 },
		{ axis: 1, sign: 1 },
		{ axis: 1, sign: -1 },
		{ axis: 2, sign: 1 },
		{ axis: 2, sign: -1 },
	];

	// Trampilla de los pasos verticales con gravedad: de `from` a `to` de la celda, en x y en z.
	const HATCH = { from: 0.38, to: 0.98 };

	// Probabilidad de seguir por la última celda: más alta = pasillos más largos.
	const CORRIDOR_BIAS = 0.8;

	// Con pasillos largos, probabilidad de seguir recto cuando se puede.
	const STRAIGHT_BIAS = 0.85;

	function createRandom(seed) {
		let state = 2166136261;
		for (const char of String(seed)) {
			state = Math.imul(state ^ char.codePointAt(0), 16777619);
		}
		return () => {
			state = (state + 0x6d2b79f5) | 0;
			let t = Math.imul(state ^ (state >>> 15), 1 | state);
			t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
			return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
		};
	}

	function toIndex(size, [x, y, z]) {
		return x + size * (y + size * z);
	}

	function toCell(size, index) {
		return [index % size, Math.floor(index / size) % size, Math.floor(index / (size * size))];
	}

	function getNeighbor(size, index, direction) {
		const { axis, sign } = DIRECTIONS[direction];
		const cell = toCell(size, index);
		cell[axis] += sign;
		return cell[axis] < 0 || cell[axis] >= size ? -1 : toIndex(size, cell);
	}

	function hasLink(maze, index, direction) {
		return (maze.links[index] & (1 << direction)) !== 0;
	}

	// Árbol creciente: laberinto perfecto (un único camino entre dos celdas cualesquiera).
	// `isLong` alarga los tramos rectos; sin él, cada semilla da el laberinto de siempre.
	function generateMaze(size, seed, isLong = false) {
		const random = createRandom(`${size}:${seed}`);
		const maze = { size, seed, isLong, links: new Uint8Array(size ** 3), start: 0, exit: 0 };
		const visited = new Uint8Array(size ** 3);
		const active = [0];
		const arrivals = new Int8Array(size ** 3).fill(-1);
		visited[0] = 1;
		while (active.length > 0) {
			const position =
				random() < CORRIDOR_BIAS ? active.length - 1 : Math.floor(random() * active.length);
			const index = active[position];
			const options = [];
			for (let direction = 0; direction < 6; direction++) {
				const neighbor = getNeighbor(size, index, direction);
				if (neighbor >= 0 && !visited[neighbor]) {
					options.push([direction, neighbor]);
				}
			}
			if (options.length === 0) {
				active.splice(position, 1);
				continue;
			}
			const ahead = isLong && options.find(([d]) => d === arrivals[index]);
			const [direction, neighbor] =
				ahead && random() < STRAIGHT_BIAS
					? ahead
					: options[Math.floor(random() * options.length)];
			arrivals[neighbor] = direction;
			maze.links[index] |= 1 << direction;
			maze.links[neighbor] |= 1 << (direction ^ 1);
			visited[neighbor] = 1;
			active.push(neighbor);
		}
		maze.exit = findFarthestCell(maze, maze.start);
		return maze;
	}

	// Anchura: devuelve el orden de visita y de qué celda se llega a cada una.
	function searchFrom(maze, from) {
		const previous = new Int32Array(maze.links.length).fill(-1);
		previous[from] = from;
		const order = [from];
		for (let i = 0; i < order.length; i++) {
			for (let direction = 0; direction < 6; direction++) {
				if (!hasLink(maze, order[i], direction)) {
					continue;
				}
				const neighbor = getNeighbor(maze.size, order[i], direction);
				if (previous[neighbor] < 0) {
					previous[neighbor] = order[i];
					order.push(neighbor);
				}
			}
		}
		return { order, previous };
	}

	function findFarthestCell(maze, from) {
		return searchFrom(maze, from).order.at(-1);
	}

	function findPath(maze, from, to) {
		const { previous } = searchFrom(maze, from);
		const path = [to];
		while (path[0] !== from) {
			path.unshift(previous[path[0]]);
		}
		return path;
	}

	// ¿Hay pared en el plano `plane` del eje `axis`, a la altura de `cell`? El plano k separa las
	// celdas k-1 y k; `cell[axis]` se ignora.
	function hasWall(maze, axis, plane, cell) {
		if (plane <= 0 || plane >= maze.size) {
			return true;
		}
		const before = [...cell];
		before[axis] = plane - 1;
		return !hasLink(maze, toIndex(maze.size, before), axis * 2);
	}

	function listWalls(maze) {
		const walls = [];
		for (let axis = 0; axis < 3; axis++) {
			const [u, v] = [(axis + 1) % 3, (axis + 2) % 3];
			for (let plane = 0; plane <= maze.size; plane++) {
				for (let i = 0; i < maze.size; i++) {
					for (let j = 0; j < maze.size; j++) {
						const cell = [0, 0, 0];
						cell[u] = i;
						cell[v] = j;
						if (hasWall(maze, axis, plane, cell)) {
							cell[axis] = plane;
							walls.push({ axis, corner: cell });
						}
					}
				}
			}
		}
		return walls;
	}

	function listPassages(maze) {
		const passages = [];
		for (let index = 0; index < maze.links.length; index++) {
			for (let direction = 0; direction < 6; direction += 2) {
				if (hasLink(maze, index, direction)) {
					passages.push([index, getNeighbor(maze.size, index, direction)]);
				}
			}
		}
		return passages;
	}

	// Suelo que queda alrededor de cada trampilla: cuatro trozos de panel por paso vertical.
	function listHatchPanels(maze) {
		const { from, to } = HATCH;
		const panels = [];
		for (let index = 0; index < maze.links.length; index++) {
			if (!hasLink(maze, index, 2)) {
				continue;
			}
			const corner = toCell(maze.size, index);
			corner[1] += 1;
			panels.push(
				{ axis: 1, corner, from: [0, 0], to: [1, from] },
				{ axis: 1, corner, from: [0, to], to: [1, 1] },
				{ axis: 1, corner, from: [0, from], to: [from, to] },
				{ axis: 1, corner, from: [to, from], to: [1, to] },
			);
		}
		return panels;
	}

	// ¿Toca alguna pared el cuerpo? body: { side, below, above, hatches }, medido desde `position`.
	// Con `hatches`, un paso vertical solo está abierto en su trampilla.
	function hitsWall(maze, position, { side, below, above, hatches }) {
		const [x, y, z] = position;
		const min = [x - side, y - below, z - side];
		const max = [x + side, y + above, z + side];
		const clamp = (value) => Math.min(maze.size - 1, Math.max(0, Math.floor(value)));
		for (let axis = 0; axis < 3; axis++) {
			const [u, v] = [(axis + 1) % 3, (axis + 2) % 3];
			for (let plane = Math.floor(min[axis]) + 1; plane < max[axis]; plane++) {
				for (let i = clamp(min[u]); i <= clamp(max[u]); i++) {
					for (let j = clamp(min[v]); j <= clamp(max[v]); j++) {
						const cell = [0, 0, 0];
						cell[u] = i;
						cell[v] = j;
						if (hasWall(maze, axis, plane, cell)) {
							return true;
						}
						const fits =
							min[u] >= i + HATCH.from &&
							max[u] <= i + HATCH.to &&
							min[v] >= j + HATCH.from &&
							max[v] <= j + HATCH.to;
						if (hatches && axis === 1 && !fits) {
							return true;
						}
					}
				}
			}
		}
		return false;
	}

	// Mueve eje a eje, así el jugador resbala por la pared en vez de quedarse clavado.
	function moveBox(maze, position, delta, body) {
		const result = [...position];
		const steps = Math.max(1, Math.ceil(Math.max(...delta.map(Math.abs)) / body.side));
		for (let step = 0; step < steps; step++) {
			for (let axis = 0; axis < 3; axis++) {
				let amount = delta[axis] / steps;
				for (let attempt = 0; attempt < 6 && amount !== 0; attempt++) {
					const candidate = [...result];
					candidate[axis] += amount;
					if (!hitsWall(maze, candidate, body)) {
						result[axis] = candidate[axis];
						break;
					}
					amount /= 2;
				}
			}
		}
		return result;
	}

	return {
		DIRECTIONS,
		HATCH,
		createRandom,
		findPath,
		generateMaze,
		getNeighbor,
		hasLink,
		hitsWall,
		listHatchPanels,
		listPassages,
		listWalls,
		moveBox,
		searchFrom,
		toCell,
		toIndex,
	};
})();

if (typeof module !== "undefined") {
	module.exports = Maze;
}
