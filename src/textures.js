// Texturas de pared generadas por código: color, brillo y relieve. Ni DOM ni WebGL.
// Van generadas y no en ficheros porque, desde file://, el navegador no deja subir imágenes a WebGL.
const Textures = (() => {
	const smooth = (from, to, value) => {
		const t = Math.min(1, Math.max(0, (value - from) / (to - from)));
		return t * t * (3 - 2 * t);
	};
	const mix = (a, b, t) => a + (b - a) * t;
	const mixColor = (a, b, t) => [mix(a[0], b[0], t), mix(a[1], b[1], t), mix(a[2], b[2], t)];
	const scaleColor = (color, factor) => [color[0] * factor, color[1] * factor, color[2] * factor];

	// Ruido suave que casa por los bordes: se repite cada `columns` × `rows` nudos.
	// Se llama millones de veces: los arrays intermedios lo hacían tres veces más lento.
	function createNoise(random, columns, rows) {
		const knots = Float32Array.from({ length: columns * rows }, random);
		return (u, v) => {
			const x = u * columns;
			const y = v * rows;
			const x0 = Math.floor(x);
			const y0 = Math.floor(y);
			const fx = x - x0;
			const fy = y - y0;
			const tx = fx * fx * (3 - 2 * fx);
			const ty = fy * fy * (3 - 2 * fy);
			const left = x0 % columns;
			const right = (x0 + 1) % columns;
			const low = (y0 % rows) * columns;
			const high = ((y0 + 1) % rows) * columns;
			const bottom = knots[left + low] + (knots[right + low] - knots[left + low]) * tx;
			const top = knots[left + high] + (knots[right + high] - knots[left + high]) * tx;
			return bottom + (top - bottom) * ty;
		};
	}

	// Suma de ruidos cada vez más finos, entre 0 y 1.
	function createFractalNoise(random, period, octaves) {
		const layers = Array.from({ length: octaves }, (_, i) =>
			createNoise(random, period * 2 ** i, period * 2 ** i),
		);
		const total = 2 - 2 ** (1 - octaves);
		return (u, v) => {
			let sum = 0;
			let weight = 1 / total;
			for (let i = 0; i < octaves; i++) {
				sum += layers[i](u, v) * weight;
				weight /= 2;
			}
			return sum;
		};
	}

	// Cada material da una función (u, v) → { height, color, gloss }, todo entre 0 y 1.
	function createBrick(random) {
		const [columns, rows] = [4, 8];
		const tones = Float32Array.from({ length: columns * rows }, random);
		const grain = createFractalNoise(random, 16, 4);
		const stain = createFractalNoise(random, 3, 4);
		return (u, v) => {
			const wobble = (grain(u, v) - 0.5) * 0.05;
			const row = Math.floor(v * rows);
			// Las filas impares van corridas medio ladrillo.
			const x = u * columns + (row % 2) * 0.5;
			const column = Math.floor(x) % columns;
			const [alongX, alongY] = [x - Math.floor(x), v * rows - row];
			// El ladrillo mide el doble de ancho que de alto: se iguala el grosor de la junta.
			const edge = Math.min(
				Math.min(alongX, 1 - alongX) * 2,
				Math.min(alongY, 1 - alongY),
			);
			const body = smooth(0.06, 0.17, edge + wobble);
			const tone = tones[column + row * columns];
			const brick = mixColor([0.5, 0.2, 0.14], [0.83, 0.42, 0.28], tone);
			const shade = 0.7 + 0.35 * grain(u, v) + 0.25 * (stain(u, v) - 0.5);
			return {
				height: body * (0.75 + 0.15 * tone) + 0.14 * grain(u, v),
				color: scaleColor(mixColor([0.58, 0.55, 0.5], brick, body), shade),
				gloss: 0.04,
			};
		};
	}

	function createStone(random) {
		const count = 5;
		const stones = Array.from({ length: count * count }, () => [random(), random(), random()]);
		const grain = createFractalNoise(random, 12, 5);
		const stain = createFractalNoise(random, 4, 4);
		return (u, v) => {
			const [x, y] = [
				u * count + (stain(u, v) - 0.5) * 0.5,
				v * count + (stain(v, u) - 0.5) * 0.5,
			];
			// Voronoi: la junta está donde empatan las dos piedras más cercanas.
			let nearest = Infinity;
			let second = Infinity;
			let tone = 0;
			for (let j = Math.floor(y) - 1; j <= Math.floor(y) + 1; j++) {
				for (let i = Math.floor(x) - 1; i <= Math.floor(x) + 1; i++) {
					const index = ((i + count) % count) + ((j + count) % count) * count;
					const stone = stones[index];
					const dx = i + 0.15 + 0.7 * stone[0] - x;
					const dy = j + 0.15 + 0.7 * stone[1] - y;
					const distance = Math.sqrt(dx * dx + dy * dy);
					if (distance < nearest) {
						second = nearest;
						nearest = distance;
						tone = stone[2];
					} else if (distance < second) {
						second = distance;
					}
				}
			}
			const gap = second - nearest;
			const body = smooth(0.03, 0.2, gap);
			const stone = mixColor([0.46, 0.47, 0.5], [0.78, 0.74, 0.67], tone);
			const shade = 0.55 + 0.6 * grain(u, v);
			return {
				height: body * 0.55 + 0.2 * smooth(0.1, 0.8, gap) + 0.28 * grain(u, v),
				color: scaleColor(mixColor([0.2, 0.19, 0.17], stone, body), shade),
				gloss: 0.08 * body,
			};
		};
	}

	function createMetal(random) {
		const plates = 2;
		const tones = Float32Array.from({ length: plates * plates }, random);
		// Rayas del cepillado: ruido muy estirado a lo ancho.
		const brushed = createNoise(random, 6, 256);
		const fine = createFractalNoise(random, 24, 4);
		const stain = createFractalNoise(random, 4, 5);
		return (u, v) => {
			const [x, y] = [u * plates, v * plates];
			const [i, j] = [Math.floor(x), Math.floor(y)];
			const [px, py] = [Math.min(x - i, 1 - x + i), Math.min(y - j, 1 - y + j)];
			const plate = smooth(0.012, 0.035, Math.min(px, py));
			const rivetDistance = Math.hypot(px - 0.11, py - 0.11);
			const rivet = Math.sqrt(Math.max(0, 1 - (rivetDistance / 0.04) ** 2));
			// El óxido sale de las juntas y de los remaches.
			const nearEdge = 1 - smooth(0, 0.3, Math.min(px, py));
			const rust = smooth(0.58, 0.72, stain(u, v) + 0.16 * nearEdge);
			const steel = mixColor([0.5, 0.54, 0.6], [0.68, 0.71, 0.75], tones[i + j * plates]);
			const shade = 0.78 + 0.3 * brushed(u, v);
			const surface = mixColor(
				scaleColor(steel, shade),
				scaleColor([0.5, 0.26, 0.12], 0.5 + 0.9 * fine(u, v)),
				rust,
			);
			return {
				height: plate * 0.5 + rivet * 0.35 + rust * 0.12 * fine(u, v) + 0.01 * brushed(u, v),
				color: mixColor([0.1, 0.1, 0.11], surface, plate),
				gloss: 0.75 * plate * (1 - 0.92 * rust),
			};
		};
	}

	// relief: cuánto sobresale lo más alto, en anchos de panel.
	const MATERIALS = {
		brick: { create: createBrick, relief: 0.022 },
		stone: { create: createStone, relief: 0.035 },
		metal: { create: createMetal, relief: 0.018 },
	};

	// Devuelve dos imágenes RGBA de size × size: `color` (alfa = brillo) y `normal` (0-255 = -1..1).
	function generate(name, size, random) {
		const { create, relief } = MATERIALS[name];
		const getSurface = create(random);
		const color = new Uint8Array(size * size * 4);
		const normal = new Uint8Array(size * size * 4);
		const heights = new Float32Array(size * size);
		const toByte = (value) => Math.round(255 * Math.min(1, Math.max(0, value)));
		for (let y = 0; y < size; y++) {
			for (let x = 0; x < size; x++) {
				const index = x + y * size;
				const surface = getSurface((x + 0.5) / size, (y + 0.5) / size);
				heights[index] = surface.height;
				for (let channel = 0; channel < 3; channel++) {
					color[index * 4 + channel] = toByte(surface.color[channel]);
				}
				color[index * 4 + 3] = toByte(surface.gloss);
			}
		}
		const getHeight = (x, y) => heights[((x + size) % size) + ((y + size) % size) * size];
		const scale = (relief * size) / 2;
		for (let y = 0; y < size; y++) {
			for (let x = 0; x < size; x++) {
				const slopeX = (getHeight(x - 1, y) - getHeight(x + 1, y)) * scale;
				const slopeY = (getHeight(x, y - 1) - getHeight(x, y + 1)) * scale;
				const length = Math.sqrt(slopeX * slopeX + slopeY * slopeY + 1);
				const index = (x + y * size) * 4;
				normal[index] = toByte(slopeX / length / 2 + 0.5);
				normal[index + 1] = toByte(slopeY / length / 2 + 0.5);
				normal[index + 2] = toByte(1 / length / 2 + 0.5);
				normal[index + 3] = 255;
			}
		}
		return { size, color, normal };
	}

	return { NAMES: Object.keys(MATERIALS), generate };
})();

if (typeof module !== "undefined") {
	module.exports = Textures;
}
