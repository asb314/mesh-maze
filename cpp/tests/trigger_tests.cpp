#include "bot.h"
#include "core/arena.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/hearing.h"
#include "core/level.h"
#include "core/session.h"
#include "core/trigger.h"
#include "editor/block.h"
#include "editor/editor.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kStep = 1.0 / 120;
constexpr double kPi = std::numbers::pi;

// Un pasillo recto de ocho celdas, del inicio a la salida, y otro detrás, separado por paredes.
Blueprint createCorridors() {
	Blueprint plan = createEmptyBlueprint({8, 1, 2});
	for (int cell = 0; cell < 7; ++cell) {
		setLink(plan.layout, cell, East, true);
		setLink(plan.layout, cell + 8, East, true);
	}
	plan.layout.start = 0;
	plan.layout.exit = 7;
	return plan;
}

// Pone en ese lado una pared que se abre sola.
void addWall(Blueprint& plan, int cell, int direction) {
	setLink(plan.layout, cell, direction, true);
	plan.doors.push_back(doorAt(plan.layout, cell, direction, true, false, true));
}

TriggerPlan openAt(Cause cause, int cell, int target, int direction) {
	return {.cause = cause, .cell = cell, .effect = Effect::Open, .target = target, .direction = direction};
}
TriggerPlan appearAt(Cause cause, int cell, int target) {
	return {.cause = cause, .cell = cell, .effect = Effect::Appear, .target = target};
}
TriggerPlan closeAt(Cause cause, int cell, int target, int direction) {
	return {.cause = cause, .cell = cell, .effect = Effect::Close, .target = target, .direction = direction};
}
TriggerPlan say(Cause cause, int cell, const std::string& text) {
	return {.cause = cause, .cell = cell, .effect = Effect::Say, .target = cell, .text = text};
}

// Anda hacia el este hasta esa celda, o hasta que se acaba el tiempo.
void walkTo(Session& session, int cell, double seconds = 20) {
	session.turn(kPi / 2 - session.look().yaw, 0);
	for (double time = 0; time < seconds && session.currentCell() != cell; time += kStep) {
		session.step({.forward = 1}, kStep);
	}
	REQUIRE(session.currentCell() == cell);
}

void wait(Session& session, double seconds) {
	for (double time = 0; time < seconds; time += kStep) {
		session.step({}, kStep);
	}
}

int count(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

bool hasProblem(const Blueprint& plan, const std::string& part) {
	const std::vector<Problem> problems = checkBlueprint(plan);
	return std::any_of(problems.begin(), problems.end(), [&](const Problem& problem) { return problem.text.find(part) != std::string::npos; });
}

// Uno de cada: al pisar, al coger un cristal y al caer un vigilante.
Blueprint createSample() {
	Blueprint plan = createCorridors();
	plan.crystals = {3};
	plan.guards = {{12}, {14}};
	addWall(plan, 5, South);
	plan.triggers = {
		openAt(Cause::Step, 2, 5, South),
		appearAt(Cause::Take, 3, 14),
		{.cause = Cause::Fall, .cell = 12, .effect = Effect::Ring, .target = 9, .noise = Noise::Bell},
		say(Cause::Step, 2, "Cuidado: ¡el suelo! # 3, y «más»"),
		closeAt(Cause::Step, 1, 3, East),
		{.cause = Cause::Take, .cell = 3, .effect = Effect::Flood, .target = 10, .seconds = 15},
	};
	return plan;
}

TriggerPlan lightAt(int cell, int target, Light light) {
	return {.cause = Cause::Step, .cell = cell, .effect = Effect::Light, .target = target, .light = light};
}

} // namespace

