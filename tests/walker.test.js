const assert = require("node:assert/strict");
const test = require("node:test");
const Maze = require("../src/maze.js");
const Walker = require("../src/walker.js");

const FRAME = 1 / 60;
const IDLE = { walk: [0, 0], up: false, down: false };
const HATCH_CENTER = (Maze.HATCH.from + Maze.HATCH.to) / 2;
const cases = [3, 4, 5, 8].flatMap((size) =>
	["a", "b", "malla"].flatMap((seed) =>
		[false, true].map((isLong) => Maze.generateMaze(size, seed, isLong)),
	),
);

const getFeet = (walker) => walker.position[1] - Walker.BODY.below;
const getCurrent = (maze, walker) => Maze.toIndex(maze.size, walker.position.map(Math.floor));

function createAt(maze, index) {
	return Walker.create(Walker.getStand(maze, Maze.toCell(maze.size, index)));
}

// Avanza fotogramas hasta que se cumpla `isDone`; falla si no llega.
function run(maze, walker, getInput, isDone, message) {
	for (let frame = 0; frame < 600; frame++) {
		if (isDone(walker)) {
			return walker;
		}
		walker = Walker.step(maze, walker, getInput(walker), FRAME);
		assert.ok(!Maze.hitsWall(maze, walker.position, Walker.BODY), "dentro de una pared");
	}
	assert.fail(message);
}

function walkTo(maze, walker, [x, z], keys = {}) {
	const getOffset = ({ position }) => [x - position[0], z - position[2]];
	return run(
		maze,
		walker,
		(w) => {
			// Primero un eje y luego el otro, como quien rodea la trampilla por el borde.
			const [dx, dz] = getOffset(w);
			const clamp = (value) => Math.max(-1, Math.min(1, value / 0.03));
			return { ...IDLE, ...keys, walk: Math.abs(dx) > 0.005 ? [clamp(dx), 0] : [0, clamp(dz)] };
		},
		(w) => Math.hypot(...getOffset(w)) < 0.01,
		`no llega a ${x}, ${z}`,
	);
}

test("Should_ReachExitOnFoot_When_GravityIsOn", () => {
	for (const maze of cases) {
		const path = Maze.findPath(maze, maze.start, maze.exit);
		let walker = createAt(maze, maze.start);
		for (let i = 1; i < path.length; i++) {
			const [x, y, z] = Maze.toCell(maze.size, path[i]);
			const rise = y - Maze.toCell(maze.size, path[i - 1])[1];
			const hatch = [x + HATCH_CENTER, z + HATCH_CENTER];
			if (rise > 0) {
				walker = walkTo(maze, walker, hatch, { up: true });
				walker = run(
					maze,
					walker,
					() => ({ ...IDLE, up: true }),
					(w) => getFeet(w) >= y,
					"no sube",
				);
			} else if (rise < 0) {
				// Sin agarrarse: basta con ponerse encima de la trampilla para caer.
				walker = run(
					maze,
					walker,
					({ position }) => ({
						...IDLE,
						walk: [hatch[0] - position[0], hatch[1] - position[2]].map((v) =>
							Math.max(-0.7, Math.min(0.7, v * 10)),
						),
					}),
					(w) => getFeet(w) < y + 0.4,
					"no cae",
				);
				// Se agarra a la escalera para no seguir cayendo si debajo hay otra trampilla.
				walker = run(
					maze,
					walker,
					(w) => ({ ...IDLE, up: getFeet(w) < y, down: getFeet(w) > y + 0.02 }),
					(w) => getFeet(w) >= y && getFeet(w) <= y + 0.03,
					"no se para",
				);
			}
			walker = walkTo(maze, walker, [x + 0.2, z + 0.2]);
			assert.equal(getCurrent(maze, walker), path[i]);
		}
	}
});

test("Should_StandStill_When_NoKeyIsPressed", () => {
	for (const maze of cases) {
		for (let index = 0; index < maze.links.length; index++) {
			let walker = createAt(maze, index);
			for (let frame = 0; frame < 30; frame++) {
				walker = Walker.step(maze, walker, IDLE, FRAME);
			}
			assert.ok(walker.grounded);
			assert.equal(getCurrent(maze, walker), index);
		}
	}
});

