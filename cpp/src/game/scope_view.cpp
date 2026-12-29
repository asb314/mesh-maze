#include "game/scope_view.h"

#include "base/canvas_shaders.h"

namespace meshmaze {

namespace {

// Usa kCanvasVertex, con la ventana entera en `box`.
constexpr const char* kScopeFragment = R"(
in vec2 vPoint;
uniform vec4 box;
uniform float share; // 0, lejos del ojo, y 1, pegada a él
uniform float kick;  // al disparar, la mira salta: de 0 a 1
uniform vec4 crossColor;
out vec4 fragment;

const float LENS = 0.46; // el radio del cristal: todo va en alturas de ventana

void main() {
	float pixel = 1.0 / box.w;
	vec2 at = (vPoint - 0.5) * vec2(box.z / box.w, 1.0); // hacia abajo, positivo
	float size = LENS * mix(2.6, 1.0, share) * (1.0 - 0.06 * kick);
	vec2 fromLens = at - vec2(0.0, 0.05 * kick);
	float beyond = length(fromLens) - size; // negativo dentro del cristal

	// Cerca del borde, el cristal se oscurece. Fuera todo es negro, con un aro de metal que apenas brilla.
	vec4 paint = vec4(0.0, 0.0, 0.0, 0.9 * smoothstep(-0.1, 0.0, beyond));
	float ring = smoothstep(0.004, 0.012, beyond) * smoothstep(0.03, 0.016, beyond);
	vec3 metal = ring * (vec3(0.05, 0.055, 0.06) + 0.06 * dot(fromLens / max(length(fromLens), 1e-4), vec2(-0.6, -0.8)));
	paint = mix(paint, vec4(metal, 1.0), smoothstep(-pixel, pixel, beyond));

	// La cruz: fina en el medio, para que no tape, y gruesa por los lados y por abajo. Y una marca cada poco. Con un borde oscuro, para que
	// se vea también sobre algo claro.
	vec2 side = abs(at);
	float along = max(side.x, side.y);
	float across = min(side.x, side.y);
	bool isAbove = at.y < 0.0 && side.y > side.x;
	float wide = !isAbove && along > 0.24 ? 0.0035 : 0.0;
	float line = smoothstep(wide + 1.2 * pixel, wide + 0.4 * pixel, across) * step(0.008, along);
	float edge = smoothstep(wide + 3.0 * pixel, wide + pixel, across) * step(0.007, along);
	float mark = abs(fract(along / 0.04 + 0.5) - 0.5) * 0.04;
	line = max(line, along > 0.03 && along < 0.22 ? smoothstep(1.4 * pixel, 0.6 * pixel, mark) * step(across, 0.007) : 0.0);
	line = max(line, smoothstep(0.0022 + pixel, 0.0022, length(at))); // y el punto del centro, que es adonde va el tiro
	line *= step(beyond, 0.0) * share;
	paint.a = max(paint.a, 0.45 * edge * step(beyond, 0.0) * share);
	vec4 ink = vec4(crossColor.rgb, line);
	float alpha = ink.a + paint.a * (1.0 - ink.a);
	fragment = vec4((ink.rgb * ink.a + paint.rgb * paint.a * (1.0 - ink.a)) / max(alpha, 1e-4), alpha * min(1.0, 4.0 * share));
}
)";

} // namespace

ScopeView::ScopeView() : m_program(std::string(shaders::kVersion) + shaders::kCanvasVertex, std::string(shaders::kVersion) + kScopeFragment) {}

void ScopeView::draw(Canvas& canvas, float share, float kick, const Rgba& cross) const {
	if (share <= 0) {
		return;
	}
	m_program.use();
	m_program.set("share", share);
	m_program.set("kick", kick);
	m_program.set("crossColor", cross.r, cross.g, cross.b, cross.a);
	canvas.drawEffect(m_program);
}

} // namespace meshmaze
