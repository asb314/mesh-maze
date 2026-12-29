#include "core/light.h"

#include "core/guard.h"
#include "core/language.h"
#include "core/random.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <numbers>

namespace meshmaze {

namespace {

constexpr double kDarkShare = 0.4; // qué parte del laberinto queda a oscuras, con Lighting::Zones
constexpr int kZoneCells = 22;	   // celdas de cada trozo, más o menos

// Un número de 0 a 1, siempre el mismo para esos dos.
double rollOf(int one, int other) {
	std::uint32_t mix = static_cast<std::uint32_t>(one) * 73856093U ^ static_cast<std::uint32_t>(other) * 19349663U;
	mix = (mix ^ mix >> 15) * 2246822519U;
	mix = (mix ^ mix >> 13) * 3266489917U;
	return (mix ^ mix >> 16) / 4294967296.0;
}

// El brillo en las esquinas de una cara de esa celda.
std::array<float, 4> lightCorners(const Maze& layout, const std::vector<Light>& cells, bool gravity, int cell, int axis) {
	std::array<float, 4> corners = {};
	const int across = (axis + 1) % 3;
	const int up = (axis + 2) % 3;
	// Con gravedad, entre dos plantas solo hay una trampilla: por ahí no pasa bastante luz.
	const auto hasWay = [&](int from, int direction) { return (layout.hasLink(from, direction) && (!(gravity && axisOf(direction) == 1) || layout.isStairWay(from, direction))) || layout.opensHall(from, direction) || layout.hasLowWall(from, direction); };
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
		double steady = 0;
		double flickering = 0;
		int count = 0;
		for (const int member : group) {
			if (member >= 0) {
				const bool isFlickering = cells[member] == Light::Flickering;
				const double low = brightnessOf(isFlickering ? Light::Dark : cells[member]);
				steady += low;
				flickering += isFlickering ? brightnessOf(Light::Lit) - low : 0;
				++count;
			}
		}
		corners[corner] = packLight(steady / count, flickering / count);
	}
	return corners;
}

} // namespace

const char* nameLight(Light light) {
	const char* names[] = {tr("Lit"), tr("Dim"), tr("Dark"), tr("Flickering")};
	static_assert(std::size(names) == kLightCount);
	return names[static_cast<int>(light)];
}

const char* nameLighting(Lighting lighting) {
	const char* names[] = {tr("Everywhere"), tr("Dark zones"), tr("Nowhere"), tr("Flickering")};
	static_assert(std::size(names) == kLightingCount);
	return names[static_cast<int>(lighting)];
}

double brightnessOf(Light light) {
	return light == Light::Dim ? 0.3 : light == Light::Dark ? 0.02 : 1;
}

Light flickerAt(double seconds) {
	const double time = std::fmod(seconds, kFlickerLit + kFlickerDark + kFlickerDim);
	return time < kFlickerLit ? Light::Lit : time < kFlickerLit + kFlickerDark ? Light::Dark : Light::Dim;
}

double powerAt(Light flicker) {
	const double low = brightnessOf(Light::Dark);
	return (brightnessOf(flicker) - low) / (1 - low);
}

double softPowerAt(double seconds) {
	const double dark = std::fmod(seconds, kFlickerLit + kFlickerDark + kFlickerDim) - kFlickerLit; // lo que llevan apagadas
	return std::clamp(std::max(1 - dark / 0.5, (dark - kFlickerDark) / kFlickerDim), 0.0, 1.0);
}

double loosePowerAt(double seconds, int cell) {
	constexpr double kBeat = 0.5; // en cada uno se apaga una vez como mucho: así no pasa de tres en un segundo
	constexpr int kMoodBeats = 8; // y cada tantos cambia de humor
	const double beats = seconds / kBeat + 31 * rollOf(cell, -1);
	const int beat = static_cast<int>(beats);
	const int mood = beat / kMoodBeats;
	const double humor = rollOf(cell, mood);
	const double buzz = 0.95 + 0.05 * std::sin(41 * seconds + cell); // un temblor que casi no se nota
	if (humor < 0.35) {
		return buzz;
	}
	if (humor > 0.85 && beat % kMoodBeats < 4) { // se queda apagada, y por el filamento aún pasa algo
		return 0.06 * buzz;
	}
	// Se apaga un momento, más o menos largo, en cualquier parte del golpe.
	const int roll = 8 * beat;
	const double length = 0.12 + 0.3 * rollOf(cell, roll + 1);
	const double from = (1 - length) * rollOf(cell, roll + 2);
	const double place = beats - beat;
	const bool isOut = rollOf(cell, roll + 3) < 0.8 && place >= from && place < from + length;
	return isOut ? 0.3 * rollOf(cell, roll + 4) : buzz;
}

double softLoosePowerAt(double seconds, int cell) {
	return 0.75 + 0.25 * std::sin(2 * std::numbers::pi * (seconds / 3.5 + rollOf(cell, -1)));
}

float packLight(double steady, double flickering) {
	return static_cast<float>(steady + 8 * std::round(64 * flickering)); // la primera nunca llega a 8
}

float packLight(Light light) {
	const double low = brightnessOf(light == Light::Flickering ? Light::Dark : light);
	return packLight(low, brightnessOf(light) - low);
}

int sightAt(Light light, bool hasFlashlightOn) {
	if (hasFlashlightOn || light == Light::Lit || light == Light::Flickering) {
		return kGuardSight;
	}
	return light == Light::Dim ? 3 : 1;
}

std::vector<Light> paintLights(const Maze& layout, Lighting lighting, const std::string& seed) {
	std::vector<Light> cells(layout.links.size(), lighting == Lighting::Nowhere ? Light::Dark : Light::Lit);
	if (lighting != Lighting::Zones && lighting != Lighting::Flickering) {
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
	if (lighting == Lighting::Flickering) {
		std::replace(cells.begin(), cells.end(), Light::Dark, Light::Flickering);
		return cells;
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
