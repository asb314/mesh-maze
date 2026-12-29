#include "core/random.h"
#include "render/prop_maker.h"
#include "render/reflection.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>

using namespace meshmaze;

namespace {

// Un espejo o un charco en medio de una celda, mirando hacia dentro de ella.
Mirror mirrorAt(int wall, int variant = 0) {
	Maze maze;
	maze.size = {5, 5, 5};
	const PropKind kind = wall == Down ? PropKind::Puddle : PropKind::Mirror;
	Mirror mirror = mirrorOf(maze, {kind, maze.indexOf({2, 2, 2}), wall, variant});
	mirror.isInSight = true;
	return mirror;
}

} // namespace

TEST_CASE("Un reflejo cae en la pantalla justo donde caería el punto reflejado") {
	Random random("reflejos");
	const auto between = [&](double low, double high) { return low + (high - low) * random.next(); };
	for (const int wall : {East, West, South, North, Down}) {
		CAPTURE(wall);
		const Mirror mirror = mirrorAt(wall);
		for (int turn = 0; turn < 40; ++turn) {
			const Camera camera = {{between(2.1, 2.9), between(2.1, 2.9), between(2.1, 2.9)}, {between(-4, 4), between(-1.4, 1.4)}, turn % 2 == 0 ? 1 : between(1, 3), turn % 4 < 2 ? 0 : between(-1.5, 1.5)};
			REQUIRE(distanceTo(mirror, camera.eye) > 0);
			const Matrix straight = viewProjectionOf(camera, 1.6);
			const Matrix reflected = reflectedViewProjection(mirror, camera, 1.6);
			for (int i = 0; i < 20; ++i) {
				const Vec3 point = {between(0, 5), between(0, 5), between(0, 5)};
				const Vec3 there = projectPoint(straight, reflectPoint(mirror, point));
				const Vec3 here = projectPoint(reflected, point);
				if (std::abs(there[2]) < 0.1) {
					continue; // al lado de los ojos, las cuentas se disparan
				}
				CHECK(here[0] == doctest::Approx(there[0]).epsilon(0.01));
				CHECK(here[1] == doctest::Approx(there[1]).epsilon(0.01));
				CHECK(here[2] == doctest::Approx(there[2]).epsilon(0.01));
				// Y de lo que tiene delante, solo se dibuja lo que está a este lado del espejo.
				const double depth = reflected[2] * point[0] + reflected[6] * point[1] + reflected[10] * point[2] + reflected[14];
				const bool isOnScreen = here[2] > 0 && std::abs(here[0]) < 1 && std::abs(here[1]) < 1;
				if (isOnScreen && std::abs(distanceTo(mirror, point)) > 0.01) {
					CHECK((depth > -here[2] && depth < here[2]) == (distanceTo(mirror, point) > 0));
				}
			}
		}
	}
}

TEST_CASE("Los reflejos que se dibujan: los que están a la vista, los más cercanos y uno solo para todos los charcos") {
	const Viewport view = {0, 0, 800, 600};
	const Camera camera = {{2.5, 2.6, 2.9}, {0, -0.3}}; // hacia el norte, y algo hacia abajo
	std::vector<Mirror> mirrors = {mirrorAt(North), mirrorAt(South), mirrorAt(Down), mirrorAt(East)};
	std::vector<Reflection> reflections = listReflections(mirrors, camera, view);
	REQUIRE(reflections.size() == 3); // el del este, el charco y el del norte; el del sur queda a la espalda
	CHECK(reflections[0].mirrors == std::vector{3});
	CHECK(reflections[1].mirrors == std::vector{2});
	CHECK(reflections[2].mirrors == std::vector{0});
	for (const Reflection& reflection : reflections) {
		CHECK(reflection.zone.left >= 0);
		CHECK(reflection.zone.bottom >= 0);
		CHECK(reflection.zone.left + reflection.zone.width <= view.width);
		CHECK(reflection.zone.bottom + reflection.zone.height <= view.height);
	}
	// El trozo de pantalla del espejo lo contiene entero, y poco más.
	const Matrix matrix = viewProjectionOf(camera, 800.0 / 600);
	const Vec3 low = projectPoint(matrix, pointOn(mirrors[0], -1, -1));
	const Vec3 high = projectPoint(matrix, pointOn(mirrors[0], 1, 1));
	const Viewport& zone = reflections[2].zone;
	CHECK(zone.left < (low[0] + 1) * 400);
	CHECK(zone.left + zone.width > (high[0] + 1) * 400);
	CHECK(zone.width < (high[0] - low[0]) * 400 + 60);

	Mirror farther = mirrors[2];
	farther.center[2] -= 1; // otro charco en el mismo suelo
	reflections = listReflections({mirrors[2], farther}, camera, view);
	REQUIRE(reflections.size() == 1);
	CHECK(reflections[0].mirrors == std::vector{0, 1});

	mirrors[0].isInSight = false; // con una puerta cerrada delante
	for (const Reflection& reflection : listReflections(mirrors, camera, view)) {
		CHECK(reflection.mirrors != std::vector{0});
	}
	// Con muchos a la vez, solo unos pocos: cada uno es dibujar el laberinto otra vez.
	std::vector<Mirror> many;
	for (int i = 0; i < 6; ++i) {
		many.push_back(mirrorAt(North));
		many.back().center[2] -= 0.1 * i;
	}
	reflections = listReflections(many, camera, view);
	REQUIRE(reflections.size() == kMostReflections);
	CHECK(reflections[0].mirrors == std::vector{0});
	CHECK(listReflections({}, camera, view).empty());
}

