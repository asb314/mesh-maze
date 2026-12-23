// Andar con gravedad: caer, saltar y subir por escaleras. Lógica pura, como `Maze`.
// Con gravedad, los pasos verticales no abren todo el suelo, sino una trampilla en una esquina
// (Maze.HATCH). Así siempre queda por dónde rodearla y cualquier laberinto se puede resolver a pie.
const Walker = (() => {
	const { HATCH, hasLink, moveBox, toIndex } =
		typeof require === "undefined" ? Maze : require("./maze.js");

	// Cuerpo medido desde los ojos. La celda mide 1 y la trampilla deja 0,38 de suelo.
	const BODY = { side: 0.18, below: 0.55, above: 0.12, hatches: true };
	const WALK_SPEED = 1.7;
	const CLIMB_SPEED = 1.3;
	const GRAVITY = 6;
	const JUMP_SPEED = 1.5;
	const FALL_LIMIT = 6;
	// Margen para agarrarse a la escalera desde arriba y para asomar los pies sobre el suelo.
	const GRIP = 0.03;
	const HATCH_CENTER = (HATCH.from + HATCH.to) / 2;

	function create(position) {
		return { position, velocity: 0, climbing: false, grounded: false };
	}

	// Dónde poner al jugador en una celda: en el centro o, si hay trampilla, en la esquina con suelo.
	function getStand(maze, [x, y, z]) {
		const side = hasLink(maze, toIndex(maze.size, [x, y, z]), 3) ? 0.2 : 0.5;
		return [x + side, y + BODY.below + 0.001, z + side];
	}

	function isOnLadder(maze, [x, y, z]) {
		const isInside = (value) => {
			const rest = value - Math.floor(value);
			return rest > HATCH.from && rest < HATCH.to;
		};
		if (!isInside(x) || !isInside(z)) {
			return false;
		}
		const feet = y - BODY.below;
		return [feet - GRIP, feet + GRIP].some((height) => {
			const level = Math.floor(height);
			return (
				level >= 0 &&
				level < maze.size &&
				hasLink(maze, toIndex(maze.size, [Math.floor(x), level, Math.floor(z)]), 2)
			);
		});
	}

	// input: { walk: [x, z] de longitud 0 a 1, up, down }. Devuelve el nuevo estado.
	function step(maze, walker, { walk, up, down }, seconds) {
		const climbing =
			isOnLadder(maze, walker.position) && (up || down || walker.climbing);
		let velocity = Math.max(-FALL_LIMIT, walker.velocity - GRAVITY * seconds);
		if (climbing) {
			velocity = CLIMB_SPEED * (Number(up) - Number(down));
		} else if (up && walker.grounded) {
			velocity = JUMP_SPEED;
		}

		let [x, z] = walk.map((value) => value * WALK_SPEED * seconds);
		if (velocity !== 0 && climbing && x === 0 && z === 0) {
			// Al subir o bajar se centra en la trampilla, para no engancharse en el borde.
			const reach = WALK_SPEED * seconds;
			[x, z] = [walker.position[0], walker.position[2]].map((value) =>
				Math.min(reach, Math.max(-reach, Math.floor(value) + HATCH_CENTER - value)),
			);
		}
		const moved = moveBox(maze, walker.position, [x, 0, z], BODY);
		const stopped =
			Math.abs(walker.position[0] + x - moved[0]) + Math.abs(walker.position[2] + z - moved[2]);
		if (climbing && !up && !down && stopped > 1e-9) {
			// Agarrado y empujando contra el borde de la trampilla: sube, en vez de quedarse atascado.
			velocity = CLIMB_SPEED;
		}
		const rise = velocity * seconds;
		let position = moveBox(maze, moved, [0, rise, 0], BODY);
		if (climbing && velocity > 0 && !isOnLadder(maze, position)) {
			// Se acabó la escalera: se queda arriba, agarrado, hasta que eche a andar.
			position = moved;
		}
		const blocked = Math.abs(position[1] - moved[1] - rise) > 1e-9;
		const grounded = blocked && velocity < 0;
		return {
			position,
			velocity: blocked ? 0 : velocity,
			climbing: climbing && !grounded && isOnLadder(maze, position),
			grounded,
		};
	}

	return { BODY, create, getStand, isOnLadder, step };
})();

if (typeof module !== "undefined") {
	module.exports = Walker;
}
