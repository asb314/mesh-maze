#include "core/ghost.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <sstream>

namespace meshmaze {

namespace {

constexpr double kPointSeconds = 0.1;
constexpr std::size_t kMostPoints = 9000; // un cuarto de hora
constexpr const char* kHeader = "mesh-maze-ghost 1";
// De un punto al siguiente nadie anda tanto: ha sido un teletransporte, o lo han mandado al principio.
constexpr double kJumpLength = 0.7;
constexpr double kStrideSpeed = 1.2; // celdas por segundo a las que ya da pasos enteros
// En el fichero todo va en centésimas.
constexpr double kPrecision = 100;

} // namespace

void GhostTrack::record(const Session& session) {
	Vec3 position = session.position();
	if (session.hasGravity()) {
		position[1] += 0.5 - kWalkBody.below; // de los ojos a media altura de la celda, contando desde los pies
	}
	// Si el reloj ha saltado, por una pista, el fantasma se queda quieto ese rato.
	while (static_cast<double>(m_points.size()) * kPointSeconds <= session.seconds() && !isTooLong()) {
		add(position, session.look().yaw);
	}
}

void GhostTrack::add(const Vec3& position, double yaw) {
	const double step = m_points.empty() ? 0 : length(position - m_points.back().position);
	const double walked = m_points.empty() ? 0 : m_points.back().walked;
	m_points.push_back({position, yaw, walked + (step < kJumpLength ? step : 0)});
}

double GhostTrack::seconds() const {
	return static_cast<double>(m_points.size()) * kPointSeconds;
}

bool GhostTrack::isTooLong() const {
	return m_points.size() > kMostPoints;
}

std::optional<Stance> GhostTrack::stanceAt(double seconds) const {
	const double place = std::max(0.0, seconds) / kPointSeconds;
	const auto index = static_cast<std::size_t>(place);
	if (index + 1 >= m_points.size()) {
		return std::nullopt;
	}
	const Point& from = m_points[index];
	const Point& to = m_points[index + 1];
	if (length(to.position - from.position) >= kJumpLength) {
		return Stance{from.position, from.yaw, from.walked, 0};
	}
	const double part = place - static_cast<double>(index);
	const double turn = std::remainder(to.yaw - from.yaw, 2 * std::numbers::pi); // por el lado más corto
	Stance stance;
	stance.position = from.position + (to.position - from.position) * part;
	stance.yaw = from.yaw + turn * part;
	stance.walked = from.walked + (to.walked - from.walked) * part;
	stance.stride = std::min(1.0, (to.walked - from.walked) / kPointSeconds / kStrideSpeed);
	return stance;
}

std::string GhostTrack::toText(const std::string& levelId) const {
	std::ostringstream text;
	text << kHeader << '\n' << levelId << '\n';
	const auto round = [](double value) { return std::lround(value * kPrecision); };
	for (const Point& point : m_points) {
		text << round(point.position[0]) << ' ' << round(point.position[1]) << ' ' << round(point.position[2]) << ' ' << round(point.yaw) << '\n';
	}
	return text.str();
}

std::optional<GhostTrack> GhostTrack::fromText(const std::string& text, const std::string& levelId) {
	std::istringstream lines(text);
	std::string header;
	std::string id;
	std::getline(lines, header);
	std::getline(lines, id);
	if (header != kHeader || id != levelId) {
		return std::nullopt;
	}
	GhostTrack track;
	Vec3 position = {};
	double yaw = 0;
	while (!track.isTooLong() && lines >> position[0] >> position[1] >> position[2] >> yaw) {
		track.add(position * (1 / kPrecision), yaw / kPrecision);
	}
	return track.m_points.empty() ? std::nullopt : std::optional(track);
}

} // namespace meshmaze
