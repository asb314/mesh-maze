#include "core/sign.h"

#include "core/blueprint_text.h"
#include "core/session.h"
#include "editor/block.h"
#include "editor/editor.h"

#include "doctest/doctest.h"

#include <algorithm>

using namespace meshmaze;

namespace {

// Un pasillo recto de esas celdas, con una fila cerrada detrás.
Blueprint createCorridor(int length) {
	Blueprint plan = createEmptyBlueprint({length, 1, 2});
	for (int cell = 0; cell + 1 < length; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, length - 1, South, true);
	return plan;
}

} // namespace

TEST_CASE("Los carteles se escriben y se leen igual, y no cambian el nivel") {
	Blueprint plan = createCorridor(5);
	CHECK(writeBlueprint(plan).find("signs") == std::string::npos);
	plan.signs = {{SignKind::Board, 0, North, "Cuidado: ¡la araña! # 3, y «más»"}, {SignKind::Note, 1, South, "a"}, {SignKind::Plaque, 1, North, "b: c"}};
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(writeBlueprint(plan), error);
	CHECK(error == "");
	REQUIRE(read);
	CHECK(*read == plan);
	CHECK(levelIdOf(plan) == levelIdOf(createCorridor(5)));
}

TEST_CASE("Lo mal escrito de los carteles se explica") {
	Blueprint plan = createCorridor(5);
	plan.signs = {{SignKind::Board, 2, North, "Hola"}};
	const std::string text = writeBlueprint(plan);
	const auto problemWith = [&](const std::string& line) {
		std::string changed = text;
		const std::string old = "board 3,1,1 north Hola";
		const std::size_t place = changed.find(old);
		REQUIRE(place != std::string::npos);
		changed.replace(place, old.size(), line);
		std::string error;
		CHECK_FALSE(readBlueprint(changed, error));
		return error;
	};
	CHECK(problemWith("poster 3,1,1 north Hola").find("'poster'") != std::string::npos);
	CHECK(problemWith("board 9,1,1 north Hola").find("outside the maze") != std::string::npos);
	CHECK(problemWith("board 3,1,1 up Hola").find("the wall of a sign") != std::string::npos);
	CHECK(problemWith("board 3,1,1 Hola").find("the wall of a sign") != std::string::npos);
	CHECK(problemWith("board 3,1,1 north").find("has to say something") != std::string::npos);
	CHECK(problemWith("board 3,1,1 east Hola").find("a whole wall") != std::string::npos); // por ahí se pasa
	CHECK(problemWith("board 3,1,1 north Hola\nnote 3,1,1 north Adiós").find("already a sign") != std::string::npos);
}

TEST_CASE("Un cartel necesita una pared entera, sin nada más en ella") {
	Blueprint plan = createCorridor(5);
	CHECK(fitsSign(plan, 2, North));
	CHECK(fitsSign(plan, 2, South));
	CHECK_FALSE(fitsSign(plan, 2, East));
	CHECK_FALSE(fitsSign(plan, 2, Up));
	CHECK_FALSE(fitsSign(plan, 5 + 1, North)); // esa celda está cerrada
	plan.windows.push_back(windowAt(plan.layout, 2, North));
	CHECK_FALSE(fitsSign(plan, 2, North));
	plan.traps.push_back({2, North}); // dispara hacia el norte: está en la del sur
	CHECK_FALSE(fitsSign(plan, 2, South));
	plan.crushers[3] = true;
	CHECK_FALSE(fitsSign(plan, 3, North));
}

TEST_CASE("Al aire libre, sin pared detrás, el cartel necesita suelo para su poste") {
	Blueprint plan = createEmptyBlueprint({3, 2, 3});
	for (const int floor : {0, 1}) {
		for (int x = 0; x < 3; ++x) {
			for (int z = 0; z < 3; ++z) {
				plan.materials[plan.layout.indexOf({x, floor, z})] = floor == 0 ? Material::Field : Material::OpenAir;
			}
		}
	}
	const int below = plan.layout.indexOf({1, 0, 1});
	const int above = plan.layout.indexOf({1, 1, 1});
	setLink(plan.layout, below, Up, true);
	setLink(plan.layout, below, North, true);
	CHECK(fitsSign(plan, below, West));
	CHECK_FALSE(fitsSign(plan, above, West));
}

TEST_CASE("Un cartel se lee al ponerse delante y mirarlo") {
	Blueprint plan = createCorridor(5);
	plan.signs = {{SignKind::Board, 2, North, "norte"}, {SignKind::Board, 2, South, "sur"}, {SignKind::Board, 0, West, "fondo"}};
	Session session(plan);
	const Maze& maze = session.maze();
	const auto readFrom = [&](const Vec3& eye, const Vec3& forward) {
		const SignPlan* const sign = findSignAhead(plan, maze, eye, forward);
		return sign ? sign->text : "";
	};
	const Vec3 middle = centerOf(maze.cellOf(2));
	CHECK(readFrom(middle, {0, 0, -1}) == "norte");
	CHECK(readFrom(middle, {0, 0, 1}) == "sur");
	CHECK(readFrom(middle, {1, 0, 0}) == "");
	CHECK(readFrom(middle - Vec3{0.6, 0, 0}, {0.95, 0, -0.31}) == ""); // de reojo, al pasar
	CHECK(readFrom(middle, {-1, 0, 0}) == ""); // el del fondo está lejos
	CHECK(readFrom(centerOf(maze.cellOf(1)) - Vec3{0.3, 0, 0}, {-1, 0, 0}) == "fondo"); // desde la celda de al lado
	CHECK(readFrom(centerOf(maze.cellOf(5 + 2)), {0, 0, -1}) == ""); // y no a través de la pared
}

