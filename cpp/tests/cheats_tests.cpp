#include "bot.h"
#include "core/cheats.h"
#include "core/progress.h"

#include "doctest/doctest.h"

#include <initializer_list>
#include <numbers>
#include <optional>
#include <string>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

Cheats with(std::initializer_list<Cheat> list) {
	Cheats cheats;
	for (const Cheat cheat : list) {
		cheats.set(cheat, true);
	}
	return cheats;
}

// El último truco que sale al escribir unas letras.
std::optional<Cheat> typeAll(CheatCodeReader& reader, const std::string& letters) {
	std::optional<Cheat> last;
	for (const char letter : letters) {
		last = reader.type(letter);
	}
	return last;
}

// Un pasillo recto, hacia el este, con un vigilante quieto en medio.
Blueprint createCorridor() {
	Blueprint blueprint = createEmptyBlueprint({6, 1, 2});
	Maze& maze = blueprint.layout;
	maze.start = 0;
	maze.exit = 5;
	for (int cell = 0; cell < 5; ++cell) {
		setLink(maze, cell, East, true);
	}
	blueprint.guards.push_back({3, Patrol::Still, {}});
	return blueprint;
}

void push(Session& session, const PlayerInput& input, double seconds) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step(input, kFrame);
	}
}

void face(Session& session, double yaw) {
	session.turn(yaw - session.look().yaw, -session.look().pitch);
}

constexpr double kEast = std::numbers::pi / 2;
constexpr PlayerInput kForward = {1, 0, false, false};

} // namespace

TEST_CASE("Los códigos de DOOM se reconocen entre otras teclas") {
	CheatCodeReader reader;
	for (int i = 0; i < kCheatCount; ++i) {
		const auto cheat = static_cast<Cheat>(i);
		CAPTURE(codeOf(cheat));
		CHECK(typeAll(reader, std::string("wasdid") + codeOf(cheat)) == cheat);
		CHECK_FALSE(reader.type('d')); // no se repite con la letra siguiente
	}
	CHECK(typeAll(reader, "idspispopd") == Cheat::Walls);
	CHECK_FALSE(typeAll(reader, "iddq"));
	CHECK_FALSE(typeAll(reader, "wasdwasdaaddssww"));
}

TEST_CASE("Modo dios: el vigilante no lo atrapa") {
	for (const bool isGod : {false, true}) {
		CAPTURE(isGod);
		Session session(createCorridor());
		session.setCheats(isGod ? with({Cheat::God}) : Cheats{});
		face(session, kEast);
		push(session, kForward, 4);
		CHECK(session.isFinished() == isGod);
		CHECK((session.timesCaught() == 0) == isGod);
		CHECK(session.hasCheated() == isGod);
	}
}

TEST_CASE("Atravesar paredes: llega a la salida sin pasillos y no se sale del laberinto") {
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Blueprint blueprint = createEmptyBlueprint({5, 2, 3}); // todo son paredes
		blueprint.gravity = gravity;
		blueprint.layout.start = 0;
		blueprint.layout.exit = 4;
		Session session(blueprint);
		face(session, kEast);
		push(session, kForward, 3);
		CHECK(session.currentCell() == 0);

		session.setCheats(with({Cheat::Walls}));
		face(session, -kEast);
		push(session, kForward, 3); // contra la pared de fuera
		CHECK(session.position()[0] > 0);
		CHECK(session.currentCell() == 0);
		face(session, kEast);
		push(session, kForward, 4);
		CHECK(session.isFinished());
		CHECK_FALSE(session.hasCrossed(0, East)); // en el mapa no queda un pasillo que no existe
		CHECK(session.hasVisited(2));
	}
}

TEST_CASE("Al dejar de atravesar paredes donde no hay pasos, vuelve al inicio") {
	for (const bool gravity : {false, true}) {
		Blueprint blueprint = createEmptyBlueprint({4, 1, 3}); // un pasillo por arriba; lo demás, macizo
		blueprint.gravity = gravity;
		for (int cell = 0; cell < 3; ++cell) {
			setLink(blueprint.layout, cell, East, true);
		}
		blueprint.layout.exit = 3;
		Session session(blueprint);
		session.setCheats(with({Cheat::Walls}));
		face(session, 2 * kEast); // hacia el sur
		push(session, kForward, 1);
		REQUIRE(session.maze().linkCount(session.currentCell()) == 0);
		session.setCheats({});
		CHECK(session.currentCell() == 0);
		CHECK(session.maze().indexAt(session.position()) == 0);
		push(session, kForward, 0.5);
		CHECK(session.currentCell() == 0);
	}
}

