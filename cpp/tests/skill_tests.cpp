// Las cuatro dificultades de la campaña.
#include "bot.h"
#include "core/blueprint_text.h"
#include "core/cry.h"
#include "core/progress.h"
#include "core/recording.h"
#include "core/trigger.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false};
constexpr Skill kSkills[] = {Skill::Calm, Skill::Normal, Skill::Nightmare}; // las que tienen vigilantes

// Un pasillo recto de 14 celdas, con una pistola en la segunda y el vigilante en `guard`.
Blueprint createCorridor(int guard, Skill skill, GuardKind kind = GuardKind::Plain) {
	constexpr int kLength = 14;
	Blueprint plan = createEmptyBlueprint({kLength, 1, 2});
	for (int cell = 0; cell + 1 < kLength; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, 1, South, true);
	plan.layout.exit = kLength + 1;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	plan.guards = {{guard, Patrol::Still, {}, kind}};
	plan.items = {{ItemKind::Pistol, 1}};
	plan.skill = skill;
	return plan;
}

void wait(Session& session, double seconds) {
	for (double left = seconds; left > 0; left -= kFrame) {
		session.step(kStay, kFrame);
	}
}

// Coge la pistola, derriba al vigilante sin moverse del sitio y vuelve al inicio.
void shootGuard(Session& session) {
	Cheats cheats;
	cheats.set(Cheat::God, true);
	cheats.set(Cheat::Ammo, true);
	session.setCheats(cheats);
	REQUIRE(Bot(session).goTo(1));
	session.takeOut(Weapon::Pistol);
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	for (int frame = 0; frame < 60 * 120 && session.guards()[0].isAlive(); ++frame) {
		session.step({0.001, 0, false, false, true}, kFrame);
	}
	REQUIRE_FALSE(session.guards()[0].isAlive());
	REQUIRE(Bot(session).goTo(0));
}

} // namespace

TEST_CASE("Cada dificultad cambia lo lejos que ven los vigilantes") {
	const int reaches[] = {4, 5, 7};
	for (const Skill skill : kSkills) {
		for (int distance = 3; distance <= 9; ++distance) {
			CAPTURE(distance);
			Session session(createCorridor(1 + distance, skill));
			REQUIRE(Bot(session).stepTo(1));
			wait(session, 0.1);
			CHECK(session.isChased() == (distance <= reaches[static_cast<int>(skill)]));
		}
	}
	// A oscuras, solo de cerca, en todas.
	for (const Skill skill : kSkills) {
		for (const int distance : {1, 2}) {
			Blueprint plan = createCorridor(1 + distance, skill);
			plan.lights.assign(plan.lights.size(), Light::Dark);
			Session session(plan);
			while (session.currentCell() == 0) {
				session.step({1, 0, false, false}, kFrame);
			}
			wait(session, 2 * kFrame);
			CHECK(session.isChased() == (distance == 1));
		}
	}
}

TEST_CASE("Cada dificultad cambia lo que corren los vigilantes, pero siempre se les puede dejar atrás") {
	double walked[kSkillCount] = {};
	for (const Skill skill : kSkills) {
		Session session(createCorridor(5, skill));
		REQUIRE(Bot(session).stepTo(1));
		wait(session, 0.8); // lo descubre, se para un momento y arranca
		const double from = session.guards()[0].position()[0];
		wait(session, 0.8);
		walked[static_cast<int>(skill)] = (from - session.guards()[0].position()[0]) / 0.8;
	}
	CHECK(walked[0] < walked[1] * 0.9);
	CHECK(walked[2] > walked[1] * 1.1);
	CHECK(walked[2] < 1.65); // el jugador anda a 1,7
	CHECK(traitsOf(Skill::Normal).speed == 1);
	CHECK(traitsOf(Skill::Normal).sight == 1);
}

