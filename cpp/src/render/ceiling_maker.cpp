#include "render/ceiling_maker.h"

#include "core/ceiling_shape.h"
#include "core/random.h"
#include "render/shape.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>

namespace meshmaze {

namespace {

constexpr int kSteps = 6;		   // trozos de cada media curva
constexpr int kPoints = 2 * kSteps; // y de la celda entera
constexpr double kBeamHalf = 0.035;
constexpr double kPilasterDepth = 0.04; // lo que sale de la pared: menos de lo que se acerca el jugador

// De 0 a 1, más juntos cerca de las paredes, donde la curva es más empinada.
double pointAt(int point) {
	return 0.5 * (1 - std::cos(std::numbers::pi * point / kPoints));
}

// De qué color es la obra. En una pared lisa, como si fuera de yeso.
Color masonryOf(Material material, Land land) {
	switch (material) {
	case Material::Brick:
		return {0.42, 0.21, 0.15};
	case Material::Metal:
		return {0.33, 0.36, 0.41};
	case Material::Wood:
		return {0.38, 0.25, 0.14};
	case Material::Tile:
		return land == Land::Snow ? Color{0.46, 0.62, 0.74} : land == Land::Space ? Color{0.5, 0.53, 0.58} : Color{0.24, 0.36, 0.34};
	case Material::Plain:
		return {0.22, 0.28, 0.42};
	case Material::Castle:
		return {0.36, 0.31, 0.25};
	case Material::Hotel:
	case Material::Marble:
		return {0.62, 0.56, 0.45};
	case Material::Kitchen:
	case Material::Pool:
	case Material::Gym:
		return {0.55, 0.57, 0.55};
	default:
		return {0.38, 0.34, 0.3};
	}
}

// Las vigas son de madera, menos en un sitio de metal.
Color beamOf(Material material, Land land) {
	const bool isMetal = material == Material::Metal || (material == Material::Tile && land == Land::Space);
	return isMetal ? Color{0.4, 0.43, 0.48} : Color{0.4, 0.27, 0.15};
}

// Una celda: x hacia el este, z hacia el sur y la altura desde el suelo de su planta.
struct Site {
	const Blueprint& plan;
	const CeilingPlan& ceilings;
	Shape& shape;
	int cell;
	Vec3 corner;

