// Los techos con forma: vigas, arcos y bóvedas. Solo adornan, y no llegan adonde estén los ojos del jugador.
#include "core/blueprint_text.h"
#include "core/ceiling_shape.h"
#include "core/hall.h"
#include "core/movement.h"
#include "core/raised_floor.h"
#include "editor/block.h"
#include "editor/editor.h"
#include "render/ceiling_maker.h"
#include "render/prop_maker.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

using namespace meshmaze;

namespace {

// Dibuja con letras qué celdas de una planta se comunican entre sí: las que no son un punto. Lo demás es piedra.
Blueprint createPlan(const std::vector<std::string>& rows, int floors = 1) {
	Blueprint plan = createEmptyBlueprint({static_cast<int>(rows[0].size()), floors, static_cast<int>(rows.size())});
	Maze& maze = plan.layout;
	const auto isOpen = [&](int x, int z) { return x < maze.size[0] && z < maze.size[2] && rows[z][x] != '.'; };
	for (int z = 0; z < maze.size[2]; ++z) {
		for (int x = 0; x < maze.size[0]; ++x) {
			if (isOpen(x, z) && isOpen(x + 1, z)) {
				setLink(maze, maze.indexOf({x, 0, z}), East, true);
			}
			if (isOpen(x, z) && isOpen(x, z + 1)) {
				setLink(maze, maze.indexOf({x, 0, z}), South, true);
			}
		}
	}
	plan.gravity = true;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Una habitación de 3 x 5 de la que sale un pasillo largo hacia el este, que se cruza con otro.
Blueprint createHouse() {
	return createPlan({
		"XXX...X..",
		"XXX...X..",
		"XXXXXXXXX",
		"XXX...X..",
		"XXX...X..",
	});
}

int cellAt(const Blueprint& plan, int x, int z, int floor = 0) {
	return plan.layout.indexOf({x, floor, z});
}

void paintAll(Blueprint& plan, CeilingShape shape) {
	for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
		plan.ceilings[cell] = fitsCeilingShape(plan, cell) ? shape : CeilingShape::Flat;
	}
}

} // namespace

TEST_CASE("Techos con forma: donde hay techo") {
	Blueprint plan = createPlan({"XXXX", "XXX."}, 3);
	Maze& maze = plan.layout;
	CHECK(fitsCeilingShape(plan, cellAt(plan, 0, 0)));
	CHECK_FALSE(fitsCeilingShape(plan, cellAt(plan, 3, 1))); // de piedra
	setLink(maze, cellAt(plan, 1, 0), Up, true);
	CHECK_FALSE(fitsCeilingShape(plan, cellAt(plan, 1, 0)));
	CHECK(fitsCeilingShape(plan, cellAt(plan, 1, 0, 1))); // la de arriba sí tiene
	setHall(maze, cellAt(plan, 2, 0, 1), true);
	CHECK_FALSE(fitsCeilingShape(plan, cellAt(plan, 2, 0))); // debajo de lo alto de una sala, no
	CHECK(fitsCeilingShape(plan, cellAt(plan, 2, 0, 1)));	 // y ahí arriba sí, aunque sea aire
	setHall(maze, cellAt(plan, 2, 0, 2), true);
	CHECK_FALSE(fitsCeilingShape(plan, cellAt(plan, 2, 0, 1)));
	CHECK(fitsCeilingShape(plan, cellAt(plan, 2, 0, 2)));
	plan.crushers[cellAt(plan, 0, 1)] = true;
	plan.lows[cellAt(plan, 1, 1)] = true;
	plan.materials[cellAt(plan, 0, 0)] = Material::OpenAir;
	plan.materials[cellAt(plan, 3, 0)] = Material::Field;
	for (const auto& [x, z] : {std::pair{0, 1}, {1, 1}, {0, 0}, {3, 0}}) {
		CAPTURE(x);
		CAPTURE(z);
		CHECK_FALSE(fitsCeilingShape(plan, cellAt(plan, x, z)));
	}
}

