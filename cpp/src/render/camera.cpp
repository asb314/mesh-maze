#include "render/camera.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

Basis axesOf(const Camera& camera) {
	const Basis basis = basisOf(camera.look);
	if (camera.roll == 0) {
		return basis;
	}
	const double across = std::cos(camera.roll);
	const double down = std::sin(camera.roll);
	return {basis.forward, basis.right * across - basis.up * down, basis.up * across + basis.right * down};
}

double halfViewOf(const Camera& camera) {
	return std::tan(kFieldOfView / 2) / camera.zoom;
}

Matrix viewProjectionOf(const Camera& camera, double aspect) {
	const Basis basis = axesOf(camera);
	const double scale = 1 / halfViewOf(camera);
	const double depth = (kFar + kNear) / (kFar - kNear);
	const double depthOffset = -2 * kFar * kNear / (kFar - kNear);
	Matrix matrix;
	for (int column = 0; column < 4; ++column) {
		// Las tres primeras columnas giran; la cuarta desplaza hasta poner el ojo en el origen.
		const auto pick = [&](const Vec3& axis) { return column < 3 ? axis[column] : -dot(axis, camera.eye); };
		matrix[column * 4] = static_cast<float>(pick(basis.right) * scale / aspect);
		matrix[column * 4 + 1] = static_cast<float>(pick(basis.up) * scale);
		matrix[column * 4 + 2] = static_cast<float>(pick(basis.forward) * depth + (column == 3 ? depthOffset : 0));
		matrix[column * 4 + 3] = static_cast<float>(pick(basis.forward));
	}
	return matrix;
}

void clipAt(Matrix& matrix, const Camera& camera, double aspect, int axis, int side, double place) {
	// Se cambia la fila de la profundidad. Hace falta saber cuánto se alejan del plano los puntos del fondo de la vista: el que más, en una
	// de sus esquinas.
	const Basis basis = axesOf(camera);
	const double tall = halfViewOf(camera);
	const double deepest = kFar * (side * basis.forward[axis] + std::abs(basis.right[axis]) * tall * aspect + std::abs(basis.up[axis]) * tall) + side * (camera.eye[axis] - place);
	const double scale = 2 * kFar / std::max(deepest, 1e-3);
	for (int column = 0; column < 4; ++column) {
		const double plane = column == 3 ? -side * place : column == axis ? side : 0;
		matrix[column * 4 + 2] = static_cast<float>(scale * plane - matrix[column * 4 + 3]);
	}
}

Vec3 projectPoint(const Matrix& viewProjection, const Vec3& point) {
	const auto project = [&](int row) {
		return viewProjection[row] * point[0] + viewProjection[row + 4] * point[1] + viewProjection[row + 8] * point[2] + viewProjection[row + 12];
	};
	const double w = project(3);
	const double away = std::max(std::abs(w), 1e-6);
	return {project(0) / away, project(1) / away, w};
}

} // namespace meshmaze