	Vec3 at(double x, double height, double z) const { return corner + Vec3{x, height, z}; }
	Material material() const { return plan.materials[cell]; }
};

// Dos vigas a lo ancho, con una ménsula en cada punta que da a una pared.
void addBeams(const Site& site) {
	const int run = site.ceilings.runOf(site.cell);
	const int side = run == East ? South : East;
	const Color wood = beamOf(site.material(), site.plan.land);
	const auto put = [&](double along, double across, double height, double halfAlong, double halfAcross, double halfHeight, const Color& color) {
		const bool isEast = run == East;
		site.shape.box(site.at(isEast ? along : across, height, isEast ? across : along), {isEast ? halfAlong : halfAcross, halfHeight, isEast ? halfAcross : halfAlong}, 0, color);
	};
	for (const double along : kBeamPlaces) {
		// Cada una, de un tono, y el mismo de una pared a la otra.
		const double place = site.corner[axisOf(run)] + along;
		const Color color = shade(wood, 0.9 + 0.2 * std::abs(std::sin(7.3 * place + 2.1 * site.corner[1])));
		put(along, 0.5, 1 - kBeamDepth / 2, kBeamHalf, 0.5, kBeamDepth / 2, color);
		for (const int way : {side, oppositeOf(side)}) {
			if (site.ceilings.isWall(site.cell, way)) {
				put(along, signOf(way) > 0 ? 0.975 : 0.025, 1 - kBeamDepth - 0.025, 0.8 * kBeamHalf, 0.025, 0.025, shade(color, 0.8));
			}
		}
	}
}

// La bóveda: una hilada de piedras, o de tablas, por cada trozo de la curva.
void addVault(const Site& site, Random& random) {
	const Color stone = masonryOf(site.material(), site.plan.land);
	const bool isSmooth = site.material() == Material::Metal || site.material() == Material::Plain || (site.material() == Material::Tile && site.plan.land == Land::Space);
	const auto place = [&](int i, int j) { return site.at(pointAt(i), site.ceilings.vaultAt(site.cell, pointAt(i), pointAt(j)), pointAt(j)); };
	for (int i = 0; i < kPoints; ++i) {
		for (int j = 0; j < kPoints; ++j) {
			const Vec3 corners[] = {place(i, j), place(i + 1, j), place(i + 1, j + 1), place(i, j + 1)};
			const Color color = shade(stone, isSmooth ? 1 : 0.88 + 0.24 * random.next());
			// Cada cara se parte por donde se cruzan dos curvas: la diagonal de la celda que pasa por ella.
			const int first = i + j == kPoints - 1 ? 1 : 0;
			for (const int step : {1, 2}) {
				const Vec3& a = corners[first];
				const Vec3& b = corners[(first + step) % 4];
				const Vec3& c = corners[(first + step + 1) % 4];
				const Vec3 normal = cross(b - a, c - a);
				const Vec3 way = normal * (1 / std::max(length(normal), 1e-12));
				site.shape.triangle({a, b, c}, {way, way, way}, {color, color, color});
			}
		}
	}
}

// Un arco de dovelas, macizo hasta el techo, y sus pilastras.
void addArch(const Site& site, const CeilingArch& arch) {
	const Color stone = arch.isVaulted || site.material() != Material::Wood ? masonryOf(site.material(), site.plan.land) : beamOf(site.material(), site.plan.land);
	const bool isEast = arch.direction == East;
	const auto at = [&](double along, double height, double out) { return isEast ? site.at(1 + out, height, along) : site.at(along, height, 1 + out); };
	for (int point = 0; point < kPoints; ++point) {
		const double from = pointAt(point);
		const double to = pointAt(point + 1);
		const double low = site.ceilings.archAt(arch, from);
		const double high = site.ceilings.archAt(arch, to);
		const Color color = shade(stone, point % 2 == 0 ? 1.12 : 0.98);
		site.shape.quad(at(from, low, -kRibHalf), at(to, high, -kRibHalf), at(to, high, kRibHalf), at(from, low, kRibHalf), shade(color, 0.92));
		for (const double out : {-kRibHalf, kRibHalf}) {
			site.shape.quad(at(from, low, out), at(to, high, out), at(to, 1, out), at(from, 1, out), color);
		}
	}
	for (const bool isHigh : {false, true}) {
		if (!(isHigh ? arch.hasHighPilaster : arch.hasLowPilaster)) {
			continue;
		}
		const double spring = site.ceilings.archAt(arch, isHigh ? 1 : 0);
		const bool isAir = !site.plan.layout.isInUse(arch.cell) || !site.plan.layout.isInUse(site.plan.layout.neighborOf(arch.cell, arch.direction));
		const double foot = isAir ? spring - 0.12 : 0; // en lo alto de una sala, solo una ménsula
		const auto block = [&](double low, double high, double depth, double half, const Color& color) {
			const double along = isHigh ? 1 - depth / 2 : depth / 2;
			site.shape.box(at(along, (low + high) / 2, 0), isEast ? Vec3{half, (high - low) / 2, depth / 2} : Vec3{depth / 2, (high - low) / 2, half}, 0, color);
		};
		block(foot, spring - 0.04, kPilasterDepth, 0.85 * kRibHalf, stone);
		block(spring - 0.04, spring + 0.01, 1.4 * kPilasterDepth, 1.15 * kRibHalf, shade(stone, 1.15));
		if (!isAir) {
			block(0, 0.06, 1.4 * kPilasterDepth, 1.15 * kRibHalf, shade(stone, 0.9));
		}
	}
}

// Recorre las celdas de un plano, cada una con su luz.
class Painter {
public:
	Painter(std::vector<float>& values, const Blueprint& plan) : m_values(values), m_plan(plan), m_ceilings(plan), m_lights(lightsOf(plan)) {}

	const CeilingPlan& ceilings() const { return m_ceilings; }

	void draw(int cell, const std::function<void(const Site&)>& add) {
		const Cell place = m_plan.layout.cellOf(cell);
		Shape shape(m_values, {}, {packLight(m_lights[cell])}, &m_plan.layout);
		add({m_plan, m_ceilings, shape, cell, {static_cast<double>(place[0]), static_cast<double>(place[1]), static_cast<double>(place[2])}});
	}

	void drawAll(CeilingShape kind, const std::function<void(const Site&)>& add) {
		for (int cell = 0; cell < m_plan.layout.cellCount(); ++cell) {
			if (m_plan.ceilings[cell] == kind) {
				draw(cell, add);
			}
		}
	}

private:
	std::vector<float>& m_values;
	const Blueprint& m_plan;
	CeilingPlan m_ceilings;
	std::vector<Light> m_lights;
};

} // namespace

void addCeilings(std::vector<float>& values, const Blueprint& plan) {
	if (!hasCeilingShapes(plan)) {
		return;
	}
	Painter painter(values, plan);
	painter.drawAll(CeilingShape::Beams, addBeams);
	for (const CeilingArch& arch : painter.ceilings().listArches()) {
		painter.draw(arch.cell, [&](const Site& site) { addArch(site, arch); });
	}
}

std::vector<float> buildVaults(const Blueprint& plan) {
	std::vector<float> values;
	if (hasCeilingShapes(plan)) {
		Random random("techos:" + plan.seed);
		Painter(values, plan).drawAll(CeilingShape::Vault, [&](const Site& site) {
			if (site.cell != plan.layout.exit) { // la salida brilla entera
				addVault(site, random);
			}
		});
	}
	return values;
}

} // namespace meshmaze
