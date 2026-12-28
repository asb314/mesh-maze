#include "bot.h"
#include "core/arena.h"
#include "core/block.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/editor.h"
#include "core/hearing.h"
#include "core/level.h"
#include "core/session.h"
#include "core/trigger.h"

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
	};
	return plan;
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
	CHECK(problemWith("step 3,1,1 close 6,1,1 south").find("'close'") != std::string::npos);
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
	REQUIRE(played.triggers.size() == 2);
	CHECK(played.triggers[0] == plan.triggers[0]);
	CHECK(played.triggers[1] == plan.triggers[3]);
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
	REQUIRE(larger.triggers.size() == 4);
	CHECK(larger.layout.cellOf(larger.triggers[0].target) == Cell{5, 0, 0});
	CHECK(larger.triggers[0].direction == South);
	editor.resize({4, 1, 3});
	CHECK(editor.blueprint().triggers.size() == 1); // solo queda el mensaje

	const Blueprint copied = copyBlock(plan, {.corner = {2, 0, 0}, .width = 4, .depth = 2});
	Blueprint target = createEmptyBlueprint({8, 1, 4});
	pasteBlock(target, turnBlock(copied), {0, 0, 0});
	REQUIRE(target.triggers.size() == 2); // sin los de los vigilantes, que no se copian
	CHECK(fitsTrigger(target, target.triggers[0]));
	CHECK(target.triggers[1].text == plan.triggers[3].text);
}

TEST_CASE("Al pegar encima o vaciar un trozo solo se van los disparadores que caben enteros en él y no son de un vigilante") {
	const Blueprint plan = createSample();
	const Blueprint empty = createEmptyBlueprint({4, 1, 2});
	Blueprint pasted = plan;
	pasteBlock(pasted, empty, {2, 0, 0}); // el vigilante sigue ahí, y tiene que seguir esperando a su disparador
	CHECK(pasted.triggers == std::vector<TriggerPlan>{plan.triggers[1], plan.triggers[2]});
	Blueprint wiped = plan;
	wipeBlock(wiped, {.corner = {2, 0, 0}, .width = 4, .depth = 2});
	CHECK(wiped.triggers == pasted.triggers);
	Blueprint half = plan;
	wipeBlock(half, {.corner = {2, 0, 0}, .width = 4, .depth = 1}); // la pared da a la otra fila: no va con el trozo
	CHECK(half.triggers == std::vector<TriggerPlan>{plan.triggers[0], plan.triggers[1], plan.triggers[2]});
	const Blueprint block = copyBlock(plan, {.corner = {2, 0, 0}, .width = 4, .depth = 1});
	CHECK(block.triggers.size() == 1); // solo el mensaje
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
