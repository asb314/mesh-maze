#include "editor/level_camera.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace meshmaze {

namespace {

constexpr double kNearestZoom = 0.2;
constexpr double kFarthestZoom = 2.5;
constexpr double kCloseUp = 7;			// en celdas: desde aquí se ve bien lo que hay en una
constexpr double kSteepest = -std::numbers::pi / 2;
constexpr double kFlattest = -0.25; // lo más tumbada que se puede mirar la maqueta: por debajo del corte no se vería
constexpr double kSectionYaw = 1.1; // y lo que se puede girar una sección, para no verla por detrás
constexpr double kSectionPitch = 0.9;
constexpr double kSectionRise = 0.2; // y desde debajo del suelo solo se vería el suelo
constexpr double kCutPlace = 0.96;	// la parte de la celda que se deja: justo hasta antes de la pared o del techo
constexpr double kLens = 5;			// así se aplana: desde más lejos, y con más aumento
constexpr double kFarthestEye = 150; // sin pasar de kFar

double yawOf(LevelView view) {
	return view == LevelView::Side ? -std::numbers::pi / 2 : 0;
}

} // namespace

void LevelCamera::place(const Cell& size, int floor, double aspect) {
	m_size = size;
	m_floor = floor;
	m_aspect = aspect;
}

void LevelCamera::setModel(bool isModel) {
	m_isModel = isModel;
	turn(0, 0); // una maqueta no se puede mirar desde tan abajo
}

void LevelCamera::setView(LevelView view) {
	if (view == LevelView::Free) {
		reset();
		return;
	}
	if (m_isModel && !isSection()) {
		m_offset[1] = m_floor + 0.5 - m_size[1] / 2.0;
	}
	m_view = view;
	m_isFlat = true;
	if (!isNear()) { // entero y en medio, por la fila de antes; si se miraba de cerca, se sigue ahí
		m_zoom = 1;
		const double kept = m_offset[cutAxis()];
		m_offset = {0, 0, 0};
		m_offset[cutAxis()] = kept;
	}
	m_look = {yawOf(view), view == LevelView::Top ? kSteepest : 0};
}

void LevelCamera::reset() {
	m_view = LevelView::Free;
	m_isFlat = false;
	const bool isLow = m_size[1] * 3 <= std::min(m_size[0], m_size[2]);
	m_look = {0.55, isLow ? -1.2 : -0.6};
	m_zoom = 1;
	m_offset = {0, 0, 0};
	m_isCentered = false;
}

void LevelCamera::turn(double yaw, double pitch) {
	if (yaw != 0 || pitch != 0) {
		m_isFlat = false;
		m_view = isSection() ? m_view : LevelView::Free;
	}
	m_look.yaw += yaw;
	m_look.pitch += pitch;
	if (isSection()) {
		m_look.yaw = std::clamp(m_look.yaw, yawOf(m_view) - kSectionYaw, yawOf(m_view) + kSectionYaw);
		m_look.pitch = std::clamp(m_look.pitch, -kSectionPitch, kSectionRise);
	} else {
		m_look.pitch = std::clamp(m_look.pitch, kSteepest, m_isModel ? kFlattest : -kSteepest);
	}
}

void LevelCamera::slide(double right, double up) {
	const double tall = 2 * distance() * halfViewOf({}); // lo que se ve de arriba abajo
	const Vec3 aside = {std::cos(m_look.yaw), 0, std::sin(m_look.yaw)};
	const bool isStanding = m_view == LevelView::Front || m_view == LevelView::Side;
	const Vec3 ahead = isStanding ? Vec3{0, 1, 0} : Vec3{std::sin(m_look.yaw), 0, -std::cos(m_look.yaw)};
	const Vec3 way = aside * (right * tall) + ahead * (up * tall);
	for (int axis = 0; axis < 3; ++axis) {
		if (!isStanding || axis != cutAxis()) { // sin cambiar de fila
			m_offset[axis] = std::clamp(m_offset[axis] + way[axis], -m_size[axis] / 2.0, m_size[axis] / 2.0); // ni perderlo de vista
		}
	}
}

