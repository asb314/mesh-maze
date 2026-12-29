#include "core/blueprint_text.h"
#include "core/progress.h"
#include "core/session.h"
#include "core/window.h"
#include "editor/editor.h"
#include "render/prop_maker.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr double kPi = std::numbers::pi;
constexpr Vec3 kEast = {1, 0, 0};

// Dos pasillos paralelos de cinco celdas, uno al sur del otro, que solo se unen al final. S está en el del norte.
Blueprint createHalls() {
	Blueprint plan = createEmptyBlueprint({5, 1, 2});
	Maze& maze = plan.layout;
	maze.start = 0;
	maze.exit = maze.indexOf({0, 0, 1});
	for (int x = 0; x < 4; ++x) {
		setLink(maze, maze.indexOf({x, 0, 0}), East, true);
		setLink(maze, maze.indexOf({x, 0, 1}), East, true);
	}
	setLink(maze, 4, South, true);
	plan.gravity = true;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

Maze withWindows(const Blueprint& plan) {
	Maze maze = plan.layout;
	openWindows(maze, plan);
	return maze;
}

void face(Session& session, double yaw, double pitch = 0) {
	session.turn(yaw - session.look().yaw, pitch - session.look().pitch);
}

void wait(Session& session, double seconds) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step({}, kFrame);
	}
}

// Anda hacia el este hasta el centro de esa columna.
void walkTo(Session& session, int column) {
	face(session, kPi / 2);
	for (int i = 0; i < 3000 && session.position()[0] < column + 0.5; ++i) {
		session.step({1}, kFrame);
	}
	REQUIRE(session.position()[0] >= column + 0.5);
}

std::vector<GameEvent> fire(Session& session) {
	session.takeEvents();
	session.step({.fire = true}, kFrame);
	return session.takeEvents();
}

int countOf(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

} // namespace

TEST_CASE("Por una ventana se ve, pero no se pasa") {
	Blueprint plan = createHalls();
	const int here = plan.layout.indexOf({2, 0, 0});
	const int beyond = plan.layout.indexOf({2, 0, 1});
	CHECK_FALSE(canSee(withWindows(plan), true, here, beyond));
	for (const bool hasGlass : {false, true}) {
		CAPTURE(hasGlass);
		plan.windows = {{here, South, hasGlass}};
		const Maze maze = withWindows(plan);
		CHECK(canSee(maze, true, here, beyond));
		CHECK(canSee(maze, true, beyond, here));
		CHECK_FALSE(canSee(maze, true, here - 1, beyond - 1)); // al lado sigue habiendo pared
		CHECK(maze.beyondWindow(here, South) == beyond);
		CHECK(maze.beyondWindow(beyond, North) == here);

		Session session(plan);
		walkTo(session, 2);
		face(session, kPi);
		for (int i = 0; i < 240; ++i) {
			session.step({1, 0, i % 60 == 0, false}, kFrame); // ni saltando
		}
		CHECK(session.currentCell() == here);
	}
}

TEST_CASE("Un vigilante descubre al jugador por una ventana y va a por él dando la vuelta") {
	Blueprint plan = createHalls();
	const int here = plan.layout.indexOf({1, 0, 0});
	plan.guards = {{plan.layout.indexOf({1, 0, 1}), Patrol::Still}};
	for (const bool hasWindow : {false, true}) {
		CAPTURE(hasWindow);
		plan.windows = hasWindow ? std::vector<WindowPlan>{{here, South}} : std::vector<WindowPlan>{};
		Session session(plan);
		walkTo(session, 1);
		wait(session, 1.5);
		CHECK(session.isChased() == hasWindow);
		CHECK((session.guards()[0].position()[0] > 1.6) == hasWindow); // hacia el este: por ahí se llega
		CHECK(session.guards()[0].position()[2] > 1);				   // y no a través de la pared
	}
}

