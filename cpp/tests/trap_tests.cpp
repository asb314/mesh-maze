// Los lanzaclavos.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/progress.h"
#include "core/thing_sound.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false}; // quieto del todo, el reloj no arrancaría

// Tres celdas en fila, con el inicio en la primera y otra fila debajo, y un lanzaclavos en el fondo que las barre.
//   S . T <
//   . . E
Blueprint createRow(int length = 5) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, 2, South, true); // el hueco en el que esperar
	setLink(plan.layout, length - 1, South, true);
	plan.layout.exit = 2 * length - 1;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	plan.traps = {{length - 1, West}};
	return plan;
}

int countEvents(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

void play(Session& session, double seconds) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step(kStay, kFrame);
	}
}

} // namespace

TEST_CASE("Cada poco, los clavos barren el pasillo entero y quitan un corazón") {
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Blueprint plan = createRow();
		plan.gravity = gravity;
		Session session(plan);
		CHECK(session.hasHearts());
		REQUIRE(Bot(session).goTo(1));
		session.takeEvents();
		const int before = session.hearts();
		play(session, kTrapPeriod + 0.02);
		CHECK(countEvents(session, GameEvent::Nailed) == 1); // una salva da una vez
		CHECK(session.hearts() == before - 1);
		play(session, kTrapPeriod);
		CHECK(session.hearts() == before - 2);
		while (session.timesCaught() == 0 && session.seconds() < 20) {
			play(session, 0.1);
		}
		CHECK(countEvents(session, GameEvent::NailedDown) == 1);
		CHECK(session.currentCell() == session.maze().start);
		CHECK(session.hearts() == kHearts);
		play(session, 3 * kTrapPeriod);
		CHECK(session.hearts() == kHearts); // en el inicio no hacen nada, aunque lleguen
	}
}

TEST_CASE("Avisa antes de disparar, y a la vuelta de la esquina no dan") {
	Session session(createRow());
	REQUIRE(Bot(session).follow({{2, 0, 1}}));
	const int hearts = session.hearts();
	int glows = 0;
	int shots = 0;
	bool wasGlowing = session.traps()[0].isGlowing();
	std::size_t flying = session.volleys().size();
	for (double time = 0; time < 4 * kTrapPeriod - 0.05; time += kFrame) {
		session.step(kStay, kFrame);
		const bool isGlowing = session.traps()[0].isGlowing();
		glows += isGlowing && !wasGlowing;
		if (session.volleys().size() > flying) {
			++shots;
			CHECK(wasGlowing);
		}
		wasGlowing = isGlowing;
		flying = session.volleys().size();
	}
	CHECK(glows == 4);
	CHECK(shots == 4);
	CHECK(session.hearts() == hearts);
}

TEST_CASE("Con el jugador intocable no hacen nada, y una armadura se lleva los clavos") {
	Blueprint plan = createRow();
	plan.items = {{ItemKind::Armor, 1}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(1));
	REQUIRE(session.hasArmor());
	play(session, kTrapPeriod + 0.02);
	CHECK_FALSE(session.hasArmor());
	CHECK(session.hearts() == kHearts);

	Session safe(createRow());
	Cheats cheats;
	cheats.set(Cheat::God, true);
	safe.setCheats(cheats);
	REQUIRE(Bot(safe).goTo(1));
	play(safe, 4 * kTrapPeriod);
	CHECK(safe.hearts() == kHearts);
}

TEST_CASE("Los paran las paredes y las puertas cerradas; un vidrio, no") {
	Blueprint plan = createRow();
	const auto farthest = [&](const Blueprint& blueprint) {
		Session session(blueprint);
		double reach = 0;
		for (double time = 0; time < 1.5 * kTrapPeriod; time += kFrame) {
			session.step(kStay, kFrame);
			for (const Volley& volley : session.volleys()) {
				reach = std::max(reach, volley.reach);
			}
		}
		return reach;
	};
	CHECK(farthest(plan) == doctest::Approx(5));
	Blueprint shut = plan;
	shut.locks[0] = {2, East, 7};
	CHECK(farthest(shut) == doctest::Approx(2));

	Blueprint glazed = plan;
	setLink(glazed.layout, 2, East, false);
	CHECK(farthest(glazed) == doctest::Approx(2));
	glazed.windows = {windowAt(glazed.layout, 2, East)};
	CHECK(farthest(glazed) == doctest::Approx(5));
	Session session(glazed);
	play(session, 1.5 * kTrapPeriod);
	CHECK(session.windows()[0].glass == Window::Glass::Broken);
}

