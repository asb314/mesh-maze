#pragma once

#include "core/vec3.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

// Las seis direcciones van por parejas opuestas: +x, -x, +y, -y, +z, -z.
// Gracias a ese orden, la contraria de d es d ^ 1 y su eje es d / 2.
enum Direction { East, West, Up, Down, South, North };
inline constexpr int kDirectionCount = 6;

inline int axisOf(int direction) {
	return direction / 2;
}
inline int signOf(int direction) {
	return direction % 2 == 0 ? 1 : -1;
}
inline int oppositeOf(int direction) {
	return direction ^ 1;
}

inline constexpr int kSideWays[] = {East, West, South, North}; // las que no suben ni bajan

// Lo que se aparta de su sitio una esquina de la cuadrícula, en pasos de kBendStep (bent_wall.h).
struct Bend {
	std::int8_t x = 0;
	std::int8_t z = 0;

	bool operator==(const Bend&) const = default;
};
inline constexpr double kBendStep = 0.025;
// Como mucho, 0,3 celdas hacia cada lado: así nunca llega a la cruz por la que se anda, del medio de una celda al de sus pasos.
inline constexpr int kMostBend = 12;

// Por dónde va una pared, vista desde arriba: de la esquina de menor coordenada a la otra. A la altura del suelo de su planta.
struct WallLine {
	Vec3 from;
	Vec3 to;

	double span() const { return length(to - from); }
	Vec3 way() const { return (to - from) * (1 / span()); }
	Vec3 nearestTo(const Vec3& point) const; // el punto de ella que está más cerca, a su misma altura
	double distanceTo(const Vec3& point) const; // sin contar la altura
};

// Un laberinto. No tiene por qué ser un cubo: con una sola planta es uno en 2D.
struct Maze {
	// Si conviene entrar ahora en una celda con una prensa (crusher.h).
	enum class Peril : std::uint8_t {
		None,
		Soon, // no da tiempo a cruzarla despacio
		Now,  // está abajo: no se cabe
	};

	Cell size = {0, 0, 0}; // celdas a lo ancho (x), plantas (y) y celdas al fondo (z)
	// Un número por celda. Si su bit d está encendido, hay paso en la dirección d.
	std::vector<std::uint8_t> links;
	// Lo mismo con las ventanas: por ahí se ve y se dispara, pero no se pasa. Casi siempre está vacío: solo hacen falta
	// al jugar y al dibujar (ver openWindows, en window.h). Una que da a otra celda está en las dos; una que da afuera,
	// solo en la suya.
	std::vector<std::uint8_t> windows;
	// Y con los lados que dan al aire libre, sin nada que tape la vista. Casi siempre está vacío (ver listAirs, en outdoors.h).
	std::vector<std::uint8_t> airs;
	// Y con los lados que son un muro bajo (low_wall.h). Vacío, si no hay ninguno.
	std::vector<std::uint8_t> lowWalls;
	// Y con los teletransportes: a qué celda lleva cada una, o -1. Casi siempre está vacío: solo lo llevan los laberintos con
	// los que se buscan caminos para el jugador (ver openTeleports, en teleport.h).
	std::vector<int> jumps;
	// En qué celdas la subida es un ascensor, y no una escalera (ver markLifts, en lift.h). Vacío, si no hay ninguno.
	std::vector<bool> lifts;
	// Qué celdas son un pasadizo bajo: su techo queda a kLowHeight del suelo (ver markLows, en low_passage.h). Vacío, si no hay ninguna.
	std::vector<bool> lows;
	// En qué celdas la subida es el hueco de un montacargas: sin escalera y del tamaño de la celda, no de una trampilla (ver markShafts,
	// en hoist.h). Vacío, si no hay ninguno.
	std::vector<bool> shafts;
	// Qué celdas son la parte alta de una sala de varias plantas (hall.h): una galería, si hay algún paso, y si no, solo aire. Vacío, si no hay ninguna.
	std::vector<bool> halls;
	// Hacia dónde sube la escalera de peldaños de cada una, o -1 (stair.h). La celda de encima es su hueco: no tiene suelo. Vacío, si no hay ninguna.
	std::vector<int> stairs;
	// Cuáles de ellas son lisas: una rampa. Vacío, si no hay ninguna.
	std::vector<bool> ramps;
	// Lo que se eleva el suelo de cada una, en escalones de kRaiseStep (raised_floor.h). Vacío, si todos están abajo.
	std::vector<std::uint8_t> raises;
	// Y lo que baja el techo, en los mismos escalones (cell_height.h). Vacío, si todos están arriba.
	std::vector<std::uint8_t> drops;
	// Lo que se aparta de su sitio cada esquina de la cuadrícula, la misma en todas las plantas: con ellas las paredes van en cualquier ángulo
	// (bent_wall.h). Son size[0] + 1 por fila. Vacío, si todas están en el suyo, que es lo normal.
	std::vector<Bend> bends;
	// Las plataformas de los montacargas, que se mueven. Para quien anda son un suelo más, y tapan la vista y los disparos.
	struct Platform {
		int cell = 0;	   // una de las de su hueco
		double height = 0; // desde el suelo del laberinto