TEST_CASE("Techos con forma: las vigas y los arcos cruzan por lo más corto") {
	const Blueprint plan = createHouse();
	const CeilingPlan ceilings(plan);
	for (int z = 0; z < 5; ++z) {
		for (int x = 0; x < 3; ++x) {
			CAPTURE(x);
			CAPTURE(z);
			CHECK(ceilings.runOf(cellAt(plan, x, z)) == South); // también en la fila de la que sale el pasillo
		}
	}
	for (const int x : {3, 4, 5, 6, 7, 8}) {
		CAPTURE(x);
		CHECK(ceilings.runOf(cellAt(plan, x, 2)) == East);
	}
	CHECK(ceilings.runOf(cellAt(plan, 6, 0)) == South);
	CHECK(ceilings.runOf(cellAt(plan, 6, 4)) == South);
}

TEST_CASE("Techos con forma: un arco va de una pared a la otra") {
	Blueprint plan = createHouse();
	paintAll(plan, CeilingShape::Arches);
	const CeilingPlan ceilings(plan);
	const std::vector<CeilingArch> arches = ceilings.listArches();
	const auto find = [&](int x, int z, int direction) {
		const auto found = std::find_if(arches.begin(), arches.end(), [&](const CeilingArch& arch) { return arch.cell == cellAt(plan, x, z) && arch.direction == direction; });
		return found == arches.end() ? CeilingArch{-1} : *found;
	};
	for (int x = 0; x < 3; ++x) {
		const CeilingArch arch = find(x, 0, South);
		CAPTURE(x);
		REQUIRE(arch.cell >= 0);
		CHECK(arch.span == 3);
		CHECK(arch.place == x);
		CHECK(arch.hasLowPilaster == (x == 0));
		CHECK(arch.hasHighPilaster == (x == 2));
		CHECK_FALSE(arch.isVaulted);
	}
	CHECK(find(0, 0, East).cell < 0); // a lo largo no hay
	CHECK(find(3, 2, East).span == 1);
	CHECK(find(3, 2, East).hasLowPilaster);
	CHECK(find(3, 2, East).hasHighPilaster);
	// Sube hacia el centro, y casa con el trozo de al lado.
	const CeilingArch west = find(0, 0, South);
	const CeilingArch middle = find(1, 0, South);
	CHECK(ceilings.archAt(west, 0) < ceilings.archAt(west, 0.5));
	CHECK(ceilings.archAt(west, 1) == doctest::Approx(ceilings.archAt(middle, 0)));
	CHECK(ceilings.archAt(middle, 0.25) == doctest::Approx(ceilings.archAt(middle, 0.75)));
	// Una puerta secreta no lleva pilastra al lado, que se quedaría en el aire al abrirse.
	plan.doors.push_back(doorAt(plan.layout, cellAt(plan, 3, 2), East, true));
	const CeilingPlan hidden(plan);
	for (const CeilingArch& arch : hidden.listArches()) {
		CHECK_FALSE((arch.cell == cellAt(plan, 3, 2) && arch.direction == East));
		if (arch.cell == cellAt(plan, 2, 2) && arch.direction == East) {
			CHECK(arch.hasLowPilaster);
		}
	}
	CHECK(hidden.isWall(cellAt(plan, 3, 2), East));
}

TEST_CASE("Techos con forma: la bóveda casa de una celda a otra") {
	Blueprint plan = createHouse();
	paintAll(plan, CeilingShape::Vault);
	const CeilingPlan ceilings(plan);
	const Maze& maze = plan.layout;
	for (int cell = 0; cell < maze.cellCount(); ++cell) {
		for (int step = 0; step <= 10; ++step) {
			const double along = step / 10.0;
			CAPTURE(cell);
			CAPTURE(along);
			if (maze.hasLink(cell, East)) {
				CHECK(ceilings.vaultAt(cell, 1, along) == doctest::Approx(ceilings.vaultAt(maze.neighborOf(cell, East), 0, along)));
			}
			if (maze.hasLink(cell, South)) {
				CHECK(ceilings.vaultAt(cell, along, 1) == doctest::Approx(ceilings.vaultAt(maze.neighborOf(cell, South), along, 0)));
			}
		}
	}
	// En el pasillo baja hacia sus dos paredes, y a lo largo es igual.
	const int corridor = cellAt(plan, 4, 2);
	CHECK(ceilings.vaultAt(corridor, 0.5, 0.05) < ceilings.vaultAt(corridor, 0.5, 0.5));
	CHECK(ceilings.vaultAt(corridor, 0.1, 0.3) == doctest::Approx(ceilings.vaultAt(corridor, 0.9, 0.7)));
	// En el cruce, solo hacia las esquinas.
	const int crossing = cellAt(plan, 6, 2);
	CHECK(ceilings.vaultAt(crossing, 0.05, 0.05) < 0.9);
	CHECK(ceilings.vaultAt(crossing, 0.05, 0.5) == doctest::Approx(ceilings.vaultAt(crossing, 0.5, 0.5)));
}

