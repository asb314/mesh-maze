// Cómo es cada vigilante: lo que ve a oscuras, si es astuto, lo que aguanta y lo que corre.
#include "core/blueprint_text.h"
#include "core/session.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr double kPi = std::numbers::pi;
constexpr int kLength = 16;

// Un pasillo recto y a oscuras hacia el este, con la salida al fondo de otro que sale del inicio, y un vigilante quieto.
Blueprint createDarkCorridor(int guard, GuardKind kind, const GuardTraits& traits = {}) {
	Blueprint plan = createEmptyBlueprint({kLength, 1, 2});
	for (int cell = 0; cell + 1 < kLength; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, 0, South, true);
	plan.layout.exit = kLength;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	plan.lights.assign(plan.lights.size(), Light::Dark);
	plan.guards = {{guard, Patrol::Still, {}, kind, traits}};
	return plan;
}

void play(Session& session, double seconds, const PlayerInput& input = {0.001, 0, false, false}) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step(input, kFrame);
	}
}

// Anda por el pasillo hacia el este hasta esa celda, y dice si lo han visto por el camino.
bool isSeenWalkingTo(Session& session, int cell) {
	session.turn(kPi / 2 - session.look().yaw, 0);
	for (int frame = 0; frame < 3000 && session.position()[0] < cell + 0.5; ++frame) {
		session.step({1}, kFrame);
		if (session.isChased()) {
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("Cada clase es de una manera, y se le puede cambiar todo") {
	CHECK(eyesOf(GuardKind::Plain) == Eyes::Plain);
	CHECK(eyesOf(GuardKind::Hunter) == Eyes::Flashlight);
	CHECK(eyesOf(GuardKind::Wraith) == Eyes::Night);
	CHECK(eyesOf(GuardKind::Flyer) == Eyes::Night);
	CHECK(eyesOf(GuardKind::Flyer, Eyes::Plain) == Eyes::Plain);
	for (int kind = 0; kind < kGuardKindCount; ++kind) {
		const auto guard = static_cast<GuardKind>(kind);
		CHECK(eyesOf(guard) != Eyes::Usual);
		CHECK(healthOf(guard, Toughness::Weak) * 2 == healthOf(guard));
		CHECK(healthOf(guard, Toughness::Tough) == healthOf(guard) * 2);
	}
	CHECK(speedOf(Pace::Slow) < 1);
	CHECK(speedOf(Pace::Usual) == 1);
	CHECK(speedOf(Pace::Fast) > 1);
}

TEST_CASE("A oscuras unos solo ven de cerca, y las criaturas de la noche, igual que a plena luz") {
	const auto isSeen = [](GuardKind kind, Eyes eyes) {
		Session session(createDarkCorridor(10, kind, {.eyes = eyes}));
		return isSeenWalkingTo(session, 7); // a tres celdas
	};
	CHECK_FALSE(isSeen(GuardKind::Plain, Eyes::Usual));
	CHECK_FALSE(isSeen(GuardKind::Shooter, Eyes::Usual));
	CHECK_FALSE(isSeen(GuardKind::Boss, Eyes::Usual));
	CHECK(isSeen(GuardKind::Wraith, Eyes::Usual));
	CHECK(isSeen(GuardKind::Flyer, Eyes::Usual));
	CHECK(isSeen(GuardKind::Hunter, Eyes::Usual)); // mira hacia el pasillo más largo, que es por donde viene
	CHECK_FALSE(isSeen(GuardKind::Wraith, Eyes::Plain));
	CHECK_FALSE(isSeen(GuardKind::Hunter, Eyes::Plain));
	CHECK(isSeen(GuardKind::Plain, Eyes::Night));
	CHECK(isSeen(GuardKind::Plain, Eyes::Flashlight));

	// De cerca ven todos; y con la niebla en medio, ninguno de lejos.
	Session close(createDarkCorridor(10, GuardKind::Plain));
	CHECK(isSeenWalkingTo(close, 9));
	Blueprint foggy = createDarkCorridor(10, GuardKind::Flyer);
	foggy.foggy.assign(foggy.foggy.size(), true);
	Session hidden(foggy);
	CHECK_FALSE(isSeenWalkingTo(hidden, 7));

	Session watched(createDarkCorridor(12, GuardKind::Flyer));
	CHECK(isSeenWalkingTo(watched, 1) == false);
	CHECK(watched.isHidden());
	CHECK(watched.isNightWatched());
	Session calm(createDarkCorridor(12, GuardKind::Plain));
	CHECK_FALSE(calm.isNightWatched());
}

TEST_CASE("Quien no ve a oscuras va a tientas: despacio y parándose") {
	// Da la vuelta entre dos sitios, en los primeros segundos.
	const auto walk = [](GuardKind kind, Eyes eyes, Light light) {
		Blueprint plan = createDarkCorridor(4, kind, {.eyes = eyes});
		plan.guards[0].patrol = Patrol::Route;
		plan.guards[0].route = {14};
		plan.lights.assign(plan.lights.size(), light);
		Session session(plan);
		play(session, 6);
		return session.guards()[0].position()[0];
	};
	const double lit = walk(GuardKind::Plain, Eyes::Usual, Light::Lit);
	const double dark = walk(GuardKind::Plain, Eyes::Usual, Light::Dark);
	CHECK(dark > 5);
	CHECK(dark - 4.5 < 0.45 * (lit - 4.5));
	CHECK(walk(GuardKind::Plain, Eyes::Usual, Light::Dim) == lit);
	CHECK(walk(GuardKind::Plain, Eyes::Night, Light::Dark) == lit);
	CHECK(walk(GuardKind::Hunter, Eyes::Usual, Light::Dark) == lit);

	// Persiguiendo a alguien, lo guía la linterna de su presa, si la lleva encendida.
	for (const bool hasLight : {false, true}) {
		Session session(createDarkCorridor(6, GuardKind::Plain));
		REQUIRE(isSeenWalkingTo(session, 5));
		if (hasLight) {
			session.toggleFlashlight();
		}
		play(session, 0.1);
		CHECK(session.guards()[0].isGroping() == !hasLight);
	}
}

TEST_CASE("Quien lleva linterna solo ve lo que alumbra: por detrás se le puede llegar") {
	// Al principio mira hacia el pasillo más largo: en la cuarta celda, hacia el este, de espaldas al que viene del inicio.
	Session behind(createDarkCorridor(4, GuardKind::Hunter));
	CHECK(behind.guards()[0].facing() == East);
	CHECK_FALSE(isSeenWalkingTo(behind, 2));

	const std::vector<int> beam = behind.listBeam(behind.guards()[0]);
	CHECK(beam == std::vector<int>{4, 5, 6, 7, 8, 9});
	CHECK(behind.isHidden());
	Blueprint dead = createDarkCorridor(5, GuardKind::Hunter); // y con pared detrás, mira hacia el inicio: a quien está allí lo alumbra
	setLink(dead.layout, 5, East, false);
	Session lighted(dead);
	CHECK(lighted.guards()[0].facing() == West);
	CHECK_FALSE(lighted.isHidden());

	// Con todo encendido no la necesita, y ve igual por delante que por detrás.
	Blueprint plan = createDarkCorridor(4, GuardKind::Hunter);
	plan.lights.assign(plan.lights.size(), Light::Lit);
	Session lit(plan);
	CHECK(lit.listBeam(lit.guards()[0]).empty());
	CHECK(isSeenWalkingTo(lit, 2));

	// Desde la luz también alumbra lo que tiene a oscuras delante.
	plan.lights[8] = Light::Dark;
	Session edge(plan);
	CHECK(edge.listBeam(edge.guards()[0]).size() == 6);

	// La luz no atraviesa una puerta cerrada ni una pared; una ventana, sí.
	Blueprint shut = createDarkCorridor(4, GuardKind::Hunter);
	shut.doors = {doorAt(shut.layout, 6, East)};
	Session blocked(shut);
	CHECK(blocked.listBeam(blocked.guards()[0]) == std::vector<int>{4, 5, 6});
	Blueprint walled = createDarkCorridor(4, GuardKind::Hunter);
	setLink(walled.layout, 6, East, false);
	walled.windows = {windowAt(walled.layout, 6, East, true)};
	Session seen(walled);
	CHECK(seen.guards()[0].facing() == West); // ahora el más largo es el otro
	CHECK(seen.listBeam(seen.guards()[0]) == std::vector<int>{4, 3, 2, 1, 0});
	setLink(walled.layout, 0, East, false);
	setLink(walled.layout, 0, South, true);
	Session through(walled);
	CHECK(listAhead(through.walls(), 4, East, kGuardSight) == std::vector<int>{5, 6, 7, 8, 9});

	Session fallen(createDarkCorridor(4, GuardKind::Hunter));
	CHECK(fallen.listBeam(Session(createDarkCorridor(4, GuardKind::Plain)).guards()[0]).empty());
}

TEST_CASE("Uno resistente aguanta el doble, y uno rápido llega antes") {
	for (const Toughness toughness : {Toughness::Weak, Toughness::Usual, Toughness::Tough}) {
		const Maze maze = createDarkCorridor(4, GuardKind::Plain).layout;
		Guard guard(maze, 4, {4}, "golpes", false, GuardKind::Plain, Skill::Normal, {.toughness = toughness});
		CHECK(guard.health() == guard.fullHealth());
		int hits = 0;
		for (; guard.isAlive(); ++hits) {
			guard.hurt(1);
		}
		CHECK(hits == healthOf(GuardKind::Plain, toughness));
		guard.rise(maze);
		CHECK(guard.health() == healthOf(GuardKind::Plain, toughness));
	}
	const auto walk = [](Pace pace) {
		const Maze maze = createDarkCorridor(4, GuardKind::Plain).layout;
		Guard guard(maze, 4, {4}, "paso", false, GuardKind::Plain, Skill::Normal, {.pace = pace});
		guard.seek(maze, 12);
		for (int frame = 0; frame < 240; ++frame) {
			guard.step(maze, maze, false, centerOf({0, 0, 1}), kFrame);
		}
		return guard.position()[0];
	};
	CHECK(walk(Pace::Slow) < walk(Pace::Usual));
	CHECK(walk(Pace::Usual) < walk(Pace::Fast));
}

TEST_CASE("La voz de un vigilante astuto solo la atienden los demás astutos") {
	// Dos quietos a la vista uno del otro, en un pasillo a oscuras: al primero lo despierta el jugador al acercarse.
	for (const Wits wits : {Wits::Usual, Wits::Clever}) {
		Blueprint plan = createDarkCorridor(6, GuardKind::Plain, {.wits = Wits::Clever});
		plan.guards.push_back({12, Patrol::Still, {}, GuardKind::Plain, {.wits = wits}});
		Session session(plan);
		REQUIRE(isSeenWalkingTo(session, 5));
		play(session, 0.1);
		CHECK(session.guards()[1].isSearching() == (wits == Wits::Clever));
	}
	// Con un nivel de astutos, al revés: el que se ha cambiado va a lo suyo.
	Blueprint plan = createDarkCorridor(6, GuardKind::Plain);
	plan.cleverGuards = true;
	plan.guards.push_back({12, Patrol::Still, {}, GuardKind::Plain, {.wits = Wits::Simple}});
	Session session(plan);
	REQUIRE(isSeenWalkingTo(session, 5));
	play(session, 0.1);
	CHECK_FALSE(session.guards()[1].isSearching());
	CHECK(plan.isClever(Wits::Usual));
	CHECK_FALSE(plan.isClever(Wits::Simple));
	plan.skill = Skill::Nightmare;
	CHECK(plan.isClever(Wits::Simple)); // en Pesadilla lo son todos
}

TEST_CASE("Cómo es cada vigilante se escribe en el fichero, solo si no es como los de su clase") {
	Blueprint plan = createDarkCorridor(6, GuardKind::Hunter);
	CHECK(writeBlueprint(plan).find("hunter 1: still\n") != std::string::npos);
	CHECK(writeBlueprint(plan).find("night-eyes") == std::string::npos);
	const std::string id = levelIdOf(plan);
	plan.guards[0].traits = {Wits::Clever, Eyes::Night, Toughness::Tough, Pace::Slow};
	plan.guards.push_back({9, Patrol::Route, {11, 13}, GuardKind::Plain, {.eyes = Eyes::Flashlight, .pace = Pace::Fast}});
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("hunter 1: still clever night-eyes tough slow\n") != std::string::npos);
	CHECK(text.find("guard 2: route 12,1,1 14,1,1 flashlight fast\n") != std::string::npos);
	CHECK(levelIdOf(plan) != id);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	CAPTURE(error);
	REQUIRE(read);
	CHECK(read->guards == plan.guards);

	const auto fails = [&](const std::string& words) {
		std::string broken = text;
		broken.replace(broken.find("still clever night-eyes tough slow"), 34, words);
		return !readBlueprint(broken, error).has_value();
	};
	CHECK_FALSE(fails("still weak simple"));
	CHECK(fails("still listo"));
	CHECK(fails("night-eyes still"));
	CHECK(fails("still 3,1,1"));
}

TEST_CASE("En el editor, cada vigilante empieza siendo como los de su clase, y se cambia") {
	Blueprint plan = createDarkCorridor(6, GuardKind::Plain);
	Editor editor(plan);
	editor.tool = Tool::Guard;
	editor.selectGuard(1);
	editor.press({10, -1}, false);
	editor.release();
	REQUIRE(editor.blueprint().guards.size() == 2);
	CHECK(editor.blueprint().guards[1].traits == GuardTraits{});
	editor.selectGuard(0);
	editor.setGuardTraits({.eyes = Eyes::Flashlight, .toughness = Toughness::Tough});
	CHECK(editor.blueprint().guards[0].traits.toughness == Toughness::Tough);
	CHECK(editor.blueprint().guards[1].traits == GuardTraits{});
	editor.setGuardKind(GuardKind::Hunter); // la linterna ya es lo suyo
	CHECK(editor.blueprint().guards[0].traits.eyes == Eyes::Usual);
	CHECK(editor.blueprint().guards[0].traits.toughness == Toughness::Tough);
	editor.undo();
	editor.undo();
	CHECK(editor.blueprint() == [&] {
		Blueprint before = plan;
		before.guards.push_back({10});
		return before;
	}());
}
