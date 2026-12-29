#include "core/bent_wall.h"
#include "core/level.h"
#include "core/random.h"
#include "editor/block.h"
#include "editor/editor.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <tuple>

using namespace meshmaze;

namespace {

// El mismo plano con las listas en orden: al pegar, lo pegado pasa al final.
Blueprint inOrder(Blueprint plan) {
	const auto sort = [](auto& things, auto sideOf) {
		std::sort(things.begin(), things.end(), [&](const auto& a, const auto& b) { return std::pair(a.cell, sideOf(a)) < std::pair(b.cell, sideOf(b)); });
	};
	const auto directionOf = [](const auto& thing) { return thing.direction; };
	std::sort(plan.crystals.begin(), plan.crystals.end());
	sort(plan.items, [](const ItemPlan&) { return 0; });
	sort(plan.doors, directionOf);
	sort(plan.windows, directionOf);
	sort(plan.traps, directionOf);
	sort(plan.rafts, [](const RaftPlan& raft) { return raft.end; });
	sort(plan.signs, [](const SignPlan& sign) { return sign.wall; });
	sort(plan.triggers, [](const TriggerPlan& trigger) { return std::tuple(trigger.cell, trigger.target, trigger.effect); });
	sort(plan.sounds, [](const SoundPlan&) { return 0; });
	if (plan.props) {
		sort(*plan.props, [](const Prop& prop) { return prop.wall; });
	}
	if (plan.characters) {
		sort(*plan.characters, [](const CharacterPlan&) { return 0; });
	}
	return plan;
}

BlockArea randomArea(const Cell& size, Random& random) {
	const int floor = random.below(size[1]);
	return areaBetween({random.below(size[0]), floor, random.below(size[2])}, {random.below(size[0]), floor, random.below(size[2])});
}

// Un plano con de todo en una esquina de 3 x 2.
Blueprint createSample() {
	Blueprint plan = createEmptyBlueprint({7, 2, 6});
	const auto at = [&](int x, int z) { return plan.layout.indexOf({x, 0, z}); };
	plan.layout.start = at(6, 5);
	setLink(plan.layout, at(0, 0), East, true);
	setLink(plan.layout, at(1, 0), South, true);
	setLink(plan.layout, at(2, 0), South, true);
	setLink(plan.layout, at(2, 1), East, true); // sale del trozo
	plan.doors.push_back(doorAt(plan.layout, at(1, 0), South, true));
	plan.windows.push_back(windowAt(plan.layout, at(0, 1), West));
	plan.traps.push_back({at(0, 0), East});
	plan.materials[at(1, 0)] = Material::Metal;
	plan.lights[at(2, 0)] = Light::Dark;
	plan.waters[at(1, 1)] = Water::Deep;
	plan.currents[at(1, 1)] = North;
	plan.crystals = {at(2, 1)};
	plan.items = {{ItemKind::Medikit, at(0, 1)}};
	plan.props = std::vector<Prop>{{PropKind::Barrel, at(0, 0), North, 1}};
	plan.characters = std::vector<CharacterPlan>{{CharacterKind::Explorer, at(1, 0)}};
	return plan;
}

} // namespace

TEST_CASE("Un trozo de cualquier nivel: cuatro giros o dos reflejos lo dejan igual, y pegado en su sitio no cambia nada") {
	Random random("trozos");
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		const Blueprint plan = createBlueprint(level);
		for (int i = 0; i < 4; ++i) {
			const BlockArea area = randomArea(plan.layout.size, random);
			const Blueprint block = copyBlock(plan, area);
			CHECK(turnBlock(turnBlock(turnBlock(turnBlock(block)))) == block);
			CHECK(mirrorBlock(mirrorBlock(block)) == block);
			// Reflejar y girar es lo mismo que girar tres veces y reflejar.
			CHECK(turnBlock(mirrorBlock(block)) == mirrorBlock(turnBlock(turnBlock(turnBlock(block)))));
			Blueprint again = plan;
			pasteBlock(again, block, area.corner);
			CHECK(inOrder(again) == inOrder(plan));
		}
	}
}

