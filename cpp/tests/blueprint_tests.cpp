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
name: Two floors
gravity: yes
guard 1: route 1,2,1 3,2,1

floor 1
+---+---+---+
|S   a ^|  *|
+---+---+   +
|           |
+---+---+---+

floor 2
+---+---+---+
|   |     1 |
+   +-A-+---+
|          E|
+---+---+---+

walls 1
BBS
BSS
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
	CHECK(sample.name == "Two floors");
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
		CHECK(after.lights == before.lights);
		CHECK(after.doors.size() == before.doors.size());
		CHECK(Session(after).walls().links == Session(before).walls().links); // tampoco cambian de sitio las que no llevan llave
		CHECK(after.flashlight == before.flashlight);
		CHECK(after.props == before.props);
		CHECK(std::set<int>(after.crystals.begin(), after.crystals.end()) == std::set<int>(before.crystals.begin(), before.crystals.end()));
		CHECK(writeBlueprint(after) == writeBlueprint(before));
		CHECK(Session(after).maze().links == Session(before).maze().links); // las puertas, en el mismo sitio
		CHECK(isPlayable(after));
	}
}

TEST_CASE("Luces, linterna y objetos se leen como están escritos, y si no se usan no salen en el fichero") {
	const std::string plain = writeBlueprint(read(kSample));
	for (const char* word : {"lights", "flashlight", "objects", "characters", "without a key", "lamp", "mirror"}) {
		CHECK(plain.find(word) == std::string::npos); // así los ficheros de siempre siguen iguales, y conservan su récord
	}
	const std::string extra = "\nlights 2\nx-.\n...\n\nobjects\npicture 1,1,1 north 9\nshelf 3,2,2 east\n";
	const Blueprint plan = read(replaced(kSample, "|           |", "|F          |") + extra);
	const Maze& maze = plan.layout;
	CHECK(plan.flashlight == maze.indexOf({0, 0, 1}));
	CHECK(plan.lights[maze.indexOf({0, 1, 0})] == Light::Dark);
	CHECK(plan.lights[maze.indexOf({1, 1, 0})] == Light::Dim);
	CHECK(plan.lights[maze.indexOf({0, 0, 0})] == Light::Lit); // de la planta 1 no dice nada
	CHECK(writeBlueprint(plan).find("flickering") == std::string::npos);
	const Blueprint failing = read(std::string(kSample) + "\nlights 1\n.~.\n...\n");
	CHECK(failing.lights[1] == Light::Flickering);
	CHECK(read(writeBlueprint(failing)) == failing);
	REQUIRE(plan.props);
	CHECK(*plan.props == std::vector<Prop>{{PropKind::Picture, 0, North, 8}, {PropKind::Shelf, maze.indexOf({2, 1, 1}), East, 0}});
	CHECK(read(writeBlueprint(plan)) == plan);
	CHECK(writeBlueprint(plan).find("mirror") == std::string::npos); // ni estos, si no hay
	const Blueprint shiny = read(std::string(kSample) + "\nobjects\nmirror 1,1,1 north 5\npuddle 1,1,1 down 2\n");
	CHECK(*shiny.props == std::vector<Prop>{{PropKind::Mirror, 0, North, 4}, {PropKind::Puddle, 0, Down, 1}});
	CHECK(read(writeBlueprint(shiny)) == shiny);
	// Sin ninguno, que es distinto de repartirlos solos.
	const Blueprint bare = read(std::string(kSample) + "\nobjects\n");
	REQUIRE(bare.props);
	CHECK(bare.props->empty());
	CHECK(propsOf(bare).empty());
	CHECK(read(writeBlueprint(bare)) == bare);

	const std::string sample = std::string(kSample) + "\nobjects\n"; // la primera línea libre es la 25
	CHECK(errorOf(sample + "piano 1,1,1 north").find("'piano'") != std::string::npos);
	CHECK(errorOf(sample + "vase 1,1,1 left").find("'north'") != std::string::npos);
	CHECK(errorOf(sample + "vase 1,1,1 up").find("doesn't fit") != std::string::npos);
	CHECK(errorOf(sample + "vase 1,9,1 north").find("outside") != std::string::npos);
	CHECK(errorOf(sample + "vase 1,1,1 east").find("doesn't fit") != std::string::npos);
	CHECK(errorOf(sample + "vase 1,1,1 north 7").find("only 6") != std::string::npos);
	CHECK(errorOf(sample + "vase 1,1,1 north 2 blue").find("'blue'") != std::string::npos);
	CHECK(errorOf(sample + "vase 1,1,1 north\nplant 1,1,1 north").find("already") != std::string::npos);
	CHECK(errorOf(std::string(kSample) + "\nlights 1\n..?\n...\n").find("'?'") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "|           |", "|F   F      |")).find("twice") != std::string::npos);
}