TEST_CASE("Techos con forma: no llegan a los ojos del jugador") {
	for (const int raise : {0, 1, 2}) {
		for (const CeilingShape shape : {CeilingShape::Beams, CeilingShape::Arches, CeilingShape::Vault}) {
			Blueprint plan = createHouse();
			for (const int z : {1, 2}) {
				for (int x = 0; x < 5; ++x) {
					setRaise(plan.layout, cellAt(plan, x, z), raise);
				}
			}
			paintAll(plan, shape);
			const CeilingPlan ceilings(plan);
			const auto check = [&](int cell, double fromWall, double height) {
				CAPTURE(raise);
				CAPTURE(cell);
				CAPTURE(fromWall);
				if (fromWall >= kFlyBody.side) {
					CHECK(height > 1 - kFlyBody.above);
				}
				if (fromWall >= kWalkBody.side - 0.061) { // contra una pared se acerca un poco más: 0.12
					const double highest = plan.layout.raiseAt(cell) > 0 ? 1 - kWalkBody.above : 0.75; // lo que sube de un salto
					CHECK(height >= highest - 0.002);
				}
			};
			for (const CeilingArch& arch : ceilings.listArches()) {
				for (double along = 0.02; along < 1; along += 0.02) {
					const double low = arch.hasLowPilaster ? along : 1;
					const double high = arch.hasHighPilaster ? 1 - along : 1;
					check(arch.cell, std::min(low, high), ceilings.archAt(arch, along));
				}
			}
			for (int cell = 0; cell < plan.layout.cellCount() && shape == CeilingShape::Vault; ++cell) {
				for (double x = 0.02; x < 1 && fitsCeilingShape(plan, cell); x += 0.04) {
					for (double z = 0.02; z < 1; z += 0.04) {
						// De las paredes y también de las esquinas: el cuerpo choca con ellas.
						const int sideX = x > 0.5 ? East : West;
						const int sideZ = z > 0.5 ? South : North;
						const double fromX = std::min(x, 1 - x);
						const double fromZ = std::min(z, 1 - z);
						const bool isWalledX = ceilings.isWall(cell, sideX);
						const bool isWalledZ = ceilings.isWall(cell, sideZ);
						const bool isCorner = !isWalledX && !isWalledZ && (ceilings.isWall(plan.layout.neighborOf(cell, sideX), sideZ) || ceilings.isWall(plan.layout.neighborOf(cell, sideZ), sideX));
						check(cell, std::min({isWalledX ? fromX : 1.0, isWalledZ ? fromZ : 1.0, isCorner ? std::max(fromX, fromZ) : 1.0}), ceilings.vaultAt(cell, x, z));
					}
				}
			}
			CHECK(1 - kBeamDepth > 1 - kWalkBody.above);
		}
	}
}

TEST_CASE("Techos con forma: se dibujan dentro de su celda") {
	Blueprint plan = createHouse();
	const std::vector<float> plain = buildProps(plan);
	CHECK(buildVaults(plan).empty());
	for (const CeilingShape shape : {CeilingShape::Beams, CeilingShape::Arches, CeilingShape::Vault}) {
		paintAll(plan, shape);
		std::vector<float> values = buildProps(plan);
		const std::vector<float> vaults = buildVaults(plan);
		CAPTURE(static_cast<int>(shape));
		CHECK(values.size() > plain.size());
		CHECK(vaults.empty() == (shape != CeilingShape::Vault));
		values.insert(values.end(), vaults.begin(), vaults.end());
		constexpr std::size_t kNumbers = 10; // por vértice: posición, normal, color y luz
		bool isRight = true;
		for (std::size_t i = plain.size(); i + kNumbers <= values.size(); i += kNumbers) {
			isRight = isRight && values[i] > -0.001f && values[i] < 9.001f && values[i + 1] > -0.001f && values[i + 1] < 1.001f;
			isRight = isRight && std::abs(std::hypot(values[i + 3], values[i + 4], values[i + 5]) - 1) < 0.001f;
		}
		CHECK(isRight);
	}
}

