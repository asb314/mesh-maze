#include "render/shape.h"

#include <algorithm>
#include <numbers>

namespace meshmaze {

namespace {

constexpr double kPi = std::numbers::pi;

} // namespace

Vec3 cross(const Vec3& a, const Vec3& b) {
	return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

Color shade(const Color& color, double factor) {
	return {color[0] * factor, color[1] * factor, color[2] * factor};
}

void Shape::append(const std::array<double, 3>& numbers) {
	for (const double number : numbers) {
		m_values.push_back(static_cast<float>(number));
	}
}

void Shape::triangle(const std::array<Vec3, 3>& points, const std::array<Vec3, 3>& normals, const std::array<Color, 3>& colors) {
	for (int i = 0; i < 3; ++i) {
		append(m_maze ? m_maze->bent(m_frame.place(points[i])) : m_frame.place(points[i]));
		append(m_frame.turn(normals[i]));
		append(colors[i]);
		m_values.insert(m_values.end(), m_tail.begin(), m_tail.end());
	}
}

void Shape::quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Color& low, const Color& high) {
	const Vec3 normal = cross(b - a, d - a);
	const double size = length(normal);
	if (size < 1e-12) {
		return;
	}
	const Vec3 n = normal * (1 / size);
	triangle({a, b, c}, {n, n, n}, {low, low, high});
	triangle({a, c, d}, {n, n, n}, {low, high, high});
}

void Shape::box(const Vec3& center, const Vec3& half, double angle, const Color& color) {
	const auto corner = [&](int x, int y, int z) {
		const double u = x * half[0];
		const double w = z * half[2];
		return center + Vec3{u * std::cos(angle) - w * std::sin(angle), y * half[1], u * std::sin(angle) + w * std::cos(angle)};
	};
	quad(corner(-1, -1, 1), corner(1, -1, 1), corner(1, 1, 1), corner(-1, 1, 1), color);
	quad(corner(1, -1, -1), corner(-1, -1, -1), corner(-1, 1, -1), corner(1, 1, -1), color);
	quad(corner(1, -1, 1), corner(1, -1, -1), corner(1, 1, -1), corner(1, 1, 1), color);
	quad(corner(-1, -1, -1), corner(-1, -1, 1), corner(-1, 1, 1), corner(-1, 1, -1), color);
	quad(corner(-1, 1, 1), corner(1, 1, 1), corner(1, 1, -1), corner(-1, 1, -1), color);
	quad(corner(-1, -1, -1), corner(1, -1, -1), corner(1, -1, 1), corner(-1, -1, 1), color);
}

void Shape::ball(const Vec3& center, const Vec3& half, const Color& color) {
	constexpr int kRings = 6;
	constexpr int kSides = 10;
	// Un punto de una bola de radio 1: desde el centro, también dice hacia dónde mira la superficie.
	const auto at = [&](int ring, int side) {
		const double tilt = kPi * ring / kRings;
		const double angle = 2 * kPi * side / kSides;
		return Vec3{std::sin(tilt) * std::cos(angle), -std::cos(tilt), std::sin(tilt) * std::sin(angle)};
	};
	const auto place = [&](const Vec3& way) { return center + Vec3{way[0] * half[0], way[1] * half[1], way[2] * half[2]}; };
	const auto normal = [&](const Vec3& way) {
		const Vec3 slope = {way[0] / half[0], way[1] / half[1], way[2] / half[2]};
		return slope * (1 / length(slope));
	};
	const auto add = [&](const Vec3& a, const Vec3& b, const Vec3& c) {
		triangle({place(a), place(b), place(c)}, {normal(a), normal(b), normal(c)}, {color, color, color});
	};
	for (int ring = 0; ring < kRings; ++ring) {
		for (int side = 0; side < kSides; ++side) {
			if (ring > 0) { // en los polos, un triángulo basta
				add(at(ring, side), at(ring, side + 1), at(ring + 1, side + 1));
			}
			if (ring + 1 < kRings) {
				add(at(ring, side), at(ring + 1, side + 1), at(ring + 1, side));
			} else {
				add(at(ring, side), at(ring, side + 1), at(ring + 1, side));
			}
		}
	}
}

void Shape::lathe(const Vec3& base, const std::vector<Slice>& slices, bool hasStaves, int sides) {
	for (const auto& [low, high, color] : slices) {
		const double rise = high[1] - low[1];
		const double grow = high[0] - low[0];
		const double size = std::max(std::hypot(rise, grow), 1e-9);
		for (int side = 0; side < sides; ++side) {
			const auto at = [&](int turn, const std::array<double, 2>& ring) {
				const double angle = 2 * kPi * turn / sides;
				return base + Vec3{ring[0] * std::cos(angle), ring[1], ring[0] * std::sin(angle)};
			};
			const auto normal = [&](int turn) {
				const double angle = 2 * kPi * turn / sides;
				return Vec3{std::cos(angle) * rise / size, -grow / size, std::sin(angle) * rise / size};
			};
			const Color tone = hasStaves && side % 2 == 0 ? shade(color, 0.8) : color; // las tablas de un barril
			const Vec3 a = normal(side);
			const Vec3 b = normal(side + 1);
			triangle({at(side, low), at(side + 1, low), at(side + 1, high)}, {a, b, b}, {tone, tone, tone});
			triangle({at(side, low), at(side + 1, high), at(side, high)}, {a, b, a}, {tone, tone, tone});
		}
	}
}

} // namespace meshmaze