TEST_CASE("Al girar y al reflejar, cada cosa va a su sitio y mira hacia donde toca") {
	const Blueprint block = copyBlock(createSample(), {{0, 0, 0}, 3, 2});
	const Blueprint mirrored = mirrorBlock(block);
	const auto at = [&](int x, int z) { return mirrored.layout.indexOf({x, 0, z}); };
	CHECK(mirrored.layout.hasLink(at(2, 0), West));
	CHECK(mirrored.findDoor(at(1, 0), South)->isSecret);
	CHECK(mirrored.findWindow(at(2, 1), East));
	CHECK(mirrored.traps[0] == TrapPlan{at(2, 0), West});
	CHECK(mirrored.currents[at(1, 1)] == North);
	CHECK(mirrored.crystals == std::vector<int>{at(0, 1)});

	const Blueprint turned = turnBlock(block); // de 3 x 2 pasa a 2 x 3: lo de arriba queda a la derecha
	const auto there = [&](int x, int z) { return turned.layout.indexOf({x, 0, z}); };
	CHECK(turned.layout.size == Cell{2, 1, 3});
	CHECK(turned.layout.hasLink(there(1, 0), South));
	CHECK(turned.findDoor(there(1, 1), West)->isSecret);
	CHECK(turned.findWindow(there(0, 0), North));
	CHECK(turned.traps[0] == TrapPlan{there(1, 0), South});
	CHECK(turned.currents[there(0, 1)] == East);
	CHECK(turned.lights[there(1, 2)] == Light::Dark);
	CHECK((*turned.props)[0] == Prop{PropKind::Barrel, there(1, 0), East, 1});
	CHECK((*turned.characters)[0].cell == there(1, 1));
}

TEST_CASE("Pegar no toca los pasos de alrededor, lo que es único ni las puertas de color, y lo que se sale se pierde") {
	Blueprint plan = createSample();
	const Blueprint block = copyBlock(plan, {{0, 0, 0}, 3, 2});
	const auto at = [&](int x, int z) { return plan.layout.indexOf({x, 0, z}); };
	plan.items.push_back({ItemKind::Idol, at(5, 4)}); // donde caería el cristal
	plan.guards.push_back({at(4, 3)});
	plan.crystals.push_back(at(3, 3));
	setLink(plan.layout, at(2, 3), East, true);
	setLink(plan.layout, at(4, 3), East, true);
	plan.locks[0].cell = at(4, 3); // en el bloque, ahí hay una pared
	pasteBlock(plan, block, {3, 0, 3});
	CHECK(plan.layout.hasLink(at(2, 3), East));
	CHECK(plan.layout.hasLink(at(3, 3), East));
	CHECK(plan.findDoor(at(4, 3), South)->isSecret);
	CHECK(plan.layout.hasLink(at(4, 3), East));
	CHECK(plan.locks[0].hasDoor());
	CHECK(plan.idolCell() == at(5, 4));
	CHECK(plan.guards.size() == 1);
	CHECK(plan.crystals == std::vector<int>{at(2, 1)}); // el que había se ha ido, y el copiado no cabe
	CHECK(plan.waters[at(4, 4)] == Water::Deep);

	const Blueprint before = plan;
	pasteBlock(plan, block, {-2, 1, 5}); // solo cabe la celda de arriba a la derecha
	int changed = 0;
	for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
		changed += plan.lights[cell] != before.lights[cell];
	}
	CHECK(changed == 1);
	CHECK(plan.lights[plan.layout.indexOf({0, 1, 5})] == Light::Dark);
}

