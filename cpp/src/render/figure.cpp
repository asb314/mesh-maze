#include "render/figure.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <numbers>

namespace meshmaze {

namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kStepLength = 0.17; // lo que anda con cada dibujo
// Andando solo se inclina un poco hacia quien la mira desde arriba: más, y se metería en las paredes.
constexpr double kMostTilt = 0.45;
// Lo que se acerca al ojo, para que al arrimarse a una pared no la corte. Va por la línea de la mirada, así que se ve
// igual de grande.
constexpr double kPull = 0.14;
constexpr double kHoverHeight = 0.28; // a lo que vuela un bicho sobre el suelo
constexpr double kSmallSize = 0.36;	  // una araña pequeña, respecto a su madre
// Las que van en la cara del jugador: a qué distancia del ojo, lo que mide ahí media pantalla de alto y lo que ellas.
constexpr double kFaceDistance = 0.25;
constexpr double kFaceHalf = 0.19;
constexpr double kFaceHeight = 0.09;

// Una lámina de ese ancho y ese alto que se apoya en `base`.
std::array<Vec3, 4> cornersOf(const Vec3& base, const Vec3& right, const Vec3& up, double width, double height) {
	const Vec3 side = right * (width / 2);
	return {base - side, base + side, base + side + up * height, base - side + up * height};
}

} // namespace

const SheetPlan& planOf(Sheet sheet) {
	static constexpr SheetPlan kPlans[] = {
		{"serpent", 4, 0.8}, {"worm", 4, 0.73}, {"brute", 4, 0.88}, {"marine", 4, 0.7}, {"walker", 6, 0.34}, {"orb", 2, 0.32}, {"spider", 6, 0.57},
	};
	static_assert(std::size(kPlans) == kSheetCount);
	return kPlans[static_cast<int>(sheet)];
}

Sheet sheetOf(const Figure& figure) {
	switch (figure.kind) {
	case FigureKind::Guard: {
		constexpr Sheet kGuards[kFigureVariants] = {Sheet::Serpent, Sheet::Worm, Sheet::Brute};
		return kGuards[figure.variant % kFigureVariants];
	}
	case FigureKind::Explorer:
		return Sheet::Marine;
	case FigureKind::Robot:
		return Sheet::Walker;
	case FigureKind::Critter:
		return Sheet::Orb;
	case FigureKind::Spider:
	case FigureKind::Spiderling:
		break;
	}
	return Sheet::Spider;
}

Board placeBoard(const Figure& figure, double aspect, const Vec3& eye, const Look& look, double time) {
	const SheetPlan& plan = planOf(sheetOf(figure));
	const Stance& stance = figure.stance;
	Board board;

	// Qué paso toca. Los bichos vuelan: baten sin parar.
	const double steps = figure.kind == FigureKind::Critter ? time * 7 : stance.walked / kStepLength;
	const bool isMoving = figure.kind == FigureKind::Critter || stance.stride > 0.05;
	board.row = figure.isGesturing ? plan.steps : isMoving ? static_cast<int>(steps) % plan.steps : 0;

	if (figure.isOnFace) {
		const Basis basis = basisOf(look);
		const Vec3 center = eye + basis.forward * kFaceDistance + (basis.right * stance.position[0] + basis.up * stance.position[1]) * kFaceHalf;
		const Vec3 right = basis.right * std::cos(stance.yaw) + basis.up * std::sin(stance.yaw);
		const Vec3 up = basis.up * std::cos(stance.yaw) - basis.right * std::sin(stance.yaw);
		board.corners = cornersOf(center - up * (kFaceHeight / 2), right, up, kFaceHeight * aspect, kFaceHeight);
		return board;
	}

	// Y qué lado: de los ocho, contados desde el frente.
	const Vec3 way = stance.position - eye;
	const double sight = std::atan2(way[0], -way[2]);
	const int side = static_cast<int>(std::lround((stance.yaw - sight - kPi) / (kPi / 4))) & 7;
	board.isMirrored = side > 4;
	board.column = board.isMirrored ? 8 - side : side;

	const Vec3 right = {std::cos(sight), 0, std::sin(sight)};
	const Vec3 ahead = {std::sin(sight), 0, -std::cos(sight)};
	double tilt = std::atan2(-way[1], std::hypot(way[0], way[2])); // desde arriba, positivo
	if (!figure.isFloating) {
		tilt = std::clamp(tilt, -kMostTilt, kMostTilt);
	}
	const Vec3 up = Vec3{0, std::cos(tilt), 0} + ahead * std::sin(tilt);

	const double height = plan.height * (figure.kind == FigureKind::Spiderling ? kSmallSize : 1);
	// Con gravedad la celda se pisa por abajo; sin ella, la figura flota en medio.
	const bool isFlying = figure.kind == FigureKind::Critter;
	const double bob = figure.isFloating || isFlying ? 0.025 * std::sin(time * 2.2 + 5 * stance.position[0] + 3 * stance.position[2]) : 0;
	const double lift = bob + (figure.isFloating ? 0 : (isFlying ? kHoverHeight : 0) - 0.5);
	const Vec3 base = stance.position + Vec3{0, lift, 0} - up * (figure.isFloating ? height / 2 : 0);
	board.corners = cornersOf(base, right, up, height * aspect, height);
	for (Vec3& corner : board.corners) {
		const Vec3 line = corner - eye;
		corner = corner - line * std::min(kPull / std::max(length(line), 1e-6), 0.5);
		if (!figure.isFloating) {
			corner[1] = std::max(corner[1], base[1]); // desde la planta de abajo, sus pies asomarían por el techo
		}
	}
	return board;
}

} // namespace meshmaze
