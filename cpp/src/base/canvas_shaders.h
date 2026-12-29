#pragma once

// Los sombreadores de los menús, el marcador y el texto. En render/shaders.h se explica qué es un sombreador.
namespace meshmaze::shaders {

// Un rectángulo en píxeles. No necesita datos de vértices: las cuatro esquinas salen de gl_VertexID.
inline constexpr const char* kCanvasVertex = R"(
uniform vec4 box;       // x, y, ancho y alto
uniform vec2 viewport;
out vec2 vPoint;        // punto del rectángulo, de 0 a 1

void main() {
	vPoint = vec2(gl_VertexID / 2, gl_VertexID % 2);
	vec2 pixel = box.xy + vPoint * box.zw;
	// En OpenGL la pantalla va de -1 a 1 y la y crece hacia arriba.
	gl_Position = vec4(pixel.x / viewport.x * 2.0 - 1.0, 1.0 - pixel.y / viewport.y * 2.0, 0.0, 1.0);
}
)";

inline constexpr const char* kCanvasFragment = R"(
in vec2 vPoint;
uniform vec4 box;
uniform vec4 color;
uniform float radius;   // esquinas redondeadas
uniform int shape;      // 0, un rectángulo; 1, un texto; 2, una punta de flecha; 3, un triángulo; 4, cuatro lados cualesquiera
uniform vec4 ends[2];   // sus puntos, dos en cada uno
uniform vec2 aim;       // hacia dónde señala
uniform sampler2D letters;
out vec4 fragment;

void main() {
	if (shape == 1) {
		fragment = vec4(color.rgb, color.a * texture(letters, vPoint).a);
		return;
	}
	if (shape == 2) {
		// Alargada y con una muesca detrás: un triángulo de lados iguales parece señalar a tres sitios. La distancia a los lados y a la muesca.
		vec2 place = (vPoint - 0.5) * box.zw;
		float size = 0.5 * box.z - 1.0;
		float along = dot(place, aim);
		float across = abs(dot(place, vec2(-aim.y, aim.x)));
		float outside = max((-along - 0.34 * size - 0.5 * across) / 1.12, dot(vec2(along - size, across), vec2(0.404, 0.915)));
		fragment = vec4(color.rgb, color.a * clamp(0.5 - outside, 0.0, 1.0));
		return;
	}
	if (shape == 3) {
		vec2 place = (vPoint - 0.5) * box.zw;
		float outside = max(0.866 * abs(place.x) - 0.5 * place.y, place.y) - 0.5 * (0.5 * box.z - 1.0);
		fragment = vec4(color.rgb, color.a * clamp(0.5 - outside, 0.0, 1.0));
		return;
	}
	if (shape == 4) {
		vec2 place = box.xy + vPoint * box.zw;
		vec2 points[4] = vec2[4](ends[0].xy, ends[0].zw, ends[1].xy, ends[1].zw);
		float outside = -1e6; // lo que se sale del lado del que más
		for (int i = 0; i < 4; ++i) {
			vec2 way = points[(i + 1) % 4] - points[i];
			vec2 away = place - points[i];
			outside = max(outside, (way.y * away.x - way.x * away.y) / max(length(way), 1e-3));
		}
		fragment = vec4(color.rgb, color.a * clamp(0.5 - outside, 0.0, 1.0));
		return;
	}
	// Distancia al borde redondeado: negativa dentro y positiva fuera.
	vec2 fromCenter = abs(vPoint - 0.5) * box.zw;
	vec2 beyond = fromCenter - box.zw * 0.5 + radius;
	float distance = length(max(beyond, 0.0)) + min(max(beyond.x, beyond.y), 0.0) - radius;
	fragment = vec4(color.rgb, color.a * clamp(0.5 - distance, 0.0, 1.0));
}
)";

} // namespace meshmaze::shaders
