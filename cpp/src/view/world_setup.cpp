#include "view/world_setup.h"

#include "core/cell_height.h"
#include "core/hoist.h"
#include "core/low_passage.h"
#include "core/low_wall.h"
#include "core/outdoors.h"
#include "core/raised_floor.h"
#include "core/stair.h"
#include "core/window.h"
#include "view/palette.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace meshmaze {

DrawQuality drawQualityOf(const Settings& settings) {
	return {
		.scale = settings.resolution / 100.0,
		.samples = settings.smoothing,
		.gamma = std::pow(2.0, (settings.brightness - 5) / 5.0), // de la mitad al doble
		.hasFullFog = settings.fullFog,
		.hasGlow = settings.glow,
		.canSway = settings.dizzySway,
		.hasGrid = settings.cellGrid,
		.wallColors = settings.wallTextures ? std::vector<Color3>{} : std::vector<Color3>(std::begin(palette::kMaterials), std::end(palette::kMaterials)), // los del mapa
	};
}

void raiseWalls(Renderer& renderer, const Session& session) {
	const Blueprint& blueprint = session.blueprint();
	Maze layout = blueprint.layout;
	openWindows(layout, blueprint);
	markLows(layout, blueprint);
	markShafts(layout, blueprint);
	std::vector<Panel> panels = listWalls(layout); // sin las puertas: se dibujan aparte
	if (session.hasGravity()) {
		const std::vector<Panel> floors = listHatchPanels(layout);
		panels.insert(panels.end(), floors.begin(), floors.end());
	}
	panels = listOutdoorWalls(layout, panels, blueprint.materials);
	const std::vector<Prop> props = propsOf(blueprint);
	for (const Railing& railing : listRailings(layout, blueprint.materials)) {
		const bool isReplaced = railing.isLowWall && replacesLowWall(props, layout, railing.cell, railing.direction); // por un mueble
		if (railing.isBattlement && !isReplaced) {
			panels.push_back(lowWallAt(layout, railing));
		}
	}
	const std::vector<Panel> lows = listLowPanels(layout);
	panels.insert(panels.end(), lows.begin(), lows.end());
	const std::size_t fixed = panels.size(); // lo que viene ahora no lleva detalles, o se mueve
	const std::vector<Panel> steps = listStairPanels(layout, listAirs(layout, blueprint.materials));
	panels.insert(panels.end(), steps.begin(), steps.end());
	const std::vector<Panel> raises = listRaisePanels(layout, listAirs(layout, blueprint.materials));
	panels.insert(panels.end(), raises.begin(), raises.end());
	const std::vector<Panel> drops = listDropPanels(layout, listAirs(layout, blueprint.materials));
	panels.insert(panels.end(), drops.begin(), drops.end());
	for (const Secret& secret : session.secrets()) {
		panels.push_back(panelAt(layout, secret.cell, secret.direction));
	}
	for (const Shutter& shutter : session.shutters()) { // en el mismo orden que en scene.secrets
		panels.push_back(panelAt(layout, shutter.cell, shutter.direction));
	}
	std::vector<PanelLook> looks = dressPanels(layout, panels, blueprint.materials, blueprint.seed);
	const std::vector<Secret>& secrets = session.secrets();
	const bool hasCracks = std::any_of(secrets.begin(), secrets.end(), [](const Secret& secret) { return secret.isCracked; });
	for (std::size_t i = 0; i < looks.size(); ++i) {
		// Una tubería no puede cruzar una pared que sube, ni un lanzaclavos, ni va por el hielo ni por el casco de una nave. Y donde hay paredes que caen, una grieta
		// de adorno engañaría.
		const bool hasTrap = std::any_of(blueprint.traps.begin(), blueprint.traps.end(), [&](const TrapPlan& trap) {
			const Panel wall = panelAt(layout, trap.cell, oppositeOf(trap.direction));
			return wall.axis == panels[i].axis && wall.corner == panels[i].corner;
		});
		const bool isSmooth = (blueprint.land == Land::Snow || blueprint.land == Land::Space) && (looks[i].low == Material::Tile || looks[i].high == Material::Tile);
		const bool isPlain = i >= fixed || hasTrap || isSmooth || (hasCracks && looks[i].detail == Detail::Crack);
		looks[i].detail = isPlain ? Detail::None : looks[i].detail;
	}
	const std::vector<PanelLight> lights = lightPanels(session.layout(), panels, session.plannedLights(), blueprint.gravity);
	std::vector<bool> toxic;
	std::transform(session.now().waters.begin(), session.now().waters.end(), std::back_inserter(toxic), [](Water water) { return water == Water::ToxicPond; });
	renderer.setPanels(layout, panels, looks, lights, findGlows(layout, panels, propsOf(session.now()), session.now().burning, toxic, session.plannedLights()), blueprint.land);
	showProps(renderer, session);
	renderer.setFog(session.now(), session.lights(), session.smoke());
}

void showProps(Renderer& renderer, const Session& session) {
	std::vector<Prop> broken;
	for (const FragileProp& fragile : session.fragileProps()) {
		if (fragile.isBroken) {
			broken.push_back(fragile.prop);
		}
	}
	renderer.setProps(session.now(), broken);
}

} // namespace meshmaze
