#include "game/mask_view.h"

#include "base/canvas_shaders.h"

namespace meshmaze {

namespace {

// La goma, los dos cristales redondos con su aro, y el vaho, que va y viene al respirar.
// Usa kCanvasVertex, con la ventana entera en `box`.
constexpr const char* kMaskFragment = R"(
in vec2 vPoint;
uniform vec4 box;
uniform float share;    // 0, quitada, y 1, puesta: al ponérsela, los cristales se acercan a los ojos
uniform float time;
out vec4 fragment;

const float LENS = 0.55; // el radio de un cristal: todo va en alturas de ventana

void main() {
	float aspect = box.z / box.w;
	vec2 at = (vPoint - 0.5) * vec2(aspect, 1.0) / mix(2.6, 1.0, share); // hacia abajo, positivo
	vec2 fromLens = vec2(abs(at.x) - 0.2 * aspect, at.y);
	float beyond = length(fromLens) - LENS; // negativo dentro del cristal

	// El vaho, por abajo y a manchas, y unos arañazos.
	float breath = 0.5 + 0.5 * sin(1.9 * time);
	float patches = 0.5 + 0.25 * sin(7.0 * at.x + 3.0 * at.y) * sin(9.0 * at.y - 2.0 * at.x) + 0.25 * sin(17.0 * at.x - 11.0 * at.y);
	float haze = 0.06 + (0.12 + 0.3 * breath) * smoothstep(-0.05, 0.6, at.y + 0.12 * patches);
	float scratch = smoothstep(0.995, 1.0, sin(dot(at, vec2(23.0, 14.0)) + 1.5 * sin(4.0 * at.y))) * smoothstep(0.5, 1.0, sin(dot(at, vec2(-6.0, 9.0)) + 2.0));
	haze += 0.12 * scratch;
	vec4 paint = vec4(0.5, 0.56, 0.5, 1.0) * haze; // ya multiplicado por su opacidad

	float shade = 0.85 * smoothstep(-0.2, 0.0, beyond); // cerca del borde, la sombra de la goma
	paint = vec4(paint.rgb * (1.0 - shade), paint.a * (1.0 - shade) + shade);

	float pixel = 1.5 / box.w;
	vec2 way = fromLens / max(length(fromLens), 1e-4);
	float ring = smoothstep(0.0, 0.006, beyond) * smoothstep(0.03, 0.02, beyond);
	vec3 rubber = vec3(0.022, 0.025, 0.022) + ring * (vec3(0.1, 0.105, 0.09) + 0.09 * dot(way, vec2(-0.6, -0.8)));
	paint = mix(paint, vec4(rubber, 1.0), smoothstep(-pixel, pixel, beyond));
	fragment = vec4(paint.rgb / max(paint.a, 1e-4), paint.a * min(1.0, 4.0 * share));
}
)";

} // namespace

MaskView::MaskView() : m_program(std::string(shaders::kVersion) + shaders::kCanvasVertex, std::string(shaders::kVersion) + kMaskFragment) {}

void MaskView::draw(Canvas& canvas, float share, double seconds) const {
	if (share <= 0) {
		return;
	}
	m_program.use();
	m_program.set("share", share);
	m_program.set("time", static_cast<float>(seconds));
	canvas.drawEffect(m_program);
}

} // namespace meshmaze