TEST_CASE("A los vigilantes solo les dan si persiguen al jugador") {
	Blueprint plan = createRow(8);
	plan.guards = {{5, Patrol::Still}};
	Session calm(plan);
	play(calm, 3 * kTrapPeriod); // desde el inicio no lo ve
	CHECK(calm.guards()[0].health() == kGuardHealth);

	Session chased(plan);
	REQUIRE(Bot(chased).goTo(1));
	bool isHurt = false;
	while (chased.seconds() < 12 && !isHurt) {
		chased.step(kStay, kFrame);
		isHurt = chased.guards()[0].health() < kGuardHealth;
	}
	CHECK(isHurt);
}

TEST_CASE("Los de alrededor disparan cada uno a su tiempo, y siempre igual") {
	const Maze maze = createEmptyBlueprint({4, 1, 4}).layout;
	std::set<double> waits;
	for (int cell = 0; cell < 3; ++cell) {
		const Trap trap = setTrap(maze, {cell, East});
		CHECK(trap.wait >= kTrapWarning); // da tiempo a verlo venir
		CHECK(trap.wait <= kTrapPeriod);
		waits.insert(trap.wait);
	}
	CHECK(waits.size() == 3);
}

TEST_CASE("Un lanzaclavos se guarda en el fichero, del lado del que sale") {
	Blueprint plan = createEmptyBlueprint({3, 1, 3});
	plan.name = "Clavos";
	plan.traps = {{4, East}, {4, West}, {4, South}, {4, North}}; // la celda de en medio, por los cuatro lados
	std::string error;
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("nail trap") != std::string::npos);
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->traps.size() == 4);
	for (const TrapPlan& trap : plan.traps) {
		CHECK(std::find(read->traps.begin(), read->traps.end(), trap) != read->traps.end());
	}
	CHECK(writeBlueprint(*read) == text);
	CHECK(writeBlueprint(createEmptyBlueprint({3, 1, 3})).find("nail trap") == std::string::npos); // un nivel sin ellos sigue igual

	// En una pared de fuera, solo hacia dentro. Y entre dos celdas, desde cualquiera de las dos.
	const std::string drawing = "mesh-maze 1\n\nfloor 1\n+---+---+\n|S  >  E|\n+---+---+\n|   |   |\n+---+---+\n";
	REQUIRE(readBlueprint(drawing, error));
	CHECK(readBlueprint(drawing, error)->traps == std::vector<TrapPlan>{{1, East}});
	const std::string outside = "mesh-maze 1\n\nfloor 1\n+---+---+\n|S  |  E>\n+---+---+\n|   |   |\n+---+---+\n";
	CHECK_FALSE(readBlueprint(outside, error));
	CHECK(error.find("5") != std::string::npos);
	const std::string crooked = "mesh-maze 1\n\nfloor 1\n+-v-+-<-+\n|S  |  E|\n+---+---+\n|   |   |\n+---+---+\n";
	CHECK_FALSE(readBlueprint(crooked, error));
}

TEST_CASE("En el editor se ponen en una pared, y quitan lo que hubiera") {
	Editor editor(createEmptyBlueprint({3, 1, 3}));
	const auto click = [&](const Spot& spot, bool isErasing = false) {
		editor.press(spot, isErasing);
		editor.release();
	};
	editor.tool = Tool::Passage;
	click({4, East});
	REQUIRE(editor.blueprint().layout.hasLink(4, East));
	editor.tool = Tool::Lock;
	editor.lock = kTrapColor;
	click({4, East}); // donde había un paso, vuelve a haber pared
	CHECK_FALSE(editor.blueprint().layout.hasLink(4, East));
	CHECK(editor.blueprint().traps == std::vector<TrapPlan>{{4, West}});
	click({5, West}); // la misma pared, desde el otro lado: le da la vuelta
	CHECK(editor.blueprint().traps == std::vector<TrapPlan>{{5, East}});
	editor.undo();
	CHECK(editor.blueprint().traps == std::vector<TrapPlan>{{4, West}});
	editor.redo();
	click({4, Up}); // en el suelo o en el techo, no
	click({4, -1});
	CHECK(editor.blueprint().traps.size() == 1);

	editor.lock = kGlassColor;
	click({4, East}); // una ventana la quita, y al revés
	CHECK(editor.blueprint().traps.empty());
	CHECK(editor.blueprint().windows.size() == 1);
	editor.lock = kTrapColor;
	click({4, East});
	CHECK(editor.blueprint().windows.empty());
	CHECK(editor.blueprint().traps.size() == 1);
	editor.lock = kNoColor;
	click({4, East}); // y una puerta
	CHECK(editor.blueprint().traps.empty());
	editor.lock = kTrapColor;
	click({4, East});
	CHECK(editor.blueprint().doors.empty());
	click({5, West}, true); // se quita desde cualquiera de los dos lados
	CHECK(editor.blueprint().traps.empty());

	click({8, East});
	REQUIRE(editor.blueprint().traps.size() == 1);
	editor.resize({3, 1, 2});
	CHECK(editor.blueprint().traps.empty());
}