		bool operator==(const Platform&) const = default;
	};
	std::vector<Platform> platforms;
	// Y el peligro que hay en cada una. Vacío, si no hay prensas. Quien va solo por el laberinto se para delante (ver Traveler).
	std::vector<Peril> perils;
	// Hacia dónde lleva la corriente en cada una, o -1 (water.h). Vacío, si no hay ninguna. Un camino da un rodeo por no ir en contra.
	std::vector<int> currents;
	int start = 0;
	int exit = 0;

	int cellCount() const { return static_cast<int>(links.size()); }
	int indexOf(const Cell& cell) const { return cell[0] + size[0] * (cell[1] + size[1] * cell[2]); }
	// La celda de ese punto, o la más cercana si está fuera. Cuenta con las paredes torcidas.
	int indexAt(const Vec3& position) const;
	// Lo mismo, pero fuera del laberinto da una que no existe.
	Cell placeOf(const Vec3& point) const;
	Cell cellOf(int index) const { return {index % size[0], index / size[0] % size[1], index / (size[0] * size[1])}; }
	int longestSide() const { return std::max({size[0], size[1], size[2]}); }

	bool hasLink(int index, int direction) const { return (links[index] >> direction & 1) != 0; }
	// Celda vecina en esa dirección, o -1 si se sale del laberinto.
	int neighborOf(int index, int direction) const;
	bool hasWindow(int index, int direction) const { return !windows.empty() && (windows[index] >> direction & 1) != 0; }
	bool hasAir(int index, int direction) const { return !airs.empty() && (airs[index] >> direction & 1) != 0; }
	bool hasLowWall(int index, int direction) const { return !lowWalls.empty() && (lowWalls[index] >> direction & 1) != 0; }
	// ¿Se ve y se dispara por ese punto de ese lado, aunque no se pase? Por una ventana, o al aire libre, por encima de la valla.
	bool isOpenAt(int index, int direction, const Vec3& point) const;
	// La celda que se ve por la ventana de ese lado o al aire libre, o -1 si no se ve ninguna o da afuera.
	int beyondWindow(int index, int direction) const;
	// A dónde lleva el teletransporte de esa celda, o -1.
	int jumpFrom(int index) const { return jumps.empty() ? -1 : jumps[index]; }
	Peril perilOf(int index) const { return perils.empty() ? Peril::None : perils[index]; }
	int currentAt(int index) const { return currents.empty() ? -1 : currents[index]; }
	// Lo que cuesta un paso: uno y, por cada una de sus dos celdas que tenga la corriente en contra, otro más.
	int effortOf(int index, int direction) const;
	bool hasLift(int index) const { return !lifts.empty() && lifts[index]; }
	bool isLow(int index) const { return !lows.empty() && lows[index]; }
	bool hasShaft(int index) const { return !shafts.empty() && shafts[index]; }
	// ¿Es parte del hueco de un montacargas? También la de arriba del todo, de la que ya no se sube.
	bool isInShaft(int index) const { return hasShaft(index) || (!shafts.empty() && neighborOf(index, Down) >= 0 && hasShaft(neighborOf(index, Down))); }
	int stairAt(int index) const { return stairs.empty() ? -1 : stairs[index]; }
	bool hasStair(int index) const { return stairAt(index) >= 0; }
	bool isRamp(int index) const { return !ramps.empty() && ramps[index]; }
	bool isStairwell(int index) const { return !stairs.empty() && neighborOf(index, Down) >= 0 && hasStair(neighborOf(index, Down)); }
	Bend bendAt(int x, int z) const { return bends.empty() ? Bend{} : bends[x + (size[0] + 1) * z]; }
	Vec3 cornerAt(int x, int z) const; // dónde está esa esquina
	bool isBentWall(int index, int direction) const; // alguna de sus dos esquinas no está en su sitio
	bool isBentCell(int index) const; // o alguna de las cuatro de la celda
	// Cuántas veces `way` hay que andar desde ese punto de la celda hasta salir por ese lado. Infinitas, si no va hacia él.
	double reachTo(int index, int direction, const Vec3& from, const Vec3& way) const;
	WallLine lineOf(int index, int direction) const; // la pared de ese lado, que no puede ser el suelo o el techo
	// Un punto junto a una pared: a lo largo de ella, contando desde su medio, a qué altura y cuánto se separa hacia dentro de la celda.
	Vec3 pointOnWall(int index, int direction, double along, double height, double out) const;
	// A dónde va a parar un punto de la cuadrícula recta, y al revés. Lo que está junto a una pared, sigue junto a ella.
	Vec3 bent(const Vec3& point) const;
	Vec3 unbent(const Vec3& point) const;
	// ¿Llega a esa columna de celdas algo así de ancho que está en ese punto?
	bool touches(int column, int row, const Vec3& point, double side) const;
	// Hacia dónde sube la escalera de la que es parte, o -1. También la celda de encima, que es su hueco.
	int flightAt(int index) const { return isStairwell(index) ? stairAt(neighborOf(index, Down)) : stairAt(index); }
	bool isInStair(int index) const { return flightAt(index) >= 0; }
	// ¿Sube o baja ese paso por una?
	bool isStairWay(int index, int direction) const { return axisOf(direction) == 1 && !stairs.empty() && hasLink(index, direction) && hasStair(direction == Up ? index : neighborOf(index, Down)); }
	int raiseAt(int index) const { return raises.empty() ? 0 : raises[index]; }
	// Lo mismo, en celdas.
	double raiseOf(int index) const;
	int dropAt(int index) const { return drops.empty() ? 0 : drops[index]; }
	// A qué altura está el techo, desde el suelo de la planta.
	double ceilingOf(int index) const;
	// Los escalones que quitan, entre dos celdas vecinas o en una sola, el suelo más alto y el techo más bajo. Donde no hay techo, ninguno.
	int squeezeBetween(int one, int other) const;
	// ¿Hay que agacharse para pasar de una a otra? Con la misma dos veces, para estar en ella.
	bool needsCrouch(int from, int to) const;
	bool needsCrouch(int index) const { return needsCrouch(index, index); }
	// La celda en la que está alguien con los ojos ahí. En una sala alta, de pie sobre un suelo a tres escalones, ya asoman a la planta de arriba.
	int standingAt(const Vec3& eyes) const;
	// ¿Tiene algo encima del suelo de la planta: unos peldaños, o un suelo elevado?
	bool hasRelief(int index) const { return hasStair(index) || raiseAt(index) > 0; }
	// La altura de lo que se pisa en ese punto de una celda así.
	double floorIn(int index, const Vec3& point) const;
	// La del suelo elevado más alto de los que pisa alguien así de ancho, si pisa alguno.
	std::optional<double> shelfUnder(const Vec3& point, double side) const;
	// Desde dónde sube la barandilla de ese lado: desde su suelo y, si es un muro bajo, desde el más bajo de
	// los dos; con una tarima, desde un escalón, para que por arriba también se vea.
	double railBase(int index, int direction) const;
	// Cuánto se eleva el suelo para un vigilante: de uno a otro pasa en cuesta, sin dar un salto.
	double raiseUnder(const Vec3& point) const;
	// La altura de los peldaños en ese punto de una celda de escalera. Para quien anda son una cuesta: suben una planta en una celda.
	double slopeIn(int index, const Vec3& point) const;
	// Lo mismo, si ese punto está en una.
	std::optional<double> slopeAt(const Vec3& point) const;
	// El medio de una celda, a media altura: por donde van los vigilantes. En una escalera o en un suelo elevado, a esa altura sobre lo que se pisa.
	Vec3 middleOf(int index) const;
	// ¿Abre la subida toda la celda, y no solo una trampilla?
	bool opensWide(int index) const { return hasShaft(index) || hasStair(index); }
	bool isHall(int index) const { return !halls.empty() && halls[index]; }
	// ¿Es solo aire, dentro de una sala alta? Hay que preguntárselo a un laberinto con todas las puertas abiertas: en uno con ellas cerradas, una
	// galería puede haberse quedado sin pasos.
	bool isHollow(int index) const { return isHall(index) && !isInUse(index); }
	// ¿Da ese lado de la celda al aire de una sala alta, sin pared, techo ni suelo?
	bool opensHall(int index, int direction) const;
	// Con gravedad, ¿queda ese punto, a la altura del suelo o del techo de la celda, en el hueco por el que se baja o se sube?
	bool isInOpening(int index, int direction, const Vec3& point) const;
	// ¿Hay una plataforma en esa columna de celdas entre esas dos alturas?
	const Platform* platformBetween(int index, double low, double high) const;
	// ¿Queda ese punto, que está en esa celda, por encima de su techo?
	bool isOverhead(int index, const Vec3& point) const;
	// ¿Se puede estar en la celda? A una sin ningún paso no se llega: es como si fuera de piedra.
	// También una celda sin pasos con un muro bajo al lado: no se entra, pero se ve (es donde van los muebles grandes de prop.h).
	bool isInUse(int index) const { return links[index] != 0 || index == start || (!lowWalls.empty() && lowWalls[index] != 0); }
	// ¿Une esas dos celdas el paso que sale de `index` en esa dirección? Da igual en qué orden se den.
	bool joins(int index, int direction, int one, int other) const;
	// Cuántos pasos salen de la celda. Con uno solo es un callejón sin salida.
	int linkCount(int index) const;
	// ¿Está una al lado de la otra?
	bool areNeighbors(int one, int other) const;
	// ¿Y con un paso en medio? En un camino, dos seguidas que no lo tienen son un teletransporte.
	bool areLinked(int one, int other) const;

