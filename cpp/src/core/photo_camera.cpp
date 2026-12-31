#include "core/photo_camera.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr Body kCameraBody = {0.1, 0.1, 0.1, false}; // menor que cualquiera: cabe allí donde estén los ojos de quien juega
constexpr double kPace = 0.45;						 // de lo que se vuela en la partida: para encuadrar se va despacio
constexpr double kSteepest = 1.55;
constexpr double kWidest = 0.7;
constexpr double kNearest = 4;

} // namespace

void PhotoCamera::turn(double yaw, double pitch) {
	m_look.yaw += yaw;
	m_look.pitch = std::clamp(m_look.pitch + pitch, -kSteepest, kSteepest);
}

void PhotoCamera::fly(const Maze& walls, const PlayerInput& input, double seconds) {
	const Basis basis = basisOf(m_look);
	const Vec3 way = basis.forward * input.forward + basis.right * input.right + Vec3{0, static_cast<double>(input.up) - input.down, 0};
	const Vec3 next = stepFlight(walls, m_eye, way, kPace * std::min(1.0, length(way)), seconds, false, kCameraBody);
	// En el límite se queda quieta, pero puede volver.
	if (const double away = length(next - m_home); away <= m_reach || away < length(m_eye - m_home)) {
		m_eye = next;
	}
}

void PhotoCamera::zoomBy(double steps) {
	m_zoom = std::clamp(m_zoom * std::exp(0.12 * steps), kWidest, kNearest);
}

} // namespace meshmaze
