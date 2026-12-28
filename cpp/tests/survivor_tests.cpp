// Las personas atrapadas, a las que hay que sacar del laberinto.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/survivor.h"
#include "core/talk.h"

#include <doctest/doctest.h>

#include <algorithm>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto de doce celdas, con el inicio en una punta, la salida en la otra y una persona en cada una de esas.
Blueprint createCorridor(const std::vector<int>& people) {
	Blueprint plan = createEmptyBlueprint({12, 1, 3});
	for (int x = 0; x < 11; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = 11;
	for (const int cell : people) {
		plan.items.push_back({ItemKind::Survivor, cell});
	}
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

void wait(Session& session, double seconds) {
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
}

int count(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

// El vuelo guiado, hasta que sale o pasa un minuto.
void fly(Session& session) {
	Cheats cheats;
	cheats.set(Cheat::Flight, true);
	session.setCheats(cheats);
	for (int frame = 0; frame < 120 * 60 && !session.isFinished(); ++frame) {
		session.step({}, kFrame);
	}
}

int cellOf(const Session& session, const Survivor& survivor) {
	return session.layout().indexAt(survivor.position());
}

} // namespace

TEST_CASE("La salida no se abre hasta que todas siguen al jugador, y entonces salen con él") {
	for (const bool gravity : {true, false}) {
		CAPTURE(gravity);
		Blueprint plan = createCorridor({3, 7});
		plan.gravity = gravity;
		plan.layout.exit = 5; // entre las dos
		Session session(plan);
		CHECK(session.missingCount() == 2);
		CHECK(session.goal() == 3);
		wait(session, 1);
		CHECK(cellOf(session, session.survivors()[0]) == 3); // espera en su sitio
		Bot bot(session);
		REQUIRE(bot.goTo(4));
		CHECK(session.missingCount() == 1);
		CHECK(session.goal() == 7);
		CHECK(count(session.takeEvents(), GameEvent::SurvivorJoined) == 1);
		REQUIRE(bot.goTo(6)); // pasando por la salida
		CHECK_FALSE(session.isFinished());
		CHECK(count(session.takeEvents(), GameEvent::ExitBlocked) == 1);
		REQUIRE(bot.goTo(8));
		CHECK_FALSE(session.needsRescue());
		CHECK_FALSE(session.isExitClosed());
		CHECK(session.goal() == 5);
		REQUIRE(bot.goTo(5));
		CHECK(session.isFinished());
	}
}

TEST_CASE("Van en fila, cada una detrás de la anterior, y del amigo si lo hay") {
	for (const bool hasFriend : {false, true}) {
		CAPTURE(hasFriend);
		Blueprint plan = createCorridor({2, 3, 4});
		if (hasFriend) {
			plan.items.push_back({ItemKind::Friend, 1});
		}
		Session session(plan);
		REQUIRE(Bot(session).goTo(9));
		wait(session, 3);
		double previous = hasFriend ? session.companion()->position()[0] : session.position()[0];
		for (const Survivor& survivor : session.survivors()) {
			CHECK(survivor.isFollowing());
			CHECK(survivor.position()[0] < previous - 0.4);
			CHECK(survivor.position()[0] > previous - 1.3);
			previous = survivor.position()[0];
		}
		// Al volver, lo dejan pasar y se ponen detrás.
		REQUIRE(Bot(session).goTo(1));
		wait(session, 3);
		for (const Survivor& survivor : session.survivors()) {
			CHECK(length(survivor.position() - session.position()) < 4.5);
		}
	}
}

TEST_CASE("Si un vigilante toca a una, se queda donde está hasta que vuelven a por ella") {
	Blueprint plan = createCorridor({2});
	const int alcove = plan.layout.indexOf({4, 0, 1});
	setLink(plan.layout, 4, South, true);
	plan.guards = {{alcove, Patrol::Still}}; // los ve pasar, y sale detrás: a quien alcanza es a la última
	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.goTo(7)); // y ahí se para
	const Survivor& survivor = session.survivors()[0];
	for (int frame = 0; frame < 120 * 20 && survivor.isFollowing() && session.timesCaught() == 0; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	CHECK(survivor.isScared());
	CHECK(session.timesCaught() == 0);
	CHECK(count(session.takeEvents(), GameEvent::SurvivorScared) == 1);
	CHECK(session.missingCount() == 1);
	CHECK(session.isExitClosed());
	const int place = cellOf(session, survivor);
	CHECK(session.goal() == place);

	Cheats cheats;
	cheats.set(Cheat::God, true); // para que el vigilante deje en paz al jugador
	session.setCheats(cheats);
	wait(session, 2);
	CHECK(cellOf(session, survivor) == place);
	CHECK(length(survivor.position() - centerOf(session.layout().cellOf(place))) < 0.05);
	REQUIRE(bot.goTo(place));
	CHECK(survivor.isFollowing());
	CHECK_FALSE(survivor.canBeScared()); // nada más recogerla, no: si no, no habría forma de sacarla de ahí
	wait(session, 5);
	CHECK(survivor.canBeScared());
	CHECK(survivor.isFollowing()); // con trampas tampoco se asusta nadie
}

TEST_CASE("Si atrapan al jugador, las que lo siguen vuelven con él, y las demás se quedan donde estaban") {
	Blueprint plan = createCorridor({2, 9});
	plan.guards = {{7, Patrol::Still}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(3));
	while (session.timesCaught() == 0 && session.seconds() < 20) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK(session.missingCount() == 1);
	CHECK(cellOf(session, session.survivors()[0]) <= 1);
	CHECK(cellOf(session, session.survivors()[1]) == 9);
	CHECK(session.goal() == 9);
}

TEST_CASE("El camino pasa a por todas, abriendo antes las puertas que hagan falta, y después por el ídolo") {
	Blueprint plan = createCorridor({2, 10});
	setLink(plan.layout, plan.layout.indexOf({4, 0, 0}), South, true);
	plan.locks[0] = {.cell = 7, .direction = East, .keyCell = plan.layout.indexOf({4, 0, 1})};
	plan.layout.exit = 6;
	plan.items.push_back({ItemKind::Idol, 1});
	Session session(plan);
	REQUIRE(session.locks().size() == 1);
	const std::vector<int> way = findWayOut(session.maze(), session.locks(), plan.idolCell(), plan.survivorCells());
	REQUIRE_FALSE(way.empty());
	const auto placeOf = [&](int cell) { return std::find(way.begin(), way.end(), cell) - way.begin(); };
	CHECK(placeOf(2) < placeOf(session.locks()[0].keyCell));
	CHECK(placeOf(session.locks()[0].keyCell) < placeOf(10));
	CHECK(way.back() == plan.layout.exit);
	CHECK(std::find(way.begin() + placeOf(10), way.end(), 1) != way.end()); // el ídolo, al final: con él corre el reloj
	// El vuelo guiado lo sigue.
	fly(session);
	CHECK(session.isFinished());
	CHECK(session.targetSeconds() > Session(createCorridor({})).targetSeconds());
}

TEST_CASE("El vuelo guiado también va a por ellas") {
	Blueprint plan = createCorridor({3, 8});
	plan.layout.exit = 5;
	plan.guards = {{6, Patrol::Still}};
	Session session(plan);
	fly(session);
	CHECK(session.isFinished());
	CHECK_FALSE(session.needsRescue());
}

TEST_CASE("Se guardan en el fichero, y el comprobador avisa si no se puede llegar a alguna") {
	Blueprint plan = createCorridor({3, 8});
	std::string error;
	const std::string text = writeBlueprint(plan);
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	REQUIRE_MESSAGE(copy, error);
	CHECK(copy->survivorCells() == std::vector{3, 8});
	CHECK(text.find("# Y someone trapped") != std::string::npos);
	CHECK(writeBlueprint(createCorridor({})).find("trapped") == std::string::npos);
	CHECK(checkBlueprint(plan).empty());

	plan.items.push_back({ItemKind::Survivor, plan.layout.indexOf({5, 0, 2})});
	const std::vector<Problem> problems = checkBlueprint(plan);
	REQUIRE_FALSE(problems.empty());
	CHECK(problems[0].isSerious);
	CHECK(problems[0].cell == plan.layout.indexOf({5, 0, 2}));
}

TEST_CASE("Piden socorro, dan las gracias y avisan de que ya están todas") {
	Session session(createCorridor({5, 8}));
	Talk talk;
	std::vector<Phrase> phrases;
	const auto listen = [&] {
		if (const std::optional<Speech> speech = talk.listen(session, session.takeEvents(), kFrame)) {
			phrases.push_back(speech->phrase);
			CHECK(speakerOf(speech->phrase) == Speaker::Survivor);
		}
	};
	Bot bot(session);
	for (const int cell : {1, 5, 8, 11}) {
		REQUIRE(bot.goTo(cell));
		listen();
		for (int frame = 0; frame < 120 * 3 && !session.isFinished(); ++frame) {
			session.step({0.001, 0, false, false}, kFrame);
			listen();
		}
	}
	CHECK(phrases == std::vector{Phrase::SurvivorHere, Phrase::SurvivorJoined, Phrase::SurvivorAll, Phrase::SurvivorWin});
}

TEST_CASE("En la campaña hay tres personas en la mina, una en la prisión y dos en el embalse y en las ruinas, y corrientes en la mina, el embalse y las ruinas") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		const Blueprint plan = createBlueprint(level);
		CHECK(plan.survivorCells().size() == (level.id == "h41" || level.id == "h65" ? 3 : level.id == "h42" ? 1 : level.id == "n23" || level.id == "h58" ? 2 : 0));
		CHECK(plan.hasCurrents() == (level.id == "h41" || level.id == "n23" || level.id == "h58"));
	}
}

