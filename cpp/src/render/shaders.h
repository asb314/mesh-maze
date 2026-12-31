#pragma once

// Los sombreadores: programas que se ejecutan en la tarjeta gráfica. Están en GLSL, un lenguaje
// parecido a C con vectores (vec2, vec3, vec4) y matrices (mat4). base/gl.h explica qué hace cada tipo.
namespace meshmaze::shaders {

// En los de 3D, multiplicar un punto por `viewProjection` lo lleva del laberinto a la pantalla: esa
// matriz lleva dentro la posición de la cámara y la perspectiva (lo lejano, más pequeño).

// Deshace packLight (light.h): la luz que hay siempre y, según cómo estén las lámparas que fallan, la que dan ellas. Va delante de
// los sombreadores de vértices de paredes y objetos.
inline constexpr const char* kUnpackLight = R"(
uniform float power; // de 0, apagadas, a 1

float unpackLight(float light) {
	float flickering = floor(light / 8.0);
	return light - 8.0 * flickering + flickering / 64.0 * power;
}
)";

// Las luces y la niebla, iguales para paredes y objetos: si no, los objetos parecerían pegados encima. Va delante de todos
// los sombreadores de fragmentos en 3D. `range` es la distancia del ojo al punto, menos en guardLight.
inline constexpr const char* kLights = R"(
uniform int mode;           // cómo se dibuja: los de WallMode, en renderer.cpp
uniform vec3 eye;
uniform vec4 flashlightAim; // hacia dónde alumbra la linterna del jugador, y con qué fuerza (0, apagada)
uniform float flash;        // el fogonazo de un disparo, de 0 a 1
uniform float nightVision;  // con la visión nocturna, la luz que hay como poco en todas partes
uniform float scope;        // por la mira del rifle, de 0 a 1: lo lejano se apaga menos. Si no, de tan lejos no se vería nada
uniform float time;         // segundos
uniform vec3 fogSize;       // las medidas del laberinto; con 0, no hay niebla
uniform sampler3D fog;      // en cada celda, lo espesa que es, la luz que hay y si está llena de agua
uniform bool isFogPlain;    // con la niebla sencilla (getPlainFog)
uniform vec4 mirrorPlane;   // en un reflejo, el plano de su espejo (Scene::mirrorPlane); si no, ceros
uniform vec4 guards[9];     // vigilantes y lo que vuela: posición y fuerza de su luz; negativa, azul, y con 0 no hay (ver kMaxRedLights)
uniform int guardCount;      // las que hay de verdad
uniform vec4 looseLamps[8]; // las lámparas flojas de cerca: el centro de su celda y con qué fuerza alumbran, de 0 a 1 (ver kMaxLooseLamps)
uniform int looseWays[8];   // y los lados por los que sale su luz, un bit cada uno, en el orden de Direction, en maze.h
uniform int looseCount;
uniform vec4 beams[4];      // las linternas de los vigilantes y de las demás personas: de dónde sale la luz y con qué fuerza (Scene::Beam)
uniform vec4 beamAims[4];   // hacia dónde
uniform vec4 beamLows[4];   // y la caja a la que llega: así no atraviesa las paredes
uniform vec4 beamHighs[4];
uniform int beamCount;

const int XRAY = 0;
const int PANEL = 1;
const int SOLID = 2;
const int DOOM = 3;
const vec3 GUARD_COLOR = vec3(1.0, 0.13, 0.08);
const vec3 PLASMA_COLOR = vec3(0.2, 0.4, 1.0);
const vec3 LAMP_COLOR = vec3(1.0, 0.8, 0.48);
// De dónde sale la luz del jugador, contado desde el ojo. Justo en él, el relieve no haría sombra.
const vec3 LAMP_OFFSET = vec3(0.1, 0.15, 0.07);

// Un foco de borde suave que llega lejos. `aim`: hacia dónde alumbra y con qué fuerza.
float spotlight(vec3 way, vec4 aim) {
	float range = max(length(way), 1e-4);
	return aim.w * smoothstep(0.8, 0.96, dot(way / range, aim.xyz)) / (1.0 + 0.05 * range * range);
}

// Cuánto alumbran las linternas un punto, dado lo que lo separa del ojo: la del jugador y las de los vigilantes.
float flashlightAt(vec3 offset) {
	float light = spotlight(offset, flashlightAim);
	vec3 point = eye + 0.998 * offset; // algo antes de la pared: así se sabe de qué lado se mira
	for (int i = 0; i < beamCount; ++i) {
		bool isInside = all(greaterThanEqual(point, beamLows[i].xyz)) && all(lessThanEqual(point, beamHighs[i].xyz));
		light += isInside ? spotlight(point - beams[i].xyz, vec4(beamAims[i].xyz, beams[i].w)) : 0.0;
	}
	return light;
}

// Cuánto alumbran ahora las lámparas flojas en un punto, de 0 a 1: se nota en toda su celda y, por donde sale su luz, cada vez menos.
// Lejos de ellas, 1.
float looseLight(vec3 offset) {
	float light = 1.0;
	vec3 point = eye + 0.998 * offset; // algo antes de la pared: así se sabe de qué celda es
	for (int i = 0; i < looseCount; ++i) {
		vec3 way = point - looseLamps[i].xyz;
		vec3 away = abs(way);
		float far = max(away.x, max(away.y, away.z));
		float share = 1.0;
		if (far > 0.5) {
			int axis = away.x == far ? 0 : away.y == far ? 1 : 2;
			bool isBeside = far < 1.5 && max(away[(axis + 1) % 3], away[(axis + 2) % 3]) <= 0.5;
			bool isOpen = (looseWays[i] >> (2 * axis + (way[axis] > 0.0 ? 0 : 1)) & 1) == 1;
			share = isBeside && isOpen ? 1.5 - far : 0.0;
		}
		light *= 1.0 - share * (1.0 - looseLamps[i].w);
	}
	return light;
}

// La luz de la celda. A oscuras queda un poco justo al lado, para no perderse del todo. Un disparo la sube de golpe.
float roomLight(float light, vec3 offset) {
	float range = length(offset);
	return max(max(light * mix(0.25, 1.0, looseLight(offset)), nightVision), 0.3 * exp(-1.2 * range)) + 0.6 * flash;
}

// Las dos juntas: la de la celda se apaga con la distancia; la de la linterna ya viene apagada.
float fadeLight(float room, float flashlight, float range) {
	range *= 1.0 - 0.8 * scope;
	return room / (1.0 + 0.12 * range * range) + flashlight;
}

// Lo mismo, como en DOOM: solo depende de la profundidad, no del ángulo, y baja en 16 escalones. La linterna, que no
// es de DOOM, va suave.
float fadeDoomLight(float room, float flashlight) {
	float depth = (1.0 - 0.8 * scope) / gl_FragCoord.w;
	float light = room * min(1.25 / (1.0 + 0.03 * depth * depth), 1.0);
	return min(ceil(light * 16.0) / 16.0 + flashlight, 1.0);
}

// La luz de un vigilante a `range` celdas de él. Llega poco más allá de la suya.
float guardLight(vec4 guard, float range) {
	float reach = max(1.0 - range / 1.7, 0.0);
	return abs(guard.w) * reach * reach;
}

// Y con su color.
vec3 guardGlow(vec4 guard, float range) {
	return (guard.w < 0.0 ? PLASMA_COLOR : GUARD_COLOR) * guardLight(guard, range);
}

const vec3 FOG_COLOR = vec3(0.4, 0.44, 0.5);
const float FOG_THICKNESS = 1.5; // con la que queda detrás de una celda, menos de la cuarta parte

// El gas tóxico, por colores: verde, amarillo y violeta. Tiene algo de luz propia, para que se vea también a oscuras.
const vec3 GAS_COLORS[3] = vec3[](vec3(0.22, 0.52, 0.06), vec3(0.62, 0.48, 0.03), vec3(0.4, 0.13, 0.62));
const float GAS_THICKNESS = 1.25;

// Al aire libre no alumbra la celda, sino el sol, o la luna. Lo mismo vale para el paisaje (kLandscape).
uniform int sky; // los valores de Sky, en window.h
const int SUNSET = 1;
const int NIGHT = 2;
const float OUTDOORS = 2.5; // una luz mayor es kDaylight, en light.h

uniform int land; // los valores de Land, en level.h
const int COAST = 1;
const int FARM = 2;
const int JUNGLE = 3;
const int SNOW = 4;
const int SPACE = 5; // el campo es la Luna; sin campo, se está en órbita
const vec3 SNOW_COLOR = vec3(0.86, 0.91, 1.0);
const vec3 SNOW_LIMIT = vec3(0.83, 0.85, 0.88); // con más, tanta nieve al sol resplandecería

vec3 getSunWay() { // al sureste: se ve desde dos lados
	return normalize(sky == SUNSET ? vec3(0.78, 0.13, 0.6) : vec3(0.72, 0.36, 0.55));
}

vec3 getSunColor() {
	return land == SPACE ? vec3(1.0, 0.98, 0.94) : sky == NIGHT ? vec3(0.85, 0.9, 1.0) : sky == SUNSET ? vec3(1.0, 0.62, 0.3) : vec3(1.0, 0.96, 0.85);
}

vec3 getHorizon() {
	return land == SPACE ? vec3(0.004, 0.006, 0.014) : sky == NIGHT ? vec3(0.07, 0.11, 0.2) : sky == SUNSET ? vec3(1.0, 0.55, 0.28) : vec3(0.72, 0.87, 0.98);
}

// La luz que recibe algo al aire libre: la del cielo, más cuanto más mira hacia arriba, y la del sol, si le da. `toSun` y `toSky` son
// los cosenos entre hacia dónde mira y esos dos sitios.
vec3 getDaylight(float toSun, float toSky) {
	if (land == SPACE) { // sin aire, las sombras son más oscuras: solo las aclara la Tierra, con su luz azul
		return vec3(0.2, 0.24, 0.32) * (0.95 + 0.1 * toSky) + vec3(0.76, 0.74, 0.69) * (sky == NIGHT ? 0.16 : 1.0) * max(toSun, 0.0);
	}
	vec3 air = sky == NIGHT ? vec3(0.1, 0.13, 0.2) : sky == SUNSET ? vec3(0.5, 0.36, 0.34) : vec3(0.56, 0.64, 0.76);
	vec3 beam = getSunColor() * (sky == NIGHT ? 0.3 : sky == SUNSET ? 1.1 : 0.95);
	return air * (0.82 + 0.28 * toSky) + beam * max(toSun, 0.0);
}

// Lo lejano se va perdiendo en el aire.
vec3 addHaze(vec3 color, float range) {
	return land == SPACE ? color : mix(getHorizon(), color, exp(-0.01 * range));
}

const vec3 WATER_COLOR = vec3(0.04, 0.27, 0.36);
const vec3 TOXIC_COLOR = vec3(0.13, 0.5, 0.03); // la tóxica, que además tiene luz propia
const float WATER_THICKNESS = 0.4; // a tres celdas ya se ve mal

vec3 waterTint; // cómo tiñe el agua lo que está dentro: lo deja puesto getFog

// La red de luz que hace el agua, de 0 a 1, y que no para quieta.
float getRipple(vec2 place) {
	vec2 at = 6.0 * place + 0.8 * vec2(sin(4.1 * place.y + 0.9 * time), sin(4.7 * place.x - 0.8 * time));
	float net = abs(sin(at.x + 0.5 * time) + sin(1.1 * at.y - 0.4 * time));
	return pow(max(0.0, 1.0 - net), 3.0);
}

// Lo que hay en el aire de una celda: los cuatro números de `fog`. Fuera del laberinto, nada.
vec4 getAir(vec3 cell) {
	return textureLod(fog, (cell + 0.5) / fogSize, 0.0);
}

// La niebla sencilla, de Opciones, Gráficos: tapa lo mismo que la otra (getFog), pero es lisa, y tarda mucho menos. No sirve si hay agua.
vec4 getPlainFog(vec3 offset) {
	float range = length(offset);
	vec3 way = offset / max(range, 1e-4);
	vec3 side = vec3(way.x < 0.0 ? -1.0 : 1.0, way.y < 0.0 ? -1.0 : 1.0, way.z < 0.0 ? -1.0 : 1.0);
	vec3 stride = 1.0 / max(abs(way), 1e-5);
	vec3 cell = floor(eye);
	vec3 next = (0.5 * side + 0.5 + side * (cell - eye)) * stride;
	// En un reflejo se empieza a contar en el espejo: lo de antes ya lo pone él.
	float start = mirrorPlane == vec4(0.0) ? 0.0 : max(0.0, -dot(mirrorPlane, vec4(eye, 1.0)) / max(dot(mirrorPlane.xyz, way), 1e-4));
	float beam = 0.7 * flashlightAim.w * smoothstep(0.8, 0.96, dot(way, flashlightAim.xyz)); // como en flashlightAt
	vec3 color = vec3(0.0);
	float depth = 0.0; // toda la niebla que ha atravesado ya
	float from = 0.0;
	for (int i = 0; i < 40 && from < range && depth < 4.6; ++i) {
		float to = min(min(next.x, min(next.y, next.z)), range);
		vec4 air = getAir(cell);
		if (air.x > 0.0) {
			float middle = 0.5 * (from + to);
			float lit = max(air.y, nightVision) + 0.6 * flash + beam / (1.0 + 0.05 * middle * middle);
			vec3 light = FOG_COLOR * lit;
			float thick = FOG_THICKNESS;
			if (air.w > 0.0) {
				light = GAS_COLORS[int(3.0 * air.w + 0.5) - 1] * max(lit, 0.4);
				thick = GAS_THICKNESS;
			}
			for (int j = 0; j < guardCount; ++j) {
				light += 0.5 * guardGlow(guards[j], length(guards[j].xyz - eye - middle * way));
			}
			float before = exp(-depth);
			depth += thick * air.x * max(to - max(from, start), 0.0);
			color += (before - exp(-depth)) * light;
		}
		vec3 isNext = vec3(lessThanEqual(next, min(next.yzx, next.zxy)));
		next += isNext * stride;
		cell += isNext * side;
		from = to;
	}
	return vec4(color * (mode == PANEL ? 0.55 : 1.0), exp(-depth));
}

