#include "app/scene_builder.h"

#include "app/palette.h"

#include <cmath>

namespace meshmaze {

namespace {

// Las líneas del camino van algo por debajo de los ojos, para no taparlos.
constexpr Vec3 kGuideOffset = {0.08, -0.3, 0.08};
// Hasta dónde se dibujan las escaleras. En la malla se ven a través de las paredes y estorban.
constexpr double kLadderRange = 9;
constexpr double kLadderRangeMesh = 2.5;

void addExitAndCrystals(Scene& scene, const Session& session, double time, double lineWidth) {
	const Maze& maze = session.maze();
	const Vec3 exit = centerOf(maze.cellOf(maze.exit));
	scene.addCube(exit, 0.22, time, palette::kExit, lineWidth);
	scene.addGem(exit, 0.15, -time, palette::kExit);
	for (const Crystal& crystal : session.crystals()) {
		if (!crystal.taken) {
			const double bob = 0.03 * std::sin(time * 2 + crystal.cell); // sube y baja un poco
			scene.addGem(centerOf(maze.cellOf(crystal.cell)) + Vec3{0, bob, 0}, 0.14, time, palette::kCrystal);
		}
	}
}

// Un vigilante: un núcleo rojo con dos aros que giran. Cuando persigue, gira y late más deprisa.
void addGuard(Scene& scene, const Guard& guard, const Vec3& position, double time) {
	const bool isChasing = guard.isChasing();
	const double angle = time * (isChasing ? 7 : 1.6);
	const double beat = 0.5 + 0.5 * std::sin(time * (isChasing ? 14 : 3));
	scene.addGem(position, 0.1 + 0.03 * beat, angle, palette::kGuard);
	const double radius = isChasing ? 0.24 : 0.2;
	const Vec3 side = {radius * std::cos(angle), 0, radius * std::sin(angle)};
	const Vec3 across = {-radius * std::sin(angle), 0, radius * std::cos(angle)};
	const Vec3 up = {0, radius, 0};
	scene.addRing(position, side, up, palette::kGuard, 3);
	scene.addRing(position, across, (side + up) * std::sqrt(0.5), palette::kGuard, 2);
	scene.guardLights.push_back({position, isChasing ? 1.3 + 0.5 * beat : 0.8 + 0.2 * beat});
}

// Una escalera por paso vertical, pegada al borde de la trampilla y asomando por arriba.
void addLadders(Scene& scene, const Session& session, double range) {
	const Maze& maze = session.maze();
	for (int index = 0; index < maze.cellCount(); ++index) {
		if (!maze.hasLink(index, Up)) {
			continue;
		}
		const Cell cell = maze.cellOf(index);
		const double x = cell[0] + 0.94;
		const double y = cell[1];
		const double left = cell[2] + 0.54;
		const double right = cell[2] + 0.82;
		if (length(Vec3{x, y + 0.5, (left + right) / 2} - scene.camera.eye) > range) {
			continue;
		}
		scene.addLine({x, y, left}, {x, y + 1.12, left}, palette::kLadder, 3);
		scene.addLine({x, y, right}, {x, y + 1.12, right}, palette::kLadder, 3);
		for (double rung = 0.08; rung < 1.1; rung += 0.125) {
			scene.addLine({x, y + rung, left}, {x, y + rung, right}, palette::kLadder, 3);
		}
	}
}

// En la malla, un marco en cada paso de la celda en la que se está: lo que no tiene marco es pared.
void addDoors(Scene& scene, const Session& session) {
	const Maze& maze = session.maze();
	const int current = session.currentCell();
	for (int direction = 0; direction < kDirectionCount; ++direction) {
		if (!maze.hasLink(current, direction)) {
			continue;
		}
		const int axis = axisOf(direction);
		// Algo menos de media celda, para que el marco no se meta en la esquina de las paredes.
		double middle = 0;
		double half = 0.44;
		if (session.level().gravity && axis == 1) {
			middle = kHatchCenter - 0.5;
			half = (kHatchTo - kHatchFrom) / 2;
		}
		const auto corner = [&](int u, int v) {
			Vec3 point = centerOf(maze.cellOf(current));
			point[axis] += signOf(direction) * 0.5;
			point[(axis + 1) % 3] += middle + u * half;
			point[(axis + 2) % 3] += middle + v * half;
			return point;
		};
		const Color3& color = session.hasCrossed(current, direction) ? palette::kDoorVisited : palette::kDoor;
		scene.addLine(corner(-1, -1), corner(1, -1), color, 2);
		scene.addLine(corner(1, -1), corner(1, 1), color, 2);
		scene.addLine(corner(1, 1), corner(-1, 1), color, 2);
		scene.addLine(corner(-1, 1), corner(-1, -1), color, 2);
	}
}

void addHintPath(Scene& scene, const Session& session, const Vec3& offset, double lineWidth) {
	const Maze& maze = session.maze();
	const std::vector<int> path = findPath(maze, session.currentCell(), maze.exit);
	for (std::size_t i = 1; i < path.size(); ++i) {
		const Vec3 from = centerOf(maze.cellOf(path[i - 1])) + offset;
		const Vec3 to = centerOf(maze.cellOf(path[i])) + offset;
		scene.addLine(from, to, palette::kHint, lineWidth);
	}
}

} // namespace

Scene buildPlayScene(const Session& session, WallView view, double blend, double time) {
	const Maze& maze = session.maze();
	Scene scene;
	scene.camera = {session.positionAt(blend), session.look()};
	scene.walls = view;
	scene.mazeSize = maze.size;
	scene.exitCell = maze.cellOf(maze.exit);
	scene.exitLight = 1.5 + 0.25 * std::sin(time * 3); // late despacio, para llamar la atención

	addExitAndCrystals(scene, session, time, 3);
	for (const Guard& guard : session.guards()) {
		addGuard(scene, guard, guard.positionAt(blend), time);
	}
	// La estela: por dónde se ha pasado ya.
	for (int index = 0; index < maze.cellCount(); ++index) {
		for (const int direction : {East, Up, South}) { // las otras tres son las mismas, vistas al revés
			if (session.hasCrossed(index, direction)) {
				const Vec3 from = centerOf(maze.cellOf(index)) + kGuideOffset;
				const Vec3 to = centerOf(maze.cellOf(maze.neighborOf(index, direction))) + kGuideOffset;
				scene.addLine(from, to, palette::kVisited, 1.5);
			}
		}
	}
	if (session.isHintVisible()) {
		addHintPath(scene, session, kGuideOffset, 4);
	}
	if (view == WallView::Mesh) {
		addDoors(scene, session);
	}
	if (session.level().gravity) {
		addLadders(scene, session, view == WallView::Mesh ? kLadderRangeMesh : kLadderRange);
	}
	return scene;
}

Scene buildMapScene(const Session& session, const Look& look, double distance, bool showAll, double time) {
	const Maze& maze = session.maze();
	const double half = maze.size / 2.0;
	const Vec3 center = {half, half, half};
	Scene scene;
	scene.camera = {center - basisOf(look).forward * distance, look};
	scene.mazeSize = maze.size;
	scene.focus = distance;
	scene.fade = 1.6 / maze.size; // lo de atrás se apaga: sin eso, el cubo es una maraña plana

	scene.addCube(center, half, 0, palette::kFrame, 1.5);
	addExitAndCrystals(scene, session, time, 3);
	// Los vigilantes solo salen en el mapa cuando pasan por lo ya explorado.
	for (const Guard& guard : session.guards()) {
		if (showAll || session.hasVisited(maze.indexAt(guard.position()))) {
			addGuard(scene, guard, guard.position(), time);
		}
	}

	const int current = session.currentCell();
	for (int index = 0; index < maze.cellCount(); ++index) {
		if (!showAll && !session.hasVisited(index)) {
			continue;
		}
		const Vec3 from = centerOf(maze.cellOf(index));
		scene.addPoint(from, session.hasVisited(index) ? palette::kVisited : palette::kPassage, 0.12);
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			if (!maze.hasLink(index, direction)) {
				continue;
			}
			const Vec3 to = centerOf(maze.cellOf(maze.neighborOf(index, direction)));
			// Cada celda pinta su mitad del pasillo. Así, un paso sin cruzar queda como un cabo suelto.
			const Vec3 middle = (from + to) * 0.5;
			if (session.hasCrossed(index, direction)) {
				scene.addLine(from, middle, palette::kVisited, 5);
			} else if (index == current && !showAll) {
				scene.addLine(from, middle, palette::kNearby, 4);
			} else {
				scene.addLine(from, middle, palette::kPassage, 3);
			}
		}
	}
	if (session.isHintVisible()) {
		addHintPath(scene, session, {0, 0, 0}, 7);
	}
	return scene;
}

} // namespace meshmaze
