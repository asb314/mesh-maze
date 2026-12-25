#include "core/discovery.h"
#include "core/session.h"

#include "doctest/doctest.h"

#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr double kPi = std::numbers::pi;

// Un pasillo recto de siete celdas hacia el este. De la cuarta (la 3) sale un ramal de dos hacia el sur.
Blueprint createBranch(Light light = Light::Lit) {
	Blueprint plan = createEmptyBlueprint({7, 1, 3});
	for (int x = 0; x + 1 < 7; ++x) {
		setLink(plan.layout, x, East, true);
	}
	setLink(plan.layout, 3, South, true);
	setLink(plan.layout, 10, South, true);
	plan.layout.start = 0;
	plan.layout.exit = 6;
	plan.lights.assign(plan.lights.size(), light);
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Sin moverse, mira hacia ahí un rato.
void stare(Session& session, double yaw, double pitch = 0, double seconds = 3) {
	session.turn(yaw - session.look().yaw, pitch - session.look().pitch);
	for (double left = seconds; left > 0; left -= kFrame) {
		session.step({}, kFrame);
	}
}

} // namespace

TEST_CASE("A la vista: se ve un punto si no hay pared, puerta ni techo en medio") {
	const Maze maze = createBranch().layout;
	const Vec3 eye = {0.5, 0.5, 0.5};
	CHECK(isInSight(maze, true, eye, {0.6, 0.4, 0.1})); // en la misma celda
	CHECK(isInSight(maze, true, eye, {6.9, 0.3, 0.7})); // al fondo del pasillo
	CHECK(isInSight(maze, true, eye, {6.5, 0.5, 0.01})); // en su pared, por este lado
	CHECK_FALSE(isInSight(maze, true, eye, {6.5, 0.5, -0.01}));
	CHECK_FALSE(isInSight(maze, true, eye, {3.5, 0.5, 2.5})); // detrás de la esquina
	CHECK(isInSight(maze, true, {3.5, 0.5, 0.5}, {3.5, 0.5, 2.5}));

	Maze tower = createEmptyBlueprint({2, 2, 2}).layout;
	setLink(tower, 0, Up, true);
	CHECK(isInSight(tower, false, eye, {0.5, 1.5, 0.5}));
	CHECK_FALSE(isInSight(tower, true, eye, {0.2, 1.5, 0.2})); // con gravedad, solo por la trampilla
}

TEST_CASE("El mapa se descubre con la vista, sin necesidad de pisar") {
	Session session(createBranch());
	const Discovery& discovery = session.discovery();
	CHECK(discovery.knows(0)); // donde empieza lo sabe todo
	CHECK(discovery.hasSeen(0, West));
	CHECK_FALSE(discovery.knows(1));

	stare(session, -kPi / 2); // de cara a la pared del oeste no aprende nada
	CHECK_FALSE(discovery.knows(1));

	stare(session, kPi / 2);
	for (int cell = 1; cell <= 6; ++cell) {
		CHECK(discovery.knows(cell));
		CHECK_FALSE(session.hasVisited(cell));
	}
	CHECK(discovery.hasSeen(6, East)); // la pared del fondo
	CHECK(discovery.hasSeen(3, South)); // y que ahí sale un ramal
	CHECK_FALSE(discovery.knows(17)); // pero no a dónde lleva: el final queda detrás de la esquina
	CHECK_FALSE(discovery.knows(7)); // ni lo que hay al otro lado de una pared
	CHECK(session.seconds() == 0); // mirar no pone el reloj en marcha
}

TEST_CASE("Un lado visto desde una celda se conoce también desde la vecina") {
	Session session(createBranch());
	stare(session, kPi / 2);
	const Maze& maze = session.maze();
	CHECK_FALSE(session.discovery().hasSeen(8, North));
	CHECK(session.discovery().knowsSide(maze, 8, North)); // la 8 está pegada al pasillo, por el sur
	CHECK_FALSE(session.discovery().knowsSide(maze, 8, South));
	CHECK(session.discovery().knowsSide(maze, 0, North)); // sin vecina
}

