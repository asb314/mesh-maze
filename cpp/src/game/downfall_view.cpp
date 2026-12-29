#include "game/downfall_view.h"

#include "core/missile.h"
#include "core/session.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr double kFallShare = 0.4;	   // qué parte del tiempo está cayendo; el resto, en el suelo
constexpr double kLeastSeconds = 0.35; // lo que se ve siempre
constexpr double kHitSeconds = 0.35;
constexpr double kLyingHeight = 0.09;  // los ojos, sobre el suelo
constexpr double kLyingRoll = 1.25;	   // radianes: casi de lado
constexpr double kAdriftDrop = 0.12;   // flotando
constexpr double kAdriftRoll = 0.6;

} // namespace

void DownfallView::start(const Scene& scene, const Downfall& downfall, double seconds, bool hasBlood) {
	m_scene = scene;
	m_from = scene.camera;
	m_floor = downfall.body[1] - 0.5;
	m_isAdrift = downfall.isAdrift;
	m_isBurst = downfall.isBurst;
	m_age = 0;
	m_length = seconds;
	m_scene.flash = 0;
	m_scene.front.clear(); // la flecha del camino
	m_scene.wound = hasBlood ? 1 : 0;
	std::erase_if(m_scene.figures, [](const Figure& figure) { return figure.isOnFace; }); // el arma
	place();
}

double DownfallView::fallen() const {
	return std::min(1.0, m_age / (m_length * (m_isAdrift ? 1 : kFallShare)));
}

bool DownfallView::update(double seconds) {
	const bool wasUp = fallen() < 1;
	m_age += seconds;
	m_scene.time += seconds;
	// Las chispas y las explosiones acaban; los demás se quedan como estaban: es solo un momento.
	for (Figure& figure : m_scene.figures) {
		figure.age += figure.age >= 0 ? seconds : 0;
	}
	std::erase_if(m_scene.figures, [](const Figure& figure) {
		return (figure.kind == FigureKind::Impact && figure.age > kImpactSeconds) || ((figure.kind == FigureKind::Barrel || figure.kind == FigureKind::Missile) && figure.age > kBlastSeconds);
	});
	place();
	return wasUp && fallen() >= 1 && !m_isAdrift;
}

void DownfallView::skip() {
	if (m_age > kLeastSeconds) {
		stop();
	}
}

double DownfallView::flash() const {
	return std::max(0.0, 1 - m_age / kHitSeconds);
}

void DownfallView::place() {
	const double share = fallen();
	const double drop = m_isAdrift ? kAdriftDrop : std::max(0.0, m_from.eye[1] - m_floor - kLyingHeight);
	Camera& camera = m_scene.camera;
	camera.eye[1] = m_from.eye[1] - drop * share * share; // cada vez más deprisa
	camera.roll = (m_isAdrift ? kAdriftRoll : kLyingRoll) * share * share * (3 - 2 * share);
	camera.look.pitch = m_from.look.pitch * (1 - share);
	const double dark = std::clamp((m_age / m_length - 0.3) / 0.7, 0.0, 1.0);
	m_scene.blackout = dark * dark;
	for (Figure& figure : m_scene.reflectedFigures) {
		if (figure.kind == FigureKind::Player) {
			figure.age = m_age; // en un espejo también cae
			figure.isBurst = m_isBurst;
		}
	}
}

} // namespace meshmaze