TEST_CASE("Los objetos no se ponen donde hay un lanzaclavos") {
	Blueprint plan = createBlueprint(campaignLevels()[6]);
	const std::vector<Prop> props = propsOf(plan);
	const auto hung = std::find_if(props.begin(), props.end(), [&](const Prop& prop) { return axisOf(prop.wall) != 1 && fitsTrap(plan, prop.cell, oppositeOf(prop.wall)); });
	REQUIRE(hung != props.end());
	plan.traps = {{hung->cell, oppositeOf(hung->wall)}};
	const std::vector<Prop> left = propsOf(plan);
	CHECK(std::none_of(left.begin(), left.end(), [&](const Prop& prop) { return plan.findTrap(prop.cell, prop.wall) != nullptr; }));
	CHECK(left.size() < props.size());
}

TEST_CASE("Los repartidos al azar dejan pasar sin perder nada") {
	int total = 0;
	for (int number = 0; number < 12; ++number) {
		CAPTURE(number);
		Level level = createRandomLevel(Difficulty::Hard, "clavos" + std::to_string(number));
		level.guards = level.spiders = level.ambushes = level.shooters = level.hunters = level.fires = level.weapons = 0;
		level.hasFriend = false;
		level.traps = kMaxTraps;
		const Blueprint plan = createBlueprint(level);
		total += static_cast<int>(plan.traps.size());
		const std::vector<int> steps = stepsFrom(plan.layout, plan.layout.start);
		for (const TrapPlan& trap : plan.traps) {
			CHECK(fitsTrap(plan, trap.cell, trap.direction));
			const std::vector<int> line = listTrapLine(plan.layout, trap.cell, trap.direction);
			CHECK(line.size() <= 3);
			CHECK(std::none_of(line.begin(), line.end(), [&](int cell) { return steps[cell] < 3; }));
		}
		CHECK(isPlayable(plan));
		std::string error;
		const std::optional<Blueprint> read = readBlueprint(writeBlueprint(plan), error);
		REQUIRE_MESSAGE(read, error);
		CHECK(read->traps.size() == plan.traps.size());

		Session session(plan);
		Bot bot(session);
		REQUIRE(bot.openDoors());
		REQUIRE(bot.sneakTo(session.maze().exit));
		CHECK(session.isFinished());
		CHECK(session.hearts() == kHearts);
		CHECK(session.timesCaught() == 0);
	}
	CHECK(total > 40);

	Progress progress;
	progress.freeMaze.traps = 4;
	CHECK(Progress::fromText(progress.toText()).freeMaze.traps == 4);
}

TEST_CASE("Un lanzaclavos suena al ponerse al rojo, al disparar y al dar en la pared") {
	Session session(createRow());
	REQUIRE(Bot(session).follow({{2, 0, 1}}));
	session.takeEvents();
	ThingListener listener(session);
	std::vector<int> counts(kThingSoundCount);
	for (double time = 0; time < 2 * kTrapPeriod - 0.05; time += kFrame) {
		session.step(kStay, kFrame);
		for (const HeardThing& heard : listener.listen(session, session.takeEvents())) {
			++counts[static_cast<int>(heard.sound)];
		}
	}
	for (const ThingSound sound : {ThingSound::TrapClick, ThingSound::NailsFly, ThingSound::NailsHit}) {
		CHECK(counts[static_cast<int>(sound)] == 2);
	}
}