// La niebla, el gas y el agua que hay entre el ojo y un punto: su color y, en `a`, qué parte de lo de detrás deja ver. Va de celda en
// celda, y en cada una suma el trozo que atraviesa.
vec4 getFog(vec3 offset) {
	vec4 total = vec4(0.0, 0.0, 0.0, 1.0);
	waterTint = vec3(1.0);
	if (fogSize.x == 0.0) {
		return total;
	}
	if (isFogPlain) {
		return getPlainFog(offset);
	}
	float range = length(offset);
	vec3 way = offset / max(range, 1e-4);
	vec3 side = vec3(way.x < 0.0 ? -1.0 : 1.0, way.y < 0.0 ? -1.0 : 1.0, way.z < 0.0 ? -1.0 : 1.0);
	vec3 stride = 1.0 / max(abs(way), 1e-5);
	vec3 cell = floor(eye);
	vec3 next = (0.5 * side + 0.5 + side * (cell - eye)) * stride; // a qué distancia cambia de celda en cada eje
	float from = 0.0;
	bool wasWet = false;
	bool wasToxic = false;
	vec3 face = vec3(0.0); // por qué cara ha entrado en la celda
	for (int i = 0; i < 40 && from < range && total.a > 0.01; ++i) {
		float to = min(min(next.x, min(next.y, next.z)), range);
		vec4 air = getAir(cell);
		bool isWet = air.z > 0.0;
		bool isToxic = isWet && air.z < 0.75;
		int gas = isWet ? 0 : int(3.0 * air.w + 0.5);
		vec3 place = 0.5 * (from + to) * way;
		vec3 point = eye + place;
		// En un reflejo, lo que hay entre el ojo y el espejo ya lo pone el propio espejo.
		if ((air.x > 0.0 || isWet || wasWet) && dot(mirrorPlane, vec4(point, 1.0)) >= 0.0) {
			float lit = max(air.y, max(nightVision, isToxic ? 0.75 : gas > 0 ? 0.4 : 0.0)) + 0.6 * flash + 0.7 * flashlightAt(place);
			// La superficie brilla a ondas, y más cuanto más de refilón se mira. El margen es para que no salga encima de una pared. Y donde se
			// acaba el laberinto no la hay: el mar sigue.
			bool isInside = all(greaterThanEqual(cell, vec3(0.0))) && all(lessThan(cell, fogSize));
			if (i > 0 && isWet != wasWet && isInside && from < range - 0.004) {
				vec3 at = eye + from * way;
				float slant = 1.0 - abs(dot(way, face));
				float share = 0.14 + 0.6 * slant * slant * slant;
				float ripple = getRipple(face.y > 0.5 ? at.xz : face.x > 0.5 ? at.zy : at.xy);
				bool isGreen = isToxic || wasToxic; // al salir, la celda en la que está ya es otra
				total.rgb += total.a * (isGreen ? max(lit, 0.75) : lit) * (share * (isGreen ? vec3(0.3, 0.6, 0.1) : vec3(0.22, 0.48, 0.58)) + 0.3 * ripple * (isGreen ? vec3(0.7, 1.0, 0.3) : vec3(0.55, 0.9, 1.0)));
				total.a *= 1.0 - share;
			}
			// La niebla se mueve despacio, a jirones.
			float wisp = sin(2.6 * point.x + 0.5 * time + 1.7 * sin(2.1 * point.z)) * sin(2.9 * point.z - 0.35 * time) + sin(4.0 * point.y + 1.3 * point.x + 0.3 * time);
			float thick = air.x * (gas > 0 ? GAS_THICKNESS * (1.0 + 0.4 * wisp) : FOG_THICKNESS * (1.0 + 0.22 * wisp));
			float pass = exp(-(isWet ? WATER_THICKNESS : thick) * (to - from));
			vec3 light = (isToxic ? TOXIC_COLOR : isWet ? WATER_COLOR : gas > 0 ? GAS_COLORS[gas - 1] : FOG_COLOR) * lit;
			for (int j = 0; j < guardCount; ++j) {
				light += 0.5 * guardGlow(guards[j], length(guards[j].xyz - point));
			}
			total.rgb += total.a * (1.0 - pass) * light;
			total.a *= pass;
		}
		vec3 isNext = vec3(lessThanEqual(next, min(next.yzx, next.zxy)));
		next += isNext * stride;
		cell += isNext * side;
		from = to;
		wasWet = isWet;
		wasToxic = isToxic;
		face = isNext;
	}
	if (wasWet) {
		vec3 end = eye + offset;
		waterTint = (wasToxic ? vec3(0.62, 1.0, 0.35) : vec3(0.62, 0.94, 1.0)) * (0.85 + 0.7 * getRipple(end.xz + 0.55 * end.y));
	}
	total.rgb *= mode == PANEL ? 0.55 : 1.0; // en la malla todo es más oscuro
	return total;
}

// El haz de esas linternas en el aire, por el polvo que alumbra: lo que se ve de él entre el ojo y un punto. Se suma a pasos, desde que la
// mirada entra en las celdas a las que llega la luz hasta que sale, y cada píxel empieza un poco antes o después: así no salen rayas.
vec3 getBeams(vec3 offset) {
	const int STEPS = 14;
	float range = length(offset);
	vec3 way = offset / max(range, 1e-4);
	way = mix(way, vec3(1e-5), lessThan(abs(way), vec3(1e-5)));
	// En un reflejo se empieza a contar en el espejo: lo de antes ya lo pone él.
	float start = mirrorPlane == vec4(0.0) ? 0.0 : max(0.0, -dot(mirrorPlane, vec4(eye, 1.0)) / max(dot(mirrorPlane.xyz, way), 1e-4));
	float shift = fract(52.98 * fract(dot(gl_FragCoord.xy, vec2(0.0671, 0.00584))));
	float haze = 0.0;
	for (int i = 0; i < beamCount; ++i) {
		vec3 one = (beamLows[i].xyz - eye) / way;
		vec3 other = (beamHighs[i].xyz - eye) / way;
		vec3 first = min(one, other);
		vec3 last = max(one, other);
		float from = max(start, max(first.x, max(first.y, first.z)));
		float stride = (min(range, min(last.x, min(last.y, last.z))) - from) / float(STEPS);
		for (int j = 0; j < STEPS && stride > 0.0; ++j) {
			vec3 ray = eye + (from + (float(j) + shift) * stride) * way - beams[i].xyz;
			haze += stride * spotlight(ray, vec4(beamAims[i].xyz, beams[i].w)) / (0.25 + dot(ray, ray));
		}
	}
	return 0.22 * haze * vec3(1.0, 0.95, 0.82);
}

// Pone la niebla delante de un color ya multiplicado por su opacidad. `isAlone` es para lo que tiene detrás algo que ya la
// lleva puesta, como las figuras; si no, tapa también lo que se vea a través.
vec4 addFog(vec4 color, vec3 offset, bool isAlone) {
	vec4 mist = getFog(offset);
	mist.rgb += beamCount > 0 && mode != XRAY ? getBeams(offset) : vec3(0.0);
	return vec4(color.rgb * waterTint * mist.a + mist.rgb * (isAlone ? color.a : 1.0), isAlone ? color.a : 1.0 - (1.0 - color.a) * mist.a);
}
)";

// ---------------------------------------------------------------------------------------------
// Paredes
// ---------------------------------------------------------------------------------------------

inline constexpr const char* kWallVertex = R"(
in vec3 position;
in vec2 uv;      // punto del panel, de 0 a 1
in float axis;   // eje al que mira el panel: 0 = x, 1 = y (suelos y techos), 2 = z; en una rampa, 3 más la dirección en la que sube
in vec2 layers;  // dibujo de cada cara (la de menor coordenada y la otra), o -1 si es lisa; al aire libre, 100 más
in float detail; // qué lleva encima: los valores de Detail, en decor.h
in vec2 joins;   // por qué lados sigue igual cada cara (PanelLook, en decor.h)
in vec2 glows;   // lo que brilla en cada cara: los valores de Glow, en prop.h
in vec4 lightLow;  // luz en las esquinas de cada cara (ver PanelLight, en light.h), con packLight
in vec4 lightHigh;
in vec3 bend;    // en un laberinto torcido, lo que se aparta de su sitio en x y en z, y el seno de lo que gira la pared
uniform mat4 viewProjection;
uniform vec3 eye;
uniform vec3 size;
uniform float lift; // si es una puerta secreta, cuánto ha subido, de 0 a 1; si no, -1
uniform bool hasGrid; // que se distinga cada celda de la siguiente
out vec2 vUv;
out vec3 vOffset;      // del ojo al punto
out vec3 vPlain;       // el punto, donde estaría sin torcer
out vec3 vColor;
flat out vec3 vNormal; // hacia dónde mira su cara alta
flat out int vAxis;
flat out vec3 vSlope;
flat out vec2 vShift;
flat out int vLayer;
flat out int vIsOutside;
flat out int vDetail;
flat out int vJoins;
flat out float vGlow;
flat out vec4 vLight;

void main() {
	vUv = uv;
	vec3 place = position + vec3(bend.x, max(lift, 0.0), bend.y);
	vOffset = place - eye;
	vPlain = position + vec3(0.0, max(lift, 0.0), 0.0);
	int code = int(axis);
	vAxis = code > 2 ? 1 : code;
	float straight = sqrt(1.0 - bend.z * bend.z);
	vNormal = vAxis == 0 ? vec3(straight, 0.0, -bend.z) : vAxis == 1 ? vec3(0.0, 1.0, 0.0) : vec3(-bend.z, 0.0, straight);
	vSlope = code == 3 ? vec3(1.0, 0.0, 0.0) : code == 4 ? vec3(-1.0, 0.0, 0.0) : code == 7 ? vec3(0.0, 0.0, 1.0) : code == 8 ? vec3(0.0, 0.0, -1.0) : vec3(0.0);
	bool isLow = code <= 2 && dot(vOffset, vNormal) > 0.0; // la cara que da al ojo; de una rampa solo se ve la de arriba
	vLayer = int(isLow ? layers.x : layers.y);
	vIsOutside = vLayer > 50 ? 1 : 0;
	vLayer -= 100 * vIsOutside;
	vec4 light = isLow ? lightLow : lightHigh;
	vLight = vec4(unpackLight(light.x), unpackLight(light.y), unpackLight(light.z), unpackLight(light.w));
	vDetail = int(detail);
	vJoins = int(isLow ? joins.x : joins.y);
	vGlow = isLow ? glows.x : glows.y;
	// Un color por orientación (el suelo y el techo siempre azules), para no perder el norte.
	vec3 base = vAxis == 0 ? vec3(1.0, 0.36, 0.62) : vAxis == 1 ? vec3(0.25, 0.62, 1.0) : vec3(1.0, 0.72, 0.25);
	// Los paneles vecinos alternan de tono: si no, una pared larga parece un pasillo. Sin la cuadrícula, el tono cambia poco a poco.
	float climb = dot(vSlope, vec3(uv.y, 0.0, uv.x));
	climb += dot(vSlope, vec3(1.0)) < 0.0 ? 1.0 : 0.0; // lo que ha subido ahí la rampa
	vec3 corner = position - (vAxis == 0 ? vec3(0.0, uv) : vAxis == 1 ? vec3(uv.y, climb, uv.x) : vec3(uv, 0.0));
	float parity = mod(floor(corner.x + corner.y + corner.z + 0.5), 2.0);
	vColor = base * (0.65 + 0.35 * (hasGrid ? corner : vec3(position.x, corner.y, position.z)) / size) * (!hasGrid ? 0.8 : parity > 0.5 ? 1.0 : 0.62);
	// Cada panel empieza la textura en un punto distinto, para que no se note que se repite.
	vec3 cell = floor(corner + 0.5) + 7.0 * axis;
	vShift = fract(sin(vec2(dot(cell, vec3(12.99, 78.23, 37.72)), dot(cell, vec3(39.35, 11.14, 83.16)))) * 43.75);
	vShift *= 1.0 - float(vIsOutside); // al aire libre, no: una fachada es una sola pared, y un prado, un solo prado
	vShift *= vLayer >= 12 ? 0.0 : 1.0; // ni en una habitación (ROOM, más abajo): el zócalo va abajo, y el dibujo de la moqueta, de una celda a otra
	gl_Position = viewProjection * vec4(place, 1.0);
}
)";

// Los valores de `mode` son los de WallMode, en renderer.cpp.
inline constexpr const char* kWallFragment = R"(
in vec2 vUv;
in vec3 vOffset;
in vec3 vPlain;
in vec3 vColor;
flat in vec3 vNormal;
flat in int vAxis;
flat in vec3 vSlope;    // hacia dónde sube, si es una rampa
flat in vec2 vShift;
flat in int vLayer;     // capa de su dibujo en colorMap y normalMap (Pattern, en texture_maker.h), o -1 si la pared es lisa
flat in int vIsOutside; // 1, al aire libre
flat in int vDetail;
flat in int vJoins;
flat in float vGlow;
flat in vec4 vLight;
uniform vec3 exitCell;
uniform float exitLight;
uniform vec3 secretCell; // la salida secreta
uniform vec4 door;      // color de la puerta que se dibuja y de qué clase es (DoorStyle); con 0, es una pared
uniform float doorLight; // la luz que hay delante de ella
uniform int doorShape;   // y la forma de su cerradura
uniform float lift;      // si es una puerta secreta, cuánto ha subido; si no, -1
uniform int crack;       // 1, una pared agrietada; 2, el boquete que deja al caer; 0, ni una cosa ni otra
uniform sampler2DArray colorMap;  // color y brillo
uniform sampler2DArray normalMap; // relieve y distancia a la junta más cercana
uniform bool hasGrid;             // el borde de cada celda; si no, solo el de las esquinas
uniform bool hasTextures;         // si no, cada pared va del color de su material, sin dibujo
uniform vec4 wallColors[27];      // y son estos, uno por capa
uniform float jointReach;         // la distancia que en normalMap vale 1
uniform float lineWidth;          // los píxeles que mide aquí uno de la ventana (DrawQuality::scale)
out vec4 fragment;

const int CRACK = 1;
const int PIPE = 2;
const int CASTLE = 5; // los de Pattern, en texture_maker.h
const int GRASS = 6;
const int HEDGE = 7;
const int ICE = 10;
const int HULL = 11;
const int ROOM = 12; // desde aquí, las de las habitaciones
// Las clases de puerta: con cerradura, de madera, de metal o de las que abre una palanca o una diana.
const float LOCKED = 1.0;
const float METAL = 3.0;
const float REMOTE = 4.0;
const float TIMED = 5.0;
const float TARGET = 6.0;
const vec3 GOLD = vec3(1.0, 0.78, 0.3);
const vec3 PINK = vec3(1.0, 0.42, 0.72);
// Los valores de Glow.
const float LAMP_GLOW = 1.0;
const float FIRE_GLOW = 2.0;
const float TOXIC_GLOW = 3.0;
const float TOXIC_WALL_GLOW = 4.0;
const float FAILING_LAMP_GLOW = 5.0;
// Cuánto tapa en la malla cada pared visible lo que tiene detrás: 0 nada, 1 todo.
const float PANEL_OPACITY = 0.4;

