#include "render/reflection.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace meshmaze {

namespace {

constexpr double kGlassDepth = 0.008; // lo que se separa el cristal de la pared
constexpr double kWaterDepth = 0.004; // y el agua del suelo
constexpr int kMargin = 12;			  // el agua se mueve: al borde, enseña un poco de lo de al lado

// Los charcos, en celdas: la mitad de lo que miden en x y en z.
constexpr std::array<double, 2> kPuddles[] = {{0.4, 0.28}, {0.3, 0.42}, {0.42, 0.38}, {0.26, 0.3}, {0.42, 0.24}, {0.34, 0.34}};

bool isSamePlane(const Mirror& a, const Mirror& b) {
	return a.axis == b.axis && a.side == b.side && std::abs(a.center[a.axis] - b.center[b.axis]) < 1e-6;
}

// El trozo de pantalla que ocupa. Vacío, con ancho o alto 0, si no se ve.
Viewport zoneOf(const Mirror& mirror, const Matrix& matrix, const Viewport& view) {
	double low[2] = {1, 1};
	double high[2] = {-1, -1};
	int behind = 0;
	for (const auto& [along, across] : {std::pair{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}) {
		const Vec3 place = projectPoint(matrix, pointOn(mirror, along, across));
		behind += place[2] < kNear ? 1 : 0;
		for (int axis = 0; axis < 2; ++axis) {
			low[axis] = std::min(low[axis], place[axis]);
			high[axis] = std::max(high[axis], place[axis]);
		}
	}
	if (behind == 4) {
		return {view.left, view.bottom, 0, 0};
	}
	if (behind > 0) {
		return view; // con una esquina detrás de los ojos no se sabe hasta dónde llega
	}
	const auto toPixels = [](double place, int size) { return static_cast<int>(std::lround((place + 1) / 2 * size)); };
	const int left = std::max(0, toPixels(low[0], view.width) - kMargin);
	const int right = std::min(view.width, toPixels(high[0], view.width) + kMargin);
	const int bottom = std::max(0, toPixels(low[1], view.height) - kMargin);
	const int top = std::min(view.height, toPixels(high[1], view.height) + kMargin);
	const bool isSeen = low[0] < 1 && high[0] > -1 && low[1] < 1 && high[1] > -1;
	return isSeen ? Viewport{view.left + left, view.bottom + bottom, right - left, top - bottom} : Viewport{view.left, view.bottom, 0, 0};
}

Viewport join(const Viewport& a, const Viewport& b) {
	const int left = std::min(a.left, b.left);
	const int bottom = std::min(a.bottom, b.bottom);
	return {left, bottom, std::max(a.left + a.width, b.left + b.width) - left, std::max(a.bottom + a.height, b.bottom + b.height) - bottom};
}

} // namespace

Mirror mirrorOf(const Maze& layout, const Prop& prop) {
	Mirror mirror;
	mirror.axis = axisOf(prop.wall);
	mirror.side = -signOf(prop.wall);
	mirror.center = centerOf(layout.cellOf(prop.cell));
	mirror.isWater = prop.kind == PropKind::Puddle;
	mirror.variant = prop.variant;
	mirror.center[mirror.axis] += signOf(prop.wall) * (0.5 - (mirror.isWater ? kWaterDepth : kGlassDepth));
	if (mirror.isWater) {
		mirror.center[1] += layout.raiseOf(prop.cell);
		static_assert(std::size(kPuddles) == 6); // tantos como dice countVariants
		mirror.halfAlong = kPuddles[prop.variant][0];
		mirror.halfAcross = kPuddles[prop.variant][1];
	} else {
		const MirrorShape shape = mirrorShapeOf(prop.variant);
		mirror.center[1] += shape.middle - 0.5;
		mirror.halfAlong = shape.halfWidth;
		mirror.halfAcross = shape.halfHeight;
		mirror.isOval = shape.isOval;
	}
	return mirror;
}

Mirror pondIn(const Maze& layout, const std::vector<Water>& waters, int cell, double rise) {
	Mirror mirror;
	mirror.axis = 1;
	mirror.center = centerOf(layout.cellOf(cell)) - Vec3{0, 0.5 - std::max(kWaterDepth, rise), 0};
	mirror.halfAlong = 0.5;
	mirror.halfAcross = 0.5;
	mirror.isWater = true;
	mirror.isPond = true;
	mirror.isToxic = isToxic(waters[cell]);
	for (std::size_t i = 0; i < mirror.bends.size(); ++i) {
		const Cell place = layout.cellOf(cell);
		const Bend bend = layout.bendAt(place[0] + static_cast<int>(i % 2), place[2] + static_cast<int>(i / 2));
		mirror.bends[i] = {bend.x * kBendStep, 0, bend.z * kBendStep};
	}
	constexpr int kSides[] = {East, West, South, North};
	for (std::size_t i = 0; i < mirror.shores.size(); ++i) {
		mirror.shores[i] = layout.hasLink(cell, kSides[i]) && waters[layout.neighborOf(cell, kSides[i])] != waters[cell];
	}
	return mirror;
}

Vec3 pointOn(const Mirror& mirror, double along, double across) {
	Vec3 point = mirror.center;
	point[mirror.axis == 0 ? 2 : 0] += along * mirror.halfAlong;
	point[mirror.axis == 1 ? 2 : 1] += across * mirror.halfAcross;
	for (std::size_t i = 0; i < mirror.bends.size(); ++i) {
		point = point + mirror.bends[i] * ((i % 2 == 1 ? 1 + along : 1 - along) * (i / 2 == 1 ? 1 + across : 1 - across) / 4);
	}
	return point;
}

double distanceTo(const Mirror& mirror, const Vec3& point) {
	return mirror.side * (point[mirror.axis] - mirror.center[mirror.axis]);
}

Vec3 reflectPoint(const Mirror& mirror, const Vec3& point) {
	Vec3 other = point;
	other[mirror.axis] = 2 * mirror.center[mirror.axis] - point[mirror.axis];
	return other;
}

Camera reflectCamera(const Mirror& mirror, const Camera& camera) {
	const Look& look = camera.look;
	const Look other = mirror.axis == 1 ? Look{look.yaw, -look.pitch} : Look{mirror.axis == 0 ? -look.yaw : std::numbers::pi - look.yaw, look.pitch};
	return {reflectPoint(mirror, camera.eye), other, camera.zoom, -camera.roll};
}

Matrix reflectedViewProjection(const Mirror& mirror, const Camera& camera, double aspect) {
	const Camera other = reflectCamera(mirror, camera);
	Matrix matrix = viewProjectionOf(other, aspect);
	// Un reflejo cambia la izquierda por la derecha; en el suelo, lo de arriba por lo de abajo.
	const int flipped = mirror.axis == 1 ? 1 : 0;
	for (int column = 0; column < 4; ++column) {
		matrix[column * 4 + flipped] *= -1;
	}
	// La fila de la profundidad se cambia para que lo más cercano que se dibuja sea el propio espejo. Hace falta saber cuánto se
	// alejan de él los puntos del fondo de la vista: el que más, en una de sus esquinas.
	const Basis basis = axesOf(other);
	const double tall = halfViewOf(camera);
	const double deepest = kFar * (mirror.side * basis.forward[mirror.axis] + std::abs(basis.right[mirror.axis]) * tall * aspect + std::abs(basis.up[mirror.axis]) * tall) + distanceTo(mirror, other.eye);
	const double scale = 2 * kFar / std::max(deepest, 1e-3);
	for (int column = 0; column < 4; ++column) {
		const double plane = column == 3 ? -mirror.side * mirror.center[mirror.axis] : column == mirror.axis ? mirror.side : 0;
		matrix[column * 4 + 2] = static_cast<float>(scale * plane - matrix[column * 4 + 3]);
	}
	return matrix;
}

std::vector<Reflection> listReflections(const std::vector<Mirror>& mirrors, const Camera& camera, const Viewport& view) {
	const Matrix matrix = viewProjectionOf(camera, static_cast<double>(view.width) / view.height);
	std::vector<int> order;
	for (int i = 0; i < static_cast<int>(mirrors.size()); ++i) {
		if (mirrors[i].isInSight && distanceTo(mirrors[i], camera.eye) > 0) {
			order.push_back(i);
		}
	}
	std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return length(mirrors[a].center - camera.eye) < length(mirrors[b].center - camera.eye); });

	std::vector<Reflection> reflections;
	for (const int i : order) {
		const Viewport zone = zoneOf(mirrors[i], matrix, view);
		if (zone.width <= 0 || zone.height <= 0) {
			continue;
		}
		const auto same = std::find_if(reflections.begin(), reflections.end(), [&](const Reflection& other) { return isSamePlane(mirrors[other.mirrors[0]], mirrors[i]); });
		if (same != reflections.end()) {
			same->mirrors.push_back(i);
			same->zone = join(same->zone, zone);
		} else if (static_cast<int>(reflections.size()) < kMostReflections) {
			reflections.push_back({{i}, zone});
		}
	}
	return reflections;
}

} // namespace meshmaze