TEST_CASE("Techos con forma: se guardan en el fichero") {
	Blueprint plan = createHouse();
	CHECK(writeBlueprint(plan).find("vaults") == std::string::npos);
	plan.ceilings[cellAt(plan, 0, 0)] = CeilingShape::Beams;
	plan.ceilings[cellAt(plan, 4, 2)] = CeilingShape::Arches;
	plan.ceilings[cellAt(plan, 6, 2)] = CeilingShape::Vault;
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("vaults 1\nb........\n.........\n....a.v..\n") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->ceilings == plan.ceilings);
	CHECK(writeBlueprint(*read) == text);
	// Dentro de la piedra no puede haber ninguno.
	std::string wrong = text;
	wrong.replace(wrong.find("vaults 1\nb..."), 13, "vaults 1\nb..v");
	CHECK_FALSE(readBlueprint(wrong, error));
	CHECK(error.find("vaults") != std::string::npos);
}

TEST_CASE("Techos con forma: el editor los pone y los quita") {
	Editor editor(createHouse());
	const auto shapeAt = [&](int x, int z) { return editor.blueprint().ceilings[cellAt(editor.blueprint(), x, z)]; };
	const auto drag = [&](std::initializer_list<std::pair<int, int>> cells, bool isErasing) {
		bool isFirst = true;
		for (const auto& [x, z] : cells) {
			const Spot spot = {cellAt(editor.blueprint(), x, z)};
			isFirst ? editor.press(spot, isErasing) : editor.drag(spot);
			isFirst = false;
		}
		editor.release();
	};
	editor.tool = Tool::Material;
	editor.material = Material::Castle;
	editor.ceiling = CeilingShape::Vault;
	const std::vector<Material> walls = editor.blueprint().materials;
	drag({{1, 2}, {2, 2}, {3, 2}, {3, 1}, {4, 2}}, false); // la del medio es de piedra: se la salta
	CHECK(shapeAt(1, 2) == CeilingShape::Vault);
	CHECK(shapeAt(4, 2) == CeilingShape::Vault);
	CHECK(shapeAt(3, 1) == CeilingShape::Flat);
	CHECK(editor.blueprint().materials == walls);
	drag({{2, 2}}, true);
	CHECK(shapeAt(2, 2) == CeilingShape::Flat);
	editor.undo();
	CHECK(shapeAt(2, 2) == CeilingShape::Vault);

	// Al cambiar las medidas y al copiar van con su celda.
	editor.resize({10, 2, 5});
	CHECK(shapeAt(3, 2) == CeilingShape::Vault);
	CHECK(shapeAt(9, 2) == CeilingShape::Flat);
	// Con una subida deja de haber techo.
	editor.tool = Tool::Hatch;
	editor.way = kLadderWay;
	drag({{1, 2}}, false);
	CHECK(editor.blueprint().layout.hasLink(cellAt(editor.blueprint(), 1, 2), Up));
	CHECK(shapeAt(1, 2) == CeilingShape::Flat);
	CHECK(shapeAt(3, 2) == CeilingShape::Vault);

	// Después de las paredes, la siguiente opción es el primer techo.
	editor.tool = Tool::Material;
	editor.ceiling = CeilingShape::Flat;
	editor.material = kCellMaterials[std::size(kCellMaterials) - 1];
	for (const CeilingShape shape : {CeilingShape::Beams, CeilingShape::Arches, CeilingShape::Vault, CeilingShape::Flat}) {
		editor.chooseNextOption();
		CHECK(editor.ceiling == shape);
	}
	CHECK(editor.material == kCellMaterials[0]);
}