// Una línea fina, a `gap` píxeles de su centro: 1 encima y 0 fuera. A menos resolución no puede ser más fina que un píxel: se hace más tenue,
// y así desde lejos se ve igual.
float drawLine(float gap) {
	return min(lineWidth, 1.0) * (1.0 - clamp(gap / max(lineWidth, 1.0) - 0.4, 0.0, 1.0));
}

// Cuadrícula de `divisions` × `divisions` líneas finas: 1 sobre una línea y 0 fuera.
float grid(float divisions) {
	vec2 scaled = vUv * divisions;
	vec2 pixel = max(fwidth(scaled), 1e-5);
	vec2 gap = abs(fract(scaled - 0.5) - 0.5) / pixel;
	// De lejos las líneas se juntan: se pasa a su media, para que no parpadeen.
	return mix(drawLine(min(gap.x, gap.y)), 0.2, smoothstep(0.25, 0.7, lineWidth * max(pixel.x, pixel.y)));
}

// Marco oscuro en el borde de cada panel, como una viga: separa una celda de la siguiente. 0 en la viga y 1 fuera. Sin la cuadrícula, solo
// donde la pared se acaba, hace esquina o cambia de material.
float getBeam() {
	vec4 margin = vec4(vUv, 1.0 - vUv);
	if (!hasGrid) {
		margin += vec4((ivec4(vJoins) >> ivec4(0, 1, 2, 3)) & 1);
	}
	return smoothstep(0.02, 0.05, min(min(margin.x, margin.y), min(margin.z, margin.w)));
}

// ¿Es una cara de esa celda? Por dentro o, con algo de margen, también por fuera.
bool isIn(vec3 cell, float margin) {
	vec3 point = vPlain;
	point[vAxis] -= sign(dot(vOffset, vNormal)) * 0.01;
	return all(lessThan(abs(point - cell - 0.5), vec3(0.5 + margin)));
}

// Las salidas tienen luz propia: se ven encendidas desde lejos, sin que la distancia las apague.
vec3 lightExit(vec3 color, vec3 lit) {
	return isIn(exitCell, 0.0) ? color * GOLD * exitLight : isIn(secretCell, 0.0) ? color * PINK * 1.5 : lit;
}

// Hacia dónde mira la cara que se ve.
vec3 faceNormal() {
	return vSlope == vec3(0.0) ? -sign(dot(vOffset, vNormal)) * vNormal : normalize(vec3(0.0, 1.0, 0.0) - vSlope);
}

// La luz roja de los vigilantes. No llega a las caras que le dan la espalda: así no se cuela por detrás de una pared.
vec3 lightGuards() {
	vec3 total = vec3(0.0);
	for (int i = 0; i < guardCount; ++i) {
		vec3 way = guards[i].xyz - vOffset - eye;
		// El panel mira hacia el jugador; si el vigilante está al otro lado, no lo alumbra.
		bool isFacing = dot(way, faceNormal()) > 0.0;
		total += isFacing ? guardGlow(guards[i], length(way)) : vec3(0.0);
	}
	return total;
}

// Pasa una dirección a los ejes de la textura: horizontal, vertical y hacia el jugador.
vec3 toPanel(vec3 v) {
	if (vSlope != vec3(0.0)) { // los dos ejes del suelo, inclinados como ella
		return vec3(dot(v, normalize(vec3(0.0, vSlope.z, 1.0))), dot(v, normalize(vec3(1.0, vSlope.x, 0.0))), dot(v, faceNormal()));
	}
	float side = -sign(dot(vOffset, vNormal));
	return vAxis == 1 ? vec3(v.zx, v.y * side) : vec3(vAxis == 0 ? dot(v.xz, vec2(-vNormal.z, vNormal.x)) : dot(v.xz, vec2(vNormal.z, -vNormal.x)), v.y, dot(v, vNormal) * side);
}

// Punto del panel, en horizontal y vertical. En las paredes, su vertical es la del laberinto: los
// ladrillos quedan tumbados.
vec2 panelPoint() {
	return vAxis == 0 ? vUv.yx : vUv;
}

// Las juntas del material, en líneas finas: 1 sobre una junta y 0 fuera. En la malla distinguen las zonas.
float joints() {
	float pixel = max(max(fwidth(vUv.x), fwidth(vUv.y)), 0.002);
	float gap = texture(normalMap, vec3(panelPoint(), vLayer)).a * jointReach;
	return mix(drawLine(gap / pixel), 0.2, smoothstep(0.02, 0.07, lineWidth * pixel)); // de lejos, su media, como en grid()
}

// Lo único que delata a una puerta secreta: no encaja del todo, y deja una rendija cerca del borde. 1 en la rendija.
float getGap() {
	vec2 margin = min(vUv, 1.0 - vUv);
	float gap = abs(min(margin.x, margin.y) - 0.075);
	float pixel = max(fwidth(vUv.x), fwidth(vUv.y));
	return lift < 0.0 ? 0.0 : 1.0 - smoothstep(0.003, 0.007 + pixel, gap);
}

// Una pared agrietada: de un desconchón en el centro salen rayas en zigzag, con otras más cortas entre ellas. 1 en las
// grietas y 0 fuera.
float getCracks() {
	if (crack != 1) {
		return 0.0;
	}
	vec2 point = panelPoint() - 0.5 + 0.1 * (vShift - 0.5);
	float reach = length(point);
	float turn = 9.0 * atan(point.y, point.x) / 6.2832 + 9.0 * vShift.x;
	turn += 0.5 * abs(fract(7.0 * reach + vShift.y) - 0.5) + 0.3 * abs(fract(17.0 * reach) - 0.5);
	float ray = mod(floor(turn), 9.0);
	vec2 chance = fract(sin(vec2(ray + 1.0, ray + 5.0) * vec2(12.99, 78.23) + 6.0 * vShift) * 43.75);
	float side = fract(turn) - 0.5 - 0.5 * (chance.x - 0.5);
	float gap = abs(side) * reach * 6.2832 / 9.0; // lo que hay hasta la raya, y luego hasta la que cruza de una a otra
	float width = 0.021 * (1.0 - smoothstep(0.1, 0.36 + 0.14 * chance.y, reach));
	float bridge = abs(reach - 0.16 - 0.16 * chance.y - 0.12 * side);
	float pixel = max(fwidth(vUv.x), fwidth(vUv.y));
	float lines = 1.0 - smoothstep(0.4 * width, width + 0.7 * pixel, gap);
	lines *= smoothstep(0.0, 0.004, width);
	lines = max(lines, (1.0 - smoothstep(0.003, 0.008 + 0.7 * pixel, bridge)) * step(0.35, chance.x));
	float bite = 0.05 + 0.05 * abs(fract(turn * 0.78) - 0.5) + 0.03 * chance.y; // el desconchón
	return max(lines, 1.0 - smoothstep(bite, bite + 0.006 + pixel, reach));
}

// Cuánto falta hasta el borde del boquete, a dentelladas; dentro es negativo. Por abajo llega al suelo.
float getHole() {
	vec2 point = panelPoint() - 0.5;
	point.y *= point.y < 0.0 ? 0.78 : 1.0;
	float turn = atan(point.y, point.x) / 6.2832 + vShift.x;
	float bite = abs(fract(turn * 7.0) - 0.5) + 0.6 * abs(fract(turn * 17.0 + 0.3) - 0.5);
	vec2 square = point * point;
	return sqrt(sqrt(dot(square, square))) - 0.34 - 0.13 * bite;
}

// Cómo es la pared en un punto, con su detalle ya puesto.
struct Skin {
	vec3 color;
	vec3 relief; // hacia dónde mira, en los ejes del panel
	float gloss;
};

Skin getSkin() {
	vec3 place = vec3(panelPoint() + (hasGrid ? vShift : vec2(0.0)), vLayer); // sin cuadrícula, el dibujo sigue de una celda a otra
	vec4 surface = texture(colorMap, place);
	Skin skin = Skin(surface.rgb, normalize(texture(normalMap, place).xyz * 2.0 - 1.0), surface.a);
	vec2 point = panelPoint() - 0.5;
	if (vDetail == CRACK) {
		// Una raya que zigzaguea de arriba abajo y se afina hacia las puntas.
		vec2 bend = abs(fract(point.y * vec2(3.0, 7.0) + vShift) - 0.5);
		float gap = abs(point.x + 0.3 * vShift.x - 0.4 + 0.5 * bend.x - 0.16 * bend.y);
		float width = 0.022 * (1.0 - smoothstep(0.05, 0.42, abs(point.y)));
		skin.color *= 1.0 - 0.9 * (1.0 - smoothstep(0.4 * width, width + 0.002, gap));
	} else if (vDetail == PIPE) {
		// Una tubería de cobre que cruza la pared, con una abrazadera a cada lado, y su sombra debajo. Sin la cuadrícula se vería cortada: se mete
		// en la pared por las abrazaderas.
		bool isClamp = abs(abs(point.x) - (hasGrid ? 0.3 : 0.42)) < 0.03;
		bool isBeyond = !hasGrid && abs(point.x) > 0.45;
		float height = point.y - 0.27; // sobre el centro de la tubería
		float across = height / (isClamp ? 0.062 : 0.05);
		if (abs(across) < 1.0 && !isBeyond) {
			skin.color = isClamp ? vec3(0.3, 0.31, 0.33) : vec3(0.72, 0.42, 0.28);
			skin.relief = vec3(0.0, across, sqrt(1.0 - across * across));
			skin.gloss = 0.7;
		} else if (height < 0.0 && !isBeyond) {
			skin.color *= 1.0 - 0.6 * smoothstep(-0.13, -0.05, height);
		}
	}
	return skin;
}

// Lo mismo, sin dibujo ni relieve.
Skin getSolidSkin() {
	return Skin(wallColors[vLayer].rgb, vec3(0.0, 0.0, 1.0), 0.0);
}

// El resplandor de una lámpara encendida en su techo, o el de un aplique en su pared. Se acaba antes del borde.
uniform float power; // el de unpackLight

vec3 lightLamp() {
	vec2 point = panelPoint() - 0.5;
	point.y -= vAxis == 1 ? 0.0 : 0.2; // a la altura de kSconceHeight, en prop.h
	float reach = length(point);
	return (vGlow == LAMP_GLOW ? 1.0 : vGlow == FAILING_LAMP_GLOW ? power : 0.0) * looseLight(vOffset) * LAMP_COLOR * 1.1 * exp(-5.0 * reach) * smoothstep(0.62, 0.2, reach);
}

// La luz verde del agua tóxica: tiñe la pared que tiene al lado, más cuanto más abajo.
vec3 lightToxic() {
	return (vGlow == TOXIC_WALL_GLOW ? 1.0 : 0.0) * vec3(0.24, 0.72, 0.06) * exp(-3.2 * panelPoint().y) * (0.9 + 0.1 * sin(1.7 * time + 5.0 * panelPoint().x));
}

// El suelo que quema: placas oscuras y, por las grietas que quedan entre ellas, el fuego, que late. Las placas salen de
// repartir puntos: cada una es la zona que tiene más cerca el suyo, y la grieta, donde dos puntos quedan a la misma distancia.
vec3 lightFire() {
	if (vGlow != FIRE_GLOW) {
		return vec3(0.0);
	}
	vec3 world = vOffset + eye;
	vec2 place = 4.0 * (hasGrid ? vUv + 5.0 * vShift : vAxis == 0 ? world.yz : vAxis == 1 ? world.zx : world.xy);
	float nearest = 9.0;
	float second = 9.0;
	for (int i = -1; i <= 1; ++i) {
		for (int j = -1; j <= 1; ++j) {
			vec2 tile = floor(place) + vec2(i, j);
			vec2 spot = tile + 0.5 + 0.35 * sin(vec2(dot(tile, vec2(12.99, 78.23)), dot(tile, vec2(39.35, 11.14))));
			float gap = length(place - spot);
			second = gap < nearest ? nearest : min(second, gap);
			nearest = min(nearest, gap);
		}
	}
	float beat = 0.8 + 0.2 * sin(2.2 * time + 3.0 * sin(place.x) + 2.0 * place.y);
	float fire = exp(-7.0 * (second - nearest)) * beat;
	return vec3(0.22, 0.03, 0.0) * beat + mix(vec3(1.0, 0.2, 0.02), vec3(1.0, 0.8, 0.3), fire) * 1.5 * fire;
}

// Se tiñe a medias con el color de la orientación, para seguir sabiendo cuál es el suelo. Sin dibujo, menos: el color es lo único que
// distingue una zona de otra.
vec3 tintSkin(Skin skin) {
	// En un castillo, también: por dentro es de la misma piedra que por fuera. Y el hielo, siempre azul, y una nave, casi blanca.
	float share = !hasTextures || vLayer == CASTLE ? 0.2 : vLayer == ICE ? 0.08 : vLayer == HULL ? 0.16 : vLayer >= ROOM ? 0.1 : 0.45;
	return skin.color * 1.6 * mix(vec3(dot(vColor, vec3(0.42))), vColor, share);
}

// Material iluminado por la linterna del jugador. El relieve dice hacia dónde mira cada punto de la
// superficie, y con eso se calculan la sombra y el brillo.
vec3 getTextured(Skin skin, float range) {
	vec3 light = normalize(toPanel(LAMP_OFFSET - vOffset));
	vec3 halfway = normalize(light + toPanel(-vOffset / max(range, 1e-4)));
	float diffuse = max(dot(skin.relief, light), 0.0);
	float shine = skin.gloss * pow(max(dot(skin.relief, halfway), 0.0), 40.0);
	return tintSkin(skin) * (0.2 + 0.95 * diffuse) + 0.5 * shine;
}

// Material con el relieve «pintado», como en DOOM: la luz viene siempre de arriba a la izquierda.
vec3 getPainted(Skin skin) {
	// Los colores solos son más claros que las texturas.
	vec3 tint = (hasTextures ? 1.9 : 1.25) * mix(vec3(dot(vColor, vec3(0.42))), vColor, vLayer >= ROOM ? 0.08 : 0.25);
	return skin.color * tint * (0.85 + dot(skin.relief.xy, vec2(-0.6, 0.8)));
}

// Luz de DOOM. Unas orientaciones van más oscuras que otras, para que se lean las esquinas.
float getDoomLight(float room, float flashlight) {
	float contrast = vAxis == 0 ? 1.0 : vAxis == 1 ? 0.7 : 0.82;
	return contrast * fadeDoomLight(room, flashlight);
}

