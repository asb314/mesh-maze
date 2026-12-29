#include "core/difficulty.h"
#include "core/level.h"
#include "core/movement.h"
#include "core/pilot.h"
#include "core/recording.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace meshmaze;

namespace {

Cheats withFlight() {
	Cheats cheats;
	cheats.set(Cheat::Flight, true);
	return cheats;
}

// Sin tocar nada, hasta que llega o pasan esos segundos.
void wait(Session& session, double seconds) {
	for (double left = seconds; left > 0 && !session.isFinished(); left -= kStepSeconds) {
		session.step({}, kStepSeconds);
	}
}

// Vuela el laberinto entero. No se salta ninguna puerta, nadie lo toca y no se choca.
void flyThrough(const Blueprint& blueprint) {
	Session session(blueprint);
	session.setCheats(withFlight());
	const double limit = 60 + 4.0 * session.maze().cellCount();
	double stuck = 0;
	double worst = 0;
	while (!session.isFinished() && session.seconds() < limit) {
		const Vec3 before = session.position();
		session.step({}, kStepSeconds);
		stuck = length(session.position() - before) < 0.0005 ? stuck + kStepSeconds : 0;
		worst = std::max(worst, stuck);
		REQUIRE(!hitsWall(session.walls(), session.position(), kFlyBody));
	}
	CHECK(session.isFinished());
	CHECK(session.timesCaught() == 0);
	CHECK(session.hearts() == kHearts);
	CHECK(worst < 4); // como mucho, lo que tarda en abrirse una puerta
	CHECK(session.stars() == StarExit); // con trucos no hay más
}

Cheats withArrow() {
	Cheats cheats;
	cheats.set(Cheat::Arrow, true);
	cheats.set(Cheat::God, true); // aquí se prueba la flecha, no a los vigilantes
	return cheats;
}

// Juega como alguien que solo mira la flecha: se gira hacia donde señala y anda. A una diana le dispara cuando la tiene enfrente.
void followArrow(const Blueprint& blueprint) {
	Session session(blueprint);
	session.setCheats(withArrow());
	const double limit = 60 + 4.0 * session.maze().cellCount();
	while (!session.isFinished() && session.seconds() < limit) {
		const std::vector<int> way = session.hintPath();
		const Vec3 aim = pointAlong(session, way);
		if (way.size() == 1 && session.leverHere() >= 0) {
			session.push();
		}
		if (const int target = session.targetAhead(); way.size() == 1 && target >= 0 && session.hasShotAt(target)) {
			const Vec3 place = session.leverPosition(target) - session.position();
			session.turn(std::atan2(place[0], -place[2]) - session.look().yaw, std::atan2(place[1], std::hypot(place[0], place[2])) - session.look().pitch);
			session.throwBottle(); // si solo lleva botellas
			session.step({.fire = true}, kStepSeconds);
			continue;
		}
		if (session.hoistHere() >= 0) { // se lo dice un aviso
			session.push();
		}
		const bool isFlat = std::hypot(aim[0], aim[2]) > 0.2;
		if (isFlat) {
			session.turn(std::atan2(aim[0], -aim[2]) - session.look().yaw, -session.look().pitch);
		}
		session.step({isFlat ? 1.0 : 0.0, 0, aim[1] > 0.2, aim[1] < -0.2 || (isFlat && session.isByLow())}, kStepSeconds);
	}
	// Con un jefe en pie, la flecha lleva igual a la salida, pero está cerrada.
	CHECK((session.isFinished() || (session.boss() && session.currentCell() == session.maze().exit)));
}

// Un pasillo hacia el este.
Blueprint createCorridor(int length, bool gravity) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	plan.gravity = gravity;
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	plan.layout.exit = length - 1;
	plan.characters = std::vector<CharacterPlan>{};
	plan.props = std::vector<Prop>{};
	return plan;
}

} // namespace

TEST_CASE("Todos los niveles: el vuelo guiado llega solo a la salida") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		flyThrough(createBlueprint(level));
	}
}

TEST_CASE("Todos los niveles al azar: el vuelo guiado llega solo a la salida") {
	for (int difficulty = 1; difficulty < kDifficultyCount; ++difficulty) {
		for (int number = 0; number < 12; ++number) {
			const std::string seed = "vuelo" + std::to_string(number);
			CAPTURE(difficulty);
			CAPTURE(seed);
			flyThrough(createBlueprint(createRandomLevel(static_cast<Difficulty>(difficulty), seed)));
		}
	}
}

TEST_CASE("Va primero a por la llave, luego a su puerta y luego a la salida") {
	for (const bool gravity : {false, true}) {
		for (const bool isLever : {false, true}) {
			CAPTURE(gravity);
			CAPTURE(isLever);
			// La llave está al oeste, y la puerta y la salida, al este.
			Blueprint plan = createCorridor(9, gravity);
			plan.layout.start = 3;
			plan.locks[0] = {5, East, 0, isLever};
			plan.guards.push_back({4, Patrol::Still, {}}); // en medio del paso: ni lo ve ni lo toca
			Session session(plan);
			session.setCheats(withFlight());
			std::vector<int> cells = {3};
			while (!session.isFinished() && session.seconds() < 60) {
				session.step({}, kStepSeconds);
				if (session.currentCell() != cells.back()) {
					cells.push_back(session.currentCell());
				}
			}
			CHECK(cells == std::vector<int>{3, 2, 1, 0, 1, 2, 3, 4, 5, 6, 7, 8});
			CHECK(session.timesCaught() == 0);
			CHECK(!session.isChased());
		}
	}
}

