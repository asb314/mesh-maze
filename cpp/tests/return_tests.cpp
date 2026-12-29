// «Volver al inicio», del menú de pausa.
#include "bot.h"
#include "core/recording.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <string>

using namespace meshmaze;

namespace {

constexpr int kLength = 12;

// Un pasillo recto, con el inicio en una punta, la salida en la otra y un cristal en la tercera celda.
Blueprint createCorridor() {
	Blueprint plan = createEmptyBlueprint({kLength, 1, 2});
	for (int x = 0; x < kLength - 1; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = kLength - 1;
	plan.crystals = {3};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

int countReturns(Session& session) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), GameEvent::Returned));
}

void placeIn(Session& session, int cell) {
	session.placeAt(standIn(session.maze(), cell), {}, false);
}

} // namespace

TEST_CASE("Volver al inicio: conserva lo que ha cogido, el reloj se adelanta y no cuenta como que lo han atrapado") {
	Blueprint plan = createCorridor();
	plan.guards.push_back({.cell = kLength - 1, .patrol = Patrol::Still, .kind = GuardKind::Spider});
	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.goTo(4));
	REQUIRE(session.takenCount() == 1);
	REQUIRE((session.medals() & MedalUnhurt) != 0);
	const double before = session.seconds();
	CHECK(session.canReturn());
	session.returnToStart();
	CHECK(session.currentCell() == 0);
	CHECK(countReturns(session) == 1);
	CHECK(session.seconds() == doctest::Approx(before + 15)); // cuatro celdas son ocho segundos: cuenta el mínimo
	CHECK(session.takenCount() == 1);
	CHECK(session.timesCaught() == 0);
	CHECK(session.player(0).downfall.age > 1000); // nadie cae
	CHECK((session.medals() & MedalUnhurt) == 0);
	CHECK((session.medals() & MedalUnseen) != 0);
}

TEST_CASE("Volver al inicio no es un atajo: cuesta más que ir andando") {
	Session session(createCorridor());
	placeIn(session, 10);
	CHECK(session.returnPenalty() == 20);

	Blueprint plan = createCorridor();
	Session walked(plan);
	placeIn(walked, 10);
	Bot bot(walked);
	REQUIRE(bot.goTo(0));
	CHECK(walked.seconds() < session.returnPenalty());
}

TEST_CASE("Volver al inicio no vale si ya está en él, si ha terminado ni en compañía") {
	Session session(createCorridor());
	CHECK(!session.canReturn());
	session.returnToStart();
	CHECK(session.seconds() == 0);
	CHECK(countReturns(session) == 0);

	placeIn(session, 9);
	Bot bot(session);
	REQUIRE(bot.goTo(kLength - 1));
	REQUIRE(session.isFinished());
	CHECK(!session.canReturn());

	Session together(createCorridor(), 2);
	placeIn(together, 9);
	CHECK(!together.canReturn());
	together.returnToStart();
	CHECK(together.currentCell() == 9);
}

TEST_CASE("Volver al inicio devuelve el ídolo a su sitio") {
	Blueprint plan = createCorridor();
	plan.layout.exit = 0;
	plan.layout.start = 1;
	plan.items.push_back({ItemKind::Idol, 6});
	Session session(plan);
	Bot bot(session);
	REQUIRE(bot.goTo(6));
	REQUIRE(session.isEscaping());
	session.returnToStart();
	CHECK(session.currentCell() == 1);
	CHECK(!session.isEscaping());
	CHECK(session.goal() == 6);
}

TEST_CASE("Volver al inicio se graba, y sale igual al repetirlo desde su fichero") {
	Recording recording;
	recording.title = "Vuelta";
	recording.date = "2026-12-29";
	recording.blueprint = createCorridor();
	Session session(recording.blueprint);
	const auto give = [&](const Order& order) {
		recording.add(order);
		giveOrder(session, order);
		recording.check(session);
	};
	for (int step = 0; step < 400; ++step) {
		give(stepOrder({1, 0, false, false}));
	}
	REQUIRE(session.currentCell() > 3);
	give({Order::Kind::Return});
	REQUIRE(session.currentCell() == 0);
	for (int step = 0; step < 250; ++step) {
		give(stepOrder({1, 0, false, false}));
	}
	recording.seal(session);

	const std::optional<Recording> read = Recording::fromText(recording.toText());
	REQUIRE(read);
	CHECK(read->orders == recording.orders);
	Session again(read->blueprint);
	Playback playback(*read);
	bool isSame = true;
	while (const Order* order = playback.next()) {
		isSame = giveOrder(again, *order) && isSame;
	}
	CHECK(isSame);
	CHECK(again.seconds() == session.seconds());
	CHECK(again.currentCell() == session.currentCell());
}