// Cuánto tarda en arrancar desde que ve al jugador.
double measurePause(Skill skill) {
	Session session(createCorridor(5, skill));
	const Vec3 home = session.guards()[0].position();
	while (!session.isChased() && session.currentCell() < 2) {
		session.step({1, 0, false, false}, kFrame);
	}
	double seconds = 0;
	for (; session.guards()[0].position() == home && seconds < 3; seconds += kFrame) {
		session.step(kStay, kFrame);
	}
	return seconds;
}

TEST_CASE("En Pesadilla reaccionan antes, y en la tranquila, más tarde") {
	CHECK(measurePause(Skill::Calm) == doctest::Approx(0.9).epsilon(0.05));
	CHECK(measurePause(Skill::Normal) == doctest::Approx(0.6).epsilon(0.05));
	CHECK(measurePause(Skill::Nightmare) == doctest::Approx(0.3).epsilon(0.1));
}

// Un tirador apunta al jugador, que echa a andar de lado justo antes del disparo. Después sigue igual o, con `turnsBack`, da la vuelta.
int countHits(Skill skill, bool turnsBack) {
	Session session(createCorridor(5, skill, GuardKind::Shooter));
	REQUIRE(Bot(session).stepTo(1));
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	int frames = 0; // las que faltan para el disparo, en una copia de la partida
	for (Session trial = session; trial.missiles().empty() && frames < 600; ++frames) {
		trial.step(kStay, kFrame);
	}
	for (int frame = 0; frame < frames - 3; ++frame) {
		session.step(kStay, kFrame);
	}
	const PlayerInput aside = {0, -1, false, false}; // hacia el norte, que es pared
	for (int frame = 0; frame < 5; ++frame) {
		session.step(aside, kFrame);
	}
	REQUIRE(session.missiles().size() == 1);
	session.takeEvents();
	int hits = 0;
	for (int frame = 0; frame < 2 * 120 && !session.missiles().empty(); ++frame) {
		session.step(turnsBack ? PlayerInput{0, 1, false, false} : aside, kFrame);
		const std::vector<GameEvent> events = session.takeEvents();
		hits += static_cast<int>(std::count(events.begin(), events.end(), GameEvent::Scorched));
	}
	return hits;
}

TEST_CASE("En Pesadilla disparan adonde se va: se esquiva cambiando de dirección") {
	CHECK(countHits(Skill::Normal, false) == 0);
	CHECK(countHits(Skill::Nightmare, false) == 1);
	CHECK(countHits(Skill::Nightmare, true) == 0);
}

TEST_CASE("En Pesadilla siguen más tiempo a quien dejan de ver") {
	double followed[kSkillCount] = {};
	for (const Skill skill : kSkills) {
		// Lo ve por una ventana desde otro pasillo, del que no puede salir.
		Blueprint plan = createCorridor(0, skill);
		const int beyond = 14 + 4;
		setLink(plan.layout, beyond, East, true);
		plan.windows = {windowAt(plan.layout, 4, South, false)};
		plan.guards = {{beyond, Patrol::Still}};
		Session session(plan);
		REQUIRE(Bot(session).goTo(4));
		wait(session, 0.2);
		REQUIRE(session.isChased());
		REQUIRE(Bot(session).goTo(1));
		double& seconds = followed[static_cast<int>(skill)];
		for (; session.isChased() && seconds < 10; seconds += kFrame) {
			session.step(kStay, kFrame);
		}
	}
	CHECK(followed[0] == doctest::Approx(followed[1]).epsilon(0.1));
	CHECK(followed[2] - followed[1] == doctest::Approx(1.5).epsilon(0.1));
}