TEST_CASE("Lo que se ve por una ventana sale en el mapa") {
	Blueprint plan = createHalls();
	const int beyond = plan.layout.indexOf({1, 0, 1});
	for (const bool hasWindow : {false, true}) {
		CAPTURE(hasWindow);
		plan.windows = hasWindow ? std::vector<WindowPlan>{{plan.layout.indexOf({1, 0, 0}), South}} : std::vector<WindowPlan>{};
		Session session(plan);
		walkTo(session, 1);
		face(session, kPi, -0.1);
		wait(session, 1);
		CHECK(session.discovery().knowsSide(plan.layout, plan.layout.indexOf({1, 0, 0}), South));
		CHECK(session.discovery().hasSeenInside(beyond) == hasWindow);
		CHECK(session.discovery().hasSeen(beyond, South) == hasWindow);
	}
	// Una que da afuera no enseña nada más, y tampoco se rompe nada.
	plan.windows = {{plan.layout.indexOf({1, 0, 0}), North}};
	Session session(plan);
	walkTo(session, 1);
	face(session, 0);
	wait(session, 1);
	CHECK(session.discovery().knows(plan.layout.indexOf({1, 0, 0})));
	CHECK_FALSE(session.discovery().knows(beyond));
}

TEST_CASE("Las balas pasan por el hueco, y solo por el hueco") {
	Blueprint plan = createEmptyBlueprint({4, 1, 2});
	Maze& layout = plan.layout;
	setLink(layout, 0, East, true);
	setLink(layout, 2, East, true);
	plan.windows = {{1, East}, {3, East}};
	const Maze maze = withWindows(plan);

	// Por el centro cruza las dos y sale del laberinto.
	const Hit out = traceShot(maze, true, {0.5, 0.6, 0.5}, kEast, {});
	CHECK(out.isOutside);
	REQUIRE(out.windows.size() == 2);
	CHECK((out.windows[0].cell == 1 && out.windows[0].direction == East));
	CHECK((out.windows[1].cell == 3 && out.windows[1].direction == East));
	// Quien está detrás recibe el tiro.
	const Hit hit = traceShot(maze, true, {0.5, 0.6, 0.5}, kEast, {{{3.5, 0.5, 0.5}, 0.3}});
	CHECK(hit.target == 0);
	CHECK(hit.windows.size() == 1);
	// Por encima, por debajo o por un lado, da en la pared.
	for (const Vec3& from : {Vec3{0.5, 0.9, 0.5}, Vec3{0.5, 0.2, 0.5}, Vec3{0.5, 0.6, 0.1}, Vec3{0.5, 0.6, 0.9}}) {
		const Hit wall = traceShot(maze, true, from, kEast, {});
		CHECK_FALSE(wall.isOutside);
		CHECK(wall.windows.empty());
		CHECK(wall.position[0] == doctest::Approx(1.98).epsilon(0.02));
	}
}

TEST_CASE("El primer tiro rompe el vidrio") {
	Blueprint plan = createHalls();
	const int here = plan.layout.indexOf({1, 0, 0});
	plan.windows = {{here, North, true}, {here, South, false}};
	plan.items = {{ItemKind::Pistol, here}};
	Session session(plan);
	walkTo(session, 1);
	REQUIRE(session.weapon() == Weapon::Pistol);
	REQUIRE(session.windows().size() == 2);
	CHECK(session.windows()[0].isOutside);
	CHECK_FALSE(session.windows()[1].isOutside);

	face(session, 0);
	CHECK(countOf(fire(session), GameEvent::GlassBroken) == 1);
	CHECK(session.windows()[0].glass == Window::Glass::Broken);
	CHECK(session.impacts().empty()); // ha salido afuera
	wait(session, 1);
	CHECK(countOf(fire(session), GameEvent::GlassBroken) == 0);

	// Sin vidrio no hay nada que romper, y la bala da en la pared del otro pasillo.
	face(session, kPi);
	wait(session, 1);
	CHECK(countOf(fire(session), GameEvent::GlassBroken) == 0);
	CHECK(session.windows()[1].glass == Window::Glass::None);
	REQUIRE(session.impacts().size() == 1);
	CHECK(session.impacts()[0].position[2] > 1.9);

	// Al volver a empezar, el vidrio está entero.
	CHECK(Session(session.blueprint()).windows()[0].glass == Window::Glass::Whole);
}