test("Should_FallOneCell_When_SteppingOverHatch", () => {
	const maze = cases.at(-1);
	const index = [...maze.links.keys()].find((i) => {
		const below = Maze.hasLink(maze, i, 3) ? Maze.getNeighbor(maze.size, i, 3) : -1;
		return below >= 0 && !Maze.hasLink(maze, below, 3);
	});
	const [x, y, z] = Maze.toCell(maze.size, index);
	let walker = Walker.create([x + HATCH_CENTER, y + Walker.BODY.below, z + HATCH_CENTER]);
	walker = run(maze, walker, () => IDLE, (w) => w.grounded, "no aterriza");
	assert.ok(Math.abs(getFeet(walker) - (y - 1)) < 0.01);
});

test("Should_StayOnLadder_When_KeysAreReleased", () => {
	const maze = cases.at(-1);
	const index = [...maze.links.keys()].find((i) => Maze.hasLink(maze, i, 2));
	const [x, y, z] = Maze.toCell(maze.size, index);
	let walker = Walker.create([x + HATCH_CENTER, y + Walker.BODY.below + 0.01, z + HATCH_CENTER]);
	walker = run(maze, walker, () => ({ ...IDLE, up: true }), (w) => getFeet(w) > y + 0.5, "no sube");
	const height = walker.position[1];
	for (let frame = 0; frame < 60; frame++) {
		walker = Walker.step(maze, walker, IDLE, FRAME);
	}
	assert.equal(walker.position[1], height);
});

test("Should_ClimbOut_When_WalkingAgainstHatchEdge", () => {
	const maze = cases.at(-1);
	// Un paso hacia arriba a una celda que no sigue subiendo.
	const index = [...maze.links.keys()].find((i) => {
		const above = Maze.hasLink(maze, i, 2) ? Maze.getNeighbor(maze.size, i, 2) : -1;
		return above >= 0 && !Maze.hasLink(maze, above, 2);
	});
	const [x, y, z] = Maze.toCell(maze.size, index);
	// A media trampilla y sin tocar Espacio, solo andando hacia el suelo de arriba.
	const middle = [x + HATCH_CENTER, y + 0.6 + Walker.BODY.below, z + HATCH_CENTER];
	let walker = { ...Walker.create(middle), climbing: true };
	walker = walkTo(maze, walker, [x + 0.2, z + 0.2]);
	walker = run(maze, walker, () => IDLE, (w) => w.grounded, "no pisa suelo");
	assert.ok(Math.abs(getFeet(walker) - (y + 1)) < 0.01);
});

test("Should_JumpAndLand_When_NotOnLadder", () => {
	const maze = cases.at(-1);
	const index = [...maze.links.keys()].find((i) => (maze.links[i] & 0b1100) === 0);
	let walker = createAt(maze, index);
	walker = run(maze, walker, () => IDLE, (w) => w.grounded, "no pisa suelo");
	const floor = walker.position[1];
	walker = Walker.step(maze, walker, { ...IDLE, up: true }, FRAME);
	let top = 0;
	walker = run(
		maze,
		walker,
		(w) => {
			top = Math.max(top, w.position[1] - floor);
			return IDLE;
		},
		(w) => w.grounded,
		"no aterriza",
	);
	assert.ok(top > 0.1 && top < 0.33);
	assert.ok(Math.abs(walker.position[1] - floor) < 0.01);
});

test("Should_NeverCrossWalls_When_WalkingAtRandom", () => {
	for (const maze of cases) {
		const random = Maze.createRandom(`andar:${maze.seed}`);
		let walker = createAt(maze, maze.start);
		let input = IDLE;
		for (let frame = 0; frame < 4000; frame++) {
			if (frame % 25 === 0) {
				const angle = random() * Math.PI * 2;
				input = {
					walk: [Math.cos(angle), Math.sin(angle)],
					up: random() < 0.4,
					down: random() < 0.2,
				};
			}
			const before = getCurrent(maze, walker);
			// Fotogramas irregulares, hasta el máximo que admite el juego.
			walker = Walker.step(maze, walker, input, 0.005 + random() * 0.045);
			assert.ok(!Maze.hitsWall(maze, walker.position, Walker.BODY));
			const after = getCurrent(maze, walker);
			if (after !== before) {
				assert.ok(Maze.findPath(maze, before, after).length <= 4);
			}
		}
	}
});