// Una fachada, un seto o la hierba. Les da la luz del día y no la de una celda, y no llevan vigas.
vec4 getOutdoors(float range, float cracks, float hole) {
	Skin skin = vLayer < 0 ? Skin(vec3(0.62, 0.6, 0.57), vec3(0.0, 0.0, 1.0), 0.0) : hasTextures ? getSkin() : getSolidSkin();
	bool isSnowy = land == SNOW && vAxis == 1 && (vOffset.y < 0.0 || vSlope != vec3(0.0)); // el suelo, también el de una azotea
	if ((vLayer == GRASS || isSnowy) && hasTextures) {
		// La hierba dibujada es un gris medio. La nieve es casi lisa, y la arena, bastante.
		float even = isSnowy ? 0.93 : land == COAST || land == SPACE ? 0.9 : 0.0;
		skin.color = mix(skin.color, vec3(0.51), even) * 1.95 * getMeadow((vOffset + eye).xz, 1.0);
		skin.relief = normalize(mix(skin.relief, vec3(0.0, 0.0, 1.0), even));
	} else if (land == SNOW && vLayer == HEDGE && hasTextures) {
		skin.color = mix(skin.color * vec3(0.5, 0.62, 0.7), SNOW_COLOR, 0.9 * smoothstep(-0.02, 0.22, skin.relief.y)); // queda en las hojas que miran hacia arriba
	} else if (vLayer >= 0 && !hasTextures) {
		skin.color = 0.62 * (isSnowy ? SNOW_COLOR : skin.color); // los colores solos son más claros que las texturas, y al sol deslumbran
	}
	vec3 light = getDaylight(dot(skin.relief, toPanel(getSunWay())), dot(skin.relief, toPanel(vec3(0.0, 1.0, 0.0))));
	light += flashlightAt(vOffset) + 0.6 * flash + nightVision;
	vec3 color = 1.15 * skin.color * light + (0.25 + skin.color) * (lightGuards() + lightLamp() + lightToxic());
	color = isIn(exitCell, 0.0) ? 1.6 * skin.color * GOLD * exitLight : isIn(secretCell, 0.0) ? 2.0 * skin.color * PINK : color;
	color *= (1.0 - 0.6 * getGap()) * (1.0 - 0.92 * cracks) * (0.35 + 0.65 * smoothstep(0.0, 0.05, hole));
	color = isSnowy ? min(color, SNOW_LIMIT) : color;
	vec3 fire = lightFire();
	return vec4(addHaze(fire == vec3(0.0) ? color : 0.35 * color + fire, range), 1.0);
}

// El borde de la cerradura: 0 en él, y más hacia fuera. Cada color tiene su forma, para quien no los distinga: un círculo, un triángulo o un cuadrado.
// Las mismas están en addLockShape (scene_builder.cpp) y en drawLockShape (view/icons.cpp).
float getLockEdge(vec2 point) {
	vec2 side = abs(point);
	return doorShape == 1 ? max(0.866 * side.x + 0.5 * point.y, -point.y) - 0.115 : doorShape == 2 ? max(side.x, side.y) - 0.135 : length(point) - 0.15;
}

// Una puerta: plancha de color con marco, nervios y una cerradura en medio, partida en dos hojas.
vec3 getDoor() {
	vec2 point = (vAxis == 0 ? vUv.yx : vUv) - 0.5; // horizontal y vertical, con el centro en 0
	float rib = 0.75 + 0.25 * smoothstep(0.1, 0.2, abs(fract(point.y * 5.0) - 0.5));
	float border = step(0.43, max(abs(point.x), abs(point.y)));
	float seam = 1.0 - smoothstep(0.004, 0.012, abs(point.x));
	vec3 color = door.rgb * mix(0.5 * rib, 1.0, border) * (1.0 - 0.8 * seam);
	// La cerradura: una placa clara con el ojo oscuro. En la que se abre desde lejos, el dibujo de una palanca.
	float plate = 1.0 - smoothstep(-0.005, 0.005, getLockEdge(point));
	bool isHole = length(point - vec2(0.0, 0.03)) < 0.035 || (abs(point.x) < 0.014 && point.y < 0.03 && point.y > -0.07);
	if (door.a == REMOTE) {
		vec2 arm = point - vec2(0.0, -0.05);
		float along = dot(arm, vec2(-0.6, 0.8));
		bool isArm = along > 0.0 && along < 0.11 && abs(dot(arm, vec2(0.8, 0.6))) < 0.011;
		isHole = isArm || length(arm - 0.12 * vec2(-0.6, 0.8)) < 0.027 || (abs(point.x) < 0.07 && abs(point.y + 0.055) < 0.016);
	}
	if (door.a == TIMED) { // la que se vuelve a cerrar: un reloj
		bool isHand = (abs(point.x) < 0.012 && point.y > -0.012 && point.y < 0.075) || (abs(point.y) < 0.012 && point.x > 0.0 && point.x < 0.05);
		isHole = isHand || abs(length(point) - 0.1) < 0.01;
	}
	if (door.a == TARGET) { // la que se abre de un disparo: una diana
		isHole = length(point) < 0.026 || abs(length(point) - 0.075) < 0.018;
	}
	return mix(color, isHole ? vec3(0.02) : 0.35 + 0.75 * door.rgb, plate);
}

// Una puerta sin llave: de madera, con cuarterones, o de chapa, con dos ventanas. En una trampilla es una tapa: de
// tablas o, si es de metal, la de una alcantarilla.
vec3 getPlainDoor() {
	bool isMetal = door.a == METAL;
	vec2 point = (vAxis == 0 ? vUv.yx : vUv) - 0.5;
	float seam = 1.0 - smoothstep(0.004, 0.012, abs(point.x));
	vec3 color = door.rgb;
	if (vAxis == 1) {
		float reach = length(point);
		if (isMetal) {
			// Anillos y radios en relieve, y dos agujeros para levantarla.
			float turn = atan(point.y, point.x) / 6.2832;
			float ring = smoothstep(0.1, 0.2, abs(fract(reach * 8.0) - 0.5));
			float spoke = smoothstep(0.1, 0.2, abs(fract(turn * 16.0 + 0.5 * floor(reach * 8.0)) - 0.5));
			color *= 0.55 + 0.45 * ring * spoke;
			color *= length(abs(point) - vec2(0.3, 0.0)) < 0.04 ? 0.1 : 1.0;
			color = reach > 0.47 ? vec3(0.1) : color;
			seam *= 0.5;
		} else {
			color *= 0.88 + 0.12 * sin(70.0 * point.y + 4.0 * sin(8.0 * point.x));
			color *= 0.35 + 0.65 * smoothstep(0.0, 0.05, abs(fract(point.y * 5.0) - 0.5));
			color = abs(length(point - vec2(0.2, 0.0)) - 0.07) < 0.015 ? vec3(0.16) : color; // la argolla
		}
		return color * (1.0 - 0.8 * seam);
	}
	color *= isMetal ? 0.95 + 0.05 * sin(300.0 * point.y) : 0.9 + 0.1 * sin(110.0 * point.x + 5.0 * sin(7.0 * point.y));
	// Cuatro recuadros hundidos, dos por hoja. En la de metal, los de arriba son de cristal.
	vec2 place = abs(vec2(abs(point.x) - 0.235, abs(point.y) - 0.215));
	float gap = max(place.x - 0.14, place.y - 0.15); // negativo dentro
	bool isGlass = isMetal && gap < 0.0 && point.y > 0.0;
	color *= gap < 0.0 ? 0.8 : 1.0;
	color *= 1.0 - 0.6 * (1.0 - smoothstep(0.006, 0.02, abs(gap)));
	if (isGlass) {
		vec2 wire = abs(fract(point * 22.0) - 0.5);
		color = max(wire.x, wire.y) > 0.46 ? vec3(0.3) : vec3(0.1, 0.17, 0.22) + 0.12 * step(0.9, fract(2.0 * (point.x + point.y)));
	}
	color *= max(abs(point.x), abs(point.y)) > 0.45 ? 0.55 : 1.0; // el marco
	bool isHandle = abs(abs(point.x) - 0.045) < 0.013 && abs(point.y) < 0.075;
	color = isHandle ? (isMetal ? vec3(0.75, 0.78, 0.8) : vec3(0.85, 0.65, 0.3)) : color;
	return color * (1.0 - 0.8 * seam);
}

vec4 getPaint(float hole) {
	float range = length(vOffset);
	float cracks = getCracks();
	if (door.a > 0.0) {
		vec3 color;
		if (door.a == LOCKED || door.a == REMOTE || door.a == TIMED || door.a == TARGET) {
			// Con algo de luz propia, para reconocer el color de lejos.
			color = getDoor() * (0.4 + 0.8 / (1.0 + 0.12 * range * range)) + lightGuards();
		} else {
			color = getPlainDoor();
			if (doorLight > OUTDOORS && mode != XRAY && mode != PANEL) {
				vec3 light = getDaylight(toPanel(getSunWay()).z, 0.0) + flashlightAt(vOffset) + 0.6 * flash + nightVision;
				return vec4(addHaze(1.2 * color * light + (0.25 + color) * lightGuards(), range), 1.0);
			}
			float room = roomLight(min(doorLight, 1.0), vOffset);
			float light = mode == DOOM ? getDoomLight(room, flashlightAt(vOffset)) : fadeLight(room, flashlightAt(vOffset), range);
			color = 1.4 * color * light + (0.25 + color) * lightGuards();
		}
		if (mode == XRAY) {
			return vec4(color * 0.5 * exp(-0.25 * range), 1.0);
		}
		float opacity = mode == PANEL ? 0.85 : 1.0;
		return vec4(color * opacity, opacity);
	}
	float room = roomLight(mix(mix(vLight.x, vLight.y, vUv.x), mix(vLight.z, vLight.w, vUv.x), vUv.y), vOffset);
	float flashlight = flashlightAt(vOffset);
	if (mode == XRAY) {
		float strength = (hasTextures ? 0.6 * grid(4.0) : 0.0) + 1.3 * grid(1.0) + 0.8 * cracks;
		vec3 paint = vGlow == FIRE_GLOW ? vec3(1.0, 0.35, 0.05) : vGlow == TOXIC_GLOW ? vec3(0.4, 1.0, 0.1) : vColor;
		vec3 color = isIn(exitCell, 0.02) ? GOLD * exp(-0.12 * range) : isIn(secretCell, 0.02) ? PINK * exp(-0.12 * range) : paint * exp(-0.4 * range) * min(room + flashlight, 1.3);
		return vec4(color * strength, 1.0);
	}

	if (vIsOutside == 1 && mode != PANEL) {
		return getOutdoors(range, cracks, hole);
	}
	// Alumbra más lo que está cerca y de frente.
	float facing = abs(dot(vOffset, faceNormal())) / max(range, 1e-4);
	float light = fadeLight(room, flashlight, vIsOutside == 1 ? min(range, 2.0) : range); // en la malla, al aire libre se ve lejos
	float frontLight = (0.3 + 0.7 * facing) * light;
	float beam = getBeam();

	if (mode == PANEL) {
		vec3 paint = hasTextures || vLayer < 0 ? vColor : tintSkin(getSolidSkin());
		vec3 color = lightExit(vec3(0.8), paint * frontLight) + lightGuards() + lightLamp() + 0.6 * lightToxic();
		float lines = !hasTextures ? grid(1.0) : vLayer < 0 ? grid(4.0) : max(joints(), grid(1.0));
		lines = max(max(lines, 0.6 * getGap()), 1.6 * cracks);
		lines = max(lines, 1.0 - smoothstep(0.0, 0.03, hole)); // el borde del boquete
		return vec4(color * ((hasTextures ? 0.35 : 1.5) * PANEL_OPACITY + 0.7 * lines) * (0.2 + 0.8 * beam) + 0.7 * lightFire(), PANEL_OPACITY);
	}

	bool isPlain = vLayer < 0;
	Skin skin = isPlain ? Skin(vec3(0.0), vec3(0.0), 0.0) : hasTextures ? getSkin() : getSolidSkin();
	float lattice = isPlain && hasTextures && hasGrid ? grid(4.0) : 0.0; // el dibujo de las lisas
	vec3 color;
	vec3 lit;
	if (mode == DOOM) {
		color = isPlain ? vColor * (0.9 - 0.35 * lattice) : getPainted(skin);
		lit = color * getDoomLight(room, flashlight);
	} else {
		color = isPlain ? vColor * (0.8 - 0.3 * lattice) : getTextured(skin, range);
		lit = color * (isPlain ? frontLight : light);
	}
	lit = lightExit(color, lit) + (0.25 + color) * (lightGuards() + lightLamp() + lightToxic());
	lit *= 1.0 - (hasTextures ? 0.75 : 0.4) * getGap(); // sin dibujo que la disimule, más tenue
	lit *= 1.0 - 0.92 * cracks;
	lit *= 0.35 + 0.65 * smoothstep(0.0, 0.05, hole); // lo roto queda más oscuro
	vec3 fire = lightFire();
	lit = fire == vec3(0.0) ? lit : 0.35 * lit + fire;
	return vec4(lit * (0.15 + 0.85 * beam), 1.0);
}

uniform bool isDepthOnly; // la primera vuelta de la malla, que solo apunta lo lejos que está cada pared (ver Renderer::drawWorld)

void main() {
	if (lift > 0.0 && panelPoint().y + lift > 1.0) {
		discard; // lo que ha subido ya por encima del techo
	}
	float hole = crack == 2 ? getHole() : 1.0;
	if (hole < 0.0) {
		discard;
	}
	if (isDepthOnly) {
		fragment = vec4(0.0);
		return;
	}
	fragment = getPaint(hole);
	if (mode != XRAY) { // en los rayos X la tapan luego las paredes de delante
		fragment = addFog(fragment, vOffset, false);
	}
}
)";

// ---------------------------------------------------------------------------------------------
// Objetos (barriles, plantas, cuadros...)
// ---------------------------------------------------------------------------------------------

inline constexpr const char* kPropVertex = R"(
in vec3 position;
in vec3 normal;       // hacia dónde mira la superficie
in vec3 color;
in float light;       // la que hay en su celda, con packLight; más de 1, brilla solo: es el cristal de una lámpara encendida
uniform mat4 viewProjection;
uniform vec3 eye;
out vec3 vOffset;     // del ojo al punto
out float vLight;
out vec3 vNormal;
out vec3 vColor;

void main() {
	vOffset = position - eye;
	vNormal = normal;
	vLight = unpackLight(light);
	vColor = color;
	gl_Position = viewProjection * vec4(position, 1.0);
}
)";

inline constexpr const char* kPropFragment = R"(
in vec3 vOffset;
in vec3 vNormal;
in vec3 vColor;
in float vLight;
out vec4 fragment;