TEST_CASE("En el editor se elige arrastrando, cada clic pega una copia y todo se deshace paso a paso") {
	Editor editor(createSample());
	const auto at = [&](int x, int z) { return editor.blueprint().layout.indexOf({x, 0, z}); };
	const auto click = [&](int cell, bool isErasing = false) {
		editor.press({cell, -1}, isErasing);
		editor.release();
	};
	editor.tool = Tool::Block;
	CHECK_FALSE(editor.copySelection());
	editor.startPasting();
	CHECK_FALSE(editor.isPasting()); // no hay nada que pegar

	editor.press({at(2, 1), -1}, false);
	editor.drag({at(0, 0), -1});
	editor.release();
	CHECK(editor.selection() == BlockArea{{0, 0, 0}, 3, 2});
	CHECK_FALSE(editor.canUndo()); // elegir no cambia nada
	REQUIRE(editor.copySelection());

	editor.startPasting();
	CHECK(editor.pasteArea(at(4, 3)) == BlockArea{{3, 0, 3}, 3, 2});
	const Blueprint expected = editor.pastedAt(at(4, 3));
	CHECK_FALSE(editor.hasChanges());
	click(at(4, 3));
	CHECK(editor.blueprint() == expected);
	CHECK(editor.blueprint().crystals.size() == 2);
	editor.press({at(4, 1), -1}, false); // arrastrando se lleva a otro sitio, sin dejar rastro
	editor.drag({at(2, 3), -1});
	editor.drag({at(5, 1), -1});
	editor.release();
	CHECK(editor.blueprint().crystals.size() == 3);
	editor.undo();
	CHECK(editor.blueprint() == expected);

	click(at(0, 0), true);
	CHECK_FALSE(editor.isPasting());
	REQUIRE(editor.selection()); // lo elegido sigue ahí
	editor.wipeSelection();
	CHECK(editor.blueprint().layout.linkCount(at(1, 0)) == 0);
	CHECK(editor.blueprint().crystals.size() == 1);
	CHECK(editor.blueprint().materials[at(1, 0)] == Material::Metal);
	editor.undo();
	editor.undo();
	CHECK(editor.blueprint() == createSample());

	editor.resize({2, 1, 2});
	CHECK_FALSE(editor.selection()); // ya no cabe
	editor.undo();
	click(at(0, 0), true);
	CHECK_FALSE(editor.selection());
}

TEST_CASE("Una plataforma va con el trozo si cabe entera, y al pegar encima solo se queda si aún puede pasar") {
	Blueprint plan = createEmptyBlueprint({6, 1, 3});
	plan.gravity = true;
	for (int x = 0; x < 5; ++x) {
		setLink(plan.layout, x, East, true);
		plan.burning[x] = true;
	}
	plan.rafts = {{0, 4}};
	CHECK(copyBlock(plan, {{0, 0, 0}, 3, 1}).rafts.empty());
	const Blueprint whole = copyBlock(plan, {{0, 0, 0}, 5, 1});
	CHECK(whole.rafts == plan.rafts);
	CHECK(turnBlock(whole).rafts == std::vector<RaftPlan>{{0, 4}}); // ahora, hacia el sur
	CHECK(mirrorBlock(whole).rafts == std::vector<RaftPlan>{{4, 0}});

	Blueprint same = plan;
	pasteBlock(same, copyBlock(plan, {{1, 0, 0}, 2, 1}), {1, 0, 0}); // solo un trozo, y sigue quemando
	CHECK(same.rafts == plan.rafts);
	Blueprint cold = plan;
	pasteBlock(cold, copyBlock(plan, {{0, 0, 1}, 2, 1}), {1, 0, 0});
	CHECK(cold.rafts.empty());
	Blueprint wiped = plan;
	wipeBlock(wiped, {{4, 0, 0}, 1, 1});
	CHECK(wiped.rafts.empty());
}

TEST_CASE("Al vaciar un trozo se enderezan sus esquinas, menos las que aún usa otra pared") {
	Blueprint plan = createEmptyBlueprint({8, 2, 8});
	Maze& maze = plan.layout;
	for (int z = 2; z < 6; ++z) {
		for (int x = 2; x < 6; ++x) {
			setLink(maze, maze.indexOf({x, 0, z}), East, x < 5);
			setLink(maze, maze.indexOf({x, 0, z}), South, z < 5);
		}
	}
	const BlockArea room = {{2, 0, 2}, 4, 4};
	roundRoom(plan, maze.indexOf({2, 0, 2}), maze.indexOf({5, 0, 5}));
	REQUIRE(maze.bendAt(2, 2) != Bend{});
	REQUIRE(maze.bendAt(6, 6) != Bend{});

	Blueprint wiped = plan;
	wipeBlock(wiped, room);
	CHECK(wiped.layout.bends.empty());

	setLink(maze, maze.indexOf({5, 1, 5}), East, true); // un pasillo de la planta de encima
	wiped = plan;
	wipeBlock(wiped, room);
	CHECK(wiped.layout.bendAt(2, 2) == Bend{});
	CHECK(wiped.layout.bendAt(6, 6) == plan.layout.bendAt(6, 6));
}
