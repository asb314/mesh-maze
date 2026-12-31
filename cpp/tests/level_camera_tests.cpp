#include "editor/level_camera.h"

#include "core/random.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>

using namespace meshmaze;

namespace {

constexpr Cell kSize = {13, 4, 9};
constexpr LevelView kViews[] = {LevelView::Free, LevelView::Top, LevelView::Front, LevelView::Side};

LevelCamera cameraAt(LevelView view, bool isModel = true, const Cell& size = kSize, double aspect = 1.3) {
	LevelCamera camera;
	camera.place(size, 1, aspect);
	camera.setModel(isModel);
	camera.reset();
	camera.setView(view);
	return camera;
}

} // namespace

TEST_CASE("Cada vista enseña el nivel entero, sea como sea") {
	Random random("vistas");
	for (int i = 0; i < 400; ++i) {
		const Cell size = {2 + random.below(23), 1 + random.below(6), 2 + random.below(23)};
		const double aspect = 0.8 + 0.1 * random.below(15);
		for (const LevelView view : kViews) {
			const LevelCamera camera = cameraAt(view, random.below(2) == 0, size, aspect);
			const Matrix matrix = viewProjectionOf(camera.camera(), aspect);
			const std::optional<Cut> cut = camera.cut();
			for (int corner = 0; corner < 8; ++corner) {
				Vec3 point;
				for (int axis = 0; axis < 3; ++axis) {
					point[axis] = corner >> axis & 1 ? size[axis] : 0;
				}
				if (cut && cut->axis == 1) { // de la maqueta, la planta que se ve
					point[1] = cut->place - (corner >> 1 & 1);
				} else if (cut) {
					point[cut->axis] = std::min(point[cut->axis], cut->place);
				}
				const auto [x, y, distance] = projectPoint(matrix, point);
				CHECK(distance > 0);
				CHECK(distance < kFar);
				CHECK(std::abs(x) <= 1.02);
				CHECK(std::abs(y) <= 1.02);
			}
		}
	}
}

TEST_CASE("En las vistas planas, lo de lejos se ve casi igual de grande que lo de cerca") {
	const LevelCamera front = cameraAt(LevelView::Front);
	const Matrix matrix = viewProjectionOf(front.camera(), 1.3);
	const auto widthAt = [&](double z) { return projectPoint(matrix, {7, 2, z})[0] - projectPoint(matrix, {6, 2, z})[0]; };
	CHECK(widthAt(0) > 0.85 * widthAt(front.cut()->place));
}

TEST_CASE("Lo que se señala en el 3D es lo que se dibuja en ese punto") {
	Random random("puntos");
	for (const LevelView view : kViews) {
		LevelCamera camera = cameraAt(view);
		for (int i = 0; i < 100; ++i) {
			camera.turn(0.1 * (random.below(5) - 2), 0.1 * (random.below(5) - 2));
			const Cut cut = *camera.cut();
			Vec3 point = {0.1 * random.below(130), 0.1 * random.below(40), 0.1 * random.below(90)};
			point[cut.axis] = cut.place;
			const auto [x, y, distance] = projectPoint(viewProjectionOf(camera.camera(), 1.3), point);
			const std::optional<Vec3> found = camera.pointAt(x, y, cut.axis, cut.place);
			REQUIRE(found);
			CHECK(length(*found - point) < 1e-3);
		}
	}
}

TEST_CASE("Una sección se corta por la fila o la columna que se mira, y se mueve de una en una") {
	LevelCamera camera = cameraAt(LevelView::Front);
	CHECK(camera.isSection());
	CHECK(camera.slice() == 4);
	CHECK(camera.cut()->axis == 2);
	camera.moveSlice(1);
	CHECK(camera.slice() == 5);
	camera.moveSlice(100);
	CHECK(camera.slice() == kSize[2] - 1);
	camera.approach({3, 2, 1});
	CHECK(camera.slice() == 1);
	camera.slide(0.3, 0.2); // a un lado y hacia arriba: sin cambiar de fila
	CHECK(camera.slice() == 1);
	camera.approach({3, 2, 1});
	camera.setView(LevelView::Side);
	CHECK(camera.cut()->axis == 0);
	CHECK(camera.slice() == 3);
	CHECK(camera.pivot() == Cell{3, 2, 1});
}

TEST_CASE("Al girar una sección se sigue viendo por delante; al girar la vista desde arriba, deja de ser plana") {
	Random random("giros");
	for (const LevelView view : {LevelView::Front, LevelView::Side}) {
		LevelCamera camera = cameraAt(view);
		for (int i = 0; i < 300; ++i) {
			camera.turn(random.below(7) - 3, random.below(7) - 3);
			camera.zoom(random.below(2) == 0 ? 0.7 : 1.4);
			camera.moveSlice(random.below(3) - 1);
			const Cut cut = *camera.cut();
			CHECK(camera.view() == view);
			CHECK(camera.camera().eye[cut.axis] > cut.place);
		}
	}
	LevelCamera camera = cameraAt(LevelView::Top);
	camera.turn(0, 0);
	CHECK(camera.view() == LevelView::Top);
	CHECK(camera.camera().zoom > 1);
	camera.turn(0.1, 0);
	CHECK(camera.view() == LevelView::Free);
	CHECK(camera.camera().zoom == 1);
}

TEST_CASE("Con solo las líneas no se corta nada, y se pueden mirar desde abajo") {
	LevelCamera camera = cameraAt(LevelView::Front, false);
	CHECK_FALSE(camera.cut());
	CHECK_FALSE(camera.isSection());
	camera.turn(0.2, 0.9);
	CHECK(camera.view() == LevelView::Free);
	CHECK(camera.camera().look.pitch > 0.5);
	camera.setModel(true); // una maqueta, no: por debajo del corte no se vería
	CHECK(camera.camera().look.pitch < 0);
	CHECK(camera.camera().eye[1] > camera.cut()->place);
}

TEST_CASE("Al cambiar de vista desde lejos se ve entero; desde cerca, se sigue mirando lo mismo") {
	LevelCamera camera = cameraAt(LevelView::Front);
	camera.moveSlice(3);
	camera.setView(LevelView::Side);
	CHECK(camera.pivot() == Cell{6, 2, 4});
	camera.moveSlice(-2);
	camera.setView(LevelView::Top);
	CHECK(camera.pivot() == Cell{6, 1, 4}); // la planta, la del plano
	for (const LevelView from : kViews) {
		for (const LevelView to : {LevelView::Top, LevelView::Front, LevelView::Side}) {
			LevelCamera near = cameraAt(from);
			near.zoom(0.3);
			near.center({10, 1, 2});
			near.setView(to);
			CHECK(near.pivot() == Cell{10, 1, 2});
		}
	}
}