void main() {
	float range = length(vOffset);
	vec3 toEye = -vOffset / max(range, 1e-4);
	vec3 normal = normalize(vNormal);
	if (vLight > OUTDOORS && mode != PANEL) {
		normal *= dot(normal, toEye) < 0.0 ? -1.0 : 1.0;
		vec3 light = getDaylight(dot(normal, getSunWay()), normal.y) + flashlightAt(vOffset) + 0.6 * flash + nightVision;
		for (int i = 0; i < guardCount; ++i) {
			vec3 way = guards[i].xyz - vOffset - eye;
			light += guardGlow(guards[i], length(way)) * max(dot(normal, normalize(way)), 0.0);
		}
		float cap = land == SNOW ? 0.94 * smoothstep(0.3, 0.65, normalize(vNormal).y) : 0.0; // la nieve, en todo lo que mira hacia arriba
		vec3 color = 1.15 * mix(vColor, SNOW_COLOR, cap) * light;
		color = mix(color, min(color, SNOW_LIMIT), cap);
		fragment = addFog(vec4(addHaze(color, range), 1.0), vOffset, false);
		return;
	}
	if (vLight > 1.0 && vLight < OUTDOORS) {
		// El centro, casi blanco, y el borde, de su color.
		float middle = abs(dot(normal, toEye));
		vec3 glass = mix(vColor, vec3(1.0, 0.97, 0.88), 0.6 * middle * middle) * max(looseLight(vOffset), 0.15);
		fragment = addFog(vec4(glass * exp(-0.03 * range), 1.0), vOffset, false);
		return;
	}
	normal *= dot(normal, toEye) < 0.0 ? -1.0 : 1.0; // las hojas se ven por las dos caras

	vec3 glow = vec3(0.0);
	for (int i = 0; i < guardCount; ++i) {
		vec3 way = guards[i].xyz - vOffset - eye;
		glow += guardGlow(guards[i], length(way)) * max(dot(normal, normalize(way)), 0.0);
	}
	float room = roomLight(min(vLight, 1.0), vOffset);
	float flashlight = flashlightAt(vOffset);
	float light = fadeLight(room, flashlight, vLight > OUTDOORS ? min(range, 2.0) : range);
	vec3 color;
	if (mode == PANEL) {
		// En la malla, un holograma: apagado por dentro y con el contorno encendido.
		float rim = 1.0 - abs(dot(normal, toEye));
		color = vColor * (0.6 + 1.1 * rim * rim) * light;
	} else if (mode == DOOM) {
		// Como en DOOM, viene de arriba a la izquierda.
		color = vColor * fadeDoomLight(room, flashlight) * (0.75 + 0.25 * dot(normal, normalize(vec3(-0.5, 0.8, 0.3))));
	} else {
		vec3 lamp = normalize(LAMP_OFFSET - vOffset);
		color = vColor * 1.2 * (0.25 + 0.95 * max(dot(normal, lamp), 0.0)) * light;
	}
	fragment = addFog(vec4(color + (0.25 + vColor) * glow, 1.0), vOffset, false);
}
)";

// Manchas al azar.
inline constexpr const char* kBlur = R"(
float getNoise(vec2 cell) {
	cell = fract(cell * vec2(0.1031, 0.1137));
	cell += dot(cell, cell.yx + 33.33);
	return fract((cell.x + cell.y) * cell.x);
}

// Manchas suaves, de 0 a 1.
float getBlur(vec2 point) {
	vec2 cell = floor(point);
	vec2 part = fract(point);
	part *= part * (3.0 - 2.0 * part);
	float low = mix(getNoise(cell), getNoise(cell + vec2(1.0, 0.0)), part.x);
	float high = mix(getNoise(cell + vec2(0.0, 1.0)), getNoise(cell + vec2(1.0, 1.0)), part.x);
	return mix(low, high, part.y);
}

// Las mismas, con detalles cada vez más pequeños.
float getCloud(vec2 point) {
	float total = 0.0;
	float weight = 0.5;
	for (int i = 0; i < 5; ++i) {
		total += weight * getBlur(point);
		point = mat2(1.6, 1.2, -1.2, 1.6) * point + 11.3;
		weight *= 0.5;
	}
	return total;
}
)";

// Vidrios rotos y suelos: lo que comparten las ventanas y los espejos. Necesita kBlur.
inline constexpr const char* kNoise = R"(
// Los cráteres de la Luna, de un tamaño: cuánto aclaran u oscurecen el suelo. Cada cuadro tiene el suyo, y el lado que mira al sol brilla más.
float getCraters(vec2 place, float size) {
	vec2 cell = floor(place / size);
	vec2 center = 0.5 + 0.3 * (vec2(getNoise(cell + 3.0), getNoise(cell + 8.0)) - 0.5);
	vec2 way = fract(place / size) - center;
	float wide = 0.12 + 0.2 * getNoise(cell + 17.0);
	float range = length(way) / wide;
	float side = dot(way, normalize(getSunWay().xz)) / max(length(way), 1e-4);
	float slope = smoothstep(0.35, 0.95, range) * (1.0 - smoothstep(0.95, 1.25, range));
	return slope * side * 0.3 + 0.08 * (smoothstep(0.95, 1.1, range) - smoothstep(1.1, 1.9, range)) - 0.06 * (1.0 - smoothstep(0.5, 0.95, range));
}

// El color de un prado, en cada sitio: a manchas verdes y amarillentas. `detail` es cuánto se distingue la hierba, de 0 a 1. Según el paisaje, es
// de rastrojo, de selva, de arena, de nieve o de polvo de la Luna.
vec3 getMeadow(vec2 place, float detail) {
	float blades = mix(0.5, getBlur(place * 3.0), detail);
	if (land == SNOW) { // a ondas, con las sombras azules
		return mix(vec3(0.7, 0.79, 0.94), SNOW_COLOR * 1.04, smoothstep(0.3, 0.6, getCloud(place * 0.4))) * (0.97 + 0.06 * blades);
	}
	if (land == SPACE) { // polvo gris
		return vec3(0.47, 0.46, 0.45) * (0.78 + 0.4 * getCloud(place * 0.3) + 0.1 * blades + getCraters(place, 1.7) * detail + getCraters(place + 5.0, 9.0));
	}
	float patches = smoothstep(0.35, 0.65, getCloud(place * 0.09));
	if (land == COAST) {
		return mix(vec3(0.7, 0.59, 0.4), vec3(0.85, 0.75, 0.54), patches) * (0.93 + 0.14 * blades);
	}
	vec3 deep = land == FARM ? vec3(0.45, 0.43, 0.17) : land == JUNGLE ? vec3(0.15, 0.33, 0.11) : vec3(0.33, 0.5, 0.18);
	vec3 pale = land == FARM ? vec3(0.74, 0.6, 0.28) : land == JUNGLE ? vec3(0.33, 0.42, 0.15) : vec3(0.62, 0.62, 0.26);
	return mix(deep, pale, patches) * (0.86 + 0.28 * blades);
}

// En un vidrio roto, a qué distancia del centro llega cada pico, y entre uno y otro, hasta dónde se ha caído.
float getTip(float number) {
	float roll = getNoise(vec2(number, 7.0));
	return mod(number, 2.0) < 0.5 ? 0.13 + 0.14 * roll : 0.25 + 0.1 * roll;
}

// Un agujero en forma de estrella: alrededor quedan los picos, pegados al marco. Da lo que falta desde un punto hasta el borde
// del agujero, que dentro es negativo, y el número del pico.
vec2 getShard(vec2 place) {
	float turn = atan(place.y, place.x) / 6.2832 + 0.5;
	turn = 22.0 * fract(turn + 0.03 * sin(18.85 * turn) + 0.012 * sin(43.98 * turn));
	float edge = length(place) - mix(getTip(floor(turn)), getTip(mod(floor(turn) + 1.0, 22.0)), fract(turn));
	return vec2(edge, floor(turn));
}
)";

// ---------------------------------------------------------------------------------------------
// Las ventanas: el paisaje y el vidrio
// ---------------------------------------------------------------------------------------------

// Lo que hay fuera. No es una imagen: se calcula el color de cada punto según hacia dónde se mira. Así se ve igual de
// nítido de cerca que de lejos, y al moverse, lo cercano se desplaza más que lo lejano, como tras una ventana de verdad.
inline constexpr const char* kLandscape = R"(
uniform float ground;   // a qué altura está el suelo de fuera; el del laberinto es 0
uniform vec3 fieldSize; // con zonas al aire libre, lo que mide el laberinto: alrededor sigue el prado. Si no, ceros

// Lo alta que es una cordillera hacia ese lado. `turn` es la dirección, en horizontal.
float getRidge(vec2 turn, float detail) {
	return 1.0 - abs(2.0 * getCloud(turn * detail) - 0.95) * 1.6;
}

// El mar, en la costa: verde azulado cerca y, de lejos, del color del cielo. `place` es el punto de su superficie que se ve, y `range`, lo lejos
// que está. Desde debajo del agua no hay más que azul.
vec3 getSea(vec3 way, vec2 place, float range, vec3 sky, vec3 daylight) {
	if (eye.y < ground) {
		return mix(vec3(0.03, 0.2, 0.27), vec3(0.16, 0.45, 0.5), smoothstep(-0.2, 0.7, way.y)) * daylight;
	}
	float detail = exp(-0.05 * range);
	float swell = getBlur(vec2(0.8 * place.x + 0.3 * time, 2.1 * place.y + 0.12 * time)) - 0.5;
	float ripple = getBlur(vec2(4.0 * place.x - 0.4 * time, 6.0 * place.y + 0.5 * time)) - 0.5;
	float wave = 0.65 * swell + 0.5 * ripple * detail;
	float slant = pow(1.0 - abs(way.y), 3.0);
	vec3 water = mix(vec3(0.06, 0.33, 0.38), vec3(0.03, 0.18, 0.28), smoothstep(3.0, 40.0, range)) * (1.0 + 0.7 * wave) * daylight;
	vec3 color = mix(water, sky, clamp(0.12 + 0.6 * slant + 0.35 * wave * slant, 0.0, 1.0));
	float glint = pow(max(dot(normalize(vec3(way.x + 0.12 * wave, -way.y, way.z + 0.12 * ripple)), getSunWay()), 0.0), 60.0);
	color += 0.5 * daylight * glint;
	return color + 0.25 * daylight * smoothstep(0.34, 0.5, wave) * detail; // la espuma
}

// Los campos de cultivo de alrededor: parcelas, cada una con lo suyo y con sus surcos.
vec3 getPlots(vec2 place, float detail) {
	vec2 plot = floor(place / vec2(7.0, 10.0) + 0.35 * getBlur(floor(place / 21.0)));
	float kind = getNoise(plot + 3.0);
	vec3 crop = kind < 0.4 ? vec3(0.85, 0.66, 0.26) : kind < 0.62 ? vec3(0.4, 0.52, 0.16) : kind < 0.8 ? vec3(0.42, 0.29, 0.18) : vec3(0.6, 0.6, 0.24);
	float along = getNoise(plot + 9.0) < 0.5 ? place.x : place.y;
	vec2 edge = abs(fract(place / vec2(7.0, 10.0)) - 0.5);
	crop *= 0.86 + 0.18 * detail * sin(9.0 * along) + 0.14 * getBlur(place * 2.0);
	return mix(crop, vec3(0.3, 0.38, 0.15), smoothstep(0.47, 0.485, max(edge.x, edge.y))); // y las lindes
}

const float NO_GROUND = -999.0; // kNoGround, en outdoors.h

// Las estrellas del espacio: un punto en algunos cuadros de una cuadrícula puesta en las seis caras de un cubo, para que no se junten en ningún polo.
vec3 getStars(vec3 way, float scale) {
	vec3 side = abs(way);
	vec2 face = side.x > side.y && side.x > side.z ? way.yz / way.x : side.y > side.z ? way.xz / way.y + 5.0 : way.xy / way.z + 11.0;
	face = face * scale + (max(side.x, max(side.y, side.z)) == max(way.x, max(way.y, way.z)) ? 0.0 : 77.0);
	vec2 cell = floor(face);
	float kind = getNoise(cell + 5.0);
	vec2 center = 0.5 + 0.5 * (vec2(getNoise(cell + 2.0), getNoise(cell + 9.0)) - 0.5);
	float size = 0.04 + 0.1 * kind * kind;
	vec3 tint = mix(vec3(1.0, 0.8, 0.62), vec3(0.72, 0.84, 1.0), getNoise(cell + 13.0));
	return step(0.72, getNoise(cell)) * smoothstep(size, 0.2 * size, length(fract(face) - center)) * (0.35 + 0.75 * kind) * tint;
}

// Un planeta: la Tierra, con sus mares, sus nubes y la luz del sol de un lado. `dir` es hacia dónde está, y `wide`, el seno de lo que abarca. Fuera de
// él, solo el brillo de su aire. En `a`, lo que tapa.
vec4 getEarth(vec3 way, vec3 dir, float wide) {
	float near = dot(way, dir);
	float inside = near * near - (1.0 - wide * wide); // lo que le falta al rayo para rozarlo
	float gap = sqrt(max(1.0 - near * near, 0.0)) - wide; // cuánto se aparta del borde
	vec3 sun = getSunWay();
	if (near <= 0.0 || inside < 0.0) {
		vec3 rim = normalize(way - dir * near);
		float glow = near > 0.0 ? exp(-38.0 * gap / wide * 0.6) * smoothstep(-0.5, 0.5, dot(rim, sun)) : 0.0;
		return vec4(vec3(0.3, 0.6, 1.0) * 0.75 * glow, 0.0);
	}
	vec3 normal = normalize(way * (near - sqrt(inside)) - dir) ;
	// El lado que se ve, visto de frente. Lo que pasa por debajo se mueve muy despacio.
	vec3 side = normalize(cross(dir, vec3(0.0, 1.0, 0.0)));
	vec2 place = 2.6 * vec2(dot(normal, side), dot(normal, cross(side, dir))) + vec2(9.0 + 0.006 * time, 4.0);
	float soil = smoothstep(0.49, 0.53, getCloud(place));
	vec3 dry = mix(vec3(0.1, 0.24, 0.08), vec3(0.42, 0.34, 0.2), smoothstep(0.42, 0.6, getCloud(place * 2.3 + 4.0)));
	vec3 color = mix(mix(vec3(0.02, 0.09, 0.27), vec3(0.04, 0.24, 0.42), smoothstep(0.4, 0.5, getCloud(place))), dry, soil);
	vec2 wind = place * vec2(2.2, 3.4) + 1.6 * getCloud(place * 1.3 + 30.0) + vec2(0.004 * time, 20.0); // las nubes, a tiras y con remolinos
	color = mix(color, vec3(0.8), 0.9 * smoothstep(0.5, 0.75, getCloud(wind)));
	float lit = smoothstep(-0.12, 0.45, dot(normal, sun));
	float edge = 1.0 - max(dot(normal, -way), 0.0);
	color = color * (0.02 + 0.98 * lit) + vec3(0.2, 0.42, 0.85) * pow(edge, 3.0) * lit;
	return vec4(color, 1.0);
}