TEST_CASE("Un vigilante puede estar solo en algunas dificultades") {
	const bool expected[kPresenceCount][kSkillCount] = {{true, true, true, false}, {false, true, true, false}, {false, false, true, false}};
	for (int presence = 0; presence < kPresenceCount; ++presence) {
		for (int skill = 0; skill < kSkillCount; ++skill) {
			CAPTURE(presence);
			CAPTURE(skill);
			const bool isHere = expected[presence][skill];
			CHECK(isPresent(static_cast<Presence>(presence), static_cast<Skill>(skill)) == isHere);
			Blueprint plan = createCorridor(6, static_cast<Skill>(skill));
			plan.guards.push_back({.cell = 9, .patrol = Patrol::Still, .presence = static_cast<Presence>(presence)});
			const Session session(plan);
			CHECK(session.guards().size() == (skill == static_cast<int>(Skill::Stroll) ? 0u : 1u + isHere));
			CHECK(planToPlay(session.blueprint()) == session.blueprint());
		}
	}
	// Si no queda ninguno, tampoco está lo que solo sirve contra ellos; si queda alguno, sí.
	Blueprint plan = createCorridor(6, Skill::Normal, GuardKind::Spider);
	plan.guards[0].presence = Presence::OnlyNightmare;
	plan.items = {{ItemKind::Pistol, 1}, {ItemKind::Camera, 2}, {ItemKind::Medikit, 4}};
	plan.triggers = {{.cause = Cause::Step, .cell = 2, .effect = Effect::Appear, .target = 6}};
	CHECK(planToPlay(plan).items == std::vector<ItemPlan>{{ItemKind::Pistol, 1}});
	CHECK(planToPlay(plan).triggers.empty());
	plan.guards.push_back({9});
	CHECK(planToPlay(plan).items.size() == 3);
	CHECK(planToPlay(plan).triggers.empty());
	plan.skill = Skill::Nightmare;
	CHECK(planToPlay(plan) == plan);
}

TEST_CASE("En qué dificultades está cada vigilante se escribe en el fichero, si no es en todas") {
	Blueprint plan = createCorridor(3, Skill::Normal);
	const std::string id = levelIdOf(plan);
	CHECK(writeBlueprint(plan).find("nightmare") == std::string::npos);
	for (int cell = 4; cell < 9; ++cell) {
		plan.guards.push_back({.cell = cell, .patrol = Patrol::Still});
	}
	plan.guards[1].presence = Presence::FromNormal;
	plan.guards[5].presence = Presence::OnlyNightmare;
	plan.guards[5].traits.pace = Pace::Slow;
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("guard 2: still from-normal\n") != std::string::npos);
	CHECK(text.find("guard 6: still slow only-nightmare\n") != std::string::npos);
	CHECK(levelIdOf(plan) != id);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	CAPTURE(error);
	REQUIRE(read);
	CHECK(read->guards == plan.guards);
	CHECK(writeBlueprint(*read) == text);
}

TEST_CASE("En el editor se elige en qué dificultades está cada vigilante") {
	const Blueprint plan = createCorridor(6, Skill::Normal);
	Editor editor(plan);
	editor.selectGuard(0);
	editor.setGuardPresence(Presence::OnlyNightmare);
	CHECK(editor.blueprint().guards[0].presence == Presence::OnlyNightmare);
	editor.undo();
	CHECK(editor.blueprint() == plan);
	editor.selectGuard(1); // aún no está puesto
	editor.setGuardPresence(Presence::FromNormal);
	CHECK(editor.blueprint() == plan);
	// Caben nueve.
	editor.tool = Tool::Guard;
	for (int cell = 2; cell < 14; ++cell) {
		editor.selectGuard(static_cast<int>(editor.blueprint().guards.size()));
		editor.press({cell, -1}, false);
		editor.release();
	}
	CHECK(editor.blueprint().guards.size() == static_cast<std::size_t>(kMaxPlacedGuards));
}