TEST_CASE("Una ventana a una celda en la que no se puede estar da afuera") {
	Blueprint plan = createHalls();
	const int cell = plan.layout.indexOf({2, 0, 1});
	for (const int direction : {East, West, North}) {
		if (plan.layout.hasLink(cell, direction)) {
			setLink(plan.layout, cell, direction, false);
		}
	}
	plan.windows = {{plan.layout.indexOf({2, 0, 0}), South}, {plan.layout.indexOf({1, 0, 1}), East}};
	const Session session(plan);
	CHECK(session.windows()[0].isOutside);
	CHECK(session.windows()[1].isOutside);
	const Maze maze = withWindows(plan);
	CHECK_FALSE(maze.hasWindow(cell, North));
	CHECK_FALSE(canSee(maze, true, plan.layout.indexOf({2, 0, 0}), cell));
	// Lo mismo si la que no sirve es la primera de las dos.
	plan.windows = {{cell, East}};
	CHECK(withWindows(plan).hasWindow(plan.layout.indexOf({3, 0, 1}), West));
	CHECK(withWindows(plan).beyondWindow(plan.layout.indexOf({3, 0, 1}), West) == -1);
}

TEST_CASE("La pared de una ventana se parte en cuatro alrededor del hueco") {
	Blueprint plan = createHalls();
	plan.windows = {{1, South}, {0, West}};
	const std::vector<Panel> panels = listWalls(withWindows(plan));
	CHECK(panels.size() == listWalls(plan.layout).size());
	CHECK(std::count_if(panels.begin(), panels.end(), [](const Panel& panel) { return panel.hasWindow; }) == 2);
	for (const Panel& panel : panels) {
		if (!panel.hasWindow) {
			continue;
		}
		CHECK((panel.corner == (panel.axis == 0 ? Cell{0, 0, 0} : Cell{1, 0, 1})));
		std::vector<Panel> parts = cutPanel(panel, windowIn(panel));
		parts.push_back(windowIn(panel));
		double area = 0;
		for (const Panel& part : parts) {
			CHECK((part.axis == panel.axis && part.corner == panel.corner));
			area += (part.to[0] - part.from[0]) * (part.to[1] - part.from[1]);
		}
		CHECK(area == doctest::Approx(1));
		// El hueco está donde dice isInWindow.
		const Panel hole = windowIn(panel);
		Vec3 middle = {static_cast<double>(panel.corner[0]), static_cast<double>(panel.corner[1]), static_cast<double>(panel.corner[2])};
		middle[(panel.axis + 1) % 3] += (hole.from[0] + hole.to[0]) / 2;
		middle[(panel.axis + 2) % 3] += (hole.from[1] + hole.to[1]) / 2;
		CHECK(isInWindow(middle, panel.axis));
		middle[1] = kWindowHigh + 0.01;
		CHECK_FALSE(isInWindow(middle, panel.axis));
	}
}

TEST_CASE("El marco se queda pegado a su pared y no la atraviesa más de la cuenta") {
	Blueprint plan = createHalls();
	for (const int direction : {South, North}) {
		for (const bool hasGlass : {false, true}) {
			plan.windows = {{1, direction, hasGlass}};
			const std::vector<float> values = buildProps(plan);
			REQUIRE(!values.empty());
			const double face = direction == South ? 1 : 0;
			bool isRight = true;
			for (std::size_t i = 0; i < values.size(); i += kPropVertexSize) {
				isRight = isRight && std::abs(values[i + 2] - face) <= kPropDepth && values[i] > 1 && values[i] < 2 && values[i + 1] > 0 && values[i + 1] < 1;
			}
			CHECK(isRight);
		}
	}
	// Entre dos celdas a las que no se llega no hay ni pared.
	Blueprint empty = createEmptyBlueprint({3, 1, 3});
	empty.windows = {{4, East}};
	empty.props = std::vector<Prop>{};
	CHECK(buildProps(empty).empty());
}

TEST_CASE("Por una ventana entra la luz") {
	Blueprint plan = createHalls();
	plan.lights.assign(plan.lights.size(), Light::Dark);
	const int here = plan.layout.indexOf({1, 0, 0});
	const int beyond = plan.layout.indexOf({1, 0, 1});
	plan.windows = {{here, North}};
	CHECK(skyOf(plan) == Sky::Night);
	CHECK(lightsOf(plan)[here] == Light::Dim); // la de la luna
	CHECK(lightsOf(plan)[beyond] == Light::Dark);
	// Y la de una lámpara, a la celda del otro lado.
	plan.windows = {{here, South}};
	plan.props = {{PropKind::Lamp, here, Up, 0}};
	CHECK(lightsOf(plan)[here] == Light::Lit);
	CHECK(lightsOf(plan)[beyond] == Light::Dim);
	plan.windows.clear();
	CHECK(lightsOf(plan)[beyond] == Light::Dark);
}