TEST_CASE("Las palancas van en una línea aparte, que solo está si las hay") {
	Blueprint sample = read(kSample);
	CHECK(writeBlueprint(sample).find("levers") == std::string::npos);
	sample.locks[0].isLever = true;
	const std::string text = writeBlueprint(sample);
	CHECK(text.find("\nlevers: a\n") != std::string::npos);
	CHECK(read(text) == sample);
	CHECK(errorOf(replaced(text, "\nlevers: a", "\nlevers: z")).find("'z' is not understood") != std::string::npos);
	CHECK(errorOf(replaced(text, "\nlevers: a", "\nlevers: a c")).find("'c' is not in the drawing") != std::string::npos);
	sample.locks[0].cell = -1;
	CHECK(hasProblem(sample, "lever opens no door", false));
}

TEST_CASE("Los personajes se leen como están escritos, y los que no caben se explican") {
	const std::string sample = std::string(kSample) + "\ncharacters\n";
	const Blueprint plan = read(sample + "critter 2,1,2\nexplorer 1,2,2\n");
	const Maze& maze = plan.layout;
	REQUIRE(plan.characters);
	CHECK(*plan.characters == std::vector<CharacterPlan>{{CharacterKind::Critter, maze.indexOf({1, 0, 1})}, {CharacterKind::Explorer, maze.indexOf({0, 1, 1})}});
	CHECK(charactersOf(plan) == *plan.characters);
	CHECK(read(writeBlueprint(plan)) == plan);
	// Sin ninguno, que es distinto de repartirlos solos.
	const Blueprint bare = read(sample);
	REQUIRE(bare.characters);
	CHECK(charactersOf(bare).empty());
	CHECK(read(writeBlueprint(bare)) == bare);

	CHECK(errorOf(sample + "dog 2,1,2").find("'dog'") != std::string::npos);
	CHECK(errorOf(sample + "critter 2,1,2 black").find("'black'") != std::string::npos);
	CHECK(errorOf(sample + "critter 2,3,2").find("outside") != std::string::npos);
	CHECK(errorOf(sample + "critter 1,1,1").find("already something") != std::string::npos); // el inicio
	CHECK(errorOf(sample + "critter 2,2,1").find("no floor") != std::string::npos); // la trampilla de bajar
	CHECK(errorOf(sample + "critter 2,1,2\nrobot 2,1,2").find("already a character") != std::string::npos);
	CHECK(errorOf(sample + "\ncharacters\n").find("not understood") != std::string::npos);
}

TEST_CASE("Los vigilantes van en sitios distintos, aunque el laberinto sea pequeño") {
	for (int size = 3; size <= 5; ++size) {
		for (int seed = 0; seed < 60; ++seed) {
			const Blueprint blueprint = createBlueprint({"x", "", "", size, "p" + std::to_string(seed), false, false, Material::Brick, 2, kMaxGuards});
			std::set<int> cells;
			for (const GuardPlan& guard : blueprint.guards) {
				CHECK(cells.insert(guard.cell).second);
			}
			CHECK(!cells.empty());
			CHECK(read(writeBlueprint(blueprint)).guards == blueprint.guards);
		}
	}
}

TEST_CASE("Los niveles hechos a mano están bien, y conservan su idea") {
	int count = 0;
	for (const Level& level : campaignLevels()) {
		if (!level.drawing) {
			continue;
		}
		CAPTURE(level.id);
		++count;
		read(level.drawing); // si no se entiende, dice la línea
		const Blueprint blueprint = createBlueprint(level);
		CHECK(blueprint.name == level.name);
		CHECK(!blueprint.crystals.empty());
		const std::vector<Problem> problems = checkBlueprint(blueprint);
		if (level.id == "h05") { // los centinelas: el primero tapa el paso a propósito
			REQUIRE(problems.size() == 1);
			CHECK_FALSE(problems[0].isSerious);
			CHECK(problems[0].cell == blueprint.guards[0].cell);
			CHECK(blueprint.guards[1].cell == blueprint.locks[0].keyCell);
		} else {
			CHECK(problems.empty());
		}
		if (level.id == "h07") { // el espejo: las dos plantas, iguales
			const Maze& maze = blueprint.layout;
			for (int cell = 0; cell < maze.cellCount(); ++cell) {
				const Cell place = maze.cellOf(cell);
				const int other = maze.indexOf({place[0], 1 - place[1], place[2]});
				for (const int direction : {East, West, South, North}) {
					CHECK(maze.hasLink(cell, direction) == maze.hasLink(other, direction));
				}
			}
			CHECK(maze.neighborOf(maze.start, Up) == maze.exit);
		}
		if (level.id == "h11") { // la telaraña: igual del derecho que del revés, y con dos caminos para esquivar a la araña
			const Maze& maze = blueprint.layout;
			REQUIRE(blueprint.guards.size() == 1);
			CHECK(blueprint.guards[0].kind == GuardKind::Spider);
			CHECK(maze.cellOf(blueprint.guards[0].cell) == Cell{4, 0, 4});
			for (int cell = 0; cell < maze.cellCount(); ++cell) {
				const Cell place = maze.cellOf(cell);
				CHECK(maze.hasLink(cell, East) == maze.hasLink(maze.indexOf({place[2], 0, place[0]}), South));
			}
			Maze without = maze;
			for (const int direction : {East, West, South, North}) {
				setLink(without, maze.indexOf({4, 0, 4}), direction, false);
			}
			CHECK(findPath(without, maze.start, maze.exit).size() == findPath(maze, maze.start, maze.exit).size());
		}
	}
	CHECK(count == 80);
}