	bool operator==(const Maze&) const = default;
};

// Con gravedad, un paso vertical no abre todo el suelo, sino una trampilla en una esquina.
// Va de kHatchFrom a kHatchTo de la celda, en x y en z; alrededor queda sitio para rodearla.
inline constexpr double kHatchFrom = 0.38;
inline constexpr double kHatchTo = 0.98;
inline constexpr double kHatchCenter = (kHatchFrom + kHatchTo) / 2;
// ¿Está ese punto, a la altura del suelo, en el hueco?
inline bool isInHatch(const Vec3& point) {
	const auto isInside = [](double value) { return value - std::floor(value) > kHatchFrom && value - std::floor(value) < kHatchTo; };
	return isInside(point[0]) && isInside(point[2]);
}

// El hueco de una ventana: de dónde a dónde va a lo largo de la pared y desde el suelo. Queda a la altura de los ojos.
inline constexpr double kWindowFrom = 0.24;
inline constexpr double kWindowTo = 0.76;
inline constexpr double kWindowLow = 0.36;
inline constexpr double kWindowHigh = 0.84;
// Lo que miden la valla del campo, el murete de las almenas y un muro bajo: por encima se ve y se dispara.
inline constexpr double kRailHeight = 0.3;
// ¿Está ese punto de una pared, que mira al eje `axis`, en el hueco?
inline bool isInWindow(const Vec3& point, int axis) {
	const double along = point[2 - axis] - std::floor(point[2 - axis]);
	const double height = point[1] - std::floor(point[1]);
	return along > kWindowFrom && along < kWindowTo && height > kWindowLow && height < kWindowHigh;
}

