// Las marcas que se hacen con la tiza.
#include "bot.h"
#include "core/level.h"
#include "core/recording.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kPi = std::numbers::pi;
constexpr int kLength = 8;

// Un pasillo recto hacia el este, con pared a los dos lados.
Blueprint createCorridor(bool gravity = true) {
	Blueprint plan = createEmptyBlueprint({kLength, 1, 2});
	for (int x = 0; x < kLength - 1; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = kLength - 1;
	plan.gravity = gravity;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Mira hacia ahí: 0 es el norte, y un cuarto de vuelta, el este.
void look(Session& session, double yaw, double pitch = 0) {
	session.turn(yaw - session.look().yaw, pitch - session.look().pitch);
}

int count(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

} // namespace

TEST_CASE("La tiza marca la pared que se mira, y otra vez en el mismo sitio cambia la marca hasta borrarla") {
	Session session(createCorridor());
	look(session, 0);
	session.markWall();
	REQUIRE(session.chalk().size() == 1);
	const ChalkMark mark = session.chalk()[0];
	CHECK(mark.cell == 0);
	CHECK(mark.wall == North);
	CHECK(mark.shape == ChalkShape::Cross);
	CHECK(mark.position[0] == doctest::Approx(session.position()[0]));
	CHECK(mark.position[1] == doctest::Approx(session.position()[1]).epsilon(0.05));
	CHECK(mark.position[2] == doctest::Approx(0.012)); // un poco antes de la pared
	CHECK(mark.side[0] == doctest::Approx(1));
	CHECK(mark.normal()[2] == doctest::Approx(1)); // hacia quien la mira
	CHECK(count(session, GameEvent::Chalked) == 1);
	for (const ChalkShape shape : {ChalkShape::Left, ChalkShape::Right, ChalkShape::Ring}) {
		look(session, 0.05 * static_cast<int>(shape)); // sin apuntar justo al mismo punto
		session.markWall();
		REQUIRE(session.chalk().size() == 1);
		CHECK(session.chalk()[0].shape == shape);
		CHECK(session.chalk()[0].position == mark.position);
	}
	session.markWall();
	CHECK(session.chalk().empty());
	CHECK(count(session, GameEvent::ChalkErased) == 1);
	CHECK(session.seconds() == 0); // sin moverse, el reloj no arranca
}

TEST_CASE("En otra pared, en el suelo o en el techo es otra marca; al fondo de un pasillo no se llega") {
	Session session(createCorridor());
	look(session, kPi); // al sur, la otra pared
	session.markWall();
	look(session, 0);
	session.markWall();
	look(session, kPi / 2, -1.2);
	session.markWall();
	look(session, kPi / 2, 1.2);
	session.markWall();
	REQUIRE(session.chalk().size() == 4);
	CHECK(session.chalk()[0].side[0] == doctest::Approx(-1)); // desde el otro lado, la derecha es la contraria
	CHECK(session.chalk()[2].wall == Down);
	CHECK(session.chalk()[2].up[0] == doctest::Approx(1)); // hacia donde mira
	CHECK(session.chalk()[2].normal()[1] == doctest::Approx(1));
	CHECK(session.chalk()[3].wall == Up);
	CHECK(session.chalk()[3].normal()[1] == doctest::Approx(-1));
	(void)session.takeEvents();
	look(session, kPi / 2);
	session.markWall();
	CHECK(session.chalk().size() == 4);
	CHECK(count(session, GameEvent::ChalkMissed) == 1);
}

TEST_CASE("Una marca cabe entera en su pared, aunque se apunte a la esquina") {
	Session session(createCorridor());
	for (double yaw = -1.5; yaw < 1.5; yaw += 0.1) {
		for (const double pitch : {-0.6, 0.0, 0.6}) {
			if (const std::optional<ChalkMark> mark = aimChalk(session.walls(), true, session.position(), {yaw, pitch})) {
				const Cell cell = session.maze().cellOf(mark->cell);
				for (int axis = 0; axis < 3; ++axis) {
					if (axis != axisOf(mark->wall)) {
						CHECK(mark->position[axis] >= cell[axis] + kChalkSize);
						CHECK(mark->position[axis] <= cell[axis] + 1 - kChalkSize);
					}
				}
				CHECK(hasWallFor(session.walls(), true, *mark));
			}
		}
	}
}

TEST_CASE("En una pared torcida, la marca queda torcida como ella, y pegada") {
	Blueprint plan = createCorridor();
	plan.layout.bends.assign(static_cast<std::size_t>((kLength + 1) * 3), {});
	plan.layout.bends[1] = {0, 2}; // la esquina de arriba a la derecha de la primera celda
	Session session(plan);
	const std::optional<ChalkMark> mark = aimChalk(session.walls(), true, session.position(), {0, 0});
	REQUIRE(mark);
	CHECK(mark->wall == North);
	CHECK(mark->side[2] > 0.04);
	CHECK(session.walls().lineOf(0, North).distanceTo(mark->position) == doctest::Approx(0.012));
}

TEST_CASE("La marca de una puerta se borra al abrirse; la de al lado, no") {
	Blueprint plan = createCorridor();
	plan.doors = {{.cell = 0, .direction = East}};
	Session session(plan);
	look(session, kPi / 2);
	session.markWall();
	look(session, 0);
	session.markWall();
	REQUIRE(session.chalk().size() == 2);
	CHECK(session.chalk()[0].wall == East);
	look(session, kPi / 2);
	for (int step = 0; step < 240; ++step) {
		session.step({1}, kStepSeconds);
	}
	CHECK(session.currentCell() > 0);
	REQUIRE(session.chalk().size() == 1);
	CHECK(session.chalk()[0].wall == North);
}

TEST_CASE("Las marcas se quedan al volver al inicio, y con muchas se borra la más antigua") {
	Session session(createCorridor());
	look(session, 0);
	session.markWall();
	session.placeAt(standIn(session.maze(), 3), {}, false);
	session.returnToStart();
	CHECK(session.chalk().size() == 1);

	std::vector<ChalkMark> marks;
	for (std::size_t i = 0; i <= kMostChalk; ++i) {
		CHECK(putChalk(marks, {.position = {static_cast<double>(i), 0, 0}, .cell = static_cast<int>(i)}) == ChalkChange::Drawn);
	}
	CHECK(marks.size() == kMostChalk);
	CHECK(marks[0].cell == 1);
}

TEST_CASE("Una grabación repite las marcas") {
	Recording recording;
	recording.blueprint = createCorridor();
	Session session(recording.blueprint);
	const auto give = [&](const Order& order) {
		recording.add(order);
		giveOrder(session, order);
	};
	Look turn = {-session.look().yaw, 0}; // al norte
	give(turnOrder(turn));
	give({Order::Kind::Mark});
	give({Order::Kind::Mark});
	turn = {kPi, 0};
	give(turnOrder(turn));
	give({Order::Kind::Mark});
	REQUIRE(session.chalk().size() == 2);
	const std::optional<Recording> read = Recording::fromText(recording.toText());
	REQUIRE(read);
	Session again(read->blueprint);
	for (const Order& order : read->orders) {
		REQUIRE(giveOrder(again, order));
	}
	CHECK(again.chalk() == session.chalk());
}

TEST_CASE("En compañía cada marca es de quien la ha hecho, y las demás personas se enteran; todas contra todas, no") {
	for (const PartyMode mode : {PartyMode::Cooperative, PartyMode::Versus}) {
		Session session(createCorridor(), 2, {.mode = mode});
		look(session, 0);
		session.markWall();
		REQUIRE(session.chalk().size() == 1);
		CHECK(session.chalk()[0].owner == 0);
		session.watch(1);
		CHECK(count(session, GameEvent::PartnerChalked) == (mode == PartyMode::Cooperative ? 1 : 0));
	}
}
