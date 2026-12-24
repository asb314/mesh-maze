#include "core/light.h"

#include "core/guard.h"
#include "core/language.h"
#include "core/random.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

namespace {

constexpr double kDarkShare = 0.4; // qué parte del laberinto queda a oscuras, con Lighting::Zones
constexpr int kZoneCells = 22;	   // celdas de cada trozo, más o menos

// El brillo en las esquinas de una cara de esa celda.
std::array<float, 4> lightCorners(const Maze& layout, const std::vector<Light>& cells, bool gravity, int cell, int axis) {
	std::array<float, 4> corners = {};
	const int across = (axis + 1) % 3;
	const int up = (axis + 2) % 3;
	// Con gravedad, entre dos plantas solo hay una trampilla: por ahí no pasa bastante luz.
	const auto hasWay = [&](int from, int direction) { return layout.hasLink(from, direction) && !(gravity && axisOf(direction) == 1); };
	for (int corner = 0; corner < 4; ++corner) {
		const int side = across * 2 + (corner & 1 ? 0 : 1);
		const int rise = up * 2 + (corner & 2 ? 0 : 1);
		// Las cuatro celdas que se juntan en esa esquina. Se empieza en una y se va a las que comuniquen.
		std::array<int, 4> group = {cell, -1, -1, -1}; // ella, la del lado, la de arriba y la de enfrente
		for (int round = 0; round < 3; ++round) {
			const auto spread = [&](int from, int to, int direction) {
				if (group[from] >= 0 && group[to] < 0 && hasWay(group[from], direction)) {
					group[to] = layout.neighborOf(group[from], direction);
				}
			};
			spread(0, 1, side);
			spread(0, 2, rise);
			spread(1, 3, rise);
			spread(2, 3, side);
			spread(3, 1, oppositeOf(rise));
			spread(3, 2, oppositeOf(side));
		}
		double total = 0;
		int count = 0;
		for (const int member : group) {
			if (member >= 0) {
				total += brightnessOf(cells[member]);
				++count;
			}
		}
		corners[corner] = static_cast<float>(total / count);
	}
	return corners;
}

} // namespace

const char* nameLight(Light light) {
	const char* names[] = {tr("Lit"), tr("Dim"), tr("Dark")};
	static_assert(std::size(names) == kLightCount);
	return names[static_cast<int>(light)];
}

const char* nameLighting(Lighting lighting) {
	const char* names[] = {tr("Everywhere"), tr("Dark zones"), tr("Nowhere")};
	static_assert(std::size(names) == kLightingCount);
	return names[static_cast<int>(lighting)];
}

double brightnessOf(Light light) {
	return light == Light::Lit ? 1 : light == Light::Dim ? 0.3 : 0.02;
}

int sightAt(Light light, bool hasFlashlightOn) {
	if (hasFlashlightOn || light == Light::Lit) {
		return kGuardSight;
	}
	return light == Light::Dim ? 3 : 1;
}

std::vector<Light> paintLights(const Maze& layout, Lighting lighting, const std::string& seed) {
	std::vector<Light> cells(layout.links.size(), lighting == Lighting::Nowhere ? Light::Dark : Light::Lit);
	if (lighting != Lighting::Zones) {
		return cells;
	}
	Random random("luces:" + seed);
	const std::vector<int> steps = stepsFrom(layout, layout.start);
	const auto canBeDark = [&](int cell) { return cells[cell] == Light::Lit && steps[cell] > 2 && steps[cell] < kUnreachable; };
	int left = static_cast<int>(kDarkShare * layout.cellCount());
	for (int attempt = 0; attempt < layout.cellCount() && left > 0; ++attempt) {
		const int first = random.below(layout.cellCount());
		if (!canBeDark(first)) {
			continue;
		}
		// Un trozo crece desde ahí por los pasillos, de celda en celda.
		std::vector<int> zone = {first};
		cells[first] = Light::Dark;
		for (std::size_t next = 0; next < zone.size(); ++next) {
			for (int direction = 0; direction < kDirectionCount; ++direction) {
				const int beyond = layout.hasLink(zone[next], direction) ? layout.neighborOf(zone[next], direction) : -1;
				if (beyond >= 0 && canBeDark(beyond) && static_cast<int>(zone.size()) < std::min(kZoneCells, left)) {
					cells[beyond] = Light::Dark;
					zone.push_back(beyond);
				}
			}
		}
		left -= static_cast<int>(zone.size());
	}
	// Y alrededor, penumbra.
	for (int cell = 0; cell < layout.cellCount(); ++cell) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			const bool isBorder = cells[cell] == Light::Lit && cell != layout.start && layout.hasLink(cell, direction) &&
								  cells[layout.neighborOf(cell, direction)] == Light::Dark;
			if (isBorder) {
				cells[cell] = Light::Dim;
			}
		}
	}
	return cells;
}

std::vector<PanelLight> lightPanels(const Maze& layout, const std::vector<Panel>& panels, const std::vector<Light>& cells, bool gravity) {
	std::vector<PanelLight> lights;
	lights.reserve(panels.size());
	for (const Panel& panel : panels) {
		PanelLight light;
		// En el borde del laberinto solo hay celda a un lado: la otra cara no se ve.
		Cell low = panel.corner;
		--low[panel.axis];
		if (low[panel.axis] >= 0) {
			light.low = lightCorners(layout, cells, gravity, layout.indexOf(low), panel.axis);
		}
		if (panel.corner[panel.axis] < layout.size[panel.axis]) {
			light.high = lightCorners(layout, cells, gravity, layout.indexOf(panel.corner), panel.axis);
		}
		lights.push_back(light);
	}
	return lights;
}

} // namespace meshmaze