TEST_CASE("En la mina, el aire llega para dar la vuelta entera a favor de la corriente, y en contra no") {
	const auto level = std::find_if(campaignLevels().begin(), campaignLevels().end(), [](const Level& l) { return l.id == "h41"; });
	REQUIRE(level != campaignLevels().end());
	Blueprint plan = createBlueprint(*level);
	plan.layout.start = plan.layout.indexOf({4, 0, 1});
	std::vector<int> loop = {plan.layout.start}; // celda a celda, que si no el jugador simulado sale a atajar por la galería
	do {
		loop.push_back(plan.layout.neighborOf(loop.back(), plan.currents[loop.back()]));
	} while (loop.back() != plan.layout.start);
	CHECK(loop.size() == 17);
	for (const bool isAgainst : {false, true}) {
		Session session(plan);
		for (const int cell : loop) {
			Bot(session).goTo(cell);
		}
		CHECK((session.timesCaught() > 0) == isAgainst); // quien se ahoga vuelve al principio
		std::reverse(loop.begin(), loop.end());
	}
}

TEST_CASE("En los laberintos al azar se puede llegar a todas, y sacarlas") {
	for (int seed = 0; seed < 40; ++seed) {
		CAPTURE(seed);
		Level level{"rescate", "", "", 4 + seed % 4, "rescate" + std::to_string(seed), seed % 2 == 0};
		level.doors = seed % 3;
		level.guards = seed % 3 == 0 ? 1 : 0;
		const Blueprint before = createBlueprint(level);
		level.survivors = 1 + seed % kMaxSurvivors;
		const Blueprint plan = createBlueprint(level);
		CHECK(plan.layout == before.layout);
		CHECK(static_cast<int>(plan.survivorCells().size()) == level.survivors);
		CHECK(checkBlueprint(plan).empty());
		Session session(plan);
		Bot bot(session);
		REQUIRE(bot.openDoors());
		for (int tries = 0; tries < 12 && !session.isFinished(); ++tries) {
			REQUIRE(bot.sneakTo(session.goal()));
		}
		CHECK(session.isFinished());
	}
}
