#include "core/blueprint.h"
#include "core/blueprint_check.h"
#include "core/guard.h"
#include "core/light.h"
#include "core/session.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr float kDarkLight = 0.02f;

// El panel que hay a ese lado de una celda.
int panelAt(const std::vector<Panel>& panels, const Cell& corner, int axis) {
	const auto found = std::find_if(panels.begin(), panels.end(), [&](const Panel& panel) { return panel.corner == corner && panel.axis == axis; });
	REQUIRE(found != panels.end());
	return static_cast<int>(found - panels.begin());
}

// Un pasillo recto de siete celdas, con el inicio en una punta y la salida en la otra.
Blueprint createCorridor() {
	Blueprint plan = createEmptyBlueprint({7, 1, 2});
	for (int x = 0; x + 1 < 7; ++x) {
		plan.layout.links[x] |= 1 << East;
		plan.layout.links[x + 1] |= 1 << West;
	}
	plan.layout.start = 0;
	plan.layout.exit = 6;
	return plan;
}

Level levelWith(int size, const std::string& seed, Lighting lighting, bool gravity = false) {
	Level level;
	level.size = size;
	level.seed = seed;
	level.gravity = gravity;
	level.lighting = lighting;
	return level;
}

} // namespace

TEST_CASE("La luz no se cuela por las paredes, y por los pasillos cambia poco a poco") {
	Blueprint plan = createCorridor();
	for (int x = 3; x < 7; ++x) {
		plan.lights[x] = Light::Dark;
	}
	const std::vector<Panel> panels = listWalls(plan.layout);
	const std::vector<PanelLight> lights = lightPanels(plan.layout, panels, plan.lights, false);
	REQUIRE(lights.size() == panels.size());

	// La pared entre el pasillo, a oscuras, y la fila de al lado, que sigue con luz.
	const PanelLight& dark = lights[panelAt(panels, {5, 0, 1}, 2)];
	for (int corner = 0; corner < 4; ++corner) {
		CHECK(dark.low[corner] == doctest::Approx(kDarkLight));
		CHECK(dark.high[corner] == 1);
	}
	// Donde empieza lo oscuro, un lado va a media luz y sigue igual en la celda siguiente: sin saltos.
	const PanelLight& before = lights[panelAt(panels, {2, 0, 1}, 2)];
	const PanelLight& after = lights[panelAt(panels, {3, 0, 1}, 2)];
	CHECK(before.low[0] == 1);
	CHECK(before.low[1] == doctest::Approx((1 + kDarkLight) / 2));
	CHECK(after.low[0] == before.low[1]);
	CHECK(after.low[2] == before.low[3]);
	CHECK(after.low[1] == doctest::Approx(kDarkLight));
}

TEST_CASE("Las zonas a oscuras respetan el inicio, y salen siempre iguales") {
	for (int seed = 0; seed < 30; ++seed) {
		const std::string name = "luz" + std::to_string(seed);
		CAPTURE(name);
		const Blueprint plan = createBlueprint(levelWith(6, name, Lighting::Zones, seed % 2 == 0));
		const std::vector<int> steps = stepsFrom(plan.layout, plan.layout.start);
		CHECK(plan.hasDark());
		CHECK(plan.lights[plan.layout.start] == Light::Lit);
		for (std::size_t cell = 0; cell < plan.lights.size(); ++cell) {
			CHECK((steps[cell] > 2 || plan.lights[cell] != Light::Dark));
		}
		const auto darkCount = std::count(plan.lights.begin(), plan.lights.end(), Light::Dark);
		CHECK(darkCount * 2 < static_cast<long>(plan.lights.size()));
		CHECK(paintLights(plan.layout, Lighting::Zones, name) == plan.lights);
	}
	const Blueprint lit = createBlueprint(levelWith(4, "a", Lighting::Everywhere));
	const Blueprint dark = createBlueprint(levelWith(4, "a", Lighting::Nowhere));
	CHECK_FALSE(lit.hasDark());
	CHECK(std::count(dark.lights.begin(), dark.lights.end(), Light::Dark) == 64);
	CHECK(lit.layout == dark.layout); // la luz no cambia el laberinto
	CHECK(lit.crystals == dark.crystals);
}

TEST_CASE("Las lámparas que fallan se apagan de golpe y avisan antes de volver, siempre al mismo ritmo") {
	CHECK(flickerAt(0) == Light::Lit);
	CHECK(flickerAt(kFlickerLit + 0.01) == Light::Dark);
	CHECK(flickerAt(kFlickerLit + kFlickerDark + 0.01) == Light::Dim);
	CHECK(flickerAt(kFlickerLit + kFlickerDark + kFlickerDim + 0.01) == Light::Lit);
	CHECK(powerAt(Light::Dark) == 0);
	CHECK(powerAt(Light::Lit) == 1);

	// Sin golpes de luz: llega a lo mismo, pero de una centésima a otra cambia muy poco.
	CHECK(softPowerAt(kFlickerLit - 0.01) == 1);
	CHECK(softPowerAt(kFlickerLit + 1) == 0);
	for (double seconds = 0; seconds < 10; seconds += 0.01) {
		CHECK(std::abs(softPowerAt(seconds + 0.01) - softPowerAt(seconds)) < 0.03);
	}

	Blueprint plan = createCorridor();
	plan.lights[2] = Light::Flickering;
	plan.lights[4] = Light::Dark;
	Session session(plan);
	CHECK(session.plannedLights()[2] == Light::Flickering);
	int changes = 0;
	for (int frame = 0; frame < 120 * 12; ++frame) {
		session.step({}, 1.0 / 120); // también antes de echar a andar
		const std::vector<GameEvent> events = session.takeEvents();
		changes += static_cast<int>(std::count(events.begin(), events.end(), GameEvent::LightsChanged));
		CHECK(session.lights()[2] == session.flicker());
		CHECK(session.lights()[0] == Light::Lit); // a las demás no les pasa nada
		CHECK(session.lights()[4] == Light::Dark);
	}
	CHECK(changes == 7); // dos vueltas de 4,9 segundos y un apagón
}

