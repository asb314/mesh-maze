#include "render/figure.h"
#include "render/picture.h"
#include "render/sprite_files.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

using namespace meshmaze;

namespace {

constexpr double kPi = std::numbers::pi;
constexpr FigureKind kKinds[] = {FigureKind::Guard, FigureKind::Explorer, FigureKind::Robot, FigureKind::Critter, FigureKind::Spider, FigureKind::Spiderling};

// Lo que mide un dibujo de esa hoja, en píxeles.
std::pair<int, int> cellOf(const Picture& picture, Sheet sheet) {
	return {picture.width / planOf(sheet).columns, picture.height / planOf(sheet).rows};
}

} // namespace

TEST_CASE("Cada hoja trae todos sus dibujos, con los pies en el suelo y sin tocar al de al lado") {
	for (int i = 0; i < kSheetCount; ++i) {
		const auto sheet = static_cast<Sheet>(i);
		CAPTURE(planOf(sheet).file);
		const Picture picture = readPng(findSpriteFile(planOf(sheet).file));
		const auto [columns, rows] = std::pair{planOf(sheet).columns, planOf(sheet).rows};
		const auto [width, height] = cellOf(picture, sheet);
		REQUIRE(width * columns == picture.width);
		REQUIRE(height * rows == picture.height);
		for (int row = 0; row < rows; ++row) {
			for (int column = 0; column < columns; ++column) {
				CAPTURE(row);
				CAPTURE(column);
				const auto isSolid = [&, cellWidth = width, cellHeight = height](int x, int y) { return picture.at(column * cellWidth + x, row * cellHeight + y)[3] > 127; };
				int count = 0;
				int feet = 0;
				int edge = 0;
				for (int y = 0; y < height; ++y) {
					for (int x = 0; x < width; ++x) {
						count += isSolid(x, y);
						feet += y == height - 1 && isSolid(x, y);
						edge += (y == 0 || x == 0 || x == width - 1) && isSolid(x, y);
					}
				}
				// Una criatura llena su dibujo; un arma, una caída, un cartucho o una chispa pueden ocupar muy poco.
				CHECK(count > (planOf(sheet).steps > 0 ? width * height / 8 : 8));
				CHECK((feet > 0 || sheet == Sheet::Impacts || sheet == Sheet::Bottle || sheet == Sheet::ThrownKnife || sheet == Sheet::ThrownGrenade || sheet == Sheet::ThrownSmokeBomb)); // las chispas y lo que se lanza van por el aire
				CHECK((edge == 0 || isHeld(sheet))); // un arma en la mano puede llegar hasta arriba en su dibujo más alto
			}
		}
	}
	CHECK(findSpriteFile("no está").empty());
	CHECK_THROWS_AS(readPng(findSpriteFile("no está")), std::runtime_error);
}

TEST_CASE("Una figura enseña el lado que toca según desde dónde se la mira") {
	Figure figure{.kind = FigureKind::Explorer};
	figure.stance.position = {5, 0.5, 5};
	const auto look = [&](double yaw, const Vec3& eye) {
		figure.stance.yaw = yaw;
		return placeBoard(figure, 1, eye, {}, 0);
	};
	const Vec3 south = {5, 0.5, 8}; // la mira hacia el norte (yaw 0)
	CHECK(look(kPi, south).column == 0); // viene hacia el jugador
	CHECK(look(0, south).column == 4);	 // se va
	CHECK(look(-kPi / 2, south).column == 2); // cruza hacia la izquierda, como en el dibujo
	CHECK_FALSE(look(-kPi / 2, south).isMirrored);
	CHECK(look(kPi / 2, south).column == 2); // y hacia la derecha, en espejo
	CHECK(look(kPi / 2, south).isMirrored);
	CHECK(look(kPi / 2, {8, 0.5, 5}).column == 0); // desde el este, yendo hacia el este
	CHECK(look(kPi / 2 + 40 * kPi, {8, 0.5, 5}).column == 0); // las vueltas de más no cuentan
}

TEST_CASE("Los pasos se suceden al andar, y quieta se queda en el primero") {
	Figure figure{.kind = FigureKind::Guard};
	const Vec3 eye = {0, 0, 3};
	std::vector<int> rows;
	for (int i = 0; i < 40; ++i) {
		figure.stance.walked = i * 0.05;
		figure.stance.stride = 1;
		const int row = placeBoard(figure, 1, eye, {}, 0).row;
		if (rows.empty() || rows.back() != row) {
			rows.push_back(row);
		}
	}
	REQUIRE(rows.size() > 6);
	CHECK(std::vector<int>(rows.begin(), rows.begin() + 6) == std::vector<int>{0, 1, 2, 3, 0, 1});
	figure.stance.stride = 0;
	CHECK(placeBoard(figure, 1, eye, {}, 0).row == 0);
	figure.isGesturing = true;
	CHECK(placeBoard(figure, 1, eye, {}, 0).row == planOf(Sheet::Serpent).steps);
}