// Lo que se ve en el espacio: las estrellas, la Vía Láctea, la Tierra y el sol. En la Luna, además, su suelo y sus montes.
vec3 getSpace(vec3 way) {
	vec3 sun = getSunWay();
	bool isMoon = ground > NO_GROUND;
	float level = max(length(way.xz), 1e-4);
	float height = way.y / level;
	vec2 turn = way.xz / level;
	if (isMoon) {
		float soft = fwidth(height) + 1e-4;
		if (height < 0.0) {
			float range = max((eye.y - ground) / -way.y, 0.0);
			vec2 place = eye.xz + way.xz * range;
			return getMeadow(place, exp(-0.05 * range)) * getDaylight(sun.y, 1.0) * 1.1;
		}
		float hills = 0.025 + 0.13 * max(getRidge(turn, 1.7), 0.0);
		if (height < hills) {
			vec2 crag = turn * 9.0 + height * vec2(7.0, -5.0);
			float lit = clamp(0.5 + 5.0 * (getCloud(crag) - getCloud(crag + 0.12)), 0.08, 1.0);
			return vec3(0.44, 0.43, 0.42) * lit * (sky == NIGHT ? 0.35 : 1.1) * smoothstep(0.0, soft, hills - height);
		}
	}
	vec3 color = vec3(0.004, 0.006, 0.014) + getStars(way, 34.0) + 0.7 * getStars(way.zxy, 61.0);
	float band = dot(way, normalize(vec3(0.35, 0.8, -0.48)));
	float dust = getCloud(way.xz * 3.0 + way.y * 2.0 + 20.0);
	color += vec3(0.2, 0.19, 0.27) * exp(-14.0 * band * band) * smoothstep(0.25, 0.8, dust);
	vec4 earth = isMoon ? getEarth(way, normalize(vec3(-0.62, 0.42, -0.66)), 0.13) : getEarth(way, normalize(vec3(-0.35, -0.62, -0.7)), 0.62);
	color = mix(color, vec3(0.0), earth.a) + earth.rgb;
	float aim = max(dot(way, sun), 0.0);
	float glare = sky == NIGHT ? 0.0 : 0.5 * pow(aim, 90.0) + 0.12 * pow(aim, 8.0);
	color += vec3(1.0, 0.97, 0.9) * glare;
	return sky == NIGHT ? color : mix(color, vec3(1.2), smoothstep(0.9986, 0.999, aim));
}

// Va por partes, de lo más cercano a lo más lejano, y cada punto calcula solo la que se ve en él: es lo que más cuesta de
// dibujar en todo el juego.
vec3 getLandscape(vec3 way) {
	if (land == SPACE) {
		return getSpace(way);
	}
	bool isNight = sky == NIGHT;
	bool isSunset = sky == SUNSET;
	vec3 zenith = isNight ? vec3(0.015, 0.03, 0.09) : isSunset ? vec3(0.2, 0.24, 0.5) : vec3(0.16, 0.42, 0.86);
	vec3 horizon = getHorizon();
	vec3 sunColor = getSunColor();
	vec3 sun = getSunWay();
	vec3 daylight = sunColor * (isNight ? 0.3 : isSunset ? 0.7 : 1.0);

	float level = max(length(way.xz), 1e-4);
	vec2 turn = way.xz / level;
	float height = way.y / level; // 0 en el horizonte
	float soft = fwidth(height) + 1e-4;

	// El suelo: prados, bosquecillos y lagos, cada uno en su sitio.
	if (height < 0.0 || (land == COAST && eye.y < ground)) {
		float range = max((eye.y - ground) / -way.y, 0.0);
		vec2 place = eye.xz + way.xz * range;
		if (land == COAST) {
			vec3 above = mix(horizon, zenith, 0.35);
			return mix(horizon, getSea(way, place, range, above, daylight), exp(-0.012 * range));
		}
		float detail = exp(-0.012 * range); // de lejos se pierde
		float shore = getCloud(place * 0.045 + 3.0);
		// Alrededor de un campo, ni lagos ni bosques pintados: tiene que casar con su hierba.
		vec2 beyond = max(max(-place, place - fieldSize.xz), 0.0);
		float away = fieldSize.x > 0.0 ? smoothstep(4.0, 16.0, length(beyond)) : 1.0;
		shore = land == FARM || land == SNOW ? 1.0 : mix(1.0, shore, away);
		vec3 landLight = mix(getDaylight(sun.y, 1.0) * 1.1, daylight, away);
		vec3 field;
		if (shore < 0.385) {
			float ripple = 0.24 * detail * (getBlur(vec2(place.x * 1.5, place.y * 5.0 + 0.6 * time)) - 0.5);
			field = mix(horizon, zenith, 0.55 + ripple) * 0.85 + daylight * 0.5 * pow(max(dot(vec3(way.x, -way.y, way.z), sun), 0.0), 40.0);
		} else {
			vec3 meadow = getMeadow(place, detail);
			meadow = land == FARM ? mix(meadow, getPlots(place, detail), away) : meadow;
			float crowns = mix(0.5, getBlur(place * 1.7), detail);
			vec3 trees = land == SNOW ? mix(vec3(0.12, 0.2, 0.2), SNOW_COLOR, smoothstep(0.4, 0.75, crowns)) : vec3(0.1, 0.25, 0.11) * (0.7 + 0.7 * crowns);
			float thick = land == JUNGLE ? 0.3 : land == FARM ? 0.66 : 0.55; // en la selva, casi todo son árboles
			meadow = mix(meadow, trees, away * smoothstep(thick, thick + 0.07, getCloud(place * 0.16 + 31.0)));
			field = mix(meadow, vec3(0.72, 0.65, 0.45), smoothstep(0.405, 0.395, shore)) * landLight; // con su orilla de arena
		}
		vec3 distant = land == SNOW ? vec3(0.62, 0.71, 0.85) : land == FARM ? vec3(0.4, 0.4, 0.18) : vec3(0.15, 0.3, 0.15);
		return mix(mix(distant * daylight, horizon, 0.3), field, exp(-0.018 * range));
	}

	// Dos cordilleras. La de delante es un bosque, con las copas de los árboles.
	float tall = land == JUNGLE ? 2.0 : land == FARM ? 0.6 : 1.0;
	float coast = land == COAST ? smoothstep(-0.25, 0.6, -turn.y) : 1.0; // en la costa solo hay montañas hacia el norte
	float near = height < 0.15 * tall && land != COAST ? smoothstep(-soft, soft, tall * (0.02 + 0.1 * getCloud(turn * 4.0 + 7.0)) + 0.012 * getBlur(turn * 90.0) - height) : 0.0;
	vec3 forest = vec3(0.0);
	if (near > 0.0) {
		float crowns = getCloud(turn * 24.0 + height * 40.0);
		forest = (land == SNOW ? mix(vec3(0.16, 0.25, 0.26), SNOW_COLOR, smoothstep(0.4, 0.62, crowns)) : mix(vec3(0.1, 0.24, 0.13), vec3(0.2, 0.36, 0.16), crowns)) * daylight;
		forest = mix(forest, horizon, 0.22);
		if (near == 1.0) {
			return forest;
		}
	}
	// La de atrás tiene nieve y es más azul, porque hay más aire en medio.
	float peaks = land == SNOW ? 1.45 : 1.0;
	float far = height < 0.3 * peaks ? smoothstep(-soft, soft, coast * peaks * (0.05 + 0.24 * max(getRidge(turn, 2.3), 0.0)) - height) : 0.0;
	vec3 rock = vec3(0.0);
	if (far > 0.0) {
		vec2 crag = turn * 7.0 + height * vec2(6.0, -9.0); // sus paredes, unas al sol y otras a la sombra
		float lit = clamp(0.62 + 6.0 * (getCloud(crag) - getCloud(crag + 0.12)), 0.3, 1.0);
		float line = land == SNOW ? 0.02 : land == JUNGLE || land == COAST ? 0.6 : 0.13; // desde dónde hay nieve
		float snow = smoothstep(line, line + 0.04, height + 0.05 * (getBlur(turn * 40.0 + height * 60.0) - 0.5));
		rock = mix(land == JUNGLE ? vec3(0.16, 0.34, 0.24) : vec3(0.33, 0.36, 0.45), vec3(0.93, 0.95, 1.0), snow) * lit * daylight;
		rock = mix(rock, horizon, 0.45);
		if (far == 1.0) {
			return mix(rock, forest, near);
		}
	}

	// Y el cielo, con el sol o la luna.
	vec3 color = mix(horizon, zenith, smoothstep(0.0, 0.75, height));
	float aim = max(dot(way, sun), 0.0);
	color += sunColor * (isNight ? 0.1 : 0.35) * pow(aim, 12.0);
	if (isNight) {
		// Las estrellas: un punto en algunos cuadros de una cuadrícula.
		vec2 place = vec2(atan(way.z, way.x) * 22.0, height * 22.0);
		float gap = length(fract(place) - 0.5);
		float size = 0.05 + 0.09 * getNoise(floor(place) + 5.0);
		color += step(0.8, getNoise(floor(place))) * smoothstep(size, 0.0, gap) * smoothstep(0.1, 0.3, height);
	}
	float disc = isNight ? 0.9988 : 0.9982;
	color = mix(color, sunColor * 1.1, smoothstep(disc, disc + 0.0004, aim));
	vec2 drift = way.xz / (way.y + 0.18) * 0.9 + time * vec2(0.012, 0.004);
	float cover = smoothstep(0.46, 0.74, getCloud(drift)) * smoothstep(0.02, 0.2, height);
	vec3 cloud = isNight ? vec3(0.1, 0.13, 0.2) : isSunset ? vec3(1.0, 0.7, 0.55) : vec3(1.0);
	color = mix(color, cloud, 0.85 * cover);
	return mix(mix(color, rock, far), forest, near);
}
)";

inline constexpr const char* kPaneVertex = R"(
in vec3 position;
in vec2 place;  // punto del hueco, en celdas, contado desde su centro
in vec2 kind;   // si da afuera, y qué vidrio lleva: los valores de Window::Glass
in float light; // la que hay delante
uniform mat4 viewProjection;
uniform vec3 eye;
out vec3 vOffset;
out vec2 vPlace;
flat out vec2 vKind;
flat out float vLight;

void main() {
	vOffset = position - eye;
	vPlace = place;
	vKind = kind;
	vLight = light;
	gl_Position = viewProjection * vec4(position, 1.0);
}
)";

// Se dibuja dos veces: con `isGlass` a 0, solo el paisaje, y con 1, solo el vidrio.
inline constexpr const char* kPaneFragment = R"(
in vec3 vOffset;
in vec2 vPlace;
flat in vec2 vKind;
flat in float vLight;
uniform int isGlass;
uniform float dimness; // en la malla, el cielo queda muy apagado, detrás de las líneas; si no, 0
out vec4 fragment;

const float BROKEN = 2.0;

void main() {
	float range = length(vOffset);
	if (isGlass == 0) {
		if (vKind.x < 0.5) {
			discard;
		}
		vec3 way = vOffset / max(range, 1e-4);
		vec3 view = getLandscape(way);
		// Al aire libre ocupa media pantalla: si no se le pone un tope, todo él resplandece. El sol sí.
		view = fieldSize.x > 0.0 && dot(way, getSunWay()) < 0.998 ? min(view, vec3(0.84)) : view;
		fragment = addFog(vec4(view * (1.0 - dimness), 1.0), vOffset, false);
		return;
	}
	if (vKind.y < 0.5) {
		discard;
	}
	// Una luz que resbala por el vidrio en diagonal y algo de reflejo al mirarlo de lado.
	float stripe = vPlace.x + vPlace.y + 0.12 * dot(normalize(vOffset), vec3(1.0, 1.0, 1.0));
	float shine = 0.5 * smoothstep(0.03, 0.05, abs(fract(stripe * 1.7) - 0.5)) + 0.5 * smoothstep(0.1, 0.12, abs(fract(stripe * 1.7 + 0.2) - 0.5));
	vec3 way = vOffset / max(range, 1e-4);
	vec3 across = normalize(cross(dFdx(vOffset), dFdy(vOffset)));
	float slant = pow(1.0 - abs(dot(way, across)), 3.0);
	float lamp = flashlightAt(vOffset) * pow(max(abs(dot(way, across)), 0.0), 60.0); // la linterna, de frente, deslumbra
	float room = min(roomLight(vLight, vOffset) + flashlightAt(vOffset), 1.0);
	float opacity = 0.06 + 0.16 * (1.0 - shine) + 0.35 * slant;
	vec3 color = vec3(0.75, 0.88, 1.0) * (0.25 + 0.75 * room) * opacity + 0.35 * lamp;
	if (vKind.y == BROKEN) {
		float edge = getShard(vPlace).x;
		if (edge < 0.0) {
			discard;
		}
		color += 0.4 * room * (1.0 - smoothstep(0.001, 0.004, edge)) + 0.06 * room; // el corte brilla
		opacity += 0.1;
	}
	fragment = vec4(color, opacity) * getFog(vOffset).a;
}
)";

// ---------------------------------------------------------------------------------------------
// Los espejos y los charcos
// ---------------------------------------------------------------------------------------------

inline constexpr const char* kMirrorVertex = R"(
in vec3 position;
in vec2 place;  // punto, en celdas, contado desde el centro
uniform mat4 viewProjection;
uniform vec3 eye;
out vec3 vOffset;
out vec2 vPlace;

void main() {
	vOffset = position - eye;
	vPlace = place;
	gl_Position = viewProjection * vec4(position, 1.0);
}
)";

// El reflejo ya está dibujado, en `image`, donde tiene que verse (ver render/reflection.h): cada punto coge el que cae en su
// mismo píxel. Lo demás son los detalles del cristal o del agua.
inline constexpr const char* kMirrorFragment = R"(
in vec3 vOffset;
in vec2 vPlace;
uniform vec2 halfSize;
uniform bool isWater;
uniform bool isPond;  // la celda entera de un estanque
uniform bool isToxic; // y de agua tóxica
uniform vec4 shores;  // con 1, en ese lado se acaba: +x, -x, +z, -z
uniform bool isOval;
uniform bool isBroken;
uniform float number;   // cuál de los de su clase
uniform float light;    // la que hay delante
uniform sampler2D image;
uniform vec2 imageSize; // en píxeles; con 0, no lleva reflejo
uniform vec4 zone;      // el trozo de imagen que está dibujado: dos de sus esquinas
out vec4 fragment;

