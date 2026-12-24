#include "core/blueprint_text.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <sstream>
#include <stdexcept>

namespace meshmaze {

namespace {

constexpr const char* kHeader = "mesh-maze 1";
constexpr const char* kLegend =
	"# I inicio, S salida, * cristal, 1 2 3 vigilantes. El norte está arriba.\n"
	"# a b c llaves y A B C sus puertas: violeta, naranja y blanca.\n"
	"# ^ se puede subir a la planta de encima; con A, B o C, por una puerta.\n"
	"# paredes: L ladrillo, P piedra, M metal, D madera, Z azulejo, . lisa.\n";
constexpr char kMaterialLetters[] = {'.', 'L', 'P', 'M', 'D', 'Z'}; // en el orden de Material, sin Mixed
static_assert(std::size(kMaterialLetters) == kMaterialCount - 1);

// Lo que mide cada celda en el dibujo, contando una de sus paredes.
constexpr int kCellWidth = 4;

// --- Escribir ---

// La puerta que tapa el paso de una celda en una dirección, como letra, o '\0'.
char doorLetter(const Blueprint& blueprint, int cell, int direction) {
	const int beyond = blueprint.layout.neighborOf(cell, direction);
	for (int color = 0; color < kMaxDoors; ++color) {
		const LockPlan& lock = blueprint.locks[color];
		const bool isHere = lock.cell == cell && lock.direction == direction;
		const bool isBehind = lock.cell == beyond && lock.direction == oppositeOf(direction);
		if (lock.hasDoor() && (isHere || isBehind)) {
			return static_cast<char>('A' + color);
		}
	}
	return '\0';
}

char thingLetter(const Blueprint& blueprint, int cell) {
	if (cell == blueprint.layout.start) {
		return 'I';
	}
	if (cell == blueprint.layout.exit) {
		return 'S';
	}
	for (int color = 0; color < kMaxDoors; ++color) {
		if (blueprint.locks[color].keyCell == cell) {
			return static_cast<char>('a' + color);
		}
	}
	const std::vector<int>& crystals = blueprint.crystals;
	return std::find(crystals.begin(), crystals.end(), cell) != crystals.end() ? '*' : ' ';
}

char guardLetter(const Blueprint& blueprint, int cell) {
	for (std::size_t i = 0; i < blueprint.guards.size(); ++i) {
		if (blueprint.guards[i].cell == cell) {
			return static_cast<char>('1' + i);
		}
	}
	return ' ';
}

void writeFloor(std::ostream& text, const Blueprint& blueprint, int floor) {
	const Maze& maze = blueprint.layout;
	const int width = maze.size[0];
	const int depth = maze.size[2];
	std::string border = "+";
	for (int x = 0; x < width; ++x) {
		border += "---+";
	}
	text << border << '\n';
	for (int z = 0; z < depth; ++z) {
		std::string cells = "|";
		std::string walls = "+"; // las de debajo de la fila
		for (int x = 0; x < width; ++x) {
			const int cell = maze.indexOf({x, floor, z});
			const char hatch = doorLetter(blueprint, cell, Up);
			cells += thingLetter(blueprint, cell);
			cells += guardLetter(blueprint, cell);
			cells += hatch ? hatch : maze.hasLink(cell, Up) ? '^' : ' ';
			const char right = doorLetter(blueprint, cell, East);
			cells += right ? right : maze.hasLink(cell, East) ? ' ' : '|';
			const char below = doorLetter(blueprint, cell, South);
			walls += below ? std::string("-") + below + "-" : maze.hasLink(cell, South) ? "   " : "---";
			walls += '+';
		}
		text << cells << '\n' << walls << '\n';
	}
}

// Una celda, como la lee una persona: columna, planta y fila, contando desde 1.
std::string nameCell(const Maze& maze, int index) {
	const Cell cell = maze.cellOf(index);
	return std::to_string(cell[0] + 1) + "," + std::to_string(cell[1] + 1) + "," + std::to_string(cell[2] + 1);
}

// --- Leer ---

// Dentro de este fichero, un texto mal escrito es una excepción; readBlueprint la convierte en mensaje.
[[noreturn]] void fail(int line, const std::string& message) {
	throw std::runtime_error("Línea " + std::to_string(line) + ": " + message);
}

struct Line {
	int number = 0;
	std::string text;
};

// Las líneas de un dibujo: las que siguen al título, hasta una en blanco.
struct Block {
	int number = 0; // línea del título
	std::vector<Line> lines;
};

std::string trim(const std::string& text) {
	const std::size_t first = text.find_first_not_of(" \t\r");
	return first == std::string::npos ? "" : text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

// La letra de una línea en esa columna. Hay editores que quitan los espacios del final: cuentan igual.
char letterAt(const std::string& text, int column) {
	return column < static_cast<int>(text.size()) ? text[column] : ' ';
}

int readNumber(const std::string& text, int line) {
	const bool isNumber = !text.empty() && text.size() < 4 && std::all_of(text.begin(), text.end(), [](char letter) {
		return letter >= '0' && letter <= '9';
	});
	if (!isNumber) {
		fail(line, "se esperaba un número y pone «" + text + "»");
	}
	return std::stoi(text);
}

struct Reader {
	Blueprint blueprint;
	std::map<int, Block> floors;	// por número de planta
	std::map<int, Block> materials; // lo mismo, las letras de las paredes
	std::map<int, Line> patrols;	// la ronda de cada vigilante, sin interpretar aún
	std::map<int, int> guardCells;	// en qué celda está dibujado cada uno
	int starts = 0;
	int exits = 0;

	void readLines(const std::string& text);
	void readValue(const std::string& name, const std::string& value, int line);
	void readSize();
	void readFloor(int floor, const Block& block);
	void readMaterials(int floor, const Block& block);
	void readGuards();
	void putDoor(char letter, int cell, int direction, int line);
	void putThing(char letter, int cell, int line);
	void putHatch(char letter, int cell, int line);
};

void Reader::readLines(const std::string& text) {
	std::istringstream lines(text);
	std::string raw;
	int number = 0;
	bool hasHeader = false;
	Block* block = nullptr; // el dibujo que se está leyendo
	while (std::getline(lines, raw)) {
		++number;
		if (number == 1 && raw.rfind("\xEF\xBB\xBF", 0) == 0) {
			raw.erase(0, 3); // marca que añaden algunos editores al principio
		}
		const std::string line = trim(raw);
		if (line.empty()) {
			block = nullptr;
			continue;
		}
		if (line[0] == '#') {
			continue;
		}
		if (!hasHeader) {
			if (line != kHeader) {
				fail(number, std::string("el fichero tiene que empezar por «") + kHeader + "»");
			}
			hasHeader = true;
			continue;
		}
		if (block) {
			block->lines.push_back({number, line});
			continue;
		}
		if (const std::size_t colon = line.find(':'); colon != std::string::npos) {
			readValue(trim(line.substr(0, colon)), trim(line.substr(colon + 1)), number);
			continue;
		}
		std::istringstream words(line);
		std::string name;
		std::string floor;
		words >> name >> floor;
		if (name != "planta" && name != "paredes") {
			fail(number, "no se entiende «" + line + "»");
		}
		std::map<int, Block>& blocks = name == "planta" ? floors : materials;
		block = &blocks[readNumber(floor, number)];
		if (block->number != 0) {
			fail(number, "«" + line + "» está repetida");
		}
		block->number = number;
	}
	if (!hasHeader) {
		fail(1, "el fichero está vacío");
	}
}

void Reader::readValue(const std::string& name, const std::string& value, int line) {
	if (name == "nombre") {
		blueprint.name = value;
	} else if (name == "consejo") {
		blueprint.tip = value;
	} else if (name == "semilla") {
		blueprint.seed = value;
	} else if (name == "gravedad") {
		const char answer = value.empty() ? ' ' : value[0];
		if (answer != 's' && answer != 'S' && answer != 'n' && answer != 'N') {
			fail(line, "la gravedad es «sí» o «no»");
		}
		blueprint.gravity = answer == 's' || answer == 'S';
	} else if (name.rfind("vigilante ", 0) == 0) {
		patrols[readNumber(trim(name.substr(10)), line)] = {line, value};
	} else {
		fail(line, "no se entiende «" + name + "»");
	}
}

// Las medidas no se escriben: son las del dibujo.
void Reader::readSize() {
	if (floors.empty()) {
		fail(1, "falta el dibujo («planta 1»)");
	}
	const Block& first = floors.begin()->second;
	const int height = static_cast<int>(floors.size());
	if (floors.begin()->first != 1 || floors.rbegin()->first != height) {
		fail(first.number, "las plantas se numeran seguidas, desde la 1");
	}
	const int columns = first.lines.empty() ? 0 : static_cast<int>(first.lines[0].text.size());
	const int rows = static_cast<int>(first.lines.size());
	if (columns % kCellWidth != 1 || rows % 2 != 1) {
		fail(first.number, "el dibujo no está completo: cada celda son «+---» de ancho y dos líneas de alto");
	}
	const Cell size = {columns / kCellWidth, height, rows / 2};
	if (!isValidSize(size)) {
		fail(first.number, "medidas no admitidas: de " + std::to_string(kMinSide) + " a " + std::to_string(kMaxSide) +
							   " de ancho y de fondo, hasta " + std::to_string(kMaxFloors) + " plantas y " +
							   std::to_string(kMaxCells) + " celdas en total");
	}
	for (const auto& [number, block] : floors) {
		if (static_cast<int>(block.lines.size()) != rows) {
			fail(block.number, "todas las plantas tienen que medir lo mismo");
		}
		for (const Line& line : block.lines) {
			if (static_cast<int>(line.text.size()) > columns) {
				fail(line.number, "esta línea es más larga que la primera del dibujo");
			}
		}
	}
	Blueprint empty = createEmptyBlueprint(size);
	blueprint.layout = empty.layout;
	blueprint.materials = empty.materials;
}

void Reader::putDoor(char letter, int cell, int direction, int line) {
	LockPlan& lock = blueprint.locks[letter - 'A'];
	if (lock.hasDoor()) {
		fail(line, std::string("la puerta ") + letter + " está dos veces");
	}
	lock.cell = cell;
	lock.direction = direction;
	setLink(blueprint.layout, cell, direction, true);
}

void Reader::putThing(char letter, int cell, int line) {
	if (letter >= '1' && letter < '1' + kMaxGuards) {
		if (!guardCells.emplace(letter - '0', cell).second) {
			fail(line, std::string("el vigilante ") + letter + " está dos veces");
		}
	} else if (letter == 'I') {
		blueprint.layout.start = cell;
		++starts;
	} else if (letter == 'S') {
		blueprint.layout.exit = cell;
		++exits;
	} else if (letter == '*') {
		blueprint.crystals.push_back(cell);
	} else if (letter >= 'a' && letter < 'a' + kMaxDoors) {
		LockPlan& lock = blueprint.locks[letter - 'a'];
		if (lock.hasKey()) {
			fail(line, std::string("la llave ") + letter + " está dos veces");
		}
		lock.keyCell = cell;
	} else {
		fail(line, std::string("no se sabe qué es «") + letter + "»");
	}
}

void Reader::putHatch(char letter, int cell, int line) {
	if (blueprint.layout.neighborOf(cell, Up) < 0) {
		fail(line, "no hay planta encima a la que subir");
	}
	if (letter == '^') {
		setLink(blueprint.layout, cell, Up, true);
	} else {
		putDoor(letter, cell, Up, line);
	}
}

void Reader::readFloor(int floor, const Block& block) {
	const auto isDoor = [](char letter) { return letter >= 'A' && letter < 'A' + kMaxDoors; };
	Maze& maze = blueprint.layout;
	for (int z = 0; z < maze.size[2]; ++z) {
		const Line& cells = block.lines[2 * z + 1];
		const Line& walls = block.lines[2 * z + 2]; // las de debajo de la fila
		for (int x = 0; x < maze.size[0]; ++x) {
			const int cell = maze.indexOf({x, floor, z});
			const int column = x * kCellWidth + 1;
			int things = 0; // una celda admite una sola cosa, además del vigilante y la subida
			for (int place = 0; place < kCellWidth - 1; ++place) {
				const char letter = letterAt(cells.text, column + place);
				if (letter == '^' || isDoor(letter)) {
					putHatch(letter, cell, cells.number);
				} else if (letter != ' ') {
					putThing(letter, cell, cells.number);
					things += letter < '1' || letter > '9';
				}
			}
			if (things > 1) {
				fail(cells.number, "hay dos cosas en la misma celda");
			}

			// Las paredes de fuera no se miran: siempre están.
			if (x + 1 < maze.size[0]) {
				const char right = letterAt(cells.text, column + 3);
				if (isDoor(right)) {
					putDoor(right, cell, East, cells.number);
				} else if (right == ' ') {
					setLink(maze, cell, East, true);
				}
			}
			if (z + 1 < maze.size[2]) {
				const char below = letterAt(walls.text, column + 1);
				if (isDoor(below)) {
					putDoor(below, cell, South, walls.number);
				} else if (below == ' ') {
					setLink(maze, cell, South, true);
				}
			}
		}
	}
}

void Reader::readMaterials(int floor, const Block& block) {
	const Maze& maze = blueprint.layout;
	if (floor < 0 || floor >= maze.size[1]) {
		fail(block.number, "no hay ninguna planta con ese número");
	}
	if (static_cast<int>(block.lines.size()) != maze.size[2]) {
		fail(block.number, "hace falta una línea de letras por cada fila de celdas");
	}
	for (int z = 0; z < maze.size[2]; ++z) {
		const auto& [number, letters] = block.lines[z];
		if (static_cast<int>(letters.size()) != maze.size[0]) {
			fail(number, "hace falta una letra por celda");
		}
		for (int x = 0; x < maze.size[0]; ++x) {
			const auto found = std::find(std::begin(kMaterialLetters), std::end(kMaterialLetters), letters[x]);
			if (found == std::end(kMaterialLetters)) {
				fail(number, std::string("no hay paredes «") + letters[x] + "»");
			}
			const auto material = static_cast<Material>(found - std::begin(kMaterialLetters));
			blueprint.materials[maze.indexOf({x, floor, z})] = material;
		}
	}
}

void Reader::readGuards() {
	const Maze& maze = blueprint.layout;
	for (const auto& [number, cell] : guardCells) {
		GuardPlan guard{cell};
		const auto found = patrols.find(number);
		if (found != patrols.end()) {
			const auto& [line, patrol] = found->second;
			std::istringstream words(patrol);
			std::string kind;
			words >> kind;
			if (kind == "quieto") {
				guard.patrol = Patrol::Still;
			} else if (kind == "ronda") {
				guard.patrol = Patrol::Route;
				for (std::string point; words >> point;) {
					std::replace(point.begin(), point.end(), ',', ' ');
					std::istringstream numbers(point);
					Cell place = {0, 0, 0};
					for (int axis = 0; axis < 3; ++axis) {
						std::string value;
						numbers >> value;
						place[axis] = readNumber(value, line) - 1;
						if (place[axis] < 0 || place[axis] >= maze.size[axis]) {
							fail(line, "un punto de la ronda se sale del laberinto");
						}
					}
					guard.route.push_back(maze.indexOf(place));
				}
			} else if (kind != "al") {
				fail(line, "un vigilante va «al azar», «quieto» o de «ronda»");
			}
			patrols.erase(found);
		}
		blueprint.guards.push_back(guard);
	}
	if (!patrols.empty()) {
		fail(patrols.begin()->second.number, "ese vigilante no está en el dibujo");
	}
}

} // namespace

const char* const kExampleLevel = R"(mesh-maze 1
# Este fichero es un nivel: se puede cambiar con el editor del juego o aquí mismo, a mano.
# I inicio, S salida, * cristal, 1 2 3 vigilantes. El norte está arriba.
# a b c llaves y A B C sus puertas: violeta, naranja y blanca.
# ^ se puede subir a la planta de encima; con A, B o C, por una puerta.
# paredes: L ladrillo, P piedra, M metal, D madera, Z azulejo, . lisa.
nombre: Ejemplo
consejo: Coge la llave antes de subir
semilla: ejemplo
gravedad: sí
vigilante 1: ronda 4,2,1 6,2,4 1,2,3

planta 1
+---+---+---+---+---+---+
|I                   *  |
+---+---+   +   +---+---+
|       |   |           |
+   +---+   +---+---+   +
|   |           |    a  |
+   +   +---+   +---+---+
|        *  |  ^        |
+---+---+---+---+---+---+

planta 2
+---+---+---+---+---+---+
|     1         |    *  |
+   +---+---+   +   +---+
|   |       |           |
+   +   +   +---+---+   +
|       |   |    S  |   |
+---+---+   +-A-+---+   +
|                       |
+---+---+---+---+---+---+

paredes 1
LLLPPP
LLLPPP
LLLPPP
LLLPPP

paredes 2
ZZZMMM
ZZZMMM
ZZZMMM
ZZZMMM
)";

std::string makeFileName(const std::string& levelName) {
	// Las letras con acento ocupan dos números en UTF-8. Todas las del español empiezan por el mismo.
	static const std::map<std::string, char> kPlain = {
		{"á", 'a'}, {"é", 'e'}, {"í", 'i'}, {"ó", 'o'}, {"ú", 'u'}, {"ü", 'u'}, {"ñ", 'n'},
		{"Á", 'a'}, {"É", 'e'}, {"Í", 'i'}, {"Ó", 'o'}, {"Ú", 'u'}, {"Ü", 'u'}, {"Ñ", 'n'},
	};
	std::string name;
	for (std::size_t i = 0; i < levelName.size(); ++i) {
		char letter = levelName[i];
		if (const auto plain = kPlain.find(levelName.substr(i, 2)); plain != kPlain.end()) {
			letter = plain->second;
			++i;
		} else if (letter >= 'A' && letter <= 'Z') {
			letter = static_cast<char>(letter - 'A' + 'a');
		}
		if ((letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9')) {
			name += letter;
		} else if (!name.empty() && name.back() != '-') {
			name += '-';
		}
	}
	name.resize(std::min<std::size_t>(name.size(), 40));
	while (!name.empty() && name.back() == '-') {
		name.pop_back();
	}
	// Windows no deja llamar «con», «aux» o «com1» a un fichero: los nombres cortos van con algo delante.
	return name.size() > 4 ? name : name.empty() ? "nivel" : "nivel-" + name;
}

std::string levelIdOf(const Blueprint& blueprint) {
	Blueprint content = blueprint;
	content.name.clear();
	content.tip.clear();
	std::uint64_t hash = 14695981039346656037u; // FNV-1a
	for (const char letter : writeBlueprint(content)) {
		hash = (hash ^ static_cast<unsigned char>(letter)) * 1099511628211u;
	}
	std::ostringstream id;
	id << "propio-" << std::hex << hash;
	return id.str();
}

std::string writeBlueprint(const Blueprint& blueprint) {
	const Maze& maze = blueprint.layout;
	std::ostringstream text;
	text << kHeader << '\n' << kLegend;
	text << "nombre: " << blueprint.name << '\n';
	if (!blueprint.tip.empty()) {
		text << "consejo: " << blueprint.tip << '\n';
	}
	if (!blueprint.seed.empty()) {
		text << "semilla: " << blueprint.seed << '\n';
	}
	text << "gravedad: " << (blueprint.gravity ? "sí" : "no") << '\n';
	for (std::size_t i = 0; i < blueprint.guards.size(); ++i) {
		const GuardPlan& guard = blueprint.guards[i];
		text << "vigilante " << i + 1 << ": ";
		text << (guard.patrol == Patrol::Random ? "al azar" : guard.patrol == Patrol::Still ? "quieto" : "ronda");
		if (guard.patrol == Patrol::Route) {
			for (const int cell : guard.route) {
				text << ' ' << nameCell(maze, cell);
			}
		}
		text << '\n';
	}
	for (int floor = 0; floor < maze.size[1]; ++floor) {
		text << "\nplanta " << floor + 1 << '\n';
		writeFloor(text, blueprint, floor);
	}
	for (int floor = 0; floor < maze.size[1]; ++floor) {
		text << "\nparedes " << floor + 1 << '\n';
		for (int z = 0; z < maze.size[2]; ++z) {
			for (int x = 0; x < maze.size[0]; ++x) {
				text << kMaterialLetters[static_cast<int>(blueprint.materials[maze.indexOf({x, floor, z})])];
			}
			text << '\n';
		}
	}
	return text.str();
}

std::optional<Blueprint> readBlueprint(const std::string& text, std::string& error) {
	try {
		Reader reader;
		reader.readLines(text);
		reader.readSize();
		for (const auto& [number, block] : reader.floors) {
			reader.readFloor(number - 1, block);
		}
		for (const auto& [number, block] : reader.materials) {
			reader.readMaterials(number - 1, block);
		}
		reader.readGuards();
		const int drawing = reader.floors.begin()->second.number;
		if (reader.starts != 1) {
			fail(drawing, "tiene que haber un inicio (I), y solo uno");
		}
		if (reader.exits != 1) {
			fail(drawing, "tiene que haber una salida (S), y solo una");
		}
		return reader.blueprint;
	} catch (const std::runtime_error& problem) {
		error = problem.what();
		return std::nullopt;
	}
}

} // namespace meshmaze