TEST_CASE("Cada figura cabe en su pasillo, se mire desde donde se mire") {
	for (const FigureKind kind : kKinds) {
		for (int variant = 0; variant < kFigureVariants; ++variant) {
			for (const bool isFloating : {false, true}) {
				Figure figure{.kind = kind, .variant = variant, .isFloating = isFloating};
				figure.stance.position = {0.5, 0.5, 0.5};
				const Sheet sheet = sheetOf(figure);
				CAPTURE(planOf(sheet).file);
				CAPTURE(isFloating);
				const Picture picture = readPng(findSpriteFile(planOf(sheet).file));
				const auto [width, height] = cellOf(picture, sheet);
				const double aspect = static_cast<double>(width) / height;
				for (int step = 0; step < 64; ++step) {
					// Desde el mismo pasillo, a tres distancias, y por encima y por debajo.
					const double angle = step * kPi / 32;
					const Vec3 eye = Vec3{0.5, 0.55, 0.5} + Vec3{std::sin(angle), step % 5 * 0.5 - 1, std::cos(angle)} * (0.6 + step % 3);
					const Board board = placeBoard(figure, aspect, eye, {}, step * 0.37);
					CHECK((board.column >= 0 && board.column < planOf(sheet).columns));
					CHECK((board.row >= 0 && board.row < planOf(sheet).steps));
					for (const Vec3& corner : board.corners) {
						CHECK(std::hypot(corner[0] - 0.5, corner[2] - 0.5) < 0.72);
						if (std::abs(eye[1] - 0.55) < 0.01) {
							CHECK(corner[1] > -0.02); // ni se hunde en el suelo ni toca el techo
							CHECK(corner[1] < 0.98);
						}
					}
				}
			}
		}
	}
}

TEST_CASE("Una figura a la que dan enseña el dolor, y muerta cae y se queda en el suelo") {
	for (const FigureKind kind : {FigureKind::Guard, FigureKind::Spider}) {
		for (int variant = 0; variant < kFigureVariants; ++variant) {
			Figure figure{.kind = kind, .variant = variant};
			figure.stance.position = {0.5, 0.5, 0.5};
			const Vec3 eye = {0.5, 0.5, 2.5};
			CAPTURE(planOf(sheetOf(figure)).file);
			figure.isGesturing = true;
			figure.isInPain = true; // manda sobre el gesto
			CHECK(placeBoard(figure, 1, eye, {}, 0).row == planOf(sheetOf(figure)).steps + 1);

			figure.age = 0;
			const SheetPlan& fall = planOf(sheetOf(figure));
			CHECK(fall.steps == 0);
			CHECK(placeBoard(figure, 1, eye, {}, 0).column == 0);
			int previous = 0;
			for (; figure.age < 5; figure.age += 0.05) {
				const Board board = placeBoard(figure, 1, eye, {}, 0);
				CHECK((board.column == previous || board.column == previous + 1)); // sin saltarse ninguno
				CHECK_FALSE(board.isMirrored);
				previous = board.column;
			}
			CHECK(previous == fall.columns - 1);
		}
	}
	// Los inofensivos no se quejan: no tienen ese dibujo.
	Figure robot{.kind = FigureKind::Robot, .isInPain = true};
	CHECK(placeBoard(robot, 1, {0, 0, 3}, {}, 0).row == 0);
}

TEST_CASE("El arma en la mano sale del borde de abajo, y al disparar pasa sus dibujos y vuelve al primero") {
	const Vec3 eye = {2.5, 0.5, 4.5};
	for (const int weapon : {0, 1}) {
		Figure figure{.kind = FigureKind::Held, .variant = weapon, .isOnFace = true, .age = 0};
		const SheetPlan& plan = planOf(sheetOf(figure));
		CAPTURE(plan.file);
		CHECK(placeBoard(figure, 1, eye, {}, 0).column == 1); // el fogonazo, enseguida
		std::vector<bool> seen(plan.columns);
		for (; figure.age < 1; figure.age += 0.01) {
			seen[placeBoard(figure, 1, eye, {}, 0).column] = true;
		}
		CHECK(std::count(seen.begin(), seen.end(), true) == plan.columns); // no sobra ningún dibujo
		CHECK(placeBoard(figure, 1, eye, {}, 0).column == 0);

		const Look look{1.2, -0.3};
		const Basis basis = basisOf(look);
		const Board board = placeBoard(figure, 1, eye, look, 0);
		const Vec3 bottom = (board.corners[0] + board.corners[1]) * 0.5 - eye;
		CHECK(dot(bottom, basis.forward) > 0.1);
		CHECK(dot(bottom, basis.right) == doctest::Approx(0).epsilon(1e-9));
		const double top = dot(board.corners[2] - eye, basis.up);
		CHECK(dot(bottom, basis.up) < 0);
		CHECK(top > dot(bottom, basis.up));
	}
}