TEST_CASE("El fichero de un nivel guarda las ventanas") {
	Blueprint plan = createHalls();
	const std::string before = writeBlueprint(plan);
	CHECK(before.find("window") == std::string::npos); // sin ventanas no las nombra: conserva su récord
	plan.windows = {{0, West}, {1, North, false}, {2, South}, {4, East, false}, {plan.layout.indexOf({3, 0, 1}), South}};
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("# = a window") != std::string::npos);
	CHECK(text.find("+---+-:-+---+---+---+\n") != std::string::npos);
	CHECK(text.find("=S                  :\n") != std::string::npos);
	CHECK(text.find("+---+---+-=-+---+   +\n") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	CHECK(error.empty());
	REQUIRE(read);
	const auto sorted = [](std::vector<WindowPlan> windows) {
		std::sort(windows.begin(), windows.end(), [](const WindowPlan& a, const WindowPlan& b) { return std::pair(a.cell, a.direction) < std::pair(b.cell, b.direction); });
		return windows;
	};
	CHECK(sorted(read->windows) == sorted(plan.windows));
	CHECK(writeBlueprint(*read) == text);

	// Donde está la escalera no cabe, y donde hay un cuadro tampoco.
	const std::string ladder = "mesh-maze 1\ngravity: yes\n\nfloor 1\n+---+---+\n|S ^= E |\n+   +   +\n|       |\n+---+---+\n\nfloor 2\n+---+---+\n|   |   |\n+---+---+\n|   |   |\n+---+---+\n";
	CHECK_FALSE(readBlueprint(ladder, error));
	CHECK(error.find("the ladder is against that wall") != std::string::npos);
	const std::string picture = "mesh-maze 1\n\nfloor 1\n+-=-+---+\n|S    E |\n+   +   +\n|       |\n+---+---+\n\nobjects\npicture 1,1,1 north 1\n";
	CHECK_FALSE(readBlueprint(picture, error));
	CHECK(error.find("there is a window in that wall") != std::string::npos);
}

TEST_CASE("Los laberintos al azar llevan ventanas, y lo demás sigue en su sitio") {
	int outside = 0;
	int inside = 0;
	int withoutGlass = 0;
	for (const int size : {3, 5, 7, 9}) {
		for (const bool gravity : {false, true}) {
			CAPTURE(size);
			CAPTURE(gravity);
			Level level{"n", "", "", size, "vistas" + std::to_string(size), gravity, false, Material::Mixed, 3, 2, 0, Lighting::Zones, 0, 3, 2};
			Blueprint plan = createBlueprint(level);
			CHECK(plan == createBlueprint(level));
			REQUIRE(plan.windows.size() > 1);
			CHECK(plan.windows.size() <= static_cast<std::size_t>(1 + size * size / 4));
			const std::vector<Prop> props = propsOf(plan);
			std::set<std::pair<int, int>> places;
			for (const WindowPlan& window : plan.windows) {
				CHECK(fitsWindow(plan, window.cell, window.direction));
				CHECK(windowAt(plan.layout, window.cell, window.direction, window.hasGlass) == window);
				CHECK(places.insert({window.cell, window.direction}).second);
				(plan.layout.neighborOf(window.cell, window.direction) < 0 ? outside : inside) += 1;
				withoutGlass += !window.hasGlass;
			}
			// Solo se añaden: sin ellas, el nivel es el mismo.
			level.hasWindows = false;
			const Blueprint before = createBlueprint(level);
			CHECK(before.windows.empty());
			CHECK(propsOf(before) == props);
			std::string error;
			CHECK(readBlueprint(writeBlueprint(plan), error));
			plan.windows.clear();
			CHECK(plan == before);
		}
	}
	CHECK(outside > 10);
	CHECK(inside > 10);
	CHECK(withoutGlass > 5);
}