// Lo que se eleva un suelo, en escalones: uno se sube andando, y dos, de un salto. Un techo baja lo mismo. Entre el suelo y el techo, con dos aún se
// cabe de pie; con tres, agachado.
inline constexpr double kRaiseStep = 0.15;
inline constexpr int kTallestRaise = 3;
inline constexpr int kDeepestDrop = 3;
inline constexpr int kCrouchSqueeze = 3;

// El hueco que deja un pasadizo bajo. Agachado se cabe; de pie, no.
inline constexpr double kLowHeight = 0.45;

// Trozo de pared, suelo o techo. `axis` es el eje al que mira y `corner`, su esquina de menor
// coordenada. `from` y `to` (de 0 a 1) lo recortan: así se hace el suelo que rodea una trampilla.
struct Panel {
	int axis = 0;
	Cell corner = {0, 0, 0};
	std::array<double, 2> from = {0, 0};
	std::array<double, 2> to = {1, 1};
	bool hasWindow = false; // entonces se dibuja lo que hay alrededor del hueco: cutPanel(panel, windowIn(panel))
	double shift = 0;		// lo que se aparta de su plano: el techo de un pasadizo bajo no está entre dos plantas
	int rim = -1;			// en una celda torcida, cuál de los cuatro trozos de suelo que hay entre las paredes y la trampilla (rimCorners)
	int slope = -1;			// en una rampa, hacia dónde sube: es la propia cuesta o, si es una pared, su costado, que acaba en ella
};