float getLight(float range) {
	if (light > OUTDOORS) {
		return min(dot(getDaylight(getSunWay().y, 1.0), vec3(0.33)) + flashlightAt(vOffset), 1.2);
	}
	float room = roomLight(light, vOffset);
	float flashlight = flashlightAt(vOffset);
	return mode == DOOM ? fadeDoomLight(room, flashlight) : min(fadeLight(room, flashlight, range), 1.2);
}

// El color de lo reflejado, cogido unos píxeles más allá. Sin reflejo, `plain`.
vec3 getReflected(vec2 shift, vec3 plain) {
	return imageSize.x > 0.0 ? texture(image, clamp(gl_FragCoord.xy + shift, zone.xy, zone.zw) / imageSize).rgb : plain;
}

vec4 getMirror(vec3 way, float range) {
	vec2 margin = halfSize - abs(vPlace);
	float border = isOval ? (1.0 - length(vPlace / halfSize)) * min(halfSize.x, halfSize.y) : min(margin.x, margin.y);
	vec2 inward = normalize(vec2(dFdx(border), dFdy(border)) + 1e-9); // hacia dentro, en la pantalla
	if (border < 0.0) {
		discard;
	}
	// El borde va en bisel: enseña lo que hay un poco más allá.
	float bevel = 1.0 - smoothstep(0.015, 0.018, border);
	vec2 shift = 0.03 * bevel * inward;
	float cut = 0.0;
	if (isBroken) {
		// Quedan los picos del borde, y cada uno ha quedado mirando hacia un lado.
		vec2 shard = getShard(0.36 * vPlace / halfSize);
		if (shard.x < 0.0) {
			discard;
		}
		shift += 0.12 * vec2(getNoise(vec2(shard.y, 3.0)) - 0.5, getNoise(vec2(shard.y, 5.0)) - 0.5);
		cut = 1.0 - smoothstep(0.002, 0.008, shard.x);
	}
	float lit = getLight(range);
	// Sin reflejo, una chapa con una luz que resbala en diagonal.
	float stripe = 1.7 * (vPlace.x + vPlace.y) + 0.5 * dot(way, vec3(1.0));
	vec3 plain = vec3(0.36, 0.44, 0.5) * (0.7 + 0.5 * smoothstep(0.12, 0.3, abs(fract(stripe) - 0.5))) * lit;
	vec3 color = getReflected(shift * imageSize.y / (0.5 + range), plain) * vec3(0.88, 0.95, 0.93);
	// Con los años, el azogue se pica por los bordes.
	float stain = smoothstep(0.5, 0.7, getCloud(11.0 * vPlace + 7.0 * number)) * (1.0 - smoothstep(0.0, 0.07, border));
	color = mix(color, vec3(0.2, 0.18, 0.14) * lit, 0.75 * stain);
	color += (0.05 * bevel + 0.5 * cut) * lit;
	// La linterna, de frente, deslumbra.
	vec3 across = normalize(cross(dFdx(vOffset), dFdy(vOffset)));
	color += 0.5 * flashlightAt(vOffset) * pow(abs(dot(way, across)), 90.0);
	return vec4(color, 1.0);
}

vec4 getWater(vec3 way, float range) {
	vec2 place = vPlace / halfSize;
	float turn = atan(place.y, place.x);
	float rim = 0.86 + 0.07 * sin(2.0 * turn + 1.9 * number) + 0.05 * sin(3.0 * turn + 4.1 * number) + 0.02 * sin(7.0 * turn + number);
	float shore = rim - length(place); // 0 en la orilla, y crece hacia dentro
	if (shore < 0.0) {
		discard;
	}
	// El agua nunca está quieta del todo. Y de cuando en cuando cae una gota, que hace un aro.
	vec2 wave = 0.3 * vec2(sin(31.0 * vPlace.x + 1.3 * time + 2.0 * sin(17.0 * vPlace.y)), sin(27.0 * vPlace.y - 1.1 * time + 2.0 * sin(19.0 * vPlace.x)));
	float beat = 0.35 * time + 0.37 * number;
	vec2 spot = halfSize * (vec2(getNoise(vec2(floor(beat), number)), getNoise(vec2(number, floor(beat)))) - 0.5);
	float gap = length(vPlace - spot) - 0.9 * fract(beat);
	float ring = exp(-900.0 * gap * gap) * (1.0 - fract(beat));
	wave += 2.5 * ring * normalize(vPlace - spot + 1e-4);
	// Mirada desde arriba, deja ver el suelo; de refilón, es casi un espejo.
	float slant = 1.0 - abs(way.y);
	float share = 0.42 + 0.53 * slant * slant;
	float lit = getLight(range);
	vec3 color = share * getReflected(0.006 * wave * imageSize.y / (0.5 + range), vec3(0.2, 0.27, 0.32) * lit);
	color += 0.1 * ring * lit;
	color += (mode == PANEL ? 0.35 : 0.12) * vec3(0.4, 0.85, 1.0) * lit * (1.0 - smoothstep(0.02, 0.07, shore)); // la orilla
	float opacity = 1.0 - 0.7 * (1.0 - share); // lo mojado queda más oscuro
	return vec4(color, opacity) * smoothstep(0.0, 0.025, shore);
}

// Lo que queda hasta la orilla, que ondula. Lo que no es orilla no cuenta: el agua sigue en la celda de al lado o llega a la pared.
float getShore(vec2 place) {
	vec4 gaps = vec4(0.5 - vPlace.x, 0.5 + vPlace.x, 0.5 - vPlace.y, 0.5 + vPlace.y) + 9.0 * (1.0 - shores);
	float gap = min(min(gaps.x, gaps.y), min(gaps.z, gaps.w));
	// En una esquina con orilla a los dos lados, redondeada.
	vec2 corner = max(0.22 - vec2(min(gaps.x, gaps.y), min(gaps.z, gaps.w)), 0.0);
	gap = min(gap, 0.22 - length(corner));
	return gap - 0.045 - 0.018 * sin(13.0 * (place.x + place.y)) - 0.012 * sin(23.0 * (place.x - place.y) + 1.0);
}

// Un estanque: refleja más que un charco y se ve más hondo.
vec4 getPond(vec3 way, float range) {
	vec2 place = (vOffset + eye).xz; // la del laberinto: así el dibujo sigue de una celda a otra
	float shore = getShore(place);
	if (shore < 0.0) {
		discard;
	}
	float lit = getLight(range);
	vec2 wave = 0.5 * vec2(sin(15.0 * place.x + 1.2 * time + 2.0 * sin(9.0 * place.y)), sin(14.0 * place.y - 1.0 * time + 2.0 * sin(11.0 * place.x)));
	wave += 0.4 * vec2(sin(37.0 * place.y + 1.9 * time), sin(33.0 * place.x - 1.7 * time));
	float slant = 1.0 - abs(way.y);
	float share = 0.38 + 0.57 * slant * slant;
	vec3 deep = vec3(0.03, 0.17, 0.2);
	if (light > OUTDOORS) { // con sol se le ve el color, y el viento la riza: si no, un muro y su reflejo parecen un muro más alto
		share *= 0.62;
		deep = mix(vec3(0.05, 0.24, 0.27), 0.5 * getHorizon(), 0.35);
		wave *= 2.2;
	}
	vec3 color = share * getReflected(0.007 * wave * imageSize.y / (0.5 + range), vec3(0.2, 0.3, 0.36) * lit);
	color += (1.0 - share) * deep * lit; // el fondo
	color += 0.16 * getRipple(place) * vec3(0.55, 0.9, 1.0) * lit * smoothstep(0.0, 0.15, shore);
	color += (mode == PANEL ? 0.4 : 0.16) * vec3(0.5, 0.85, 0.95) * lit * (1.0 - smoothstep(0.015, 0.05, shore));
	return vec4(color, 0.9) * smoothstep(0.0, 0.025, shore);
}

// El agua tóxica: una papilla espesa que se revuelve despacio y brilla sola. Son nubes de ruido, torcidas por otras que se mueven;
// donde una clara toca a una oscura queda una veta.
vec4 getToxic(float range) {
	vec2 place = (vOffset + eye).xz;
	float shore = getShore(place);
	if (shore < 0.0) {
		discard;
	}
	vec2 drift = vec2(getCloud(2.2 * place + vec2(0.11, 0.05) * time), getCloud(2.2 * place + vec2(7.3, 2.9) - vec2(0.06, 0.1) * time));
	float thick = getCloud(3.1 * place + 2.6 * drift + 0.04 * time);
	float fine = getCloud(11.0 * place + 3.0 * drift - 0.09 * time);
	float vein = exp(-28.0 * abs(thick - 0.5));
	vec3 color = mix(vec3(0.03, 0.16, 0.01), vec3(0.2, 0.62, 0.05), smoothstep(0.25, 0.78, thick + 0.3 * (fine - 0.5)));
	color += vec3(0.3, 0.55, 0.08) * vein * (0.5 + fine);
	color *= 0.92 + 0.08 * sin(2.0 * time + 6.0 * sin(place.x) + 5.0 * place.y);
	color += vec3(0.35, 0.7, 0.1) * (1.0 - smoothstep(0.01, 0.045, shore)); // la espuma de la orilla
	// De lejos se apaga un poco, para que no parezca pegada a la pantalla.
	color *= (0.55 + 0.45 / (1.0 + 0.02 * range * range)) * (mode == PANEL ? 0.8 : 1.0);
	return vec4(color, 1.0) * smoothstep(0.0, 0.02, shore);
}

void main() {
	float range = length(vOffset);
	vec3 way = vOffset / max(range, 1e-4);
	fragment = addFog(isToxic ? getToxic(range) : isPond ? getPond(way, range) : isWater ? getWater(way, range) : getMirror(way, range), vOffset, true);
}
)";

// ---------------------------------------------------------------------------------------------
// Los vigilantes y los personajes: láminas con un dibujo, al que se le da volumen
// ---------------------------------------------------------------------------------------------

inline constexpr const char* kFigureVertex = R"(
in vec3 position;
in vec2 place;        // el punto de su dibujo: (0,0) arriba a la izquierda y (1,1) abajo a la derecha
in vec4 frame;        // qué trozo de la hoja es su dibujo: la esquina y el tamaño
in vec2 light;        // la que hay donde está la figura, y lo opaca que es
in vec3 dye;          // el color que sustituye a lo verde
in vec3 right;        // en el laberinto, hacia dónde cae la derecha del dibujo
in vec3 body;         // lo que le falta por girar, lo ancho que es respecto a lo alto, y qué es: 0 plana, 1 con volumen y 2 una sombra
uniform mat4 viewProjection;
uniform vec3 eye;
out vec3 vOffset;
out vec2 vPlace;
out vec4 vFrame;
out vec2 vLight;
out vec3 vDye;
out vec3 vRight;
out vec3 vBody;

void main() {
	vOffset = position - eye;
	vPlace = place;
	vFrame = frame;
	vLight = light;
	vDye = dye;
	vRight = right;
	vBody = body;
	gl_Position = viewProjection * vec4(position, 1.0);
}
)";

inline constexpr const char* kFigureFragment = R"(
in vec3 vOffset;
in vec2 vPlace;
in vec4 vFrame;
in vec2 vLight;
in vec3 vDye;
in vec3 vRight;
in vec3 vBody;
uniform sampler2D sheet;
uniform sampler2D relief; // el volumen de los dibujos: hacia dónde mira cada punto y medio grosor (render/relief.h)
uniform float melt;   // más cerca del ojo que esto, se deshace en puntos
out vec4 fragment;

const float RELIEF_DEPTH = 0.35; // la de render/relief.h
const int RELIEF_STEPS = 14;

vec4 getRelief(float across) {
	vec2 margin = 0.5 / vec2(textureSize(relief, 0)) / vFrame.zw; // sin tocar el dibujo de al lado
	return textureLod(relief, vFrame.xy + vFrame.zw * clamp(vec2(across + 0.5, vPlace.y), margin, 1.0 - margin), 0.0);
}

// Qué punto del dibujo se ve en este de la lámina. La figura está algo girada respecto a como se pintó: se avanza por la línea de la
// mirada, de delante atrás, hasta dar con su cuerpo. Todo, en anchos de dibujo y contado desde su eje.
float findBody() {
	float across = vPlace.x - 0.5;
	float turn = vBody.x;
	float deepest = RELIEF_DEPTH / vBody.y;
	float missed = deepest; // lo más atrás que aún está fuera
	float found = -deepest;
	for (int i = 1; i <= RELIEF_STEPS; ++i) {
		float away = deepest * (1.0 - 2.0 * float(i) / float(RELIEF_STEPS));
		float depth = getRelief(across * cos(turn) + away * sin(turn)).a * deepest;
		if (depth > 0.0 && away * cos(turn) - across * sin(turn) <= depth) {
			found = away;
			break;
		}
		missed = away;
	}
	if (found == -deepest) {
		return across * cos(turn); // no da en ella: el borde del dibujo, que ya es transparente
	}
	for (int i = 0; i < 4; ++i) { // y se afina
		float middle = 0.5 * (missed + found);
		float depth = getRelief(across * cos(turn) + middle * sin(turn)).a * deepest;
		if (depth > 0.0 && middle * cos(turn) - across * sin(turn) <= depth) {
			found = middle;
		} else {
			missed = middle;
		}
	}
	return across * cos(turn) + found * sin(turn);
}

// Una mancha oscura bajo los pies: así se ve que pisa el suelo y no que flota delante de él.
float getShade() {
	return 1.0 - smoothstep(0.15, 1.0, length(2.0 * vPlace - 1.0));
}