TEST_CASE("El editor pone y quita ventanas") {
	Editor editor(createEmptyBlueprint({4, 2, 4}));
	const auto click = [&](const Spot& spot, bool isErasing = false) {
		editor.press(spot, isErasing);
		editor.release();
	};
	const auto windows = [&]() -> const std::vector<WindowPlan>& { return editor.blueprint().windows; };
	const Maze& maze = editor.blueprint().layout;
	const int cell = maze.indexOf({1, 0, 1});
	const int beyond = maze.indexOf({2, 0, 1});

	// Quita el cuadro que hubiera en esa pared, y luego ya no cabe otro.
	const auto countPictures = [&] {
		const std::vector<Prop> props = propsOf(editor.blueprint());
		return std::count_if(props.begin(), props.end(), [](const Prop& prop) { return prop.kind == PropKind::Picture; });
	};
	editor.tool = Tool::Prop;
	editor.prop = PropKind::Picture;
	click({beyond, West});
	REQUIRE(countPictures() == 1);
	editor.tool = Tool::Lock;
	editor.lock = kGlassColor;
	click({cell, East});
	CHECK(windows() == std::vector<WindowPlan>{{cell, East, true}});
	CHECK(countPictures() == 0);
	editor.tool = Tool::Prop;
	click({cell, East});
	CHECK(countPictures() == 0);

	// Se cambia por la otra clase, desde cualquier lado; en un suelo no hay.
	editor.tool = Tool::Lock;
	editor.lock = kOpeningColor;
	click({beyond, West});
	CHECK(windows() == std::vector<WindowPlan>{{cell, East, false}});
	click({cell, Up});
	click({cell, -1});
	CHECK(windows().size() == 1);
	editor.undo();
	CHECK(windows()[0].hasGlass);
	editor.redo();

	// En una pared de fuera también, y sigue ahí al crecer.
	const int corner = maze.indexOf({3, 0, 0});
	click({corner, East});
	click({maze.indexOf({0, 0, 0}), North});
	CHECK(windows().size() == 3);
	editor.resize({5, 2, 4});
	CHECK(windows() == std::vector<WindowPlan>{{maze.indexOf({1, 0, 1}), East, false}, {maze.indexOf({3, 0, 0}), East, false}, {0, North, false}});
	editor.undo();

	// Una puerta la sustituye, y al revés: entonces el paso se cierra.
	editor.lock = kNoColor;
	click({cell, East});
	CHECK(windows().size() == 2);
	CHECK(maze.hasLink(cell, East));
	editor.lock = kGlassColor;
	click({cell, East});
	CHECK(windows().size() == 3);
	CHECK(editor.blueprint().doors.empty());
	CHECK_FALSE(maze.hasLink(cell, East));
	// Abrir un paso la quita.
	editor.tool = Tool::Passage;
	click({cell, East});
	CHECK(windows().size() == 2);
	CHECK(maze.hasLink(cell, East));
	// Con el botón derecho se quita, elegida la puerta que sea.
	editor.tool = Tool::Lock;
	editor.lock = 0;
	click({corner, East}, true);
	CHECK(windows().size() == 1);

	// En la pared de una escalera, no.
	editor.setGravity(true);
	editor.tool = Tool::Hatch;
	click({beyond, -1});
	editor.tool = Tool::Lock;
	editor.lock = kGlassColor;
	click({beyond, East});
	CHECK(windows().size() == 1);
	click({beyond, South});
	CHECK(windows().size() == 2);
}

TEST_CASE("En «El mirador» se ve la salida desde el principio, pero hay que dar toda la vuelta") {
	const auto level = std::find_if(campaignLevels().begin(), campaignLevels().end(), [](const Level& l) { return l.id == "h15"; });
	REQUIRE(level != campaignLevels().end());
	const Session session(*level);
	const Maze& maze = session.maze();
	CHECK(canSee(session.walls(), true, maze.start, maze.exit));
	CHECK_FALSE(canSee(maze, true, maze.start, maze.exit)); // sin ventanas, no
	CHECK(findPath(maze, maze.start, maze.exit).size() == 18);
	// Se tarda lo mismo por un lado que por el otro: se elige según por dónde vaya el vigilante.
	for (const int x : {0, 8}) {
		const int corner = maze.indexOf({x, 0, 3});
		CHECK(findPath(maze, maze.start, corner).size() + findPath(maze, corner, maze.exit).size() == 19);
	}
}

TEST_CASE("La opción de las ventanas se guarda, y los ficheros de antes la dan por puesta") {
	Progress progress;
	CHECK(progress.freeMaze.hasWindows);
	progress.freeMaze.hasWindows = false;
	CHECK_FALSE(Progress::fromText(progress.toText()).freeMaze.hasWindows);
	CHECK(Progress::fromText("free 5 1 0 6 0 0 0 0 0 0 0").freeMaze.hasWindows);
}