TEST_CASE("En el editor, un cartel se escribe, se cambia y se quita, y cada cosa se deshace de una vez") {
	Editor editor(createCorridor(6));
	editor.tool = Tool::Sign;
	editor.signKind = SignKind::Note;
	std::optional<SignPlan> sign = editor.signAt({2, South});
	REQUIRE(sign);
	CHECK((sign->kind == SignKind::Note && sign->wall == South && sign->text.empty()));
	CHECK_FALSE(editor.signAt({2, East}));
	CHECK_FALSE(editor.signAt({-1, -1}));
	sign->text = "hola";
	editor.writeSign(*sign);
	CHECK(editor.blueprint().signs == std::vector<SignPlan>{*sign});
	CHECK(editor.signAt({2, -1}) == sign); // sin señalar la pared, el que haya
	CHECK(editor.signAt({2, North})->text.empty());

	sign->text = "adiós";
	editor.writeSign(*sign);
	CHECK(editor.blueprint().signs.size() == 1);
	CHECK(editor.undo() == 2);
	CHECK(editor.blueprint().signs[0].text == "hola");
	CHECK(editor.redo() == 2);
	editor.press({2, North}, true); // en la otra pared no hay nada que quitar
	editor.release();
	CHECK(editor.blueprint().signs.size() == 1);
	editor.press({2, South}, true);
	editor.release();
	CHECK(editor.blueprint().signs.empty());
	editor.undo();
	sign->text = "";
	editor.writeSign(*sign);
	CHECK(editor.blueprint().signs.empty());
	const int revision = editor.revision();
	editor.writeSign(*sign); // no hacer nada no cuenta como un cambio
	CHECK(editor.revision() == revision);
}

TEST_CASE("Un cartel quita el objeto de su pared, y desaparece con ella") {
	Editor editor(createCorridor(6));
	editor.setOwnProps(true);
	editor.tool = Tool::Prop;
	editor.prop = PropKind::Picture;
	editor.press({2, North}, false);
	editor.release();
	const auto hasProp = [&] {
		const std::vector<Prop>& props = *editor.blueprint().props;
		return std::any_of(props.begin(), props.end(), [](const Prop& prop) { return prop.cell == 2 && prop.wall == North; });
	};
	CHECK(hasProp());
	editor.writeSign({SignKind::Board, 2, North, "x"});
	CHECK_FALSE(hasProp());
	editor.press({2, North}, false); // ni se puede volver a poner
	editor.release();
	CHECK_FALSE(hasProp());
	editor.writeSign({SignKind::Board, 2, South, "y"});
	editor.tool = Tool::Passage;
	editor.press({2, South}, false);
	editor.release();
	REQUIRE(editor.blueprint().layout.hasLink(2, South));
	CHECK(editor.blueprint().signs == std::vector<SignPlan>{{SignKind::Board, 2, North, "x"}});
	editor.resize({2, 1, 2});
	CHECK(editor.blueprint().signs.empty());
}

TEST_CASE("Donde hay un cartel no se pone solo ningún objeto") {
	Blueprint plan = createCorridor(12);
	plan.materials.assign(plan.materials.size(), Material::Brick);
	for (const Prop& prop : propsOf(plan)) {
		if (axisOf(prop.wall) != 1 && fitsSign(plan, prop.cell, prop.wall)) {
			Blueprint other = plan;
			other.signs = {{SignKind::Board, prop.cell, prop.wall, "x"}};
			const std::vector<Prop> props = propsOf(other);
			CHECK(std::none_of(props.begin(), props.end(), [&](const Prop& one) { return one.cell == prop.cell && one.wall == prop.wall; }));
			CHECK(props.size() + 1 == propsOf(plan).size());
		}
	}
}

TEST_CASE("Un cartel se copia y se gira con su trozo") {
	Blueprint plan = createCorridor(5);
	plan.signs = {{SignKind::Plaque, 1, North, "x"}};
	const Blueprint turned = turnBlock(copyBlock(plan, {{1, 0, 0}, 1, 1}));
	REQUIRE(turned.signs.size() == 1);
	CHECK(axisOf(turned.signs[0].wall) == 0);
	pasteBlock(plan, copyBlock(plan, {{1, 0, 0}, 1, 1}), {3, 0, 0});
	CHECK(plan.signs == std::vector<SignPlan>{{SignKind::Plaque, 1, North, "x"}, {SignKind::Plaque, 3, North, "x"}});
	wipeBlock(plan, {{0, 0, 0}, 5, 1});
	CHECK(plan.signs.empty());
}
