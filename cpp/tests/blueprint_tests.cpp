#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/hearing.h"

#include "doctest/doctest.h"

#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Dos plantas, con una puerta en el camino y un vigilante de ronda. Se sube por la segunda celda.
constexpr const char* kSample = R"(mesh-maze 1
nombre: Dos plantas
gravedad: sí
vigilante 1: ronda 1,2,1 3,2,1

planta 1
+---+---+---+
|I   a ^|  *|
+---+---+   +
|           |
+---+---+---+

planta 2
+---+---+---+
|   |     1 |
+   +-A-+---+
|          S|
+---+---+---+

paredes 1
LLP
LPP
)";

Blueprint read(const std::string& text) {
	std::string error;
	const std::optional<Blueprint> blueprint = readBlueprint(text, error);
	INFO(error);
	REQUIRE(blueprint);
	return *blueprint;
}

std::string errorOf(const std::string& text) {
	std::string error;
	CHECK_FALSE(readBlueprint(text, error));
	return error;
}

std::string replaced(std::string text, const std::string& from, const std::string& to) {
	const std::size_t place = text.find(from);
	CAPTURE(from);
	REQUIRE(place != std::string::npos);
	return text.replace(place, from.size(), to);
}

bool hasProblem(const Blueprint& blueprint, const std::string& words, bool isSerious) {
	for (const Problem& problem : checkBlueprint(blueprint)) {
		if (problem.text.find(words) != std::string::npos && problem.isSerious == isSerious) {
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("Un nivel escrito a mano se lee como está dibujado") {
	const Blueprint sample = read(kSample);
	const Maze& maze = sample.layout;
	CHECK(sample.name == "Dos plantas");
	CHECK(sample.gravity);
	CHECK(maze.size == Cell{3, 2, 2});
	CHECK(maze.start == maze.indexOf({0, 0, 0}));
	CHECK(maze.exit == maze.indexOf({2, 1, 1}));
	CHECK(maze.hasLink(maze.indexOf({0, 0, 0}), East));
	CHECK(maze.hasLink(maze.indexOf({1, 0, 0}), Up));
	CHECK_FALSE(maze.hasLink(maze.indexOf({1, 0, 0}), East));
	CHECK(maze.hasLink(maze.indexOf({2, 0, 0}), South));
	CHECK(sample.crystals == std::vector<int>{maze.indexOf({2, 0, 0})});
	CHECK(sample.locks[0] == LockPlan{maze.indexOf({1, 1, 0}), South, maze.indexOf({1, 0, 0})});
	CHECK_FALSE(sample.locks[1].hasDoor());
	REQUIRE(sample.guards.size() == 1);
	CHECK(sample.guards[0].cell == maze.indexOf({2, 1, 0}));
	CHECK(sample.guards[0].patrol == Patrol::Route);
	CHECK(sample.guards[0].route == std::vector<int>{maze.indexOf({0, 1, 0}), maze.indexOf({2, 1, 0})});
	CHECK(sample.materials[maze.indexOf({2, 0, 0})] == Material::Stone);
	CHECK(sample.materials[maze.indexOf({2, 1, 0})] == Material::Brick);
}

TEST_CASE("Escribir y volver a leer un nivel no cambia nada") {
	const std::string text = writeBlueprint(read(kSample));
	CHECK(read(text) == read(kSample));
	// Tampoco con los del juego ni con los que salen al azar.
	std::vector<Level> levels = campaignLevels();
	for (int i = 1; i < kDifficultyCount; ++i) {
		levels.push_back(createRandomLevel(static_cast<Difficulty>(i), "prueba"));
	}
	for (const Level& level : levels) {
		CAPTURE(level.name);
		const Blueprint before = createBlueprint(level);
		const Blueprint after = read(writeBlueprint(before));
		CHECK(after.layout == before.layout);
		CHECK(after.materials == before.materials);
		CHECK(after.guards == before.guards);
		CHECK(after.gravity == before.gravity);
		CHECK(std::set<int>(after.crystals.begin(), after.crystals.end()) == std::set<int>(before.crystals.begin(), before.crystals.end()));
		CHECK(writeBlueprint(after) == writeBlueprint(before));
		CHECK(Session(after).maze().links == Session(before).maze().links); // las puertas, en el mismo sitio
		CHECK(isPlayable(after));
	}
}

TEST_CASE("Da igual cómo guarde el editor de texto: marcas, finales de línea o espacios que faltan") {
	std::string windows = "\xEF\xBB\xBF";
	for (const char letter : std::string(kSample)) {
		windows += letter == '\n' ? "\r\n" : std::string(1, letter);
	}
	CHECK(read(windows) == read(kSample));
	CHECK(read(replaced(kSample, "|           |", "|")) == read(kSample));
	CHECK(read(replaced(kSample, "nombre", "# un comentario\nnombre")) == read(kSample));
	CHECK(read(replaced(kSample, "a ^|", "^ a|")) == read(kSample)); // en la celda, el orden da igual
}

TEST_CASE("Un fichero mal escrito dice qué pasa y en qué línea") {
	CHECK(errorOf("") == "Línea 1: el fichero está vacío");
	CHECK(errorOf("hola").find("mesh-maze 1") != std::string::npos);
	CHECK(errorOf("mesh-maze 1\n").find("planta 1") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "gravedad: sí", "gravedad: quizá")).rfind("Línea 3:", 0) == 0);
	CHECK(errorOf(replaced(kSample, "gravedad", "gravedadd")).find("gravedadd") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "|I ", "|  ")).find("inicio") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "S|", "*|")).find("salida") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "  *|", " **|")).rfind("Línea 8:", 0) == 0);
	CHECK(errorOf(replaced(kSample, "|   |", "|  ^|")).find("encima") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "|   |", "| 1 |")).find("dos veces") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "|   |", "|a  |")).find("dos veces") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "+   +-A-+---+", "+   +-A-+-A-+")).find("dos veces") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "3,2,1", "4,2,1")).find("ronda") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "3,2,1", "3,2")).find("número") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "planta 2", "planta 3")).find("seguidas") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "LLP\n", "LLP\nLLP\n")).find("fila") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "LLP", "LXP")).find("«X»") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "vigilante 1", "vigilante 2")).find("no está") != std::string::npos);
	// Trozos al azar del fichero: puede no entenderlo, pero nunca se cuelga.
	const std::string whole = kSample;
	for (std::size_t length = 0; length < whole.size(); ++length) {
		std::string error;
		if (!readBlueprint(whole.substr(0, length), error)) {
			CHECK_FALSE(error.empty());
		}
		readBlueprint(whole.substr(length), error);
		std::string damaged = whole;
		damaged[length] = "|+-A1^ x"[length % 8];
		if (const auto odd = readBlueprint(damaged, error)) {
			Session session(*odd); // y lo que sí entiende se puede poner en marcha
			for (int frame = 0; frame < 30; ++frame) {
				session.step({1, 0, true, false}, kFrame);
			}
			session.hintPath();
			hearGuards(session);
			hearExit(session);
		}
	}
}