TEST_CASE("Al dejar de atravesar paredes, nunca se queda dentro de una") {
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Level level = {"x", "", "", 5, "paredes", gravity, false, Material::Plain, 5, 0, 2};
		Session session(level);
		Random random("paseo");
		for (int turn = 0; turn < 200 && !session.isFinished(); ++turn) {
			session.setCheats(with({Cheat::Walls}));
			session.turn(random.next() * 6, random.next() - 0.5);
			push(session, {1, 0, random.next() < 0.3, random.next() < 0.3}, random.next());
			if (session.isFinished()) {
				break;
			}
			const int cell = session.currentCell();
			session.setCheats({});
			REQUIRE_FALSE(hitsWall(session.maze(), session.position(), gravity ? session.walker().body() : kFlyBody));
			session.step({}, kFrame);
			REQUIRE(session.currentCell() == cell);
		}
	}
}

TEST_CASE("Un vigilante no se pierde si el jugador se mete donde no se llega") {
	Session session(createCorridor()); // la otra fila está cerrada
	session.setCheats(with({Cheat::God, Cheat::Walls}));
	face(session, kEast);
	push(session, kForward, 0.9);
	push(session, {}, 0.1);
	REQUIRE(session.isChased());
	face(session, 2 * kEast); // al sur, a través de la pared
	push(session, kForward, 0.6);
	CHECK(session.currentCell() / 6 == 1);
	push(session, {}, 5);
	CHECK_FALSE(session.isChased());
}

TEST_CASE("Todas las llaves: las puertas se abren sin buscarlas") {
	Session session(Level{"x", "", "", 4, "puerta", false, false, Material::Plain, 4, 0, 3});
	session.setCheats(with({Cheat::Keys}));
	session.step({}, kFrame);
	for (const Lock& lock : session.locks()) {
		CHECK(lock.hasKey);
	}
	Bot bot(session);
	REQUIRE(bot.openDoors());
	REQUIRE(bot.goTo(session.maze().exit));
	CHECK(session.isFinished());
	CHECK(session.stars() == StarExit); // aunque sobrara tiempo
}

TEST_CASE("Pista sin límite: se ve siempre y no suma tiempo") {
	Session session(Level{"x", "", "", 4, "pista"});
	session.setCheats(with({Cheat::Hint}));
	session.showHint();
	push(session, {}, 20);
	CHECK(session.isHintVisible());
	CHECK(session.seconds() == 0);
	session.setCheats({});
	CHECK_FALSE(session.isHintVisible());
}

TEST_CASE("Los trucos cuentan para toda la partida, aunque se quiten; abrir niveles no") {
	Session session(createCorridor());
	session.setCheats(with({Cheat::Levels}));
	session.step({}, kFrame);
	CHECK_FALSE(session.hasCheated());
	Cheats slow;
	slow.speed = 50;
	session.setCheats(slow);
	session.step({}, kFrame);
	session.setCheats({});
	session.step({}, kFrame);
	CHECK(session.hasCheated());
}

TEST_CASE("Terminar con trucos abre el nivel siguiente, pero no da tiempo ni récord") {
	const std::vector<Level>& levels = campaignLevels();
	Progress progress;
	progress.markFinished(levels[0].id);
	CHECK(progress.recordOf(levels[0].id).stars == StarExit);
	CHECK(progress.recordOf(levels[0].id).bestSeconds == 0);
	CHECK(progress.isUnlocked(1));
	CHECK(Progress::fromText(progress.toText()).isUnlocked(1));
	CHECK(progress.addResult(levels[0].id, StarExit | StarTime, 30)); // la primera sin trucos es récord
	progress.markFinished(levels[0].id);
	CHECK(progress.recordOf(levels[0].id).stars == (StarExit | StarTime));
	CHECK(progress.recordOf(levels[0].id).bestSeconds == 30);
	// Saltando a uno del final, se abren los de en medio: no quedan huecos en la lista.
	progress.markFinished(levels[9].id);
	CHECK(progress.isUnlocked(5));
	CHECK(progress.isUnlocked(10));
	CHECK_FALSE(progress.isUnlocked(11));
	CHECK(progress.nextLevel() == 1);
}
