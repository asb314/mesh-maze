const assert = require("node:assert/strict");
const test = require("node:test");
const Maze = require("../src/maze.js");

const SIZES = [3, 4, 5, 8, 12];
const SEEDS = ["a", "b", "malla"];
const BODY = { side: 0.18, below: 0.18, above: 0.18, hatches: false };
const cases = SIZES.flatMap((size) =>
	SEEDS.flatMap((seed) => [false, true].map((isLong) => Maze.generateMaze(size, seed, isLong))),
);

// Celdas de cada tramo recto horizontal, de pared a pared.
function listStraightRuns(maze) {
	const runs = [];
	for (const direction of [0, 4]) {
		for (let index = 0; index < maze.links.length; index++) {
			let [cell, length] = [index, 1];
			while (Maze.hasLink(maze, cell, direction)) {
				cell = Maze.getNeighbor(maze.size, cell, direction);
				length++;
			}
			if (length > 1 && !Maze.hasLink(maze, index, direction ^ 1)) {
				runs.push(length);
			}
		}
	}
	return runs;
}

test("Should_HaveMoreLongCorridors_When_LongIsOn", () => {
	const getShare = (isLong) => {
		const runs = SEEDS.flatMap((seed) => listStraightRuns(Maze.generateMaze(9, seed, isLong)));
		return runs.filter((length) => length >= 4).length / runs.length;
	};
	assert.ok(getShare(true) > 2 * getShare(false));
});

test("Should_KeepOldMazes_When_LongIsOff", () => {
	// Los laberintos compartidos por dirección no deben cambiar con el generador.
	const maze = Maze.generateMaze(3, "malla");
	assert.equal([...maze.links].join(" "), "1 22 16 5 10 20 9 19 10 5 34 52 28 16 40 8 33 18 1 3 34 36 33 6 9 2 40");
});

test("Should_BePerfectMaze_When_Generated", () => {
	for (const maze of cases) {
		assert.equal(Maze.listPassages(maze).length, maze.size ** 3 - 1);
		assert.equal(Maze.searchFrom(maze, maze.start).order.length, maze.size ** 3);
	}
});

test("Should_HaveSymmetricLinks_When_Generated", () => {
	for (const maze of cases) {
		for (let index = 0; index < maze.links.length; index++) {
			for (let direction = 0; direction < 6; direction++) {
				if (Maze.hasLink(maze, index, direction)) {
					const neighbor = Maze.getNeighbor(maze.size, index, direction);
					assert.ok(neighbor >= 0);
					assert.ok(Maze.hasLink(maze, neighbor, direction ^ 1));
				}
			}
		}
	}
});

test("Should_CoverEveryFaceOnce_When_WallsAndPassagesAreAdded", () => {
	for (const maze of cases) {
		const faces = 3 * maze.size ** 2 * (maze.size + 1);
		assert.equal(Maze.listWalls(maze).length + Maze.listPassages(maze).length, faces);
	}
});

test("Should_UseThreeAxes_When_SolvingFromStartToExit", () => {
	for (const maze of cases) {
		const path = Maze.findPath(maze, maze.start, maze.exit).map((i) => Maze.toCell(maze.size, i));
		for (let axis = 0; axis < 3; axis++) {
			assert.ok(new Set(path.map((cell) => cell[axis])).size > 1);
		}
	}
});

test("Should_RepeatMaze_When_SeedIsTheSame", () => {
	assert.deepEqual(Maze.generateMaze(6, "x"), Maze.generateMaze(6, "x"));
	assert.notDeepEqual(Maze.generateMaze(6, "x").links, Maze.generateMaze(6, "y").links);
});

test("Should_NeverCrossWalls_When_MovingAtRandom", () => {
	for (const maze of cases) {
		const random = Maze.createRandom(`paseo:${maze.seed}`);
		let position = [0.5, 0.5, 0.5];
		let cell = maze.start;
		let delta = [0, 0, 0];
		for (let step = 0; step < 4000; step++) {
			if (step % 20 === 0) {
				delta = delta.map(() => (random() - 0.5) * 0.2);
			}
			position = Maze.moveBox(maze, position, delta, BODY);
			assert.ok(!Maze.hitsWall(maze, position, BODY));
			const next = Maze.toIndex(maze.size, position.map(Math.floor));
			// Un paso puede cruzar como mucho una cara por eje, siempre por un hueco.
			if (next !== cell) {
				assert.ok(Maze.findPath(maze, cell, next).length <= 4);
				cell = next;
			}
		}
	}
});

test("Should_ReachExit_When_FollowingThePath", () => {
	for (const maze of cases) {
		let position = [0.5, 0.5, 0.5];
		for (const index of Maze.findPath(maze, maze.start, maze.exit)) {
			const center = Maze.toCell(maze.size, index).map((value) => value + 0.5);
			for (let step = 0; step < 40; step++) {
				const delta = center.map((v, a) => Math.max(-0.04, Math.min(0.04, v - position[a])));
				position = Maze.moveBox(maze, position, delta, BODY);
			}
			assert.ok(center.every((value, axis) => Math.abs(value - position[axis]) < 1e-6));
		}
	}
});