TEST_CASE("La revisión encuentra lo que impide terminar un nivel") {
	const Blueprint sample = read(kSample);
	CHECK(checkBlueprint(sample).size() == 1); // solo el cristal, que está en un cuarto cerrado
	CHECK(hasProblem(sample, "cristal", false));
	CHECK(isPlayable(sample));

	CHECK(hasProblem(read(replaced(kSample, "^", " ")), "No hay camino", true));
	CHECK(hasProblem(read(replaced(kSample, "a ^", "  ^")), "le falta su llave", true));
	CHECK(hasProblem(read(replaced(kSample, "-A-", "   ")), "no abre ninguna puerta", false));
	// La llave, detrás de su propia puerta.
	Blueprint trapped = sample;
	trapped.locks[0].keyCell = sample.layout.indexOf({1, 1, 1});
	CHECK(hasProblem(trapped, "No se puede llegar a la llave violeta", true));
	CHECK_FALSE(isPlayable(trapped));
	// Dos puertas, cada una con la llave de la otra detrás.
	Blueprint crossed = trapped;
	crossed.locks[1] = {sample.layout.start, East, sample.layout.indexOf({2, 1, 1})};
	CHECK_FALSE(isPlayable(crossed));
	CHECK(Session(crossed).hintPath().empty()); // y la pista no se queda dando vueltas

	Blueprint guarded = sample;
	guarded.guards = {{sample.layout.start}};
	CHECK(hasProblem(guarded, "está en el inicio", true));
	guarded.guards = {{sample.layout.indexOf({1, 1, 1}), Patrol::Still}};
	CHECK(hasProblem(guarded, "único camino", false));
	guarded.guards = {{sample.layout.indexOf({2, 1, 0}), Patrol::Route}};
	CHECK(hasProblem(guarded, "no tiene puntos", false));
	guarded.guards[0].route = {sample.layout.indexOf({2, 0, 1})};
	CHECK(hasProblem(guarded, "no puede llegar", false));

	CHECK_FALSE(isPlayable(createEmptyBlueprint({4, 1, 4})));
}

TEST_CASE("El nivel de ejemplo se lee, no tiene fallos y se termina con todos los cristales") {
	const Blueprint example = read(kExampleLevel);
	CHECK(checkBlueprint(example).empty());
	Session session(example);
	Bot bot(session);
	REQUIRE(bot.openDoors());
	for (const int crystal : example.crystals) {
		REQUIRE(bot.sneakTo(crystal));
	}
	REQUIRE(bot.sneakTo(example.layout.exit));
	CHECK(session.stars() >= (StarExit | StarCrystals));
	CHECK(session.timesCaught() == 0);
}

TEST_CASE("Cada nivel tiene un nombre de fichero que Windows admite, y un número propio") {
	CHECK(makeFileName("La cueva del Ñandú (2)") == "la-cueva-del-nandu-2");
	CHECK(makeFileName("") == "nivel");
	CHECK(makeFileName("¿¡!?") == "nivel");
	CHECK(makeFileName("con") == "nivel-con");
	CHECK(makeFileName("../../fuera") == "fuera");
	CHECK(makeFileName(std::string(300, 'x')).size() == 40);
	Blueprint sample = read(kSample);
	const std::string id = levelIdOf(sample);
	sample.name = "Otro nombre";
	CHECK(levelIdOf(sample) == id);
	sample.crystals.clear();
	CHECK(levelIdOf(sample) != id);
}

