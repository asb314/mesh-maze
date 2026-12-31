#include "core/blueprint.h"
#include "core/photo_camera.h"
#include "render/picture.h"

#include <doctest/doctest.h>

#include <algorithm>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 60;

// Un pasillo recto de diez celdas, hacia el este.
Maze createCorridor() {
	Blueprint plan = createEmptyBlueprint({10, 1, 1});
	for (int x = 0; x < 9; ++x) {
		setLink(plan.layout, x, East, true);
	}
	return plan.layout;
}

const Look kEast = {std::atan2(1.0, 0.0), 0};

void fly(PhotoCamera& camera, const Maze& walls, const PlayerInput& input, double seconds) {
	for (double time = 0; time < seconds; time += kFrame) {
		camera.fly(walls, input, kFrame);
	}
}

} // namespace

TEST_CASE("La cámara de las fotos no atraviesa las paredes ni se aleja más de la cuenta") {
	const Maze walls = createCorridor();
	const Vec3 home = {2.5, 0.55, 0.5};
	PhotoCamera camera(home, kEast, 1.5);
	fly(camera, walls, {.forward = 1}, 10);
	CHECK(camera.eye()[0] > home[0] + 1.4);
	CHECK(length(camera.eye() - home) <= 1.5);
	fly(camera, walls, {.forward = -1}, 0.5); // y puede volver
	CHECK(length(camera.eye() - home) < 1.4);

	PhotoCamera other(home, kEast, 1.5);
	fly(other, walls, {.right = 1}, 10);
	CHECK(other.eye()[2] < 1);
	fly(other, walls, {.up = true}, 10);
	CHECK(other.eye()[1] < 1);
	fly(other, walls, {.down = true}, 10);
	CHECK(other.eye()[1] > 0);

	PhotoCamera free(home, kEast, 100); // en una grabación
	fly(free, walls, {.forward = 1}, 20);
	CHECK(free.eye()[0] > 9);
	CHECK(free.eye()[0] < 10);
}

TEST_CASE("La cámara de las fotos acerca y aleja hasta un límite, y no da la vuelta al mirar arriba") {
	PhotoCamera camera({0.5, 0.5, 0.5}, {}, 1.5);
	CHECK(camera.zoom() == 1);
	for (int step = 0; step < 50; ++step) {
		camera.zoomBy(1);
	}
	CHECK(camera.zoom() == 4);
	for (int step = 0; step < 50; ++step) {
		camera.zoomBy(-1);
	}
	CHECK(camera.zoom() == doctest::Approx(0.7));
	camera.turn(0.3, 9);
	CHECK(camera.look().yaw == doctest::Approx(0.3));
	CHECK(camera.look().pitch < 1.6);
}

TEST_CASE("Una foto guardada en PNG se lee igual") {
	Picture picture{5, 3, {}};
	for (int i = 0; i < 5 * 3; ++i) {
		picture.pixels.insert(picture.pixels.end(), {static_cast<std::uint8_t>(17 * i), static_cast<std::uint8_t>(255 - i), 40, 255});
	}
	const Picture read = readPng(writePng(picture));
	CHECK(read.width == 5);
	CHECK(read.height == 3);
	CHECK(read.pixels == picture.pixels);

	for (std::size_t i = 3; i < picture.pixels.size(); i += 4) {
		picture.pixels[i] = 0; // lo que traiga la opacidad da igual: una foto no tiene transparencias
	}
	CHECK(readPng(writePng(picture)).pixels == read.pixels);
}