TEST_CASE("Da igual cómo guarde el editor de texto: marcas, finales de línea o espacios que faltan") {
	std::string windows = "\xEF\xBB\xBF";
	for (const char letter : std::string(kSample)) {
		windows += letter == '\n' ? "\r\n" : std::string(1, letter);
	}
	CHECK(read(windows) == read(kSample));
	CHECK(read(replaced(kSample, "|           |", "|")) == read(kSample));
	CHECK(read(replaced(kSample, "name", "# un comentario\nname")) == read(kSample));
	CHECK(read(replaced(kSample, "a ^|", "^ a|")) == read(kSample)); // en la celda, el orden da igual
}

TEST_CASE("Un fichero mal escrito dice qué pasa y en qué línea") {
	CHECK(errorOf("") == "Line 1: the file is empty");
	CHECK(errorOf("hola").find("mesh-maze 1") != std::string::npos);
	CHECK(errorOf("mesh-maze 1\n").find("floor 1") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "gravity: yes", "gravity: maybe")).rfind("Line 3:", 0) == 0);
	CHECK(errorOf(replaced(kSample, "gravity", "gravityy")).find("gravityy") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "|S ", "|  ")).find("one start") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "E|", "*|")).find("one exit") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "  *|", " **|")).rfind("Line 8:", 0) == 0);
	CHECK(errorOf(replaced(kSample, "|   |", "|  ^|")).find("above") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "|   |", "| 1 |")).find("twice") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "|   |", "|a  |")).find("twice") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "+   +-A-+---+", "+   +-A-+-A-+")).find("twice") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "E|", " E")).find("in place of a wall") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "  *|", "   *")).find("in place of a wall") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "a ^|", "a^^|")).find("two ways up") != std::string::npos);
	// Una puerta que se ha escrito una columna más allá, o en la pared de fuera, no se pierde en silencio.
	CHECK(errorOf(replaced(kSample, "+   +-A-+", "+   +--A+")).find("'A' is out of place") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "+   +-A-+", "+   A---+")).find("'A' is out of place") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "floor 1\n+---+---+", "floor 1\n+---+-D-+")).find("lead outside") != std::string::npos);
	CHECK(errorOf(replaced(replaced(kSample, "|     1 |", "|    21 |"), "floor 1", "guard 2: still\n\nfloor 1")).find("two guards") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "3,2,1", "4,2,1")).find("outside") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "3,2,1", "3,2")).find("number") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "floor 2", "floor 3")).find("in order") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "BBS\n", "BBS\nBBS\n")).find("row") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "BBS", "BXS")).find("'X'") != std::string::npos);
	CHECK(errorOf(replaced(kSample, "guard 1", "guard 2")).find("not in the drawing") != std::string::npos);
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
	CHECK(hasProblem(sample, "crystal", false));
	CHECK(isPlayable(sample));

	CHECK(hasProblem(read(replaced(kSample, "^", " ")), "no way", true));
	CHECK(hasProblem(read(replaced(kSample, "a ^", "  ^")), "has no key", true));
	CHECK(hasProblem(read(replaced(kSample, "-A-", "   ")), "opens no door", false));
	// La llave, detrás de su propia puerta.
	Blueprint trapped = sample;
	trapped.locks[0].keyCell = sample.layout.indexOf({1, 1, 1});
	CHECK(hasProblem(trapped, "The violet ● key can't be reached", true));
	CHECK_FALSE(isPlayable(trapped));
	// Dos puertas, cada una con la llave de la otra detrás.
	Blueprint crossed = trapped;
	crossed.locks[1] = {sample.layout.start, East, sample.layout.indexOf({2, 1, 1})};
	CHECK_FALSE(isPlayable(crossed));
	CHECK(Session(crossed).hintPath().empty()); // y la pista no se queda dando vueltas

	Blueprint guarded = sample;
	guarded.guards = {{sample.layout.start}};
	CHECK(hasProblem(guarded, "at the start", true));
	guarded.guards = {{sample.layout.indexOf({1, 1, 1}), Patrol::Still}};
	CHECK(hasProblem(guarded, "only way", false));
	guarded.guards = {{sample.layout.indexOf({2, 1, 0}), Patrol::Route}};
	CHECK(hasProblem(guarded, "no stops", false));
	guarded.guards[0].route = {sample.layout.indexOf({2, 0, 1})};
	CHECK(hasProblem(guarded, "can't reach", false));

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
	CHECK(makeFileName("") == "level");
	CHECK(makeFileName("¿¡!?") == "level");
	CHECK(makeFileName("con") == "level-con");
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
gravity: no

floor 1
+---+---+---+
|S  A     E |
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
gravity: no

floor 1
+---+---+---+---+
|S  A a   E     |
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