TEST_CASE("Una puerta cerrada tapa lo que hay detrás") {
	Blueprint plan = createBranch();
	SUBCASE("sin llave") { plan.doors.push_back({4, East}); }
	SUBCASE("con llave") { plan.locks[1] = {4, East, 17}; }
	Session session(plan);
	stare(session, kPi / 2);
	CHECK(session.discovery().hasSeen(4, East)); // la puerta sí la ve
	CHECK_FALSE(session.discovery().knows(5));
}

TEST_CASE("Una puerta secreta parece una pared hasta que se abre") {
	Blueprint plan = createBranch();
	plan.doors.push_back({0, East, true});
	Session session(plan);
	stare(session, kPi / 2);
	CHECK_FALSE(session.discovery().knows(1));
	CHECK_FALSE(session.layout().hasLink(0, East)); // en el mapa sale con este laberinto
	session.push();
	stare(session, kPi / 2);
	CHECK(session.discovery().knows(5));
}

TEST_CASE("A oscuras solo se descubre lo de al lado, salvo con la linterna") {
	Session session(createBranch(Light::Dark));
	const Discovery& discovery = session.discovery();
	stare(session, kPi / 2);
	CHECK_FALSE(discovery.knows(3));
	CHECK(discovery.hasSeenInside(5)); // lo que brilla se ve de lejos: un cristal, una llave
	session.toggleFlashlight();
	stare(session, kPi / 2);
	CHECK(discovery.knows(6));

	Session dim(createBranch(Light::Dim));
	stare(dim, kPi / 2);
	CHECK(dim.discovery().knows(3));
	CHECK_FALSE(dim.discovery().knows(6));
}

TEST_CASE("Al pisar una celda se conocen todos sus lados") {
	Session session(createBranch(Light::Dark));
	session.turn(kPi / 2 - session.look().yaw, 0);
	for (int i = 0; i < 1200 && session.currentCell() < 2; ++i) {
		session.step({.forward = 1}, kFrame);
	}
	REQUIRE(session.currentCell() == 2);
	for (int direction = 0; direction < kDirectionCount; ++direction) {
		CHECK(session.discovery().hasSeen(2, direction));
		CHECK(session.discovery().hasSeen(1, direction));
	}
}

TEST_CASE("Con gravedad, al piso de al lado solo se ve por la trampilla") {
	// Dos celdas en alto. La trampilla no está encima de la cabeza, sino en una esquina.
	Blueprint plan = createEmptyBlueprint({2, 3, 2});
	setLink(plan.layout, 0, Up, true);
	setLink(plan.layout, 2, Up, true);
	plan.layout.start = 0;
	plan.layout.exit = 4;
	plan.characters = std::vector<CharacterPlan>{};
	const int above = plan.layout.neighborOf(0, Up);

	plan.gravity = false;
	Session flying(plan);
	stare(flying, 0, 1.4);
	CHECK(flying.discovery().knows(plan.layout.neighborOf(above, Up)));

	plan.gravity = true;
	Session walking(plan);
	stare(walking, 0, 0);
	CHECK_FALSE(walking.discovery().knows(above)); // mirando al frente no la ve
	stare(walking, 3 * kPi / 4, 1.0); // al sureste y arriba: ahí está el hueco
	CHECK(walking.discovery().knows(above));
}

TEST_CASE("Lo descubierto sigue ahí después de que lo atrape un vigilante") {
	Blueprint plan = createBranch();
	plan.guards.push_back({2, Patrol::Still});
	Session session(plan);
	stare(session, kPi / 2);
	for (int i = 0; i < 2400 && session.timesCaught() == 0; ++i) {
		session.step({.forward = 1}, kFrame);
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK(session.discovery().knows(5));
}
