#include "bot.h"

#include "doctest/doctest.h"

#include <set>

using namespace meshmaze;

TEST_CASE("Todos los niveles se pueden terminar con las tres estrellas") {
	std::set<std::string> ids;
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		CHECK(ids.insert(level.id).second); // sin repetir

		// Una partida recogiendo todos los cristales.
		Session full(level);
		CHECK(static_cast<int>(full.crystals().size()) == level.crystals);
		Bot fullBot(full);
		REQUIRE(fullBot.openDoors());
		for (const Crystal& crystal : full.crystals()) {
			REQUIRE(fullBot.sneakTo(crystal.cell));
			CHECK(crystal.taken);
		}
		REQUIRE(fullBot.sneakTo(full.maze().exit));
		CHECK(full.isFinished());
		CHECK((full.stars() & (StarExit | StarCrystals)) == (StarExit | StarCrystals));

		// Y otra yendo directo, para el reloj. Tiene que sobrar tiempo: una persona no es tan rápida.
		Session direct(level);
		Bot directBot(direct);
		REQUIRE(directBot.openDoors());
		REQUIRE(directBot.sneakTo(direct.maze().exit));
		CHECK((direct.stars() & StarTime) != 0);
		CHECK(direct.seconds() < direct.targetSeconds() * 0.75);
		MESSAGE(level.id << ": directo " << direct.seconds() << " s, completo " << full.seconds() << " s, objetivo "
						 << direct.targetSeconds() << " s, atrapado " << direct.timesCaught() << " y " << full.timesCaught()
						 << " veces");
	}
}

TEST_CASE("Pisar la celda de salida termina la partida, se entre por donde se entre") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		Session session(level);
		REQUIRE(Bot(session).openDoors());
		const std::vector<int> path = findPath(session.maze(), session.maze().start, session.maze().exit);
		REQUIRE(Bot(session).sneakTo(path[path.size() - 2]));
		// Los últimos pasos, de uno en uno y arrimado a un lado de la puerta.
		const Vec3 step = centerOf(session.maze().cellOf(path.back())) - session.position();
		session.turn(std::atan2(step[0], -step[2]) - session.look().yaw, 0);
		for (int frame = 0; frame < 240 && !session.isFinished(); ++frame) {
			session.step({1, 0.4, step[1] > 0.7, step[1] < -0.7}, 1.0 / 120);
			CHECK(session.isFinished() == (session.currentCell() == session.maze().exit));
		}
	}
}

TEST_CASE("Los cristales están en callejones distintos, y nunca en el inicio ni en la salida") {
	for (const Level& level : campaignLevels()) {
		const Session session(level);
		std::set<int> cells;
		for (const Crystal& crystal : session.crystals()) {
			CHECK(cells.insert(crystal.cell).second);
			CHECK(session.layout().linkCount(crystal.cell) == 1);
			CHECK(crystal.cell != session.maze().start);
			CHECK(crystal.cell != session.maze().exit);
		}
	}
}

TEST_CASE("El reloj espera al primer movimiento y se para al llegar") {
	Session session(campaignLevels()[0]);
	session.step({}, 1);
	CHECK(session.seconds() == 0);
	session.step({1, 0, false, false}, 0.01);
	CHECK(session.seconds() > 0);

	Bot(session).goTo(session.maze().exit);
	REQUIRE(session.isFinished());
	const double seconds = session.seconds();
	const Vec3 position = session.position();
	session.step({1, 0, false, false}, 1);
	CHECK(session.seconds() == seconds);
	CHECK(session.position() == position);
}

TEST_CASE("Con la palanca a medias se va a media velocidad, volando y andando") {
	for (const int index : {0, 1}) { // uno sin gravedad y otro con ella
		double distances[2];
		for (const double push : {1.0, 0.5}) {
			Session session(campaignLevels()[index]);
			const Vec3 before = session.position();
			for (int frame = 0; frame < 24; ++frame) {
				session.step({push, 0, false, false}, 1.0 / 120);
			}
			const Vec3 moved = session.position() - before;
			distances[push < 1] = std::hypot(moved[0], moved[2]);
		}
		CHECK(distances[0] > 0.3);
		CHECK(distances[1] == doctest::Approx(distances[0] / 2));
	}
}

TEST_CASE("La pista cuesta tiempo, dura unos segundos y no se cobra dos veces seguidas") {
	Session session(campaignLevels()[0]);
	session.showHint();
	CHECK(session.isHintVisible());
	CHECK(session.seconds() == 15);
	session.showHint();
	CHECK(session.seconds() == 15);
	session.step({}, 10);
	CHECK_FALSE(session.isHintVisible());
}

TEST_CASE("Se avisa una sola vez de cada cristal y de la salida") {
	Session session(campaignLevels()[0]);
	Bot bot(session);
	for (const Crystal& crystal : session.crystals()) {
		bot.goTo(crystal.cell);
	}
	bot.goTo(session.maze().exit);
	int crystals = 0;
	int exits = 0;
	for (const GameEvent event : session.takeEvents()) {
		crystals += event == GameEvent::CrystalTaken;
		exits += event == GameEvent::ExitReached;
	}
	CHECK(crystals == campaignLevels()[0].crystals);
	CHECK(exits == 1);
	CHECK(session.takeEvents().empty());
}

TEST_CASE("Se recuerda por dónde se ha pasado") {
	Session session(campaignLevels()[2]);
	const std::vector<int> path = findPath(session.maze(), session.maze().start, session.maze().exit);
	Bot(session).goTo(session.maze().exit);
	int crossed = 0;
	for (int cell = 0; cell < session.maze().cellCount(); ++cell) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			crossed += session.hasCrossed(cell, direction);
		}
	}
	CHECK(crossed == 2 * (static_cast<int>(path.size()) - 1));
	for (const int cell : path) {
		CHECK(session.hasVisited(cell));
	}
}
