// Estado de la partida, entrada, cámaras y marcador.
const game = (() => {
	const FLY_BODY = { side: 0.18, below: 0.18, above: 0.18, hatches: false };
	const FLY_SPEED = 1.9;
	const GLIDE_SPEED = 7;
	const TURN_SPEED = 2;
	const MOUSE_SPEED = 0.0024;
	const PITCH_LIMIT = 1.55;
	// La estela y la pista van algo por debajo de los ojos para no taparlos.
	const GUIDE_OFFSET = [0.08, -0.3, 0.08];
	// Algo menor que media celda, para que el marco no quede enterrado en la esquina de las paredes.
	const DOOR_HALF = 0.44;
	const TEXTURES = ["brick", "stone", "metal", "plain"];
	const TEXTURE_SIZE = 512;
	const TEXTURE_KEY = "mesh-maze.texture";
	const GRAVITY_KEY = "mesh-maze.gravity";
	// En la malla las escaleras se ven a través de las paredes y estorban: solo las más cercanas.
	const LADDER_RANGE_MESH = 2.5;
	const LADDER_RANGE = 9;
	const LONG_KEY = "mesh-maze.long";
	// En el orden de las teclas 1 a 4. "depth" es la vista DOOM.
	const VIEWS = ["mesh", "solid", "outside", "depth"];
	const TEXTURED_VIEWS = ["solid", "depth"];
	const COLORS = {
		passage: [0.33, 0.42, 0.62],
		visited: [0.2, 0.95, 0.55],
		nearby: [1, 1, 1],
		door: [0.66, 0.7, 0.8],
		doorVisited: [0.14, 0.68, 0.4],
		hint: [1, 0.82, 0.2],
		ladder: [0.9, 0.62, 0.28],
		player: [0.3, 1, 0.65],
		exit: [1, 0.8, 0.3],
	};
	const MOVE_KEYS = {
		KeyW: ["forward", 1],
		KeyS: ["forward", -1],
		KeyD: ["right", 1],
		KeyA: ["right", -1],
		Space: ["up", 1],
		ShiftLeft: ["up", -1],
		ShiftRight: ["up", -1],
	};
	const TURN_KEYS = {
		ArrowLeft: ["yaw", -1],
		ArrowRight: ["yaw", 1],
		ArrowUp: ["pitch", 1],
		ArrowDown: ["pitch", -1],
	};

	const find = (id) => document.getElementById(id);
	const canvas = find("canvas");
	const renderer = Renderer.create(canvas);
	const keys = new Set();
	const state = {
		view: "mesh",
		texture: getStoredTexture(),
		gravity: localStorage.getItem(GRAVITY_KEY) === "on",
		isLong: localStorage.getItem(LONG_KEY) === "on",
	};
	const images = new Map();

	const getCenter = (index) => Maze.toCell(state.maze.size, index).map((value) => value + 0.5);
	const getPassageKey = (a, b) => (a < b ? `${a}-${b}` : `${b}-${a}`);

	function getStoredTexture() {
		const name = localStorage.getItem(TEXTURE_KEY);
		return TEXTURES.includes(name) ? name : TEXTURES[0];
	}

	// Generar una textura tarda algo más de medio segundo: solo al usarla, y una vez.
	function getImage(name) {
		if (name === "plain") {
			return null;
		}
		if (!images.has(name)) {
			images.set(name, Textures.generate(name, TEXTURE_SIZE, Maze.createRandom(name)));
		}
		return images.get(name);
	}

	// Elegir textura lleva a la vista sólida si la actual no las enseña.
	function setTexture(name) {
		state.texture = name;
		localStorage.setItem(TEXTURE_KEY, name);
		find("texture").value = name;
		setView(TEXTURED_VIEWS.includes(state.view) ? state.view : "solid");
	}

	function start(size, seed) {
		const maze = Maze.generateMaze(size, seed, state.isLong);
		Object.assign(state, {
			maze,
			passages: Maze.listPassages(maze),
			ladders: listLadders(maze),
			current: maze.start,
			target: maze.start,
			visited: new Set(),
			visitedCells: new Set([maze.start]),
			elapsed: 0,
			started: false,
			won: false,
			hint: false,
			hintUsed: false,
			tap: null,
			outside: { yaw: 0.55, pitch: -0.4, distance: size * 1.35 },
		});
		state.position = getCenter(maze.start);
		state.look = getOpenLook();
		applyGravity();
		history.replaceState(null, "", getHash(maze));
		find("long").setAttribute("aria-pressed", String(maze.isLong));
		find("size").value = String(size);
		find("seed").textContent = seed;
		find("win").hidden = true;
	}

	function getHash({ size, seed, isLong }) {
		return `#size=${size}&seed=${encodeURIComponent(seed)}${isLong ? "&long=1" : ""}`;
	}

	// Cambia la forma del laberinto, así que se empieza otro con la misma semilla.
	function toggleLong() {
		state.isLong = !state.isLong;
		localStorage.setItem(LONG_KEY, state.isLong ? "on" : "off");
		start(state.maze.size, state.maze.seed);
	}

	// Con gravedad cambian el suelo de los pasos verticales y la postura del jugador.
	function applyGravity() {
		const { maze, gravity } = state;
		renderer.setWalls([
			...Maze.listWalls(maze),
			...(gravity ? Maze.listHatchPanels(maze) : []),
		]);
		find("gravity").setAttribute("aria-pressed", String(gravity));
		if (gravity) {
			standUp();
		}
	}

	function standUp() {
		const cell = Maze.toCell(state.maze.size, state.current);
		state.walker = Walker.create(Walker.getStand(state.maze, cell));
		state.position = state.walker.position;
	}

	function toggleGravity() {
		if (state.view === "outside") {
			setView("mesh");
		}
		state.gravity = !state.gravity;
		localStorage.setItem(GRAVITY_KEY, state.gravity ? "on" : "off");
		applyGravity();
	}

	// Una escalera por paso vertical, pegada al borde de la trampilla y asomando por arriba.
	function listLadders(maze) {
		const ladders = [];
		for (let index = 0; index < maze.links.length; index++) {
			if (!Maze.hasLink(maze, index, 2)) {
				continue;
			}
			const [x, y, z] = Maze.toCell(maze.size, index);
			const [side, left, right] = [x + 0.94, z + 0.54, z + 0.82];
			const lines = [];
			const push = (...points) => lines.push(...points, ...COLORS.ladder, 3);
			push(side, y, left, side, y + 1.12, left);
			push(side, y, right, side, y + 1.12, right);
			for (let rung = 0.08; rung < 1.1; rung += 0.125) {
				push(side, y + rung, left, side, y + rung, right);
			}
			ladders.push({ center: [side, y + 0.5, (left + right) / 2], lines });
		}
		return ladders;
	}

	function startRandom(size) {
		start(size, Math.random().toString(36).slice(2, 8));
	}

	// Se empieza mirando a una salida y no a una pared.
	function getOpenLook() {
		const { maze } = state;
		const direction = [0, 4, 1, 5, 2, 3].find((d) => Maze.hasLink(maze, maze.start, d));
		return [
			{ yaw: Math.PI / 2, pitch: 0 },
			{ yaw: -Math.PI / 2, pitch: 0 },
			{ yaw: 0.3, pitch: 1.1 },
			{ yaw: 0.3, pitch: -1.1 },
			{ yaw: Math.PI, pitch: 0 },
			{ yaw: 0, pitch: 0 },
		][direction];
	}

	function setView(view) {
		const wasOutside = state.view === "outside";
		state.view = view;
		state.tap = null;
		if (view === "outside") {
			state.target = state.current;
			document.exitPointerLock?.();
		} else {
			state.position = getCenterOrPosition();
			if (wasOutside && state.gravity) {
				standUp();
			}
		}
		if (TEXTURED_VIEWS.includes(view)) {
			renderer.setTexture(getImage(state.texture));
		}
		for (const button of document.querySelectorAll("[data-view]")) {
			button.setAttribute("aria-pressed", String(button.dataset.view === view));
		}
	}

	// Al volver dentro a mitad de un deslizamiento, se termina de golpe.
	function getCenterOrPosition() {
		if (state.target === state.current) {
			return state.position;
		}
		const position = getCenter(state.target);
		enterCell(state.target);
		return position;
	}

	function toggleHint() {
		state.hint = !state.hint;
		state.hintUsed ||= state.hint;
	}

	function enterCell(index) {
		if (index === state.current) {
			return;
		}
		const path = Maze.findPath(state.maze, state.current, index);
		for (let i = 1; i < path.length; i++) {
			state.visited.add(getPassageKey(path[i - 1], path[i]));
			state.visitedCells.add(path[i]);
		}
		state.current = index;
		if (index === state.maze.exit && !state.won) {
			showWin();
		}
	}

	function showWin() {
		state.won = true;
		document.exitPointerLock?.();
		const shortest = Maze.findPath(state.maze, state.maze.start, state.maze.exit).length;
		const lines = [
			`Tiempo: ${formatTime(state.elapsed)}`,
			`Celdas pisadas: ${state.visitedCells.size} (el camino directo son ${shortest})`,
		];
		if (state.hintUsed) {
			lines.push("Con pista");
		}
		find("win-text").textContent = lines.join("\n");
		find("win").hidden = false;
	}

	function formatTime(seconds) {
		const whole = Math.floor(seconds);
		return `${Math.floor(whole / 60)}:${String(whole % 60).padStart(2, "0")}`;
	}

	// Hacia dónde lleva cada tecla desde la celda actual, según la vista.
	function getKeyDirections() {
		const outside = state.view === "outside";
		// Con gravedad se anda en horizontal aunque se mire arriba o abajo.
		const look = state.gravity ? { ...state.look, pitch: 0 } : state.look;
		const basis = Renderer.getBasis(outside ? state.outside : look);
		const snapped = outside ? getSnappedDirections(basis) : getNearestDirections(basis);
		return Object.entries(MOVE_KEYS).map(([code, [name, sign]]) => {
			const direction = snapped[name] ^ (sign < 0 ? 1 : 0);
			return { code, direction, open: Maze.hasLink(state.maze, state.current, direction) };
		});
	}

	// Dentro, cada tecla va por libre: mirando hacia arriba, W y Espacio suben las dos.
	function getNearestDirections({ forward, right }) {
		const getNearest = (vector) => {
			const axis = [0, 1, 2].sort((a, b) => Math.abs(vector[b]) - Math.abs(vector[a]))[0];
			return axis * 2 + (vector[axis] < 0 ? 1 : 0);
		};
		return { forward: getNearest(forward), right: getNearest(right), up: 2 };
	}

	// Reparte los tres ejes de la cámara entre los tres del laberinto, sin repetir ninguno.
	function getSnappedDirections(basis) {
		const free = new Set([0, 1, 2]);
		const result = {};
		for (const name of ["forward", "right", "up"]) {
			const vector = basis[name];
			const axis = [...free].sort((a, b) => Math.abs(vector[b]) - Math.abs(vector[a]))[0];
			free.delete(axis);
			result[name] = axis * 2 + (vector[axis] < 0 ? 1 : 0);
		}
		return result;
	}

	function updateWalking(seconds) {
		const basis = Renderer.getBasis({ ...state.look, pitch: 0 });
		const walk = [0, 0];
		for (const [code, [name, sign]] of Object.entries(MOVE_KEYS)) {
			if (name !== "up" && keys.has(code)) {
				walk[0] += basis[name][0] * sign;
				walk[1] += basis[name][2] * sign;
			}
		}
		const length = Math.max(1, Math.hypot(...walk));
		const input = {
			walk: walk.map((value) => (Math.abs(value) < 1e-9 ? 0 : value / length)),
			up: keys.has("Space"),
			down: keys.has("ShiftLeft") || keys.has("ShiftRight"),
		};
		state.started ||= input.up || input.down || input.walk.some((value) => value !== 0);
		state.walker = Walker.step(state.maze, state.walker, input, seconds);
		state.position = state.walker.position;
		enterCell(Maze.toIndex(state.maze.size, state.position.map(Math.floor)));
	}

	function updateFlying(seconds) {
		const basis = Renderer.getBasis(state.look);
		// Subir y bajar va con la vertical del laberinto, no con la de la mirada.
		basis.up = [0, 1, 0];
		const delta = [0, 0, 0];
		for (const [code, [name, sign]] of Object.entries(MOVE_KEYS)) {
			if (keys.has(code)) {
				basis[name].forEach((value, axis) => (delta[axis] += value * sign));
			}
		}
		const length = Math.hypot(...delta);
		if (length < 1e-6) {
			return;
		}
		state.started = true;
		const step = delta.map((value) => (value / length) * FLY_SPEED * seconds);
		state.position = Maze.moveBox(state.maze, state.position, step, FLY_BODY);
		enterCell(Maze.toIndex(state.maze.size, state.position.map(Math.floor)));
	}

	// Desde fuera se avanza celda a celda, por el eje que más se parece al de la pantalla.
	function updateOutside(seconds) {
		const center = getCenter(state.target);
		const offset = center.map((value, axis) => value - state.position[axis]);
		const distance = Math.hypot(...offset);
		const step = GLIDE_SPEED * seconds;
		if (distance > step) {
			state.position = state.position.map((v, axis) => v + (offset[axis] / distance) * step);
			return;
		}
		state.position = center;
		enterCell(state.target);
		if (state.won) {
			return;
		}
		// Un toque corto cuenta aunque se suelte antes del siguiente fotograma o a mitad de un paso.
		const { tap } = state;
		state.tap = null;
		for (const { code, direction, open } of getKeyDirections()) {
			if (open && (keys.has(code) || code === tap)) {
				state.target = Maze.getNeighbor(state.maze.size, state.current, direction);
				state.started = true;
				return;
			}
		}
	}

	function turn(yaw, pitch) {
		const camera = state.view === "outside" ? state.outside : state.look;
		camera.yaw += yaw;
		camera.pitch = Math.min(PITCH_LIMIT, Math.max(-PITCH_LIMIT, camera.pitch + pitch));
	}

	function update(seconds) {
		for (const [code, [name, sign]] of Object.entries(TURN_KEYS)) {
			if (keys.has(code)) {
				const angle = sign * TURN_SPEED * seconds;
				turn(name === "yaw" ? angle : 0, name === "pitch" ? angle : 0);
			}
		}
		if (state.won) {
			return;
		}
		if (state.view === "outside") {
			updateOutside(seconds);
		} else if (state.gravity) {
			updateWalking(seconds);
		} else {
			updateFlying(seconds);
		}
		if (state.started && !state.won) {
			state.elapsed += seconds;
		}
	}

	function pushCube(lines, center, half, angle, color, width) {
		const corner = (i) => {
			const [x, y, z] = [i & 1 ? half : -half, i & 2 ? half : -half, i & 4 ? half : -half];
			const [sin, cos] = [Math.sin(angle), Math.cos(angle)];
			return [center[0] + x * cos - z * sin, center[1] + y, center[2] + x * sin + z * cos];
		};
		for (let i = 0; i < 8; i++) {
			for (const bit of [1, 2, 4]) {
				if (!(i & bit)) {
					lines.push(...corner(i), ...corner(i | bit), ...color, width);
				}
			}
		}
	}

	// Marco dentro del hueco que hay entre la celda y su vecina en esa dirección.
	function pushDoor(lines, index, direction, color, width) {
		const { axis, sign } = Maze.DIRECTIONS[direction];
		const { from, to } = Maze.HATCH;
		const [middle, half] =
			state.gravity && axis === 1 ? [(from + to) / 2, (to - from) / 2] : [0.5, DOOR_HALF];
		const corners = [
			[-1, -1],
			[1, -1],
			[1, 1],
			[-1, 1],
		].map(([u, v]) => {
			const corner = getCenter(index);
			corner[axis] += sign * 0.5;
			corner[(axis + 1) % 3] += middle - 0.5 + u * half;
			corner[(axis + 2) % 3] += middle - 0.5 + v * half;
			return corner;
		});
		corners.forEach((corner, i) => lines.push(...corner, ...corners[(i + 1) % 4], ...color, width));
	}

	// Solo la celda actual: con las vecinas, los marcos se cruzan y confunden.
	function pushDoors(lines) {
		const { maze, current } = state;
		for (let direction = 0; direction < 6; direction++) {
			if (Maze.hasLink(maze, current, direction)) {
				const neighbor = Maze.getNeighbor(maze.size, current, direction);
				const visited = state.visited.has(getPassageKey(current, neighbor));
				pushDoor(lines, current, direction, visited ? COLORS.doorVisited : COLORS.door, 2);
			}
		}
	}

	function getScene(time) {
		const { maze, view } = state;
		const outside = view === "outside";
		const lines = [];
		const points = [];
		const shift = (center) =>
			outside ? center : center.map((value, axis) => value + GUIDE_OFFSET[axis]);
		const pushPassage = (a, b, color, width) =>
			lines.push(...shift(getCenter(a)), ...shift(getCenter(b)), ...color, width);

		const hintKeys = new Set();
		if (state.hint) {
			const path = Maze.findPath(maze, state.current, maze.exit);
			for (let i = 1; i < path.length; i++) {
				hintKeys.add(getPassageKey(path[i - 1], path[i]));
				pushPassage(path[i - 1], path[i], COLORS.hint, outside ? 7 : 3);
			}
		}
		for (const [a, b] of state.passages) {
			if (hintKeys.has(getPassageKey(a, b))) {
				continue;
			}
			if (state.visited.has(getPassageKey(a, b))) {
				pushPassage(a, b, COLORS.visited, outside ? 4 : 1.5);
			} else if (outside) {
				const nearby = a === state.current || b === state.current;
				pushPassage(a, b, nearby ? COLORS.nearby : COLORS.passage, nearby ? 4 : 2);
			}
		}
		pushCube(lines, getCenter(maze.exit), 0.22, time, COLORS.exit, 3);

		if (!outside) {
			// En las demás vistas los huecos ya se distinguen solos.
			if (view === "mesh") {
				pushDoors(lines);
			}
			if (state.gravity) {
				const range = view === "mesh" ? LADDER_RANGE_MESH : LADDER_RANGE;
				for (const ladder of state.ladders) {
					const offset = ladder.center.map((value, axis) => value - state.position[axis]);
					if (Math.hypot(...offset) < range) {
						lines.push(...ladder.lines);
					}
				}
			}
			return {
				camera: { eye: state.position, ...state.look },
				size: maze.size,
				exitCell: Maze.toCell(maze.size, maze.exit),
				// Late despacio, para que llame la atención entre paredes quietas.
				exitLight: 1.5 + 0.25 * Math.sin(time * 3),
				walls: view,
				lines,
				points,
				focus: 1,
				fade: 0.12,
			};
		}
		for (let index = 0; index < maze.links.length; index++) {
			const visited = state.visitedCells.has(index);
			points.push(...getCenter(index), ...(visited ? COLORS.visited : COLORS.passage), 0.12);
		}
		points.push(...state.position, ...COLORS.player, 0.38);
		pushCube(lines, state.position, 0.26, 0, COLORS.player, 2);
		const { forward } = Renderer.getBasis(state.outside);
		const { distance } = state.outside;
		return {
			camera: { eye: forward.map((v) => maze.size / 2 - v * distance), ...state.outside },
			size: maze.size,
			walls: null,
			lines,
			points,
			focus: distance,
			// La parte de atrás se apaga: sin eso, el cubo es una maraña plana.
			fade: 1.6 / maze.size,
		};
	}

	// Etiqueta que señala la salida; fuera de la pantalla se queda pegada al borde.
	function updateMarker(viewProjection) {
		const [x, y, z] = getCenter(state.maze.exit);
		const m = viewProjection;
		const project = (row) => m[row] * x + m[row + 4] * y + m[row + 8] * z + m[row + 12];
		const w = project(3);
		let [px, py] = [project(0) / Math.abs(w), project(1) / Math.abs(w)];
		// En vertical el margen es mayor, para que no la tapen las barras.
		const reach = Math.max(Math.abs(px) / 0.9, Math.abs(py) / 0.76);
		if (reach > 1 || w < 0) {
			[px, py] = [px / Math.max(reach, 1e-6), py / Math.max(reach, 1e-6)];
		}
		const distance = Math.hypot(...[x, y, z].map((v, axis) => v - state.position[axis]));
		const marker = find("marker");
		marker.textContent = `salida · ${distance.toFixed(1)}`;
		marker.style.left = `${(px + 1) * 50}%`;
		marker.style.top = `${(1 - py) * 50}%`;
	}

	// Las teclas de la barra se encienden si por ahí hay paso: blanco sin cruzar, verde ya cruzado.
	function updateKeyHints() {
		for (const { code, direction, open } of getKeyDirections()) {
			const hint = document.querySelector(`[data-code="${code}"]`);
			if (!hint) {
				continue;
			}
			const neighbor = Maze.getNeighbor(state.maze.size, state.current, direction);
			const visited = open && state.visited.has(getPassageKey(state.current, neighbor));
			hint.className = visited ? "visited" : open ? "open" : "";
		}
	}

	let previousTime = 0;
	function onFrame(milliseconds) {
		const seconds = Math.min(0.05, (milliseconds - previousTime) / 1000);
		previousTime = milliseconds;
		update(seconds);
		updateMarker(renderer.draw(getScene(milliseconds / 1000)));
		updateKeyHints();
		find("time").textContent = formatTime(state.elapsed);
		requestAnimationFrame(onFrame);
	}

	function bindInput() {
		addEventListener("keydown", (event) => {
			if (event.ctrlKey || event.altKey || event.metaKey) {
				return;
			}
			if (event.code in MOVE_KEYS || event.code in TURN_KEYS || event.code === "Tab") {
				event.preventDefault();
			}
			keys.add(event.code);
			if (event.repeat) {
				return;
			}
			if (event.code in MOVE_KEYS) {
				state.tap = event.code;
			}
			if (event.code === "Enter" && !find("win").hidden) {
				startRandom(state.maze.size);
				return;
			}
			if (event.code === "Tab") {
				setView(VIEWS[(VIEWS.indexOf(state.view) + 1) % VIEWS.length]);
			} else if (/^Digit[1-4]$/.test(event.code)) {
				setView(VIEWS[Number(event.code.at(-1)) - 1]);
			} else if (event.code === "KeyH") {
				toggleHint();
			} else if (event.code === "KeyT") {
				// La primera pulsación, desde otra vista, solo enseña la que ya está elegida.
				const step = TEXTURED_VIEWS.includes(state.view) ? 1 : 0;
				setTexture(TEXTURES[(TEXTURES.indexOf(state.texture) + step) % TEXTURES.length]);
			} else if (event.code === "KeyL") {
				toggleLong();
			} else if (event.code === "KeyG") {
				toggleGravity();
			} else if (event.code === "KeyN") {
				startRandom(state.maze.size);
			}
		});
		addEventListener("keyup", (event) => keys.delete(event.code));
		addEventListener("blur", () => keys.clear());
		// Pegar otra dirección en la misma pestaña no recarga la página.
		addEventListener("hashchange", startFromAddress);

		canvas.addEventListener("pointerdown", (event) => {
			if (state.view === "outside") {
				canvas.setPointerCapture(event.pointerId);
			} else if (!state.won) {
				// Si el navegador lo niega, queda girar con las flechas o arrastrando.
				Promise.resolve(canvas.requestPointerLock?.()).catch(() => {});
			}
		});
		canvas.addEventListener("pointermove", (event) => {
			const locked = document.pointerLockElement === canvas;
			if (!locked && event.buttons === 0) {
				return;
			}
			// El mismo signo sirve para mover la cabeza y para arrastrar la cara delantera del cubo.
			const speed = MOUSE_SPEED * (state.view === "outside" ? 2 : 1);
			turn(event.movementX * speed, -event.movementY * speed);
		});
		canvas.addEventListener(
			"wheel",
			(event) => {
				event.preventDefault();
				const { size } = state.maze;
				const distance = state.outside.distance * Math.exp(event.deltaY * 0.001);
				state.outside.distance = Math.min(size * 4, Math.max(1, distance));
			},
			{ passive: false },
		);

		for (const button of document.querySelectorAll("button")) {
			// Sin foco, la barra espaciadora sube en vez de volver a pulsar el botón.
			button.addEventListener("click", () => button.blur());
		}
		for (const button of document.querySelectorAll("[data-view]")) {
			button.addEventListener("click", () => setView(button.dataset.view));
		}
		find("gravity").addEventListener("click", toggleGravity);
		find("long").addEventListener("click", toggleLong);
		find("hint").addEventListener("click", toggleHint);
		find("new").addEventListener("click", () => startRandom(state.maze.size));
		find("again").addEventListener("click", () => startRandom(state.maze.size));
		find("review").addEventListener("click", () => {
			find("win").hidden = true;
			setView("outside");
		});
		find("texture").addEventListener("change", (event) => {
			setTexture(event.target.value);
			event.target.blur();
		});
		find("size").addEventListener("change", (event) => {
			startRandom(Number(event.target.value));
			event.target.blur();
		});
	}

	function startFromAddress() {
		const parameters = new URLSearchParams(location.hash.slice(1));
		const number = Number(parameters.get("size"));
		const size = Number.isInteger(number) && number >= 3 && number <= 12 ? number : 5;
		const seed = parameters.get("seed");
		if (!seed) {
			startRandom(size);
			return;
		}
		// Una dirección con semilla manda sobre lo recordado: tiene que dar ese mismo laberinto.
		state.isLong = parameters.get("long") === "1";
		start(size, seed);
	}

	startFromAddress();
	find("texture").value = state.texture;
	bindInput();
	setView("mesh");
	requestAnimationFrame(onFrame);
	return { getKeyDirections, setTexture, setView, start, state, toggleGravity, toggleLong };
})();
