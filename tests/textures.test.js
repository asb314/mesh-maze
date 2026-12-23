const assert = require("node:assert/strict");
const test = require("node:test");
const Maze = require("../src/maze.js");
const Textures = require("../src/textures.js");

const SIZE = 256;
const textures = Object.fromEntries(
	Textures.NAMES.map((name) => [
		name,
		Textures.generate(name, SIZE, Maze.createRandom(name)),
	]),
);

// Salto medio de color entre dos columnas (o filas) de píxeles.
function getJump({ color }, first, second, isRow) {
	let sum = 0;
	for (let i = 0; i < SIZE; i++) {
		const [a, b] = isRow
			? [i + first * SIZE, i + second * SIZE]
			: [first + i * SIZE, second + i * SIZE];
		for (let channel = 0; channel < 3; channel++) {
			sum += Math.abs(color[a * 4 + channel] - color[b * 4 + channel]);
		}
	}
	return sum / (SIZE * 3);
}

for (const [name, texture] of Object.entries(textures)) {
	test(`Should_TileWithoutSeam_When_Repeated: ${name}`, () => {
		for (const isRow of [false, true]) {
			let worstInside = 0;
			for (let i = 1; i < SIZE; i++) {
				worstInside = Math.max(worstInside, getJump(texture, i - 1, i, isRow));
			}
			assert.ok(getJump(texture, SIZE - 1, 0, isRow) <= worstInside * 1.1);
		}
	});

	test(`Should_HaveUnitNormals_When_Generated: ${name}`, () => {
		let tilted = 0;
		for (let i = 0; i < SIZE * SIZE; i++) {
			const [x, y, z] = [0, 1, 2].map((c) => texture.normal[i * 4 + c] / 127.5 - 1);
			assert.ok(Math.abs(Math.hypot(x, y, z) - 1) < 0.02);
			assert.ok(z > 0);
			tilted += z < 0.97 ? 1 : 0;
		}
		assert.ok(tilted > SIZE * SIZE * 0.02, "sin relieve");
	});

	test(`Should_RepeatTexture_When_SeedIsTheSame: ${name}`, () => {
		const again = Textures.generate(name, SIZE, Maze.createRandom(name));
		assert.deepEqual(again.color, texture.color);
	});
}