TEST_CASE("Un nivel propio se juega: la pista lleva a la llave, a la puerta y a la salida") {
	Blueprint sample = read(kSample);
	sample.guards.clear();
	Session session(sample);
	Bot bot(session);
	CHECK(session.hintPath().back() == sample.locks[0].keyCell);
	REQUIRE(bot.goTo(sample.locks[0].keyCell));
	CHECK(session.hintPath().back() == sample.layout.indexOf({1, 1, 1}));
	REQUIRE(bot.openDoors());
	REQUIRE(bot.goTo(sample.layout.exit));
	CHECK(session.isFinished());
}

TEST_CASE("La pista no se empeña en abrir una puerta que no hace falta") {
	// La puerta violeta corta el camino corto y no tiene la llave a mano; por abajo se llega dando un rodeo.
	const Blueprint sample = read(R"(mesh-maze 1
gravedad: no

planta 1
+---+---+---+
|I  A     S |
+   +---+   +
|       | a |
+   +---+   +
|           |
+---+---+---+
)");
	Session session(sample);
	CHECK(session.hintPath().back() == sample.layout.exit);
	CHECK(session.hintPath().size() == 7);
}

TEST_CASE("Con puertas liadas, la pista encuentra el orden en que hay que abrirlas") {
	// La llave violeta está justo detrás de su propia puerta, pero también se llega a ella por la naranja.
	const Blueprint sample = read(R"(mesh-maze 1
gravedad: no

planta 1
+---+---+---+---+
|I  A a   S     |
+   +---+-C-+---+
|     b B c     |
+---+---+---+---+
)");
	Session session(sample);
	const auto cell = [&](int x, int z) { return sample.layout.indexOf({x, 0, z}); };
	// Se puede terminar: b, puerta naranja, c, puerta blanca.
	CHECK(isPlayable(sample));
	Bot bot(session);
	CHECK(session.hintPath().back() == cell(1, 1));
	REQUIRE(bot.goTo(cell(1, 1)));
	CHECK(session.hintPath().back() == cell(2, 1)); // el otro lado de la naranja, donde está la blanca
	CHECK(session.targetSeconds() == 10 + 2 * 4 + 10 * 3 + 2);
}

TEST_CASE("Un vigilante de ronda pasa por sus puntos, en orden, y uno quieto no se mueve") {
	const Blueprint sample = read(kSample);
	Session session(sample);
	const Maze& maze = session.maze();
	const Guard& guard = session.guards()[0];
	std::vector<int> corners; // las puntas del pasillo, según las pisa
	const std::set<int> ends = {maze.indexOf({0, 1, 1}), maze.indexOf({0, 1, 0}), maze.indexOf({2, 1, 0})};
	for (int frame = 0; frame < 40 / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
		const int cell = maze.indexAt(guard.position());
		if (ends.contains(cell) && (corners.empty() || corners.back() != cell)) {
			corners.push_back(cell);
		}
	}
	const int home = maze.indexOf({2, 1, 0});
	const int far = maze.indexOf({0, 1, 0});
	const int passing = maze.indexOf({0, 1, 1});
	REQUIRE(corners.size() >= 5);
	CHECK(std::vector<int>(corners.begin(), corners.begin() + 5) == std::vector<int>{home, passing, far, passing, home});

	Blueprint still = sample;
	still.guards[0] = {home, Patrol::Still};
	Session quiet(still);
	for (int frame = 0; frame < 10 / kFrame; ++frame) {
		quiet.step({0.001, 0, false, false}, kFrame);
	}
	CHECK(quiet.guards()[0].position() == centerOf(maze.cellOf(home)));
}

TEST_CASE("Un laberinto de una sola planta, o alargado, se genera, se pinta y se termina") {
	for (const Cell& size : {Cell{12, 1, 12}, Cell{20, 1, 3}, Cell{2, 12, 2}, Cell{9, 3, 5}}) {
		for (const bool gravity : {false, true}) {
			CAPTURE(size[0]);
			CAPTURE(size[1]);
			CAPTURE(gravity);
			Blueprint blueprint = createEmptyBlueprint(size);
			blueprint.gravity = gravity;
			blueprint.layout = generateMaze(size, "prueba");
			REQUIRE(isPlayable(blueprint));
			for (const int steps : stepsFrom(blueprint.layout, blueprint.layout.start)) {
				REQUIRE(steps < kUnreachable);
			}
			Session session(blueprint);
			REQUIRE(Bot(session).goTo(session.maze().exit));
			CHECK(session.isFinished());
			CHECK(read(writeBlueprint(blueprint)) == blueprint);
		}
	}
	CHECK(isValidSize({2, 1, 2}));
	CHECK_FALSE(isValidSize({1, 1, 5}));
	CHECK_FALSE(isValidSize({24, 12, 24}));
}