TEST_CASE("En la más tranquila se empieza con un corazón más") {
	for (const Skill skill : kSkills) {
		Blueprint plan = createCorridor(6, skill, GuardKind::Spider);
		Session session(plan);
		const int full = skill == Skill::Calm ? kHearts + 1 : kHearts;
		CHECK(session.fullHearts() == full);
		CHECK(session.hearts() == full);
		REQUIRE(Bot(session).goTo(3));
		int bites = 0;
		for (int frame = 0; frame < 60 * 120 && session.timesCaught() == 0; ++frame) {
			session.step(kStay, kFrame);
			const std::vector<GameEvent> events = session.takeEvents();
			bites += static_cast<int>(std::count(events.begin(), events.end(), GameEvent::Bitten));
		}
		CHECK(bites == full - 1); // con el último, vuelta al principio
		CHECK(session.hearts() == full);
	}
	// El corazón extra pone uno por encima, y un vigilante normal lo atrapa igual.
	Blueprint plan = createCorridor(6, Skill::Calm);
	plan.items = {{ItemKind::Heart, 1}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(3));
	CHECK(session.hearts() == kHearts + 2);
	wait(session, 8);
	CHECK(session.timesCaught() == 1);
}

TEST_CASE("En pesadilla, los que caen se levantan si el jugador no está cerca") {
	for (const Skill skill : kSkills) {
		CAPTURE(static_cast<int>(skill));
		Session session(createCorridor(6, skill));
		shootGuard(session);
		CHECK(session.killCount() == 1);
		wait(session, 12);
		CHECK(session.killCount() == 1);
		CryListener listener(session);
		bool isHeard = false;
		for (int frame = 0; frame < 15 * 120; ++frame) {
			session.step(kStay, kFrame);
			for (const HeardCry& cry : listener.listen(session, kFrame)) {
				isHeard = isHeard || cry.cry == Cry::Sight;
			}
		}
		const bool hasRisen = skill == Skill::Nightmare;
		CHECK(session.guards()[0].isAlive() == hasRisen);
		CHECK(session.killCount() == (hasRisen ? 0 : 1));
		if (hasRisen) {
			CHECK(isHeard); // gruñe al levantarse
			CHECK(session.guards()[0].health() == healthOf(GuardKind::Plain));
			CHECK(session.maze().indexAt(session.guards()[0].position()) == 6);
		}
	}
	// Al lado de su sitio, no; en cuanto se aleja, sí.
	Session session(createCorridor(6, Skill::Nightmare));
	shootGuard(session);
	REQUIRE(Bot(session).goTo(5));
	wait(session, 30);
	CHECK_FALSE(session.guards()[0].isAlive());
	REQUIRE(Bot(session).goTo(1));
	wait(session, 0.1);
	CHECK(session.guards()[0].isAlive());
}

TEST_CASE("Un jefe no se levanta ni en pesadilla: la salida sigue abierta") {
	Session session(createCorridor(6, Skill::Nightmare, GuardKind::Boss));
	shootGuard(session);
	wait(session, 30);
	CHECK_FALSE(session.boss());
	CHECK_FALSE(session.isExitClosed());
}

TEST_CASE("En pesadilla, todos los vigilantes son astutos") {
	for (const Skill skill : kSkills) {
		Blueprint plan = createCorridor(6, skill);
		CHECK(plan.hasCleverGuards() == (skill == Skill::Nightmare));
		plan.cleverGuards = true;
		CHECK(plan.hasCleverGuards());
	}
}

