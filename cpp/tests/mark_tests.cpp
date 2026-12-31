// Las etiquetas que señalan la salida, a los vigilantes y a las personas con las que se juega.
#include "game/marks.h"

#include <doctest/doctest.h>

#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr float kWide = 1280; // 16:9
constexpr float kLabel = 110;

// Alguien a esa distancia, tantos grados a la derecha de adonde se mira, y tantas celdas más arriba.
Mark markAt(double degrees, double range = 3, double higher = 0, double pitch = 0, float width = kWide, float height = 720) {
	const double angle = degrees * std::numbers::pi / 180;
	const Camera camera = {.eye = {5, 0.5, 5}, .look = {0.7, pitch}};
	const Vec3 body = camera.eye + Vec3{range * std::sin(0.7 + angle), higher, -range * std::cos(0.7 + angle)};
	return placeMark(camera, {width, height}, body, kLabel);
}

} // namespace

TEST_CASE("La etiqueta de quien está delante va encima de su cabeza, y la señala") {
	const Mark ahead = markAt(0);
	CHECK(ahead.isAhead);
	CHECK(ahead.x == doctest::Approx(kWide / 2));
	CHECK(ahead.y < 360);
	CHECK(ahead.aimY == 1);
	CHECK(markAt(20).x > ahead.x);
	CHECK(markAt(-20).x < ahead.x);
	CHECK(markAt(0, 8).y > ahead.y); // de lejos, más cerca del horizonte
	CHECK(markAt(0, 0.4).isAhead);	 // de cerca la cabeza no cabe, pero está delante
}

TEST_CASE("La de quien no se ve se pega al borde del lado hacia el que hay que girar") {
	for (const double range : {0.5, 3.0, 20.0}) {
		CAPTURE(range);
		const Mark right = markAt(90, range);
		CHECK(!right.isAhead);
		CHECK(right.x > kWide * 0.9f);
		CHECK(right.aimX == doctest::Approx(1));
		const Mark left = markAt(-90, range);
		CHECK(left.x < kWide * 0.1f);
		CHECK(left.aimX == doctest::Approx(-1));
		// Detrás, abajo: si saliera arriba parecería que está delante.
		const Mark behind = markAt(180, range);
		CHECK(!behind.isAhead);
		CHECK(behind.x == doctest::Approx(kWide / 2).epsilon(0.01));
		CHECK(behind.y > 600);
		CHECK(behind.aimY == doctest::Approx(1));
		CHECK(markAt(150, range).x > kWide / 2);
		CHECK(markAt(-150, range).x < kWide / 2);
	}
	CHECK(markAt(0, 0.5, 3).y < 120); // en la planta de arriba
	CHECK(markAt(0, 0.5, -3).y > 600);
}

TEST_CASE("Ninguna etiqueta se sale de la pantalla, y al girar no da saltos") {
	for (const float width : {960.0f, 1280.0f, 1720.0f}) {
		for (double pitch = -1.5; pitch <= 1.5; pitch += 0.25) {
			for (double higher = -2; higher <= 2; higher += 0.5) {
				for (double degrees = -180; degrees < 180; degrees += 3) {
					const Mark mark = markAt(degrees, 2, higher, pitch, width);
					CHECK(std::abs(mark.x - width / 2) <= width / 2 - kLabel / 2 - 2 * kMarkArrow);
					CHECK(mark.y >= 100);
					CHECK(mark.y <= 620);
					CHECK(std::hypot(mark.aimX, mark.aimY) == doctest::Approx(1));
				}
			}
		}
	}
	Mark last = markAt(55);
	for (double degrees = 56; degrees < 305; ++degrees) { // todo lo que queda a la espalda
		const Mark mark = markAt(degrees);
		CAPTURE(degrees);
		CHECK(std::hypot(mark.x - last.x, mark.y - last.y) < 30);
		last = mark;
	}
}

TEST_CASE("Con la letra grande, la pantalla mide menos y las etiquetas siguen dentro, señalando lo mismo") {
	constexpr float kZoom = 1.3f;
	for (double degrees = -180; degrees < 180; degrees += 5) {
		CAPTURE(degrees);
		const Mark usual = markAt(degrees);
		const Mark zoomed = markAt(degrees, 3, 0, 0, kWide / kZoom, 720 / kZoom);
		CHECK(zoomed.isAhead == usual.isAhead);
		CHECK(zoomed.aimX == doctest::Approx(usual.aimX));
		CHECK(zoomed.x >= kLabel / 2);
		CHECK(zoomed.x <= kWide / kZoom - kLabel / 2);
		CHECK(zoomed.y >= 100);
		CHECK(zoomed.y <= 720 / kZoom - 100);
	}
	CHECK(markAt(10, 3, 0, 0, kWide / kZoom, 720 / kZoom).x * kZoom == doctest::Approx(markAt(10).x));
}

TEST_CASE("Las etiquetas no se tapan unas a otras") {
	for (double degrees = -180; degrees < 180; degrees += 5) {
		CAPTURE(degrees);
		std::vector<Mark> marks = {markAt(degrees), markAt(degrees + 2, 4), markAt(degrees + 4, 5)};
		const Mark first = marks[0];
		spreadMarks(marks, {960});
		CHECK(marks[0].x == first.x);
		CHECK(marks[0].y == first.y);
	}
	for (const float width : {960.0f, 1280.0f}) {
		for (double degrees = -180; degrees < 180; degrees += 5) {
			CAPTURE(degrees);
			std::vector<Mark> marks = {markAt(degrees, 3, 0, 0, width), markAt(degrees + 2, 4, 0, 0, width), markAt(degrees + 4, 5, 0, 0, width)};
			spreadMarks(marks, {width});
			for (std::size_t i = 0; i < marks.size(); ++i) {
				CHECK(marks[i].y >= 100);
				CHECK(marks[i].y <= 620);
				for (std::size_t j = 0; j < i; ++j) {
					CHECK((std::abs(marks[i].x - marks[j].x) >= kLabel || std::abs(marks[i].y - marks[j].y) >= kMarkHeight));
				}
			}
		}
	}
}