TEST_CASE("Todos los niveles: siguiendo solo la flecha se llega a la salida") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		followArrow(createBlueprint(level));
	}
}

TEST_CASE("Todos los niveles al azar: siguiendo solo la flecha se llega a la salida") {
	for (int difficulty = 1; difficulty < kDifficultyCount; ++difficulty) {
		for (int number = 0; number < 6; ++number) {
			const std::string seed = "flecha" + std::to_string(number);
			CAPTURE(difficulty);
			CAPTURE(seed);
			followArrow(createBlueprint(createRandomLevel(static_cast<Difficulty>(difficulty), seed)));
		}
	}
}

TEST_CASE("La flecha señala la llave, luego la puerta, y no sube ni baja si se va andando") {
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Blueprint plan = createCorridor(9, gravity);
		plan.layout.start = 3;
		plan.locks[0] = {5, East, 0};
		Session session(plan);
		CHECK(pointAlong(session, session.hintPath()) == Vec3{-1, 0, 0}); // al oeste, a por la llave
		session.setCheats([] {
			Cheats cheats;
			cheats.set(Cheat::Keys, true);
			return cheats;
		}());
		session.step({}, kStepSeconds);
		CHECK(pointAlong(session, session.hintPath()) == Vec3{1, 0, 0}); // y con ella, al este
	}
}

TEST_CASE("Con gravedad, la flecha lleva a la trampilla y, allí, señala arriba") {
	Blueprint plan = createEmptyBlueprint({1, 2, 1});
	plan.gravity = true;
	setLink(plan.layout, 0, Up, true);
	plan.layout.start = 0;
	plan.layout.exit = 1;
	const Session session(plan);
	const Vec3 aim = pointAlong(session, session.hintPath());
	const Vec3& here = session.position();
	if (std::hypot(kHatchCenter - here[0], kHatchCenter - here[2]) < 0.3) {
		CHECK(aim == Vec3{0, 1, 0});
	} else {
		CHECK(aim[1] == 0);
		CHECK(aim[0] * (kHatchCenter - here[0]) + aim[2] * (kHatchCenter - here[2]) > 0);
	}
}

TEST_CASE("Con una tecla se lleva a mano, y al soltarla sigue solo") {
	Session session(createCorridor(9, true));
	session.setCheats(withFlight());
	wait(session, 1.5);
	const double east = session.position()[0];
	CHECK(east > 1.5);
	for (int step = 0; step < 60; ++step) {
		session.step({-1, 0}, kStepSeconds); // hacia atrás, mirando al este
	}
	CHECK(session.position()[0] < east - 0.5);
	wait(session, 20);
	CHECK(session.isFinished());
}

TEST_CASE("Al quitar el truco vuelve a pesar, y puede seguir andando") {
	Session session(createCorridor(9, true));
	session.setCheats(withFlight());
	wait(session, 1.5);
	session.setCheats({});
	const double east = session.position()[0];
	wait(session, 1);
	CHECK(session.position()[0] == doctest::Approx(east).epsilon(0.05));
	CHECK(session.position()[1] == doctest::Approx(kWalkBody.below).epsilon(0.02)); // de pie en el suelo
	CHECK(!session.isFinished());
	CHECK(session.hasCheated());
}

TEST_CASE("Si no se puede llegar, avisa y se queda quieto") {
	Blueprint plan = createCorridor(5, false);
	plan.doors = {doorAt(plan.layout, 2, East, true)}; // una puerta secreta: el camino de la pista no la usa
	Session session(plan);
	session.setCheats(withFlight());
	wait(session, 3);
	CHECK(session.isLost());
	CHECK(session.currentCell() == 0);
	session.setCheats({});
	wait(session, 0.1);
	CHECK(!session.isLost());
}

TEST_CASE("El vuelo guiado también se graba, y ocupa muy poco") {
	const Blueprint blueprint = createBlueprint(campaignLevels()[5]);
	Recording recording;
	recording.blueprint = blueprint;
	Session session(blueprint);
	const auto give = [&](const Order& order) {
		recording.add(order);
		giveOrder(session, order);
	};
	give(cheatsOrder(withFlight()));
	while (!session.isFinished() && session.seconds() < 200) {
		give(stepOrder({}));
		recording.check(session);
	}
	REQUIRE(session.isFinished());
	CHECK(recording.orders.size() < 100);
	Session again(blueprint);
	Playback playback(recording);
	while (const Order* order = playback.next()) {
		REQUIRE(giveOrder(again, *order));
	}
	CHECK(again.isFinished());
	CHECK(again.seconds() == session.seconds());
}

TEST_CASE("Con las paredes torcidas, el vuelo guiado y la flecha también llevan a la salida") {
	for (int number = 0; number < 6; ++number) {
		CAPTURE(number);
		Level level;
		level.id = level.seed = "torcido" + std::to_string(number);
		level.size = 5;
		level.gravity = number % 2 == 0;
		level.doors = 1;
		level.bends = kMaxBends;
		flyThrough(createBlueprint(level));
		followArrow(createBlueprint(level));
	}
}