// El panel de ese lado de la celda.
Panel panelAt(const Maze& maze, int cell, int direction);
// Lo que queda de un panel al quitarle un trozo de en medio: cuatro tiras.
std::vector<Panel> cutPanel(const Panel& panel, const Panel& hole);
// El hueco de una ventana en esa pared.
Panel windowIn(const Panel& panel);

// Caja que ocupa el jugador, medida desde sus ojos.
struct Body {
	double side;  // hacia cada lado, en x y en z
	double below; // hasta los pies
	double above; // hasta la coronilla
	bool hatches; // con gravedad: solo cabe por las trampillas
};

// Crea un laberinto «perfecto»: entre dos celdas hay siempre un único camino. La salida es la celda
// más lejana del inicio. `longCorridors` alarga los tramos rectos.
Maze generateMaze(const Cell& size, const std::string& seed, bool longCorridors = false);

// Abre hasta `count` pasos más, para que haya caminos alternativos: sin ellos, un vigilante en medio
// del único camino no se podría rodear. Deja como están los callejones sin salida, y no
// abre rodeos a las puertas cerradas. Sin puertas, la salida puede cambiar de sitio: sigue siendo la
// celda más lejana.
void openLoops(Maze& maze, int count, const std::string& seed);

// Abre o cierra un paso, por sus dos lados.
void setLink(Maze& maze, int cell, int direction, bool isOpen);

// Pone un muro bajo donde hay pared, o la deja entera otra vez, por sus dos lados. setLink también lo quita: deja un paso o una pared entera.
void setLowWall(Maze& maze, int cell, int direction, bool isLowWall);

// Cierra todos los pasos de una celda.
void sealCell(Maze& maze, int cell);

// A cuántos pasos está cada celda de `from`. Las que quedan tras una puerta cerrada, a kUnreachable.
inline constexpr int kUnreachable = 1'000'000;
std::vector<int> stepsFrom(const Maze& maze, int from);

// Camino más corto de una celda a otra, con las dos incluidas. Un teletransporte es un paso más, y no se puede pasar de
// largo: para volver por el mismo hay que salir de su celda y entrar otra vez. Vacío si no se puede llegar.
std::vector<int> findPath(const Maze& maze, int from, int to);

// Todas las paredes, menos las que hay entre celdas sin ningún paso: ahí no se entra, y en la malla solo
// estorbarían. Las del inicio están siempre, y las de lo alto de una sala, también.
std::vector<Panel> listWalls(const Maze& maze);
std::vector<Panel> listHatchPanels(const Maze& maze);
// Los puntos de uno de los trozos de una celda torcida (Panel::rim), con las medidas de Panel: dos esquinas de ella y, enfrente, las dos de la trampilla.
std::array<std::array<double, 2>, 4> rimCorners(int rim);

// ¿Choca la caja con alguna pared si los ojos están en `position`?
bool hitsWall(const Maze& maze, const Vec3& position, const Body& body);

// Mueve la caja sin atravesar paredes y devuelve dónde queda.
Vec3 moveBody(const Maze& maze, const Vec3& position, const Vec3& delta, const Body& body);

} // namespace meshmaze
