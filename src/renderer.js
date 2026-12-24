// Dibujo con WebGL2 a pelo: paredes (sólidas o en malla), líneas con grosor y puntos.
const Renderer = (() => {
	const FIELD_OF_VIEW = (75 * Math.PI) / 180;
	const NEAR = 0.02;
	const FAR = 200;

	// Cuánto tapa en la malla cada pared visible lo que tiene detrás: 0 nada, 1 todo.
	const PANEL_OPACITY = 0.4;

	// Modos del sombreador de paredes.
	const XRAY = 0;
	const PANEL = 1;
	const SOLID = 2;
	const DEPTH = 3;

	// Escalones en los que baja la luz en la vista DOOM (DEPTH).
	const DOOM_LIGHTS = 16;

	const WALL_VERTEX = `#version 300 es
		in vec3 position;
		in vec2 uv;
		in float axis;
		uniform mat4 viewProjection;
		uniform vec3 eye;
		uniform float size;
		out vec2 vUv;
		out vec3 vOffset;
		flat out vec3 vColor;
		flat out int vAxis;
		flat out vec2 vShift;
		void main() {
			vUv = uv;
			vOffset = position - eye;
			vAxis = int(axis);
			// Un color por orientación (el suelo y el techo siempre azules), para no perder el norte.
			vec3 base = vAxis == 0 ? vec3(1.0, 0.36, 0.62) : vAxis == 1 ? vec3(0.25, 0.62, 1.0) : vec3(1.0, 0.72, 0.25);
			// Paneles vecinos alternan de tono: si no, una pared larga parece un pasillo y al revés.
			vec3 corner = position - (vAxis == 0 ? vec3(0.0, uv) : vAxis == 1 ? vec3(uv.y, 0.0, uv.x) : vec3(uv, 0.0));
			float parity = mod(floor(corner.x + corner.y + corner.z + 0.5), 2.0);
			vColor = base * (0.65 + 0.35 * corner / size) * (parity > 0.5 ? 1.0 : 0.62);
			// Cada panel empieza la textura en un punto distinto, para que no se note que se repite.
			vec3 cell = floor(corner + 0.5) + 7.0 * axis;
			vShift = fract(sin(vec2(dot(cell, vec3(12.99, 78.23, 37.72)), dot(cell, vec3(39.35, 11.14, 83.16)))) * 43.75);
			gl_Position = viewProjection * vec4(position, 1.0);
		}`;

	const WALL_FRAGMENT = `#version 300 es
		precision highp float;
		in vec2 vUv;
		in vec3 vOffset;
		flat in vec3 vColor;
		flat in int vAxis;
		flat in vec2 vShift;
		uniform int mode;
		uniform bool textured;
		uniform vec3 eye;
		uniform vec3 exitCell;
		uniform float exitLight;
		uniform sampler2D colorMap;
		uniform sampler2D normalMap;
		out vec4 fragment;
		float grid(float divisions) {
			vec2 scaled = vUv * divisions;
			vec2 pixel = max(fwidth(scaled), 1e-5);
			vec2 gap = abs(fract(scaled - 0.5) - 0.5) / pixel;
			float line = 1.0 - clamp(min(gap.x, gap.y) - 0.4, 0.0, 1.0);
			// De lejos o de canto las líneas se juntan: se pasa a su media para que no haga muaré.
			return mix(line, 0.2, smoothstep(0.25, 0.7, max(pixel.x, pixel.y)));
		}
		const vec3 GOLD = vec3(1.0, 0.78, 0.3);
		// ¿Es una cara de la celda de salida? Por dentro o, con algo de margen, también por fuera.
		bool isExit(float slack) {
			vec3 point = vOffset + eye;
			point[vAxis] -= sign(vOffset[vAxis]) * 0.01;
			return all(lessThan(abs(point - exitCell - 0.5), vec3(0.5 + slack)));
		}
		// La salida tiene luz propia: se ve encendida desde lejos, sin que la distancia la apague.
		vec3 lightExit(vec3 color, vec3 lit) {
			return isExit(0.0) ? color * GOLD * exitLight : lit;
		}
		// Pasa a los ejes de la textura (horizontal, vertical, hacia el jugador). En las paredes, la
		// vertical de la textura es la del laberinto: los ladrillos quedan siempre tumbados.
		vec3 toPanel(vec3 v) {
			float side = -sign(vOffset[vAxis]);
			return vAxis == 0 ? vec3(v.zy, v.x * side) : vAxis == 1 ? vec3(v.zx, v.y * side) : vec3(v.xy, v.z * side);
		}
		vec3 getTextured(float range) {
			vec2 st = (vAxis == 0 ? vUv.yx : vUv) + vShift;
			vec4 surface = texture(colorMap, st);
			vec3 relief = normalize(texture(normalMap, st).xyz * 2.0 - 1.0);
			// La luz va algo separada de los ojos: justo en ellos, el relieve no haría sombra.
			vec3 light = normalize(toPanel(vec3(0.1, 0.15, 0.07) - vOffset));
			vec3 halfway = normalize(light + toPanel(-vOffset / max(range, 1e-4)));
			float diffuse = max(dot(relief, light), 0.0);
			float shine = surface.a * pow(max(dot(relief, halfway), 0.0), 40.0);
			// Se tiñe a medias con el color de la orientación, para seguir sabiendo cuál es el suelo.
			vec3 tint = 1.6 * mix(vec3(dot(vColor, vec3(0.42))), vColor, 0.45);
			return surface.rgb * tint * (0.2 + 0.95 * diffuse) + 0.5 * shine;
		}
		// Luz de DOOM: solo depende de la profundidad, no del ángulo, y baja a escalones. Unas
		// orientaciones van más oscuras que otras, para que se lean las esquinas.
		float getDoomLight() {
			float depth = 1.0 / gl_FragCoord.w;
			float light = min(1.25 / (1.0 + 0.03 * depth * depth), 1.0);
			float contrast = vAxis == 0 ? 1.0 : vAxis == 1 ? 0.7 : 0.82;
			return contrast * ceil(light * ${DOOM_LIGHTS.toFixed(1)}) / ${DOOM_LIGHTS.toFixed(1)};
		}
		// Textura al estilo DOOM: el relieve va pintado, con la luz siempre arriba a la izquierda.
		vec3 getPainted(vec3 surface, vec3 normal) {
			vec3 tint = 1.9 * mix(vec3(dot(vColor, vec3(0.42))), vColor, 0.25);
			return surface * tint * (0.85 + dot(normal.xy * 2.0 - 1.0, vec2(-0.6, 0.8)));
		}
		void main() {
			float range = length(vOffset);
			if (mode == ${XRAY}) {
				float strength = 0.6 * grid(4.0) + 1.3 * grid(1.0);
				vec3 color = isExit(0.02) ? GOLD * exp(-0.12 * range) : vColor * exp(-0.4 * range);
				fragment = vec4(color * strength, 1.0);
				return;
			}
			float facing = abs(vOffset[vAxis]) / max(range, 1e-4);
			float headlamp = (0.3 + 0.7 * facing) / (1.0 + 0.12 * range * range);
			vec2 margin = min(vUv, 1.0 - vUv);
			// Marco oscuro en el borde de cada panel, como una viga: separa una celda de la siguiente.
			float beam = smoothstep(0.02, 0.05, min(margin.x, margin.y));
			if (mode == ${DEPTH}) {
				// La luz llega el doble de lejos que en las otras vistas: se ve cerrarse el pasillo.
				vec3 color = vColor * (0.9 - 0.35 * grid(4.0));
				if (textured) {
					vec2 st = (vAxis == 0 ? vUv.yx : vUv) + vShift;
					color = getPainted(texture(colorMap, st).rgb, texture(normalMap, st).xyz);
				}
				fragment = vec4(lightExit(color, color * getDoomLight()) * (0.15 + 0.85 * beam), 1.0);
				return;
			}
			if (mode == ${SOLID}) {
				vec3 color = textured ? getTextured(range) : vColor * (0.8 - 0.3 * grid(4.0));
				float fall = textured ? 1.0 / (1.0 + 0.12 * range * range) : headlamp;
				fragment = vec4(lightExit(color, color * fall) * (0.15 + 0.85 * beam), 1.0);
				return;
			}
			// Color premultiplicado: el relleno baja con la opacidad, pero la rejilla no.
			const float opacity = ${PANEL_OPACITY.toFixed(2)};
			vec3 color = lightExit(vec3(0.8), vColor * headlamp);
			fragment = vec4(color * (0.35 * opacity + 0.7 * grid(4.0)) * (0.2 + 0.8 * beam), opacity);
		}`;

	const LINE_VERTEX = `#version 300 es
		in vec2 corner;
		in vec3 from;
		in vec3 to;
		in vec4 color;
		uniform mat4 viewProjection;
		uniform vec2 viewport;
		uniform float width;
		uniform float focus;
		uniform float fade;
		out vec4 vColor;
		void main() {
			vec4 a = viewProjection * vec4(from, 1.0);
			vec4 b = viewProjection * vec4(to, 1.0);
			const float near = ${NEAR * 1.5};
			if (a.w < near && b.w < near) {
				gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
				return;
			}
			if (a.w < near) a = mix(b, a, (b.w - near) / (b.w - a.w));
			else if (b.w < near) b = mix(a, b, (a.w - near) / (a.w - b.w));
			vec2 direction = (b.xy / b.w - a.xy / a.w) * viewport;
			direction = length(direction) > 1e-4 ? normalize(direction) : vec2(1.0, 0.0);
			vec4 point = corner.x < 0.5 ? a : b;
			float halfWidth = max(0.5, 0.5 * width * color.a * clamp(focus / point.w, 0.4, 2.5));
			vec2 offset = vec2(-direction.y, direction.x) * corner.y + direction * (corner.x * 2.0 - 1.0);
			point.xy += offset * halfWidth * 2.0 / viewport * point.w;
			vColor = vec4(color.rgb * clamp(exp(-fade * (point.w - focus)), 0.08, 1.3), 1.0);
			gl_Position = point;
		}`;

	const POINT_VERTEX = `#version 300 es
		in vec3 position;
		in vec4 color;
		uniform mat4 viewProjection;
		uniform vec2 viewport;
		uniform float focus;
		uniform float fade;
		out vec4 vColor;
		void main() {
			gl_Position = viewProjection * vec4(position, 1.0);
			gl_PointSize = max(2.0, color.a * viewport.y / max(gl_Position.w, 0.01));
			vColor = vec4(color.rgb * clamp(exp(-fade * (gl_Position.w - focus)), 0.08, 1.3), 1.0);
		}`;

	const COLOR_FRAGMENT = `#version 300 es
		precision highp float;
		in vec4 vColor;
		uniform bool round;
		out vec4 fragment;
		void main() {
			if (round && length(gl_PointCoord - 0.5) > 0.5) discard;
			fragment = vColor;
		}`;

	function createProgram(gl, vertexSource, fragmentSource) {
		const program = gl.createProgram();
		for (const [type, source] of [
			[gl.VERTEX_SHADER, vertexSource],
			[gl.FRAGMENT_SHADER, fragmentSource],
		]) {
			const shader = gl.createShader(type);
			gl.shaderSource(shader, source);
			gl.compileShader(shader);
			if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) {
				throw new Error(gl.getShaderInfoLog(shader));
			}
			gl.attachShader(program, shader);
		}
		gl.linkProgram(program);
		if (!gl.getProgramParameter(program, gl.LINK_STATUS)) {
			throw new Error(gl.getProgramInfoLog(program));
		}
		return program;
	}

	// Ejes de la cámara. Con guiñada y cabeceo 0 mira hacia -z.
	function getBasis({ yaw, pitch }) {
		const [sinYaw, cosYaw, sinPitch, cosPitch] = [
			Math.sin(yaw),
			Math.cos(yaw),
			Math.sin(pitch),
			Math.cos(pitch),
		];
		return {
			forward: [sinYaw * cosPitch, sinPitch, -cosYaw * cosPitch],
			right: [cosYaw, 0, sinYaw],
			up: [-sinYaw * sinPitch, cosPitch, cosYaw * sinPitch],
		};
	}

	function getViewProjection(camera, aspect) {
		const { forward, right, up } = getBasis(camera);
		const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		const scale = 1 / Math.tan(FIELD_OF_VIEW / 2);
		const depth = (FAR + NEAR) / (FAR - NEAR);
		const depthOffset = (-2 * FAR * NEAR) / (FAR - NEAR);
		const matrix = new Float32Array(16);
		for (let column = 0; column < 4; column++) {
			const pick = (axis) => (column < 3 ? axis[column] : -dot(axis, camera.eye));
			matrix[column * 4] = (pick(right) * scale) / aspect;
			matrix[column * 4 + 1] = pick(up) * scale;
			matrix[column * 4 + 2] = pick(forward) * depth + (column === 3 ? depthOffset : 0);
			matrix[column * 4 + 3] = pick(forward);
		}
		return matrix;
	}

	function create(canvas) {
		const gl = canvas.getContext("webgl2", { antialias: true });
		if (!gl) {
			throw new Error("This browser does not support WebGL2.");
		}
		const wallProgram = createProgram(gl, WALL_VERTEX, WALL_FRAGMENT);
		const lineProgram = createProgram(gl, LINE_VERTEX, COLOR_FRAGMENT);
		const pointProgram = createProgram(gl, POINT_VERTEX, COLOR_FRAGMENT);

		// attributes: [nombre, componentes]; un búfer intercalado de floats por malla.
		function createMesh(program, attributes, divisor = 0) {
			const array = gl.createVertexArray();
			const buffer = gl.createBuffer();
			const stride = attributes.reduce((sum, [, count]) => sum + count, 0);
			gl.bindVertexArray(array);
			gl.bindBuffer(gl.ARRAY_BUFFER, buffer);
			let offset = 0;
			for (const [name, count] of attributes) {
				const location = gl.getAttribLocation(program, name);
				gl.enableVertexAttribArray(location);
				gl.vertexAttribPointer(location, count, gl.FLOAT, false, stride * 4, offset * 4);
				gl.vertexAttribDivisor(location, divisor);
				offset += count;
			}
			return {
				array,
				count: 0,
				setData(data) {
					gl.bindBuffer(gl.ARRAY_BUFFER, buffer);
					gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(data), gl.DYNAMIC_DRAW);
					this.count = data.length / stride;
				},
			};
		}

		const wallMesh = createMesh(wallProgram, [
			["position", 3],
			["uv", 2],
			["axis", 1],
		]);
		const lineMesh = createMesh(
			lineProgram,
			[
				["from", 3],
				["to", 3],
				["color", 4],
			],
			1,
		);
		gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
		gl.bufferData(
			gl.ARRAY_BUFFER,
			new Float32Array([0, -1, 0, 1, 1, -1, 1, 1]),
			gl.STATIC_DRAW,
		);
		const cornerLocation = gl.getAttribLocation(lineProgram, "corner");
		gl.enableVertexAttribArray(cornerLocation);
		gl.vertexAttribPointer(cornerLocation, 2, gl.FLOAT, false, 0, 0);
		const pointMesh = createMesh(pointProgram, [
			["position", 3],
			["color", 4],
		]);

		// walls: [{ axis, corner, from?, to? }]; `from` y `to` recortan el panel, de 0 a 1.
		function setWalls(walls) {
			const data = [];
			for (const { axis, corner, from = [0, 0], to = [1, 1] } of walls) {
				for (const [u, v] of [
					[from[0], from[1]],
					[to[0], from[1]],
					[to[0], to[1]],
					[from[0], from[1]],
					[to[0], to[1]],
					[from[0], to[1]],
				]) {
					const position = [...corner];
					position[(axis + 1) % 3] += u;
					position[(axis + 2) % 3] += v;
					data.push(...position, u, v, axis);
				}
			}
			wallMesh.setData(data);
		}

		const anisotropy = gl.getExtension("EXT_texture_filter_anisotropic");
		const [colorMap, normalMap] = [createTexture(0), createTexture(1)];
		let textured = false;

		function createTexture(unit) {
			const texture = gl.createTexture();
			gl.activeTexture(gl.TEXTURE0 + unit);
			gl.bindTexture(gl.TEXTURE_2D, texture);
			gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR);
			if (anisotropy) {
				gl.texParameterf(gl.TEXTURE_2D, anisotropy.TEXTURE_MAX_ANISOTROPY_EXT, 8);
			}
			setPixels(texture, unit, 1, new Uint8Array([128, 128, 255, 255]));
			return texture;
		}

		function setPixels(texture, unit, size, pixels) {
			gl.activeTexture(gl.TEXTURE0 + unit);
			gl.bindTexture(gl.TEXTURE_2D, texture);
			gl.texImage2D(
				gl.TEXTURE_2D,
				0,
				gl.RGBA,
				size,
				size,
				0,
				gl.RGBA,
				gl.UNSIGNED_BYTE,
				pixels,
			);
			gl.generateMipmap(gl.TEXTURE_2D);
		}

		// Lo que devuelve Textures.generate, o null para paredes lisas. No se ve en malla.
		function setTexture(image) {
			textured = image !== null;
			if (image) {
				setPixels(colorMap, 0, image.size, image.color);
				setPixels(normalMap, 1, image.size, image.normal);
			}
		}

		function resize() {
			const ratio = window.devicePixelRatio || 1;
			const width = Math.max(1, Math.round(canvas.clientWidth * ratio));
			const height = Math.max(1, Math.round(canvas.clientHeight * ratio));
			if (canvas.width !== width || canvas.height !== height) {
				canvas.width = width;
				canvas.height = height;
			}
		}

		function drawWalls(scene, viewProjection, mode) {
			const getUniform = (name) => gl.getUniformLocation(wallProgram, name);
			gl.useProgram(wallProgram);
			gl.uniformMatrix4fv(getUniform("viewProjection"), false, viewProjection);
			gl.uniform3fv(getUniform("eye"), scene.camera.eye);
			gl.uniform1f(getUniform("size"), scene.size);
			gl.uniform1i(getUniform("mode"), mode);
			gl.uniform3fv(getUniform("exitCell"), scene.exitCell);
			gl.uniform1f(getUniform("exitLight"), scene.exitLight);
			gl.uniform1i(getUniform("textured"), textured ? 1 : 0);
			gl.uniform1i(getUniform("colorMap"), 0);
			gl.uniform1i(getUniform("normalMap"), 1);
			gl.bindVertexArray(wallMesh.array);
			gl.drawArrays(gl.TRIANGLES, 0, wallMesh.count);
		}

		function drawGuides(scene, viewProjection) {
			for (const [program, mesh] of [
				[lineProgram, lineMesh],
				[pointProgram, pointMesh],
			]) {
				const getUniform = (name) => gl.getUniformLocation(program, name);
				gl.useProgram(program);
				gl.uniformMatrix4fv(getUniform("viewProjection"), false, viewProjection);
				gl.uniform2f(getUniform("viewport"), canvas.width, canvas.height);
				gl.uniform1f(getUniform("focus"), scene.focus);
				gl.uniform1f(getUniform("fade"), scene.fade);
				gl.uniform1i(getUniform("round"), mesh === pointMesh ? 1 : 0);
				gl.bindVertexArray(mesh.array);
				if (mesh === lineMesh) {
					gl.uniform1f(getUniform("width"), window.devicePixelRatio || 1);
					gl.drawArraysInstanced(gl.TRIANGLE_STRIP, 0, 4, mesh.count);
				} else {
					gl.drawArrays(gl.POINTS, 0, mesh.count);
				}
			}
		}

		// scene: { camera, size, exitCell, exitLight, walls: "mesh" | "solid" | "depth" | null, lines, points, focus, fade }
		// lines:  [desde(3), hasta(3), rgb(3), grosor relativo] · points: [posición(3), rgb(3), tamaño]
		function draw(scene) {
			resize();
			const viewProjection = getViewProjection(scene.camera, canvas.width / canvas.height);
			gl.viewport(0, 0, canvas.width, canvas.height);
			gl.clearColor(0.02, 0.025, 0.045, 1);
			gl.depthMask(true);
			gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
			lineMesh.setData(scene.lines);
			pointMesh.setData(scene.points);

			if (scene.walls === "mesh") {
				// Primero todo el laberinto en rejilla, sin profundidad; encima, medio opacas, solo las
				// paredes que se ven de verdad. Así un hueco se distingue de una pared.
				gl.disable(gl.DEPTH_TEST);
				gl.enable(gl.BLEND);
				gl.blendFunc(gl.ONE, gl.ONE);
				drawWalls(scene, viewProjection, XRAY);
				gl.disable(gl.BLEND);
				drawGuides(scene, viewProjection);
				gl.enable(gl.DEPTH_TEST);
				gl.colorMask(false, false, false, false);
				drawWalls(scene, viewProjection, PANEL);
				gl.colorMask(true, true, true, true);
				gl.enable(gl.BLEND);
				gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA);
				gl.depthFunc(gl.LEQUAL);
				drawWalls(scene, viewProjection, PANEL);
				gl.depthFunc(gl.LESS);
			}
			gl.disable(gl.BLEND);
			gl.enable(gl.DEPTH_TEST);
			const opaqueMode = { solid: SOLID, depth: DEPTH }[scene.walls];
			if (opaqueMode !== undefined) {
				drawWalls(scene, viewProjection, opaqueMode);
			}
			drawGuides(scene, viewProjection);
			return viewProjection;
		}

		return { draw, setTexture, setWalls };
	}

	return { create, getBasis };
})();
