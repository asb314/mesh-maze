#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/fog.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto de ocho celdas con un vigilante quieto en la última, y niebla en las que se digan.
Blueprint createCorridor(const std::vector<int>& foggy) {
	Blueprint plan = createEmptyBlueprint({8, 1, 2});
	for (int x = 0; x < 7; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = 7;
	plan.guards = {{6, Patrol::Still}};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	for (const int cell : foggy) {
		plan.foggy[cell] = true;
	}
	return plan;
}

// La primera celda en la que el vigilante ve al jugador, si este se acerca despacio.
int findSpottedCell(const Blueprint& plan) {
	Session session(plan);
	for (int cell = 1; cell < 6; ++cell) {
		REQUIRE(Bot(session).goTo(cell));
		session.step({0.001, 0, false, false}, kFrame);
		if (session.isChased()) {
			return cell;
		}
	}
	return -1;
}

} // namespace

TEST_CASE("Con niebla en medio, un vigilante solo ve al jugador de cerca") {
	CHECK(findSpottedCell(createCorridor({})) == 1);
	CHECK(findSpottedCell(createCorridor({1, 2, 3, 4, 5, 6})) == 4);
	CHECK(findSpottedCell(createCorridor({6})) == 4);
	CHECK(findSpottedCell(createCorridor({4})) == 4); // los dos fuera de ella, y entre los dos, un banco
	Blueprint dark = createCorridor({4});
	dark.lights.assign(dark.lights.size(), Light::Dark);
	CHECK(findSpottedCell(dark) == 5); // y a oscuras, menos aún

	Session session(createCorridor({2, 3}));
	CHECK_FALSE(session.isHidden());
	REQUIRE(Bot(session).goTo(2));
	CHECK(session.isInFog());
	CHECK(session.isHidden());
	session.toggleFlashlight(); // la linterna no lo descubre: no atraviesa la niebla
	CHECK(session.isHidden());
}

TEST_CASE("El mapa no descubre lo que tapa la niebla") {
	for (const bool isFoggy : {false, true}) {
		Blueprint plan = createCorridor(isFoggy ? std::vector{1, 2, 3, 4, 5, 6, 7} : std::vector<int>{});
		plan.guards.clear();
		Session session(plan);
		session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
		for (int frame = 0; frame < 240; ++frame) {
			session.step({}, kFrame);
		}
		CHECK(session.discovery().knows(2));
		CHECK(session.discovery().knows(6) != isFoggy);
	}
}

TEST_CASE("La niebla es más fina en sus orillas y no pasa por las paredes ni, con gravedad, por las trampillas") {
	Blueprint plan = createEmptyBlueprint({3, 2, 2});
	const auto at = [&](int x, int y, int z) { return plan.layout.indexOf({x, y, z}); };
	setLink(plan.layout, at(0, 0, 0), East, true);
	setLink(plan.layout, at(1, 0, 0), Up, true);
	plan.foggy[at(1, 0, 0)] = true;
	for (const bool gravity : {false, true}) {
		plan.gravity = gravity;
		const std::vector<Mist> fog = thickenFog(plan);
		CHECK(fog[at(1, 0, 0)].thickness == 1);
		CHECK(fog[at(0, 0, 0)].thickness > 0);
		CHECK(fog[at(0, 0, 0)].thickness < 1);
		CHECK(fog[at(2, 0, 0)].thickness == 0);
		CHECK((fog[at(1, 1, 0)].thickness > 0) != gravity);
	}
}

TEST_CASE("La niebla se guarda en el fichero y se pinta en el editor") {
	Editor editor(createEmptyBlueprint({3, 1, 3}));
	const std::string clear = writeBlueprint(editor.blueprint());
	CHECK(clear.find("fog") == std::string::npos); // los niveles de antes siguen igual
	editor.tool = Tool::Light;
	editor.light = LightOption::Fog;
	editor.press({3, -1}, false);
	editor.drag({4, -1});
	editor.release();
	CHECK(editor.blueprint().foggy[3]);
	CHECK(editor.blueprint().foggy[4]);
	CHECK(editor.blueprint().lights[3] == Light::Lit);
	const std::string text = writeBlueprint(editor.blueprint());
	CHECK(text.find("\nfog 1\n...\n~~.\n...\n") != std::string::npos);
	std::string error;
	const auto copy = readBlueprint(text, error);
	REQUIRE(copy);
	CHECK(*copy == editor.blueprint());
	editor.resize({2, 1, 3});
	CHECK(editor.blueprint().foggy[2]);
	CHECK_FALSE(editor.blueprint().foggy[1]);
	editor.press({2, -1}, true);
	editor.release();
	CHECK_FALSE(editor.blueprint().foggy[2]);
	editor.undo();
	CHECK(editor.blueprint().foggy[2]);

	std::string broken = text;
	broken.replace(broken.find("~~."), 3, "~x.");
	CHECK_FALSE(readBlueprint(broken, error));
}

TEST_CASE("Al azar, los bancos de niebla quedan lejos del inicio, y el laberinto se puede terminar") {
	int banks = 0;
	for (int number = 0; number < 30; ++number) {
		CAPTURE(number);
		Level level = {"libre", "", "", 5 + number % 3, "niebla" + std::to_string(number), number % 2 == 0};
		level.guards = number % 3;
		level.fogs = 1 + number % kMaxFogs;
		const Blueprint plan = createBlueprint(level);
		CHECK(createBlueprint(level) == plan);
		CHECK(checkBlueprint(plan).empty());
		CHECK(plan.hasFog());
		const std::vector<int> steps = stepsFrom(plan.layout, plan.layout.start);
		for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
			CHECK((!plan.foggy[cell] || steps[cell] > 1));
		}
		banks += static_cast<int>(std::count(plan.foggy.begin(), plan.foggy.end(), true));
		level.fogs = 0;
		Blueprint clear = createBlueprint(level);
		clear.foggy = plan.foggy;
		CHECK(clear == plan); // no cambia nada más
		Session session(plan);
		REQUIRE(Bot(session).sneakTo(session.maze().exit));
	}
	CHECK(banks > 200);
}
