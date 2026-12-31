#include "game/marks.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

constexpr float kEdge = 102;	  // lo que se deja arriba, para el reloj y los avisos, y abajo, para las teclas
constexpr float kArrowRoom = 24;  // lo que se deja a los lados para la flecha
constexpr double kHead = 0.38;	  // del centro del cuerpo a encima de la cabeza
constexpr double kFeet = 0.45;	  // y a los pies
constexpr double kNearest = 0.05; // más cerca de los ojos que esto, no se proyecta

float reachToSide(float screenWidth, float width) {
	return screenWidth / 2 - width / 2 - kArrowRoom;
}

bool overlaps(const Mark& one, const Mark& other) {
	constexpr float kGap = 6;
	const float tall = kMarkHeight + kGap + (one.isAhead != other.isAhead ? kMarkArrow : 0);
	return std::abs(one.x - other.x) < (one.width + other.width) / 2 + kGap && std::abs(one.y - other.y) < tall;
}

} // namespace

Mark placeMark(const Camera& camera, const ScreenSize& screen, const Vec3& body, float width) {
	const float middle = screen.height / 2;
	const float topReach = middle - kEdge;
	const Basis basis = basisOf(camera.look);
	const Vec3 way = body - camera.eye;
	const double right = dot(way, basis.right);
	const double up = dot(way, basis.up);
	const double forward = dot(way, basis.forward);
	const double scale = middle / halfViewOf(camera); // de celdas, a una celda de distancia, a unidades de la pantalla
	const float sideReach = reachToSide(screen.width, width);
	Mark mark = {.width = width};

	// Delante: se le ve algo, aunque sea un hombro o los pies.
	const double size = scale / std::max(forward, kNearest);
	const double side = right * size;
	const double head = (up + kHead) * size;
	const double feet = (up - kFeet) * size;
	if (forward > kNearest && std::abs(side) < screen.width / 2 && head > -middle && feet < middle) {
		mark.isAhead = true;
		mark.x = screen.width / 2 + static_cast<float>(std::clamp<double>(side, -sideReach, sideReach));
		mark.y = middle - static_cast<float>(std::clamp<double>(head + 2 * kMarkArrow + kMarkHeight / 2, -topReach, topReach));
		return mark;
	}

	// Fuera de la vista: hacia donde hay que girar. Lo que está detrás tira hacia abajo; si no, justo detrás no se sabría a qué lado ponerla.
	double aimX = right;
	double aimY = up + std::min(0.0, forward);
	const double length = std::hypot(aimX, aimY);
	aimX = length > 1e-6 ? aimX / length : 0;
	aimY = length > 1e-6 ? aimY / length : -1;
	const double reach = std::max(std::abs(aimX) / sideReach, std::abs(aimY) / topReach);
	mark.x = screen.width / 2 + static_cast<float>(aimX / reach);
	mark.y = middle - static_cast<float>(aimY / reach);
	mark.aimX = static_cast<float>(aimX);
	mark.aimY = static_cast<float>(-aimY); // en la pantalla se cuenta hacia abajo
	return mark;
}

void spreadMarks(std::vector<Mark>& marks, const ScreenSize& screen) {
	const float middle = screen.height / 2;
	const float topReach = middle - kEdge;
	for (std::size_t i = 1; i < marks.size(); ++i) {
		const auto isFree = [&](const Mark& mark) {
			const bool isInside = std::abs(mark.x - screen.width / 2) <= reachToSide(screen.width, mark.width) + 1 && std::abs(mark.y - middle) <= topReach + 1;
			return isInside && std::none_of(marks.begin(), marks.begin() + static_cast<std::ptrdiff_t>(i), [&](const Mark& placed) { return overlaps(mark, placed); });
		};
		// En el borde de arriba y en el de abajo, hacia los lados; en lo demás, hacia arriba o hacia abajo.
		const bool isSideways = !marks[i].isAhead && std::abs(marks[i].y - middle) > topReach - 1;
		constexpr float kStep = 4;
		const Mark wanted = marks[i];
		for (int step = 0; step < 200 && !isFree(marks[i]); ++step) {
			const float away = kStep * static_cast<float>(step / 2 + 1) * (step % 2 == 0 ? -1.0f : 1.0f); // cada vez más lejos, a un lado y a otro
			marks[i] = wanted;
			(isSideways ? marks[i].x : marks[i].y) += away;
		}
	}
}

} // namespace meshmaze