TEST_CASE("La luz que falla viaja a la tarjeta gráfica aparte de la que hay siempre") {
	// Lo mismo que unpackLight, en shaders.h.
	const auto unpack = [](float light, double power) {
		const double flickering = std::floor(light / 8);
		return light - 8 * flickering + flickering / 64 * power;
	};
	for (const Light phase : {Light::Lit, Light::Dim, Light::Dark}) {
		CHECK(unpack(packLight(Light::Flickering), powerAt(phase)) == doctest::Approx(brightnessOf(phase)).epsilon(0.05));
		CHECK(unpack(packLight(phase), 0) == doctest::Approx(brightnessOf(phase)));
	}
	const Blueprint plan = createBlueprint(levelWith(6, "fallan", Lighting::Flickering));
	CHECK(std::count(plan.lights.begin(), plan.lights.end(), Light::Flickering) > 0);
	CHECK(std::count(plan.lights.begin(), plan.lights.end(), Light::Dark) == 0);
	CHECK(plan.lights[plan.layout.start] == Light::Lit);
}

TEST_CASE("Cuando se apagan las lámparas, se puede pasar por delante de un vigilante") {
	// Quieto a cuatro celdas de donde se para el jugador, con todo el pasillo fallando.
	Blueprint plan = createCorridor();
	plan.lights.assign(plan.lights.size(), Light::Flickering);
	plan.guards = {{5, Patrol::Still, {}}};
	Session session(plan);
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0); // hacia el este
	while (session.flicker() == Light::Lit) {
		session.step({}, 1.0 / 120);
	}
	while (session.flicker() == Light::Dark) { // sale del refugio, que es la celda del inicio
		CHECK_FALSE(session.isChased());
		session.step({session.currentCell() == 0 ? 1.0 : 0.0, 0, false, false}, 1.0 / 120);
	}
	for (int frame = 0; frame < 120 * 3 && !session.isChased(); ++frame) { // y se queda ahí cuando vuelven
		session.step({}, 1.0 / 120);
	}
	CHECK(session.isChased());
}

TEST_CASE("A oscuras, los vigilantes solo descubren a quien pasa a su lado o lleva la linterna encendida") {
	CHECK(sightAt(Light::Lit, false) == kGuardSight);
	CHECK(sightAt(Light::Dark, true) == kGuardSight);
	CHECK(sightAt(Light::Dim, false) < kGuardSight);
	CHECK(sightAt(Light::Dark, false) < sightAt(Light::Dim, false));

	// El mismo pasillo de tres maneras, con un vigilante quieto a cuatro celdas de donde se para el jugador.
	const auto isCaught = [](Light light, bool isOn) {
		Blueprint plan = createCorridor();
		plan.lights.assign(plan.lights.size(), light);
		plan.guards = {{5, Patrol::Still, {}}};
		Session session(plan);
		if (isOn) {
			session.toggleFlashlight();
		}
		session.turn(std::numbers::pi / 2 - session.look().yaw, 0); // hacia el este
		for (int frame = 0; frame < 120 * 6 && session.timesCaught() == 0; ++frame) {
			// El inicio es un refugio: hay que salir de él.
			session.step({session.currentCell() == 0 ? 1.0 : 0.0, 0, false, false}, 1.0 / 120);
		}
		return session.timesCaught() > 0;
	};
	CHECK(isCaught(Light::Lit, false));
	CHECK(isCaught(Light::Dark, true));
	CHECK_FALSE(isCaught(Light::Dark, false));
}

TEST_CASE("La linterna se lleva desde el principio, salvo si está en el plano: entonces hay que cogerla") {
	Blueprint plan = createCorridor();
	plan.lights.assign(plan.lights.size(), Light::Dark);
	Session carried(plan);
	CHECK(carried.hasFlashlight());
	CHECK(carried.needsFlashlight());
	carried.toggleFlashlight();
	CHECK(carried.isFlashlightOn());
	CHECK_FALSE(carried.needsFlashlight());
	carried.toggleFlashlight();
	CHECK_FALSE(carried.isFlashlightOn());
	CHECK_FALSE(carried.needsFlashlight()); // ya sabe cómo

	plan.flashlight = 2;
	Session found(plan);
	found.toggleFlashlight();
	CHECK_FALSE(found.hasFlashlight());
	CHECK_FALSE(found.isFlashlightOn());
	found.turn(std::numbers::pi / 2 - found.look().yaw, 0); // hacia el este
	bool isTold = false;
	for (int frame = 0; frame < 120 * 3 && !found.hasFlashlight(); ++frame) {
		found.step({1, 0, false, false}, 1.0 / 120);
		const std::vector<GameEvent> events = found.takeEvents();
		isTold = isTold || std::find(events.begin(), events.end(), GameEvent::FlashlightTaken) != events.end();
	}
	CHECK(found.hasFlashlight());
	CHECK(found.isFlashlightOn());
	CHECK(isTold);
}

TEST_CASE("Se avisa si no se puede llegar a la linterna") {
	Blueprint plan = createCorridor();
	plan.flashlight = 3;
	CHECK(checkBlueprint(plan).empty());
	plan.flashlight = 9; // en la fila de al lado, sin pasos
	const std::vector<Problem> problems = checkBlueprint(plan);
	REQUIRE(problems.size() == 1);
	CHECK_FALSE(problems[0].isSerious);
	CHECK(problems[0].cell == 9);
}
