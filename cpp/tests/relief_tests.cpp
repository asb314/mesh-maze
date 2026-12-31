// El volumen de los personajes: cuánto se hincha cada dibujo y hacia dónde mira cada punto.
#include "render/figure.h"
#include "render/relief.h"
#include "render/sprite_files.h"

#include "doctest/doctest.h"

#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

// Hacia dónde mira un punto: a la derecha y arriba, de -1 a 1.
double rightAt(const Picture& relief, int x, int y) {
	return relief.at(x, y)[0] / 127.5 - 1;
}
double upAt(const Picture& relief, int x, int y) {
	return relief.at(x, y)[1] / 127.5 - 1;
}

} // namespace

TEST_CASE("Un dibujo se hincha por el medio, y por los bordes mira hacia fuera") {
	// Dos dibujos en la hoja: un círculo y nada.
	constexpr int kSize = 64;
	Picture sheet = {2 * kSize, kSize, std::vector<std::uint8_t>(2 * kSize * kSize * 4)};
	const auto isInside = [](int x, int y) { return std::hypot(x - 31.5, y - 31.5) < 24; };
	for (int y = 0; y < kSize; ++y) {
		for (int x = 0; x < kSize; ++x) {
			sheet.at(x, y)[3] = isInside(x, y) ? 255 : 0;
		}
	}
	const Picture relief = makeRelief(sheet, 2, 1);
	REQUIRE(relief.width == sheet.width);
	REQUIRE(relief.height == sheet.height);
	const int middle = relief.at(32, 32)[3];
	CHECK(middle > 60);
	CHECK(relief.at(32, 14)[3] < middle);
	CHECK(relief.at(2, 2)[3] == 0);
	CHECK(relief.at(kSize + 32, 32)[3] == 0); // el otro dibujo sigue plano
	CHECK(std::abs(rightAt(relief, 32, 32)) < 0.15);
	CHECK(std::abs(upAt(relief, 32, 32)) < 0.15);
	CHECK(rightAt(relief, 52, 32) > 0.3);
	CHECK(rightAt(relief, 11, 32) < -0.3);
	CHECK(upAt(relief, 32, 11) > 0.3);
	CHECK(upAt(relief, 32, 52) < -0.3);
}

TEST_CASE("Los personajes tienen volumen, y las chispas y el arma en la mano no") {
	for (const Sheet sheet : {Sheet::Soldier, Sheet::Explorer, Sheet::Guest, Sheet::Colossus, Sheet::Barrel}) {
		CAPTURE(planOf(sheet).file);
		CHECK(isRound(sheet));
		const Picture picture = readPng(findSpriteFile(planOf(sheet).file));
		const Picture relief = makeRelief(picture, planOf(sheet).columns, planOf(sheet).rows);
		int deepest = 0;
		int outside = 0; // con grosor donde no hay dibujo
		for (int y = 0; y < picture.height; ++y) {
			for (int x = 0; x < picture.width; ++x) {
				deepest = std::max<int>(deepest, relief.at(x, y)[3]);
				outside += picture.at(x, y)[3] == 0 && relief.at(x, y)[3] > 0 ? 1 : 0;
			}
		}
		CHECK(deepest > 60);
		CHECK(outside == 0);
	}
	CHECK_FALSE(isRound(Sheet::Impacts));
	CHECK_FALSE(isRound(Sheet::Pistol));
}

TEST_CASE("El volumen pone lo que le falta por girar a un dibujo, y nunca es más de medio paso") {
	constexpr double kPi = std::numbers::pi;
	Figure figure = {FigureKind::Guard};
	figure.stance.position = {0.5, 0.5, 0.5};
	double last = 0;
	bool hasBoth = false;
	for (int step = 0; step < 360; ++step) {
		CAPTURE(step);
		const double angle = step * kPi / 180;
		const Vec3 eye = {0.5 + 3 * std::sin(angle), 0.5, 0.5 + 3 * std::cos(angle)};
		const Board board = placeBoard(figure, 0.6, eye, {}, 0);
		CHECK(std::abs(board.turn) <= kPi / 8 + 1e-6);
		hasBoth = hasBoth || last * board.turn < 0;
		last = board.turn;
	}
	CHECK(hasBoth); // unas veces a un lado y otras al otro
}