TEST_CASE("De paseo no hay vigilantes, ni lo que solo sirve contra ellos, y las trampas siguen") {
	Blueprint plan = createCorridor(6, Skill::Stroll, GuardKind::Spider);
	plan.cleverGuards = true;
	plan.items = {{ItemKind::Pistol, 1}, {ItemKind::Camera, 2}, {ItemKind::Bottles, 3}, {ItemKind::Medikit, 4}, {ItemKind::Strength, 5}};
	plan.doors = {{.cell = 8, .direction = East, .isSecret = true, .isAmbush = true}, {.cell = 9, .direction = East, .isSecret = true}};
	Session session(plan);
	CHECK(session.guards().empty());
	CHECK(session.spiderlings().empty());
	CHECK(session.cameras().empty());
	CHECK_FALSE(session.blueprint().hasCleverGuards());
	REQUIRE(session.items().size() == 2); // tampoco el botiquín: no hay quien quite corazones
	CHECK(session.items()[0].kind == ItemKind::Pistol);
	CHECK(session.items()[1].kind == ItemKind::Bottles); // con ellas también se le da a una diana
	REQUIRE(session.secrets().size() == 1); // la emboscada está abierta, y la puerta secreta sigue ahí
	CHECK(session.maze().hasLink(8, East));
	CHECK_FALSE(session.maze().hasLink(9, East));
	CHECK(session.challenges() == MedalByHeart);
	CHECK(planToPlay(session.blueprint()) == session.blueprint());

	plan.traps = {{.cell = 7, .direction = South}};
	const Session trapped(plan);
	CHECK(trapped.traps().size() == 1);
	CHECK(trapped.items().size() == 3);
	CHECK(trapped.fullHearts() == kHearts + 1);

	plan.skill = Skill::Normal;
	CHECK(planToPlay(plan) == plan); // en las demás no se quita nada
}

TEST_CASE("La dificultad va en el fichero, y la normal no se escribe") {
	const std::string normal = writeBlueprint(createCorridor(6, Skill::Normal));
	CHECK(normal.find("skill") == std::string::npos); // así, los niveles de antes conservan su récord
	for (const Skill skill : {Skill::Stroll, Skill::Calm, Skill::Normal, Skill::Nightmare}) {
		const Blueprint plan = createCorridor(6, skill);
		std::string error;
		const std::optional<Blueprint> read = readBlueprint(writeBlueprint(plan), error);
		REQUIRE(read);
		CHECK(read->skill == skill);
		CHECK_FALSE(read->cleverGuards);
		CHECK(levelIdOf(plan) == levelIdOf(createCorridor(6, Skill::Normal))); // es el mismo laberinto

		// Y con él, en las grabaciones.
		Recording recording;
		recording.title = "prueba";
		recording.date = "2026-12-25";
		recording.blueprint = plan;
		recording.add(stepOrder(kStay));
		const std::optional<Recording> loaded = Recording::fromText(recording.toText());
		REQUIRE(loaded);
		CHECK(loaded->blueprint.skill == skill);
		CHECK(Session(loaded->blueprint).fullHearts() == traitsOf(skill).hearts);
	}
	std::string wrong = normal;
	wrong.insert(wrong.find("gravity:"), "skill: impossible\n");
	std::string error;
	CHECK_FALSE(readBlueprint(wrong, error));
	CHECK(error.find("nightmare") != std::string::npos);
}

TEST_CASE("Cada dificultad tiene sus estrellas, pero los niveles se abren en todas") {
	Progress progress;
	progress.addResult(recordIdOf("n01", Skill::Normal), StarExit | StarTime, 20);
	progress.addResult(recordIdOf("n01", Skill::Nightmare), StarExit, 35);
	CHECK(progress.recordOf("n01").bestSeconds == 20); // los de antes de que hubiera dificultades son de la normal
	CHECK(progress.starTotal() == 2);
	CHECK(progress.nextLevel() == 1);
	progress.skill = Skill::Nightmare;
	CHECK(progress.starTotal() == 1);
	CHECK(progress.campaignRecordOf(0).bestSeconds == 35);
	progress.skill = Skill::Calm;
	CHECK(progress.starTotal() == 0);
	CHECK(progress.nextLevel() == 0);
	CHECK(progress.isUnlocked(1));
	CHECK_FALSE(progress.isUnlocked(2));

	const Progress loaded = Progress::fromText(progress.toText());
	CHECK(loaded.skill == Skill::Calm);
	CHECK(loaded.recordOf(recordIdOf("n01", Skill::Nightmare)).bestSeconds == 35);
	CHECK(Progress::fromText("volume 7\n").skill == Skill::Normal);
	CHECK(Progress::fromText("skill 9\n").skill == Skill::Normal);
	CHECK(Progress::fromText("skill 3\n").skill == Skill::Stroll);
}