void LevelCamera::zoom(double factor) {
	m_zoom = std::clamp(m_zoom * factor, kNearestZoom, kFarthestZoom);
}

void LevelCamera::center(const Cell& cell) {
	m_isCentered = true;
	for (int axis = 0; axis < 3; ++axis) {
		m_offset[axis] = cell[axis] + 0.5 - m_size[axis] / 2.0;
	}
}

void LevelCamera::approach(const Cell& cell) {
	center(cell);
	zoom(std::min(1.0, kCloseUp / distance()));
}

Cell LevelCamera::pivot() const {
	Cell cell;
	for (int axis = 0; axis < 3; ++axis) {
		cell[axis] = std::clamp(static_cast<int>(std::floor(m_size[axis] / 2.0 + m_offset[axis])), 0, m_size[axis] - 1);
	}
	if (cutAxis() == 1) {
		cell[1] = std::clamp(m_floor, 0, m_size[1] - 1);
	}
	return cell;
}

std::optional<Cut> LevelCamera::cut() const {
	return m_isModel ? std::optional(Cut{cutAxis(), slice() + kCutPlace}) : std::nullopt;
}

void LevelCamera::moveSlice(int step) {
	const int axis = cutAxis();
	m_offset[axis] = std::clamp(slice() + step, 0, m_size[axis] - 1) + 0.5 - m_size[axis] / 2.0;
}

// A esta distancia se ve entero. En perspectiva, se gire hacia donde se gire: cabe el círculo, o la bola, en la que está metido.
double LevelCamera::distance() const {
	const double tall = halfViewOf({});
	const auto halfOf = [&](int axis) { return m_size[axis] / 2.0; };
	if (m_view == LevelView::Free && m_isModel) {
		const double radius = std::hypot(halfOf(0), halfOf(2));
		const double lean = std::cos(m_look.pitch); // de canto, la parte de delante queda más cerca
		const double forHeight = std::abs(std::sin(m_look.pitch)) / tall + lean;
		const double forWidth = std::hypot(1 / (tall * m_aspect), lean);
		return (radius * std::max(forHeight, forWidth) + 0.7) * m_zoom;
	}
	if (m_view == LevelView::Free) {
		return length({halfOf(0), halfOf(1), halfOf(2)}) / std::sin(kFieldOfView / 2) / std::min(1.0, m_aspect) * m_zoom;
	}
	const double width = halfOf(m_view == LevelView::Side ? 2 : 0) / m_aspect;
	const double height = halfOf(m_view == LevelView::Top ? 2 : 1);
	const double depth = m_isModel ? 0.5 : halfOf(cutAxis()); // que quepa también lo de delante, que se ve un poco más grande
	return (std::max(width, height) * 1.12 / tall + depth / kLens) * m_zoom;
}

Vec3 LevelCamera::target() const {
	Vec3 target = Vec3{m_size[0] / 2.0, m_size[1] / 2.0, m_size[2] / 2.0} + m_offset;
	if (m_isModel) {
		const int axis = cutAxis();
		target[axis] = slice() + (axis == 1 ? 0.3 : 0.5);
	}
	return target;
}

Camera LevelCamera::camera() const {
	const double away = distance();
	const double lens = m_isFlat ? std::clamp(kFarthestEye / away, 1.0, kLens) : 1;
	Camera camera = {target() - basisOf(m_look).forward * (away * lens), m_look, lens};
	if (const std::optional<Cut> cut = this->cut()) {
		camera.eye[cut->axis] = std::max(camera.eye[cut->axis], cut->place + 0.2);
	}
	return camera;
}

std::optional<Vec3> LevelCamera::pointAt(double x, double y, int axis, double place) const {
	const Camera camera = this->camera();
	const Basis basis = basisOf(camera.look);
	const double tall = halfViewOf(camera);
	const Vec3 way = basis.forward + basis.right * (x * tall * m_aspect) + basis.up * (y * tall);
	if (way[axis] > -1e-3) {
		return std::nullopt; // no baja hasta ahí
	}
	return camera.eye + way * ((place - camera.eye[axis]) / way[axis]);
}

} // namespace meshmaze