TEST_CASE("El cristal cabe dentro de su marco, y el charco, en su celda") {
	Blueprint plan = createEmptyBlueprint({3, 1, 3});
	const int cell = plan.layout.indexOf({1, 0, 1});
	for (const int wall : {East, West, South, North}) {
		for (int variant = 0; variant < countVariants(PropKind::Mirror); ++variant) {
			CAPTURE(wall);
			CAPTURE(variant);
			plan.props = {{PropKind::Mirror, cell, wall, variant}};
			const Mirror mirror = mirrorOf(plan.layout, plan.props->front());
			CHECK(distanceTo(mirror, centerOf({1, 0, 1})) > 0.45); // mira hacia dentro, desde la pared
			const std::vector<float> frame = buildProps(plan);
			for (const int side : {0, 1}) { // a lo largo y a lo alto
				const int axis = side == 1 ? 1 : mirror.axis == 0 ? 2 : 0;
				const double low = pointOn(mirror, side == 0 ? -1 : 0, side == 1 ? -1 : 0)[axis];
				const double high = pointOn(mirror, side == 0 ? 1 : 0, side == 1 ? 1 : 0)[axis];
				double least = 9;
				double most = -9;
				for (std::size_t i = 0; i < frame.size(); i += kPropVertexSize) {
					least = std::min<double>(least, frame[i + axis]);
					most = std::max<double>(most, frame[i + axis]);
				}
				CHECK(least < low);
				CHECK(most > high);
				CHECK(most < high + 0.08);
			}
		}
	}
	for (int variant = 0; variant < countVariants(PropKind::Puddle); ++variant) {
		const Mirror puddle = mirrorOf(plan.layout, {PropKind::Puddle, cell, Down, variant});
		CHECK(puddle.isWater);
		CHECK(puddle.center[1] == doctest::Approx(0.0).epsilon(0.01));
		CHECK(distanceTo(puddle, centerOf({1, 0, 1})) > 0.45);
		CHECK(std::max(puddle.halfAlong, puddle.halfAcross) < 0.5);
	}
}

TEST_CASE("La cámara reflejada está al otro lado, a la misma distancia, y mira en espejo") {
	for (const int wall : {East, West, South, North, Down}) {
		CAPTURE(wall);
		const Mirror mirror = mirrorAt(wall);
		const Camera camera = {{2.4, 2.6, 2.3}, {0.7, -0.4}};
		const Camera other = reflectCamera(mirror, camera);
		CHECK(distanceTo(mirror, other.eye) == doctest::Approx(-distanceTo(mirror, camera.eye)));
		const Vec3 way = basisOf(camera.look).forward;
		const Vec3 back = basisOf(other.look).forward;
		for (int axis = 0; axis < 3; ++axis) {
			CHECK(back[axis] == doctest::Approx(axis == mirror.axis ? -way[axis] : way[axis]));
		}
	}
}