TEST_CASE("Una chispa y una gota de sangre usan cada una sus dibujos") {
	Figure figure{.kind = FigureKind::Impact, .isFloating = true, .age = 0};
	const auto lastColumn = [&](int variant) {
		figure.variant = variant;
		figure.age = 0;
		const int first = placeBoard(figure, 1, {0, 0, 3}, {}, 0).column;
		figure.age = 3;
		return std::pair{first, placeBoard(figure, 1, {0, 0, 3}, {}, 0).column};
	};
	CHECK(lastColumn(0) == std::pair{0, 3});
	CHECK(lastColumn(1) == std::pair{4, 6});
	for (int kind = 0; kind < 3; ++kind) {
		CHECK(placeBoard({.kind = FigureKind::Item, .variant = kind, .age = 0}, 1, {0, 0, 3}, {}, 0).column == kind);
	}
}

TEST_CASE("Con gravedad, los pies no atraviesan el suelo aunque se mire desde la planta de abajo") {
	Figure figure{.kind = FigureKind::Guard};
	figure.stance.position = {2.5, 1.5, 2.5};
	for (const double away : {0.3, 1.0, 3.0}) {
		for (const Vec3& corner : placeBoard(figure, 1, {2.5, 0.6, 2.5 + away}, {}, 0).corners) {
			CHECK(corner[1] >= 1);
		}
	}
}

TEST_CASE("Al agrandar un dibujo se redondean sus escalones y no cambia lo demás") {
	// Una diagonal opaca de tres píxeles en una hoja vacía.
	Picture small{5, 5, std::vector<std::uint8_t>(100)};
	for (int i = 1; i < 4; ++i) {
		for (int channel = 0; channel < 4; ++channel) {
			small.at(i, i)[channel] = 255;
		}
	}
	const Picture large = enlarge(small);
	REQUIRE(large.width == 10);
	REQUIRE(large.pixels.size() == 400);
	CHECK(large.at(4, 4)[3] == 255);
	CHECK(large.at(5, 3)[3] == 0); // fuera de la diagonal, dos vecinos opacos y dos vacíos: un trozo se rellena
	CHECK(large.at(5, 2)[3] == 0);
	CHECK(large.at(4, 3)[3] == 255);
	CHECK(large.at(0, 0)[3] == 0);

	const Picture flat = {4, 4, std::vector<std::uint8_t>(64, 200)};
	CHECK(soften(enlarge(flat)).at(3, 3)[0] == 200);
	const Picture soft = soften(large);
	CHECK(soft.at(4, 4)[3] < 255);
	CHECK(soft.at(4, 4)[3] > 127);
}

TEST_CASE("La araña pequeña es como su madre, pero mucho menor; y la que va en la cara se pone delante de los ojos") {
	const Vec3 eye = {2.5, 0.5, 4.5};
	Figure figure{.kind = FigureKind::Spider};
	figure.stance.position = {2.5, 0.5, 2.5};
	const auto heightOf = [](const Board& board) { return length(board.corners[3] - board.corners[0]); };
	const Board mother = placeBoard(figure, 1.6, eye, {}, 0);
	figure.kind = FigureKind::Spiderling;
	const Board small = placeBoard(figure, 1.6, eye, {}, 0);
	CHECK(sheetOf(figure) == Sheet::Spider);
	CHECK(heightOf(small) < 0.4 * heightOf(mother));
	CHECK(small.corners[0][1] == doctest::Approx(mother.corners[0][1]).epsilon(0.002)); // las dos, en el suelo

	// En la cara: delante, mire a donde mire, y más arriba en la pantalla cuanto mayor sea la y.
	figure.isOnFace = true;
	for (const double yaw : {0.0, 1.0, 2.5, 4.0}) {
		const Look look{yaw, 0.4};
		const Basis basis = basisOf(look);
		const auto centerAt = [&](double x, double y) {
			figure.stance.position = {x, y, 0};
			const Board board = placeBoard(figure, 1.6, eye, look, 0);
			CHECK_FALSE(board.isMirrored);
			CHECK(board.column == 0);
			return (board.corners[0] + board.corners[2]) * 0.5 - eye;
		};
		CHECK(dot(centerAt(0, 0), basis.forward) > 0.1);
		CHECK(dot(centerAt(0, 0), basis.right) == doctest::Approx(0).epsilon(1e-9));
		CHECK(dot(centerAt(1, 0), basis.right) > 0.1);
		CHECK(dot(centerAt(0, 1), basis.up) > 0.1);
	}
}