TEST_CASE("Los disparadores se escriben y se leen igual") {
	const Blueprint plan = createSample();
	CHECK(writeBlueprint(createCorridors()).find("triggers") == std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(writeBlueprint(plan), error);
	CHECK(error == "");
	REQUIRE(read);
	CHECK(read->triggers == plan.triggers);
	CHECK(writeBlueprint(*read) == writeBlueprint(plan));
	CHECK(writeBlueprint(plan).find("# 'drain'") == std::string::npos); // solo se explica lo que se usa

	Blueprint other = createCorridors();
	other.waters[6] = Water::Deep;
	other.triggers = {{.cause = Cause::Step, .cell = 1, .effect = Effect::Drain, .target = 6, .seconds = 25}};
	for (int light = 0; light < kLightCount; ++light) {
		other.triggers.push_back(lightAt(2, 3, static_cast<Light>(light)));
	}
	const std::string text = writeBlueprint(other);
	CHECK(text.find("# 'drain'") != std::string::npos);
	CHECK(text.find("step 3,1,1 light 4,1,1 failing") != std::string::npos);
	const std::optional<Blueprint> again = readBlueprint(text, error);
	CHECK(error == "");
	REQUIRE(again);
	CHECK(again->triggers == other.triggers);
}

TEST_CASE("Los que suenan o hablan no cambian el récord; los que abren o llaman, sí") {
	Blueprint plan = createSample();
	const std::vector<TriggerPlan> all = plan.triggers;
	plan.triggers.clear();
	const std::string id = levelIdOf(plan);
	plan.triggers = {all[2], all[3]};
	CHECK(levelIdOf(plan) == id);
	plan.triggers = {all[0]};
	CHECK(levelIdOf(plan) != id);
	plan.triggers = {all[1]};
	CHECK(levelIdOf(plan) != id);
}

TEST_CASE("Lo mal escrito de los disparadores se explica") {
	const std::string text = writeBlueprint(createSample());
	const auto problemWith = [&](const std::string& line) {
		std::string changed = text;
		const std::string old = "step 3,1,1 open 6,1,1 south";
		const std::size_t place = changed.find(old);
		REQUIRE(place != std::string::npos);
		changed.replace(place, old.size(), line);
		std::string error;
		CHECK_FALSE(readBlueprint(changed, error));
		return error;
	};
	CHECK(problemWith("jump 3,1,1 open 6,1,1 south").find("'jump'") != std::string::npos);
	CHECK(problemWith("step 3,1,1 shut 6,1,1 south").find("'shut'") != std::string::npos);
	CHECK(problemWith("step 3,1,1 close 6,1,1 south").find("without a door") != std::string::npos); // ahí hay una pared de las que se abren
	CHECK(problemWith("step 3,1,1 close 5,1,1 north").find("without a door") != std::string::npos);
	CHECK(problemWith("step 3,1,1 close 5,1,1 west").find("closes that way already") != std::string::npos);
	CHECK(problemWith("step 3,1,1 flood 5,1,1").find("from 5 to 60") != std::string::npos);
	CHECK(problemWith("step 3,1,1 flood 5,1,1 61").find("from 5 to 60") != std::string::npos);
	CHECK(problemWith("step 9,1,1 open 6,1,1 south").find("outside the maze") != std::string::npos);
	CHECK(problemWith("step 3,1,1 open 6,1,1").find("not understood") != std::string::npos);
	CHECK(problemWith("step 3,1,1 open 6,1,1 east").find("drawn as &") != std::string::npos);
	CHECK(problemWith("take 3,1,1 open 6,1,1 south").find("nothing to take") != std::string::npos);
	CHECK(problemWith("fall 3,1,1 open 6,1,1 south").find("no guard") != std::string::npos);
	CHECK(problemWith("step 3,1,1 appear 6,1,1").find("no guard") != std::string::npos);
	CHECK(problemWith("step 3,1,1 sound 6,1,1 trumpet").find("'trumpet'") != std::string::npos);
	CHECK(problemWith("step 3,1,1 say").find("has to say something") != std::string::npos);
	CHECK(problemWith("step 3,1,1 open 6,1,1 south now").find("'now'") != std::string::npos);
	CHECK(problemWith("step 3,1,1 open 6,1,1 south\nstep 4,1,1 open 6,1,2 north").find("already") != std::string::npos); // la misma, vista desde el otro lado
}

TEST_CASE("Al pisar la celda se abre la pared, una sola vez, y sale el mensaje") {
	Blueprint plan = createSample();
	plan.guards.clear();
	plan.triggers = {plan.triggers[0], plan.triggers[3]};
	Session session(plan);
	walkTo(session, 1);
	CHECK_FALSE(session.message());
	CHECK_FALSE(session.layout().hasLink(5, South));
	session.takeEvents();
	walkTo(session, 2);
	REQUIRE(session.message());
	CHECK(session.message()->plan.text == plan.triggers[1].text);
	wait(session, 2);
	CHECK(session.layout().hasLink(5, South));
	const std::vector<GameEvent> events = session.takeEvents();
	CHECK(count(events, GameEvent::WallOpened) == 1);
	CHECK(count(events, GameEvent::AmbushSprung) == 0);
	CHECK(session.secretCount() == 0); // no hay que buscarla
	wait(session, messageSeconds(plan.triggers[1].text));
	CHECK_FALSE(session.message());
	walkTo(session, 3);
	session.turn(kPi, 0);
	for (double time = 0; time < 3; time += kStep) {
		session.step({.forward = 1}, kStep);
	}
	CHECK_FALSE(session.message()); // ha vuelto a pasar
}

TEST_CASE("En la celda del inicio salta al echar a andar") {
	Blueprint plan = createCorridors();
	plan.triggers = {say(Cause::Step, 0, "Hola")};
	Session session(plan);
	wait(session, 1);
	CHECK_FALSE(session.message());
	session.step({.forward = 0.1}, kStep);
	CHECK(session.message());
}

TEST_CASE("Una pared con disparador no la abre lo que se coge al lado") {
	Blueprint plan = createCorridors();
	plan.crystals = {1};
	addWall(plan, 1, South);
	Session usual(plan);
	walkTo(usual, 3);
	CHECK(usual.secrets()[0].isFound);
	plan.triggers = {openAt(Cause::Step, 5, 1, South)};
	Session session(plan);
	walkTo(session, 3);
	CHECK_FALSE(session.secrets()[0].isFound);
	walkTo(session, 5);
	CHECK(session.secrets()[0].isFound);
}

TEST_CASE("Un vigilante que espera a un disparador no está hasta entonces") {
	Blueprint plan = createCorridors();
	plan.crystals = {3};
	setLink(plan.layout, 6, South, true);
	plan.guards = {{.cell = 11, .patrol = Patrol::Still}, {.cell = 9, .patrol = Patrol::Still, .kind = GuardKind::Spider}};
	plan.triggers = {appearAt(Cause::Take, 3, 11), appearAt(Cause::Take, 3, 9)};
	plan.skill = Skill::Nightmare; // en la que se levantan los que han caído
	Session session(plan);
	wait(session, 1);
	walkTo(session, 2);
	wait(session, 60);
	for (const Guard& guard : session.guards()) {
		CHECK_FALSE(guard.isAlive());
		CHECK(guard.isAway());
		CHECK_FALSE(session.isInSight(guard));
	}
	CHECK(session.spiderlings().size() == kBroodSize);
	CHECK(std::none_of(session.spiderlings().begin(), session.spiderlings().end(), [&](const Spiderling& spiderling) { return spiderling.isAlive() || session.isInSight(spiderling); }));
	CHECK(session.killCount() == 0);
	CHECK(session.items().empty());
	session.takeEvents();
	for (double time = 0; time < 5 && !session.crystals()[0].taken; time += kStep) {
		session.step({.forward = 1}, kStep);
	}
	session.step({}, kStep);
	session.step({}, kStep);
	CHECK(count(session.takeEvents(), GameEvent::GuardCame) == 2);
	CHECK(session.guards()[0].isAlive());
	CHECK(session.guards()[1].isAlive());
	CHECK(std::all_of(session.spiderlings().begin(), session.spiderlings().end(), [](const Spiderling& spiderling) { return spiderling.isAlive(); }));
	wait(session, 1);
	CHECK(session.guards()[0].isSearching()); // va a ver
}

TEST_CASE("Un jefe que sale con un disparador cierra la salida al llegar, y no antes") {
	Blueprint plan = createCorridors();
	plan.guards = {{.cell = 14, .patrol = Patrol::Still, .kind = GuardKind::Boss}};
	plan.triggers = {appearAt(Cause::Step, 5, 14)};
	Session session(plan);
	walkTo(session, 4);
	CHECK(session.boss() == nullptr);
	walkTo(session, 5);
	session.step({}, kStep);
	session.step({}, kStep);
	CHECK(session.boss() != nullptr);
	CHECK(count(session.takeEvents(), GameEvent::BossFallen) == 0);
	walkTo(session, 7);
	wait(session, 0.5);
	CHECK_FALSE(session.isFinished());
}

TEST_CASE("Nadie sale encima del jugador") {
	Blueprint plan = createCorridors();
	plan.guards = {{.cell = 4, .patrol = Patrol::Still}};
	plan.triggers = {appearAt(Cause::Step, 4, 4)};
	Session session(plan);
	walkTo(session, 4);
	wait(session, 1);
	CHECK_FALSE(session.guards()[0].isAlive());
	walkTo(session, 6);
	CHECK(session.guards()[0].isAlive());
}

TEST_CASE("Al caer el vigilante salta lo suyo") {
	Blueprint plan = createCorridors();
	plan.guards = {{.cell = 5, .patrol = Patrol::Still}};
	plan.items = {{ItemKind::Shotgun, 1}};
	addWall(plan, 2, South);
	plan.triggers = {openAt(Cause::Fall, 5, 2, South), {.cause = Cause::Fall, .cell = 5, .effect = Effect::Ring, .target = 7, .noise = Noise::Bell}};
	Session session(plan);
	Cheats cheats;
	cheats.set(Cheat::God, true);
	session.setCheats(cheats);
	walkTo(session, 2);
	CHECK(hearNoises(session, 0)[static_cast<int>(Noise::Bell)].left == 0);
	for (double time = 0; time < 30 && session.guards()[0].isAlive(); time += kStep) {
		session.step({.fire = true}, kStep);
	}
	REQUIRE_FALSE(session.guards()[0].isAlive());
	wait(session, 2);
	CHECK(session.layout().hasLink(2, South));
	const Hearing bell = hearNoises(session, 0)[static_cast<int>(Noise::Bell)];
	CHECK(bell.left + bell.right > 0.1);
	wait(session, 6);
	CHECK(hearNoises(session, 0)[static_cast<int>(Noise::Bell)].left == 0); // una vez
}

TEST_CASE("El camino a la salida puede pasar por una pared que abre un disparador") {
	Blueprint plan = createCorridors();
	plan.layout.exit = 8; // en el otro pasillo, detrás del inicio
	addWall(plan, 1, South);
	CHECK(hasProblem(plan, "no way from the start")); // no la abre nada
	plan.triggers = {openAt(Cause::Step, 4, 1, South)};
	CHECK(checkBlueprint(plan).empty());

	Session session(plan);
	const std::vector<int> way = session.wayOut();
	CHECK(way == std::vector<int>{0, 1, 2, 3, 4, 3, 2, 1, 9, 8});
	CHECK(session.hintPath().back() == 4);
	walkTo(session, 4);
	CHECK(session.hintPath().back() == 9); // hasta el otro lado de la pared, como con una puerta
	wait(session, 2);
	CHECK(session.hintPath().back() == 8);

	Session flight(plan);
	Cheats cheats;
	cheats.set(Cheat::Flight, true);
	flight.setCheats(cheats);
	for (double time = 0; time < 60 && !flight.isFinished(); time += kStep) {
		flight.step({}, kStep);
	}
	CHECK(flight.isFinished());

	// Si lo que la abre está detrás de ella, no se puede terminar.
	plan.triggers = {openAt(Cause::Step, 12, 1, South)};
	CHECK(hasProblem(plan, "never opens"));
	CHECK(checkBlueprint(plan)[0].isSerious);
	CHECK(Session(plan).wayOut().empty());
	// Y si depende de un vigilante, no es seguro.
	plan.guards = {{.cell = 6}};
	plan.triggers = {openAt(Cause::Fall, 6, 1, South)};
	CHECK(checkBlueprint(plan)[0].isSerious);
}

TEST_CASE("Una pared que baja corta el camino, y hay que buscar otro") {
	Blueprint plan = createCorridors();
	setLink(plan.layout, 0, South, true);
	setLink(plan.layout, 7, South, true);
	plan.triggers = {closeAt(Cause::Step, 2, 4, East)};
	CHECK(checkBlueprint(plan).empty());

	Session session(plan);
	const std::vector<int> around = {0, 8, 9, 10, 11, 12, 13, 14, 15, 7}; // sabiendo que se cierra, por el otro pasillo
	CHECK(session.wayOut() == around);
	walkTo(session, 1);
	wait(session, 3);
	CHECK(session.shutters()[0].openness == 1);
	session.takeEvents();
	walkTo(session, 2);
	CHECK(session.hintPath() == std::vector<int>{2, 1, 0, 8, 9, 10, 11, 12, 13, 14, 15, 7});
	wait(session, 2.5);
	CHECK(session.shutters()[0].isShut);
	CHECK(session.shutters()[0].openness == 0);
	CHECK_FALSE(session.layout().hasLink(4, East));
	CHECK_FALSE(session.walls().hasLink(4, East));
	CHECK(count(session.takeEvents(), GameEvent::WallClosing) == 1);
	CHECK(session.blueprint() == plan); // el plano no cambia
	CHECK(Bot(session).goTo(7));
	CHECK(session.isFinished());
}

TEST_CASE("Una pared no baja encima de nadie") {
	Blueprint plan = createCorridors();
	plan.triggers = {closeAt(Cause::Step, 4, 4, East)};
	Session session(plan);
	walkTo(session, 4);
	while (session.position()[0] < 4.97) {
		session.step({.forward = 1}, kStep);
	}
	wait(session, 5);
	CHECK_FALSE(session.shutters()[0].isShut);
	CHECK(session.shutters()[0].openness > 0.7);
	walkTo(session, 6);
	wait(session, 2);
	CHECK(session.shutters()[0].isShut); // ya no hace falta para salir
	walkTo(session, 7);
	CHECK(session.isFinished());
}

TEST_CASE("Una pared que dejaría a alguien sin salida no baja") {
	Blueprint plan = createCorridors();
	plan.triggers = {closeAt(Cause::Step, 2, 4, East)};
	CHECK(hasProblem(plan, "never come down"));
	CHECK_FALSE(checkBlueprint(plan)[0].isSerious);
	CHECK_FALSE(Session(plan).wayOut().empty());
	Session session(plan);
	walkTo(session, 2);
	wait(session, 5);
	CHECK_FALSE(session.shutters()[0].isShut);
	CHECK(session.hintPath().back() == 7);
	walkTo(session, 7);
	CHECK(session.isFinished());

	// Con dos salidas del mismo sitio, baja una, y la otra espera.
	Blueprint fork = createCorridors();
	setLink(fork.layout, 0, South, true);
	setLink(fork.layout, 7, South, true);
	fork.triggers = {closeAt(Cause::Step, 1, 4, East), closeAt(Cause::Step, 1, 12, East)};
	Session both(fork);
	walkTo(both, 1);
	wait(both, 5);
	CHECK(both.shutters()[0].isShut);
	CHECK_FALSE(both.shutters()[1].isShut);

	// En compañía, espera a la persona que se ha quedado detrás.
	Session company(plan, 2);
	std::vector<PlayerInput> inputs(2);
	company.turn(kPi / 2 - company.look().yaw, 0);
	inputs[0].forward = 1;
	for (double time = 0; time < 20 && company.currentCell() != 6; time += kStep) {
		company.stepAll(inputs, kStep);
	}
	REQUIRE(company.currentCell() == 6);
	inputs[0] = {};
	for (double time = 0; time < 4; time += kStep) {
		company.stepAll(inputs, kStep);
	}
	CHECK_FALSE(company.shutters()[0].isShut);
}

TEST_CASE("Al volver alguien al inicio, la pared que ha bajado sube otra vez") {
	Blueprint plan = createCorridors();
	setLink(plan.layout, 0, South, true);
	setLink(plan.layout, 7, South, true);
	plan.guards = {{.cell = 5}};
	plan.triggers = {closeAt(Cause::Step, 2, 9, East)};
	Session session(plan);
	session.turn(kPi / 2 - session.look().yaw, 0);
	bool wasShut = false;
	for (double time = 0; time < 30 && session.timesCaught() == 0; time += kStep) {
		session.step({.forward = session.currentCell() < 2 ? 1.0 : 0.0}, kStep);
		wasShut = wasShut || session.shutters()[0].isShut;
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK_FALSE(session.triggers()[0].isSprung);
	wait(session, 2);
	CHECK(wasShut);
	CHECK(session.layout().hasLink(9, East));
	CHECK(session.shutters()[0].openness == 1);
}

TEST_CASE("Los vigilantes no cruzan una pared que ha bajado, ni se quedan pasmados delante") {
	Blueprint plan = createCorridors();
	plan.guards = {{.cell = 9, .patrol = Patrol::Route, .route = {11, 14}}};
	plan.triggers = {closeAt(Cause::Step, 1, 12, East)};
	Session session(plan);
	wait(session, 0.1);
	walkTo(session, 1);
	const auto cellOfGuard = [&] { return session.layout().indexAt(session.guards()[0].position()); };
	for (double time = 0; time < 20 && !session.shutters()[0].isShut; time += kStep) {
		session.step({}, kStep);
	}
	REQUIRE(session.shutters()[0].isShut);
	const bool wasBefore = cellOfGuard() <= 12;
	std::vector<bool> isVisited(16, false);
	for (double time = 0; time < 30; time += kStep) {
		session.step({}, kStep);
		isVisited[cellOfGuard()] = true;
	}
	CHECK((cellOfGuard() <= 12) == wasBefore);
	if (wasBefore) {
		CHECK(isVisited[9]);
		CHECK(isVisited[11]);
	}
}

TEST_CASE("Un disparador al que no se llega, o un vigilante cerca del inicio que aún no está") {
	Blueprint plan = createCorridors();
	plan.triggers = {say(Cause::Step, 12, "Hola")};
	CHECK(hasProblem(plan, "nobody can set off"));
	plan.triggers.clear();
	plan.guards = {{.cell = 2}};
	CHECK(hasProblem(plan, "too close to the start"));
	plan.triggers = {appearAt(Cause::Step, 6, 2)};
	CHECK_FALSE(hasProblem(plan, "too close to the start"));
}

TEST_CASE("De paseo se quitan los que hablan de vigilantes, pero no la pared del camino; en una arena, todos") {
	Blueprint plan = createSample();
	addWall(plan, 1, South); // esta la abriría el cristal
	plan.skill = Skill::Stroll;
	const Blueprint played = planToPlay(plan);
	CHECK(played.triggers == std::vector<TriggerPlan>{plan.triggers[0], plan.triggers[3], plan.triggers[4], plan.triggers[5]});
	REQUIRE(played.doors.size() == 1);
	CHECK(played.doors[0].cell == 5);
	CHECK(planToPlay(played) == played);
	CHECK(arenaOf(plan).triggers.empty());
}

TEST_CASE("En compañía los hace saltar cualquiera, y el mensaje lo leen todos") {
	Blueprint plan = createCorridors();
	plan.triggers = {say(Cause::Step, 2, "Hola")};
	Session session(plan, 2);
	session.watch(1);
	walkTo(session, 2);
	session.watch(0);
	CHECK(session.currentCell() == 0);
	CHECK(session.message());
}

TEST_CASE("En el editor, un disparador se pone con dos clics") {
	Editor editor(createCorridors());
	editor.tool = Tool::Trigger;
	editor.triggerCell = 2;
	CHECK_FALSE(editor.addTrigger({5, -1}).empty()); // falta decir qué pared
	CHECK_FALSE(editor.addTrigger({5, North}).empty()); // da afuera
	CHECK(editor.addTrigger({13, North}).empty());
	CHECK(editor.triggerCell == -1);
	REQUIRE(editor.blueprint().triggers.size() == 1);
	CHECK(editor.blueprint().triggers[0] == openAt(Cause::Step, 2, 5, South)); // dicha desde el otro lado
	REQUIRE(editor.blueprint().findDoor(5, South));
	CHECK(editor.blueprint().findDoor(5, South)->isAmbush);
	editor.triggerCell = 3;
	CHECK_FALSE(editor.addTrigger({5, South}).empty()); // ya la abre otro
	CHECK(editor.undo() >= 0); // la pared y el disparador, a la vez
	CHECK(editor.blueprint() == createCorridors());
	editor.redo();

	editor.effect = Effect::Close;
	CHECK(editor.usesSides());
	CHECK_FALSE(editor.addTrigger({2, -1}).empty());
	CHECK_FALSE(editor.addTrigger({2, South}).empty()); // ya hay una pared
	CHECK_FALSE(editor.addTrigger({5, South}).empty()); // y ahí, una de las que se abren
	CHECK(editor.addTrigger({3, West}).empty());
	CHECK(editor.blueprint().triggers.back() == closeAt(Cause::Step, 3, 2, East));
	editor.triggerCell = 1;
	CHECK_FALSE(editor.addTrigger({2, East}).empty()); // ese paso ya lo cierra otro
	editor.tool = Tool::Passage;
	editor.press({2, East}, false); // con una pared ya no hay nada que cerrar
	editor.release();
	CHECK(editor.blueprint().triggers.size() == 1);
	editor.undo();
	editor.undo();
	editor.tool = Tool::Trigger;
	editor.effect = Effect::Flood;
	editor.floodSeconds = 35;
	editor.triggerCell = 3;
	CHECK_FALSE(editor.usesSides());
	CHECK(editor.addTrigger({8, -1}).empty());
	CHECK(editor.blueprint().triggers.back() == TriggerPlan{.cause = Cause::Step, .cell = 3, .effect = Effect::Flood, .target = 8, .seconds = 35});
	editor.undo();
	editor.triggerCell = 3;

	editor.effect = Effect::Drain;
	CHECK_FALSE(editor.addTrigger({8, -1}).empty()); // no hay agua
	editor.effect = Effect::Light;
	editor.nextLight = Light::Flickering;
	CHECK(editor.addTrigger({8, -1}).empty());
	CHECK(editor.blueprint().triggers.back() == lightAt(3, 8, Light::Flickering));
	editor.undo();
	editor.triggerCell = 3;

	editor.effect = Effect::Appear;
	CHECK_FALSE(editor.addTrigger({6, -1}).empty());
	editor.tool = Tool::Guard;
	editor.press({6, -1}, false);
	editor.release();
	editor.tool = Tool::Trigger;
	CHECK(editor.addTrigger({6, -1}).empty());
	// Al llevarlo a otro sitio, va con él; al quitarlo, se va.
	editor.tool = Tool::Guard;
	editor.press({6, -1}, false);
	editor.drag({4, -1});
	editor.release();
	CHECK(editor.blueprint().triggers[1].target == 4);
	editor.press({4, -1}, true);
	editor.release();
	CHECK(editor.blueprint().triggers.size() == 1);
	// Al volver a poner una pared donde estaba la que se abre, también.
	editor.tool = Tool::Lock;
	editor.press({5, South}, true);
	editor.release();
	CHECK(editor.blueprint().triggers.empty());
}

TEST_CASE("Los mensajes se escriben, se cambian y se quitan; y el botón derecho quita los de la celda") {
	Editor editor(createCorridors());
	editor.tool = Tool::Trigger;
	TriggerPlan message = editor.messageAt(2);
	CHECK(message.text.empty());
	message.text = "Hola";
	editor.writeMessage(message);
	CHECK(editor.messageAt(2).text == "Hola");
	message.text = "Adiós";
	editor.writeMessage(message);
	REQUIRE(editor.blueprint().triggers.size() == 1);
	CHECK(editor.blueprint().triggers[0].text == "Adiós");
	message.text = "";
	editor.writeMessage(message);
	CHECK(editor.blueprint().triggers.empty());

	editor.effect = Effect::Ring;
	editor.triggerCell = 1;
	CHECK(editor.addTrigger({3, -1}).empty());
	editor.triggerCell = 3;
	CHECK(editor.addTrigger({5, -1}).empty());
	editor.press({3, -1}, true); // el que salta en ella, y no el que suena
	editor.release();
	REQUIRE(editor.blueprint().triggers.size() == 1);
	CHECK(editor.blueprint().triggers[0].cell == 1);
	editor.press({3, -1}, true); // y si no salta ninguno, ese
	editor.release();
	CHECK(editor.blueprint().triggers.empty());
}

TEST_CASE("Los disparadores siguen en su sitio al cambiar las medidas, y se copian enteros") {
	Blueprint plan = createSample();
	Editor editor(plan);
	editor.resize({10, 1, 3});
	const Blueprint& larger = editor.blueprint();
	REQUIRE(larger.triggers.size() == 6);
	CHECK(larger.layout.cellOf(larger.triggers[0].target) == Cell{5, 0, 0});
	CHECK(larger.triggers[0].direction == South);
	CHECK(larger.layout.cellOf(larger.triggers[5].target) == Cell{2, 0, 1});
	editor.resize({4, 1, 3});
	CHECK(editor.blueprint().triggers.size() == 1); // solo queda el mensaje: el cristal estaba donde ahora está la salida

	const Blueprint copied = copyBlock(plan, {.corner = {2, 0, 0}, .width = 4, .depth = 2});
	Blueprint target = createEmptyBlueprint({8, 1, 4});
	pasteBlock(target, turnBlock(copied), {0, 0, 0});
	REQUIRE(target.triggers.size() == 3); // sin los de los vigilantes, que no se copian, ni el que salta fuera
	CHECK(fitsTrigger(target, target.triggers[0]));
	CHECK(target.triggers[1].text == plan.triggers[3].text);
	CHECK(target.triggers[2].seconds == 15);
	const Blueprint shutter = copyBlock(plan, {.corner = {1, 0, 0}, .width = 4, .depth = 1});
	Blueprint turned = createEmptyBlueprint({8, 1, 4});
	pasteBlock(turned, turnBlock(shutter), {5, 0, 0});
	const auto close = std::find_if(turned.triggers.begin(), turned.triggers.end(), [](const TriggerPlan& trigger) { return trigger.effect == Effect::Close; });
	REQUIRE(close != turned.triggers.end());
	CHECK(axisOf(close->direction) == 2); // la pared gira con el trozo
	CHECK(fitsTrigger(turned, *close));
}

TEST_CASE("Al pegar encima o vaciar un trozo solo se van los disparadores que caben enteros en él y no son de un vigilante") {
	const Blueprint plan = createSample();
	const Blueprint empty = createEmptyBlueprint({4, 1, 2});
	Blueprint pasted = plan;
	pasteBlock(pasted, empty, {2, 0, 0}); // el vigilante sigue ahí, y tiene que seguir esperando a su disparador
	CHECK(pasted.triggers == std::vector<TriggerPlan>{plan.triggers[1], plan.triggers[2], plan.triggers[4]}); // y el último salta fuera
	Blueprint wiped = plan;
	wipeBlock(wiped, {.corner = {2, 0, 0}, .width = 4, .depth = 2});
	CHECK(wiped.triggers == pasted.triggers);
	Blueprint half = plan;
	wipeBlock(half, {.corner = {2, 0, 0}, .width = 4, .depth = 1}); // la pared da a la otra fila: no va con el trozo
	CHECK(half.triggers == std::vector<TriggerPlan>{plan.triggers[0], plan.triggers[1], plan.triggers[2], plan.triggers[4], plan.triggers[5]});
	const Blueprint block = copyBlock(plan, {.corner = {2, 0, 0}, .width = 4, .depth = 1});
	CHECK(block.triggers.size() == 1); // solo el mensaje
}

TEST_CASE("La luz cambia en las celdas que se juntan con esa y tienen la misma, y sus lámparas con ella") {
	Blueprint plan = createCorridors();
	for (const int cell : {3, 4, 5}) {
		plan.lights[cell] = Light::Dark;
	}
	const std::vector<int> stage = {3, 4, 5};
	const auto isSame = [](std::vector<int> one, const std::vector<int>& other) {
		std::sort(one.begin(), one.end());
		return one == other;
	};
	CHECK(isSame(listRelit(plan, 4), stage));
	CHECK(listRelit(plan, 0).size() == 3); // hasta donde está oscuro, y por la pared no pasa
	CHECK(listRelit(plan, 8).size() == 8);
	plan.props = {{PropKind::Lamp, 4, Up, kLampModels}, {PropKind::Lamp, 1, Up, 2}}; // apagada y encendida
	plan.triggers = {lightAt(1, 4, Light::Lit), lightAt(2, 5, Light::Dark), lightAt(3, 4, Light::Flickering), lightAt(3, 0, Light::Dark)};
	Session session(plan);
	const auto lampIn = [&](int cell) {
		const std::vector<Prop> props = propsOf(session.now());
		return *std::find_if(props.begin(), props.end(), [cell](const Prop& prop) { return prop.cell == cell; });
	};
	CHECK(session.lights()[4] == Light::Dark);
	CHECK_FALSE(isLit(lampIn(4)));
	session.takeEvents();
	walkTo(session, 1);
	CHECK(count(session.takeEvents(), GameEvent::LightsSwitched) == 1);
	CHECK(session.lights()[3] == Light::Lit);
	CHECK(session.lights()[5] == Light::Lit);
	CHECK(lampIn(4).variant == 0); // el mismo modelo, encendido
	walkTo(session, 2); // el mismo sitio, aunque ahora tenga otra luz
	CHECK(session.lights()[4] == Light::Dark);
	CHECK_FALSE(isLit(lampIn(4)));
	walkTo(session, 3); // y dos a la vez
	CHECK(session.plannedLights()[4] == Light::Flickering);
	CHECK(session.lights()[4] == session.flicker());
	CHECK(session.lights()[0] == Light::Dark);
	CHECK_FALSE(isLit(lampIn(1)));
	CHECK(session.blueprint() == plan);
	plan.doors.push_back(doorAt(plan.layout, 4, East)); // una puerta tapa la luz
	CHECK(isSame(listRelit(plan, 4), {3, 4}));
	plan.materials.assign(plan.materials.size(), Material::Field);
	CHECK(listRelit(plan, 4).empty());
	CHECK_FALSE(fitsTrigger(plan, plan.triggers[0]));
}

TEST_CASE("Se avisa de una luz que no cambiaría") {
	Blueprint plan = createCorridors();
	plan.triggers = {lightAt(1, 4, Light::Lit)};
	CHECK(hasProblem(plan, "This light would not change"));
	plan.triggers.push_back(lightAt(2, 5, Light::Dark)); // la apagan antes
	CHECK_FALSE(hasProblem(plan, "This light would not change"));
}

TEST_CASE("En la casa encantada no hay nadie hasta que se coge algo, y de camino se abren todas las paredes menos la del armario") {
	const std::vector<Level>& levels = campaignLevels();
	const auto house = std::find_if(levels.begin(), levels.end(), [](const Level& level) { return level.id == "h71"; });
	REQUIRE(house != levels.end());
	Blueprint plan = createBlueprint(*house);
	plan.skill = Skill::Calm;
	Session session(plan);
	const auto isAway = [](const Guard& guard) { return guard.isAway(); };
	Bot bot(session);
	REQUIRE(bot.sneakTo(session.maze().indexOf({2, 1, 4}))); // la cocina
	CHECK(std::all_of(session.guards().begin(), session.guards().end(), isAway)); // de momento solo ha andado
	CHECK(std::count_if(session.triggers().begin(), session.triggers().end(), [](const Trigger& trigger) { return trigger.isSprung && trigger.plan.effect == Effect::Open; }) == 1);
	REQUIRE(bot.openDoors());
	CHECK(std::count_if(session.guards().begin(), session.guards().end(), isAway) == 1); // la araña, que espera en la bodega
	for (const Trigger& trigger : session.triggers()) {
		if (trigger.plan.effect == Effect::Open) {
			CHECK(trigger.isSprung == (trigger.plan.cause != Cause::Fall));
		}
	}
	CHECK_FALSE(session.wayOut().empty());
}

namespace {

Blueprint createCampaign(const std::string& id) {
	const std::vector<Level>& levels = campaignLevels();
	const auto level = std::find_if(levels.begin(), levels.end(), [&](const Level& one) { return one.id == id; });
	REQUIRE(level != levels.end());
	Blueprint plan = createBlueprint(*level);
	plan.skill = Skill::Stroll;
	return plan;
}

} // namespace

TEST_CASE("En el museo, al coger el ídolo se cierran cuatro pasos, y la salida va por la puerta que se abre desde dentro") {
	Session session(createCampaign("h72"));
	REQUIRE(session.shutters().size() == 4);
	Bot bot(session);
	REQUIRE(bot.goTo(session.locks()[0].keyCell));
	REQUIRE(bot.openDoors()); // la de la sala del tesoro y, por el tejado, la del taller: la huida queda preparada
	REQUIRE(bot.goTo(session.blueprint().idolCell()));
	CHECK_FALSE(session.needsIdol());
	for (int i = 0; i < 5 * 120; ++i) {
		session.step({}, kStep);
	}
	for (const Shutter& shutter : session.shutters()) {
		CHECK(shutter.isShut);
	}
	REQUIRE(bot.goTo(session.maze().exit));
	CHECK(session.isFinished());
	CHECK(session.timesCaught() == 0);
}

TEST_CASE("En el transatlántico, quien no se da prisa se ahoga, y al volver a empezar el barco está vacío") {
	Session session(createCampaign("h73"));
	Bot bot(session);
	CHECK(session.now().waters[session.currentCell()] == Water::None);
	REQUIRE(bot.goTo(session.maze().indexOf({4, 0, 3})));
	CHECK(session.waterRise(session.currentCell()) > 0); // ya ha empezado a subir
	for (int i = 0; i < 90 * 120 && session.timesCaught() == 0; ++i) {
		session.step({}, kStep);
	}
	CHECK(session.timesCaught() == 1);
	CHECK(session.currentCell() == session.maze().start);
	CHECK(session.waterRise(session.currentCell()) == 0);
	for (const Shutter& shutter : session.shutters()) {
		CHECK_FALSE(shutter.isShut);
	}
}

TEST_CASE("En la mina, cada bomba deja seca una parte más: se coge la llave sin mojarse, y al cogerla vuelve el agua") {
	Session session(createCampaign("h74"));
	Bot bot(session);
	const int gallery = session.maze().indexOf({11, 2, 7});
	const int bottom = session.locks()[2].keyCell;
	CHECK(session.now().waters[gallery] == Water::Deep);
	CHECK(session.now().waters[bottom] == Water::Deep);
	const auto pump = [&](int number) {
		REQUIRE(bot.goTo(session.locks()[number].keyCell));
		session.push();
		for (int i = 0; i < 30 * 120; ++i) {
			session.step({}, kStep);
		}
	};
	pump(0);
	CHECK(session.now().waters[gallery] == Water::None);
	CHECK(session.now().waters[bottom] == Water::Deep);
	pump(1);
	CHECK_FALSE(session.now().hasWater());
	REQUIRE(bot.goTo(bottom));
	CHECK(session.air() == 1);
	for (int i = 0; i < 20 * 120; ++i) {
		session.step({}, kStep);
	}
	CHECK(session.isInWater()); // quien se queda, nada
}

TEST_CASE("En el teatro, los focos siguen a quien cruza el escenario") {
	Session session(createCampaign("h75"));
	Bot bot(session);
	const Maze& maze = session.maze();
	const Cell spots[] = {{3, 1, 3}, {5, 1, 4}, {7, 1, 2}, {9, 1, 4}, {11, 1, 2}};
	REQUIRE(bot.goTo(session.locks()[0].keyCell));
	session.push();
	session.step({}, kStep);
	CHECK(session.lights()[maze.indexOf({7, 1, 7})] == Light::Dark); // la sala
	REQUIRE(bot.goTo(session.locks()[1].keyCell));
	for (int i = 0; i < 3 * 120; ++i) { // se levanta el telón
		session.step({}, kStep);
	}
	for (const Cell& spot : spots) {
		CHECK(session.lights()[maze.indexOf(spot)] != Light::Lit);
	}
	for (const Cell& spot : spots) {
		REQUIRE(bot.goTo(maze.indexOf(spot)));
		for (const Cell& other : spots) {
			CHECK((session.lights()[maze.indexOf(other)] == Light::Lit) == (other == spot));
		}
	}
}

TEST_CASE("En el hospital, cada cosa que se coge deja a oscuras una parte") {
	Session session(createCampaign("h76"));
	Bot bot(session);
	const Maze& maze = session.maze();
	const int wing = maze.indexOf({3, 1, 8});
	const int upstairs = maze.indexOf({7, 2, 6});
	const auto isOut = [&](int cell) { return session.lights()[cell] == Light::Dark; };
	CHECK_FALSE(isOut(wing));
	CHECK_FALSE(isOut(upstairs));
	REQUIRE(bot.play("1,1,3"));
	CHECK(session.locks()[0].hasKey);
	CHECK(isOut(wing));
	CHECK_FALSE(isOut(upstairs));
	REQUIRE(bot.play("7,2,6 open 10,2,9"));
	CHECK(session.locks()[1].hasKey);
	CHECK(isOut(upstairs));
	REQUIRE(bot.play("7,1,7 7,1,6 7,0,6 14,0,12 pull")); // el generador
	CHECK(session.locks()[2].isOpen);
	bool isBack = false;
	bool isFailing = false;
	for (int i = 0; i < 20 * 120; ++i) { // la luz vuelve, pero falla
		session.step({}, kStep);
		isFailing = isFailing || (isBack && isOut(wing));
		isBack = isBack || session.lights()[wing] == Light::Lit;
	}
	CHECK(isBack);
	CHECK(isFailing);
}

TEST_CASE("En la estación espacial, los meteoritos cierran un paso y abren el de fuera") {
	Session session(createCampaign("h77"));
	Bot bot(session);
	const Maze& maze = session.maze();
	const int greenhouse = maze.indexOf({9, 3, 10});
	const int corridor = maze.indexOf({9, 2, 6});
	CHECK_FALSE(session.hasGravity());
	CHECK(maze.hasLink(corridor, East));
	CHECK_FALSE(maze.hasLink(greenhouse, East));
	CHECK(session.isOutdoors(maze.neighborOf(greenhouse, East)));
	REQUIRE(bot.play("5,2,3 7,3,6 open 5,4,5 pull"));
	CHECK(session.locks()[1].isOpen);
	for (int i = 0; i < 5 * 120; ++i) {
		session.step({}, kStep);
	}
	CHECK_FALSE(maze.hasLink(corridor, East));
	CHECK(maze.hasLink(greenhouse, East));
	CHECK_FALSE(findPath(maze, session.currentCell(), session.locks()[2].keyCell).empty()); // se llega al reactor, por fuera
}

TEST_CASE("En la fortaleza, el coloso no sale de su foso, y si se inunda, se ahoga") {
	Blueprint plan = createCampaign("h78");
	plan.skill = Skill::Calm;
	Session session(plan);
	Bot bot(session);
	const Maze& maze = session.maze();
	const int pit = maze.indexOf({7, 0, 2});
	CHECK(session.now().waters[pit] == Water::None);
	REQUIRE(bot.openDoors());
	REQUIRE(session.boss() != nullptr);
	const auto isInPit = [&] {
		const Cell cell = maze.cellOf(maze.indexAt(session.boss()->position()));
		return cell[1] == 0 && cell[0] >= 3 && cell[0] <= 11 && cell[2] <= 3;
	};
	for (int i = 0; i < 20 * 120 && session.boss() != nullptr; ++i) {
		CHECK(isInPit());
		session.step({}, kStep);
	}
	CHECK(session.boss() == nullptr);
	CHECK(session.now().waters[pit] == Water::Deep);
	CHECK(session.timesCaught() == 0);
}