void main() {
	float range = length(vOffset);
	if (vBody.z > 1.5) {
		fragment = vec4(0.0, 0.0, 0.0, getShade() * vLight.y * getFog(vOffset).a / (1.0 + 0.01 * range * range)); // la niebla de delante también la tapa
		return;
	}
	bool isRound = vBody.z > 0.5;
	vec2 place = isRound ? vec2(clamp(findBody() + 0.5, 0.0, 1.0), vPlace.y) : vPlace;
	vec2 acrossStep = dFdx(vPlace) * vFrame.zw;
	vec2 downStep = dFdy(vPlace) * vFrame.zw;
	vec2 uv = vFrame.xy + vFrame.zw * place;
	vec4 texel = textureGrad(sheet, uv, acrossStep, downStep);
	// El borde, nítido a cualquier distancia: pasa de dentro a fuera en un píxel de la pantalla.
	float change = abs(textureGrad(sheet, uv + acrossStep, acrossStep, downStep).a - texel.a) + abs(textureGrad(sheet, uv + downStep, acrossStep, downStep).a - texel.a);
	float opacity = clamp((texel.a - 0.5) / max(change, 0.02) + 0.5, 0.0, 1.0);
	if (opacity < 0.05) discard;
	if (range < melt && fract(sin(dot(floor(gl_FragCoord.xy), vec2(12.9898, 78.233))) * 43758.5453) > range / melt) discard;

	vec3 color = texel.rgb / max(texel.a, 0.05);
	float green = max(color.g - max(color.r, color.b), 0.0);
	color += green * (vDye - vec3(0.0, 1.0, 0.0));

	// Hacia dónde mira ese punto, y cuánto le da por eso cada luz. Una lámina plana recibe lo mismo en todas partes.
	vec3 toEye = -vOffset / max(range, 1e-4);
	vec3 normal = toEye;
	float roomShare = 1.0;
	float flashlightShare = 1.0;
	float sunShare = 0.6;
	float rim = 0.0;
	if (isRound) {
		vec3 bulge = normalize(2.0 * getRelief(place.x - 0.5).xyz - 1.0);
		vec3 ahead = normalize(cross(vRight, vec3(0.0, 1.0, 0.0))); // de la lámina al ojo, a nivel
		ahead *= dot(ahead, toEye) < 0.0 ? -1.0 : 1.0;
		normal = normalize(vRight * (bulge.x * cos(vBody.x) - bulge.z * sin(vBody.x)) + vec3(0.0, bulge.y, 0.0) + ahead * (bulge.x * sin(vBody.x) + bulge.z * cos(vBody.x)));
		vec3 screenRight = normalize(cross(vec3(0.0, 1.0, 0.0), ahead));
		roomShare = 0.16 + 1.5 * max(dot(normal, normalize(vec3(0.0, 0.7, 0.0) + 0.45 * ahead - 0.55 * screenRight)), 0.0); // las lámparas están arriba
		flashlightShare = 0.06 + 1.1 * pow(max(dot(normal, normalize(toEye + vec3(0.0, 0.35, 0.0) - 0.25 * screenRight)), 0.0), 1.4);
		sunShare = max(dot(normal, getSunWay()), 0.0);
		rim = pow(1.0 - max(dot(normal, toEye), 0.0), 3.0);
	}

	vec3 glow = vec3(0.0);
	for (int i = 0; i < guardCount; ++i) {
		vec3 way = guards[i].xyz - vOffset - eye;
		float gap = length(way);
		float share = isRound ? mix(1.0, 0.15 + 1.2 * max(dot(normal, way / max(gap, 1e-4)), 0.0), smoothstep(0.3, 0.6, gap)) : 1.0; // la suya le sale de dentro
		glow += guardGlow(guards[i], gap) * share;
	}
	float room = roomLight(min(vLight.x, 1.0), vOffset);
	float flashlight = flashlightAt(vOffset);
	vec3 light = vec3(mode == DOOM ? fadeDoomLight(room, 0.0) * roomShare + flashlight * flashlightShare : 1.2 * fadeLight(room * roomShare, flashlight * flashlightShare, range));
	light = vLight.x > OUTDOORS ? 1.15 * getDaylight(sunShare, isRound ? normal.y : 0.5) + flashlight * flashlightShare + 0.6 * flash + nightVision : light;
	color *= (1.0 + 0.35 * rim) * light + 0.5 * glow;
	color = isRound ? 1.15 * (1.0 - exp(-1.1 * color)) : color; // que a plena luz lo blanco no se queme y pierda el bulto
	fragment = addFog(vec4(color, 1.0) * opacity * vLight.y, vOffset, true);
}
)";

// ---------------------------------------------------------------------------------------------
// Líneas con grosor (escaleras, marcos, pista, mapa)
// ---------------------------------------------------------------------------------------------

// OpenGL moderno no dibuja líneas gruesas. Cada línea es un rectángulo de cuatro vértices que se
// estira entre sus dos extremos, siempre de cara a la pantalla.
inline constexpr const char* kLineVertex = R"(
in vec3 from;
in vec3 to;
in vec4 color;        // rgb y grosor
uniform mat4 viewProjection;
uniform vec2 viewport;
uniform float width;
uniform float focus;  // a esta distancia, la línea mide justo su grosor
uniform float fade;   // cuánto se apaga con la distancia
uniform vec3 eye;
out vec3 vColor;
out vec3 vOffset;     // del ojo al punto

void main() {
	vec2 corner = vec2(gl_VertexID / 2, (gl_VertexID % 2) * 2 - 1); // qué extremo y qué lado
	vOffset = mix(from, to, corner.x) - eye;
	vec4 a = viewProjection * vec4(from, 1.0);
	vec4 b = viewProjection * vec4(to, 1.0);
	// Lo que queda detrás de la cámara se recorta.
	const float near = 0.03;
	if (a.w < near && b.w < near) {
		gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
		vColor = vec3(0.0);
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
	vColor = color.rgb * clamp(exp(-fade * (point.w - focus)), 0.08, 1.3);
	gl_Position = point;
}
)";

// ---------------------------------------------------------------------------------------------
// Puntos redondos (celdas del mapa)
// ---------------------------------------------------------------------------------------------

inline constexpr const char* kPointVertex = R"(
in vec3 position;
in vec4 color;        // rgb y tamaño
uniform mat4 viewProjection;
uniform vec2 viewport;
uniform float focus;
uniform float fade;
uniform float zoom;
uniform vec3 eye;
out vec3 vColor;
out vec3 vOffset;

void main() {
	vOffset = position - eye;
	gl_Position = viewProjection * vec4(position, 1.0);
	gl_PointSize = max(2.0, zoom * color.a * viewport.y / max(gl_Position.w, 0.01));
	vColor = color.rgb * clamp(exp(-fade * (gl_Position.w - focus)), 0.08, 1.3);
}
)";

// ---------------------------------------------------------------------------------------------
// Triángulos de color liso (cristales y la gema de la salida)
// ---------------------------------------------------------------------------------------------

inline constexpr const char* kSolidVertex = R"(
in vec3 position;
in vec3 color;
uniform mat4 viewProjection;
uniform vec3 eye;
out vec3 vColor;
out vec3 vOffset;

void main() {
	vOffset = position - eye;
	gl_Position = viewProjection * vec4(position, 1.0);
	vColor = color;
}
)";

// Vale para líneas, puntos y triángulos: pinta el color tal cual, con la niebla que haya delante.
inline constexpr const char* kColorFragment = R"(
in vec3 vColor;
in vec3 vOffset;
uniform bool isRound;
out vec4 fragment;

void main() {
	if (isRound && length(gl_PointCoord - 0.5) > 0.5) discard;
	fragment = addFog(vec4(vColor, 1.0), vOffset, false);
}
)";

// La vista ya dibujada, de su imagen a la ventana (ver Renderer::draw).
inline constexpr const char* kScreenVertex = R"(
out vec2 vPoint; // de 0 a 1

void main() {
	vPoint = vec2(gl_VertexID / 2, gl_VertexID % 2);
	gl_Position = vec4(vPoint * 2.0 - 1.0, 0.0, 1.0);
}
)";

inline constexpr const char* kScreenFragment = R"(
in vec2 vPoint;
uniform sampler2D picture;
uniform float gamma; // el brillo: con más de 1, lo oscuro se aclara mucho y lo claro casi nada
uniform sampler2D glow; // el resplandor, y cuánto se nota; 0, si no hay
uniform float glowStrength;
uniform float dizziness; // el mareo, de 0 a 1
uniform bool canSway;    // si no, solo se ve doble
uniform float goggles;   // las gafas de visión nocturna, de 0 a 1
uniform float wound;     // sangre en los bordes, de 0 a 1
uniform float blackout;  // lo que se ha apagado la vista al caer, de 0 a 1
uniform float time;
uniform float aspect;
out vec4 fragment;

// Con el mareo, la vista se inclina a un lado y a otro y ondula. El centro no se mueve: ahí está el punto de mira. Se acerca un poco,
// para que por las esquinas no asome el borde.
vec2 sway(vec2 point) {
	vec2 at = (point - 0.5) * vec2(aspect, 1.0) * (1.0 - 0.16 * dizziness);
	float turn = 0.15 * dizziness * sin(1.1 * time) / max(aspect, 1.0); // cuanto más ancha, menos: sus esquinas están más lejos
	at = mat2(cos(turn), sin(turn), -sin(turn), cos(turn)) * at;
	at += 0.012 * dizziness * smoothstep(0.02, 0.4, length(at)) * vec2(sin(7.0 * at.y + 1.9 * time), sin(6.0 * at.x + 1.5 * time));
	return clamp(at / vec2(aspect, 1.0) + 0.5, 0.001, 0.999);
}

void main() {
	vec2 point = vPoint;
	if (dizziness > 0.0 && canSway) {
		point = sway(point);
	}
	vec3 color = texture(picture, point).rgb;
	if (dizziness > 0.0) {
		vec2 apart = dizziness * (canSway ? vec2(0.016 * sin(0.8 * time), 0.006 * cos(1.3 * time)) : vec2(0.012, 0.0));
		color = mix(color, texture(picture, clamp(point + apart, 0.001, 0.999)).rgb, 0.45 * min(1.0, 2.0 * dizziness)); // la otra imagen
	}
	if (glowStrength > 0.0) {
		vec3 halo = glowStrength * texture(glow, point).rgb;
		halo /= 1.0 + 2.0 * max(halo.r, max(halo.g, halo.b)); // en lo que es claro y grande, como el cielo, no pasa de la mitad
		color = 1.0 - (1.0 - color) * (1.0 - halo); // y la suma, nunca de blanco
	}
	if (goggles > 0.0) {
		// Todo en verde, con grano y más oscuro por las esquinas. Lo que ya tenía mucha luz deslumbra. Algo queda de cada color: si no,
		// las llaves no se distinguirían.
		vec2 grid = floor(vPoint * vec2(aspect, 1.0) * 380.0);
		float grain = fract(sin(dot(grid, vec2(12.9898, 78.233)) + 7.13 * floor(24.0 * mod(time, 60.0))) * 43758.5453) - 0.5;
		float seen = 1.0 - exp(-2.6 * dot(color, vec3(0.3, 0.59, 0.11)));
		seen = max(0.0, seen + 0.09 * grain);
		vec3 green = mix(vec3(0.1, 0.85, 0.22), vec3(0.75, 1.0, 0.8), smoothstep(0.55, 1.0, seen)) * seen;
		vec2 at = (vPoint - 0.5) * vec2(aspect, 1.0);
		float corner = smoothstep(0.55, 1.1, length(at));
		color = mix(color, (0.78 * green + 0.22 * color) * (1.0 - 0.75 * corner), goggles);
	}
	if (wound > 0.0) {
		// Entra a manchas, más por las esquinas; al latir, un poco más adentro.
		float blots = getCloud(vPoint * vec2(aspect, 1.0) * 4.0);
		vec2 away = abs(vPoint - 0.5) * 2.0;
		float edge = length(away * away) + 1.1 * (blots - 0.5) - 0.15 * (1.0 - wound);
		float blood = 0.55 * smoothstep(0.55, 1.1, edge) + 0.4 * smoothstep(0.84, 0.94, edge); // un velo y, encima, las manchas
		color = mix(color, vec3(0.3, 0.004, 0.004) * (0.3 + blots), min(1.0, 1.4 * wound) * blood);
	}
	color = mix(color, vec3(0.09, 0.0, 0.0), blackout);
	fragment = vec4(pow(color, vec3(1.0 / gamma)), 1.0);
}
)";

// Pasa un fotograma del vídeo a brillo y color, en un solo canal (NV12, ver video_file.h). Las cuentas son las de la televisión en alta
// definición (BT.709). La fila 0 es la de arriba.
inline constexpr const char* kVideoFragment = R"(
uniform sampler2D picture;
out vec4 fragment;

float brightnessOf(vec3 color) {
	return dot(color, vec3(0.2126, 0.7152, 0.0722));
}

void main() {
	ivec2 size = textureSize(picture, 0);
	ivec2 at = ivec2(gl_FragCoord.xy);
	float value;
	if (at.y < size.y) {
		value = 16.0 + 219.0 * brightnessOf(texelFetch(picture, ivec2(at.x, size.y - 1 - at.y), 0).rgb);
	} else {
		// La media de cuatro píxeles: se lee justo en la esquina que comparten.
		vec2 corner = vec2(at.x / 2 * 2 + 1, size.y - 1 - (at.y - size.y) * 2);
		vec3 color = texture(picture, corner / vec2(size)).rgb;
		float brightness = brightnessOf(color);
		value = 128.0 + 224.0 * (at.x % 2 == 0 ? (color.b - brightness) / 1.8556 : (color.r - brightness) / 1.5748);
	}
	fragment = vec4(value / 255.0);
}
)";

// Los tres pasos del resplandor (bloom.h). `pixel` es lo que mide un punto de la imagen que se pinta. Primero, solo lo que más brilla.
inline constexpr const char* kBrightFragment = R"(
in vec2 vPoint;
uniform sampler2D picture;
uniform vec2 pixel;
out vec4 fragment;

void main() {
	vec3 total = vec3(0.0);
	for (int i = 0; i < 16; ++i) { // repartidos por todo el punto: si no, lo fino parpadearía al moverse
		vec3 color = texture(picture, vPoint + (vec2(i / 4, i % 4) / 4.0 - 0.375) * pixel).rgb;
		total += color * smoothstep(0.8, 1.0, max(color.r, max(color.g, color.b)));
	}
	fragment = vec4(total / 16.0, 1.0);
}
)";

// Encoge a la mitad: cada punto es la media de los que tiene alrededor.
inline constexpr const char* kShrinkFragment = R"(
in vec2 vPoint;
uniform sampler2D picture;
uniform vec2 pixel;
out vec4 fragment;

void main() {
	vec3 total = vec3(0.0);
	for (int i = 0; i < 4; ++i) {
		total += texture(picture, vPoint + (vec2(i / 2, i % 2) - 0.5) * pixel).rgb;
	}
	fragment = vec4(total / 4.0, 1.0);
}
)";

// Y estira al doble, difuminando otra vez, para que no se vean cuadros.
inline constexpr const char* kSpreadFragment = R"(
in vec2 vPoint;
uniform sampler2D picture;
uniform vec2 pixel;
out vec4 fragment;

void main() {
	vec3 total = vec3(0.0);
	for (int i = 0; i < 9; ++i) {
		vec2 step = vec2(i / 3 - 1, i % 3 - 1);
		total += (2.0 - abs(step.x)) * (2.0 - abs(step.y)) * texture(picture, vPoint + 2.0 * step * pixel).rgb;
	}
	fragment = vec4(total / 16.0, 1.0);
}
)";

} // namespace meshmaze::shaders
