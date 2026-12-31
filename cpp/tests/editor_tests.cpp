#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/fire.h"
#include "core/lift.h"
#include "core/outdoors.h"
#include "core/random.h"
#include "core/session.h"
#include "core/teleport.h"
#include "editor/editor.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <functional>
#include <tuple>

using namespace meshmaze;

namespace {

// Un editor con un plano vacío y atajos para dar trazos.
struct Desk {
	Editor editor;

	explicit Desk(const Cell& size) : editor(createEmptyBlueprint(size)) {}

	const Blueprint& plan() const { return editor.blueprint(); }
	const Maze& maze() const { return plan().layout; }
	int at(int x, int y, int z) const { return maze().indexOf({x, y, z}); }

	void click(Tool tool, const Spot& spot, bool isErasing = false) {
		editor.tool = tool;
		editor.press(spot, isErasing);
		editor.release();
	}
	void draw(Tool tool, std::initializer_list<int> cells, bool isErasing = false) {
		editor.tool = tool;
		editor.press({*cells.begin(), -1}, isErasing);
		for (const int cell : cells) {
			editor.drag({cell, -1});
		}
		editor.release();
	}
};

// Lo que tiene que cumplir cualquier plano, se le haga lo que se le haga.
bool isSound(const Blueprint& plan) {
	const Maze& maze = plan.layout;
	const int count = maze.cellCount();
	const auto isInside = [&](int cell) { return cell >= 0 && cell < count; };
	std::vector<int> things = plan.crystals; // una sola cosa por celda
	things.push_back(maze.start);
	things.push_back(maze.exit);
	if (plan.flashlight >= 0) {
		things.push_back(plan.flashlight);
	}
	for (const ItemPlan& item : plan.items) {
		things.push_back(item.cell);
	}
	bool haveFloor = true;
	for (const TeleportPlan& pair : plan.teleports) {
		for (const int cell : {pair.one, pair.other}) {
			if (cell >= 0) {
				things.push_back(cell);
				haveFloor = haveFloor && isInside(cell) && fitsTeleport(plan, cell);
			}
		}
	}
	for (int cell = 0; cell < count; ++cell) {
		haveFloor = haveFloor && (!plan.burning[cell] || fitsFire(plan, cell));
	}
	for (const int cell : plan.lifts) {
		haveFloor = haveFloor && isInside(cell) && fitsLift(plan, cell) && std::count(plan.lifts.begin(), plan.lifts.end(), cell) == 1;
	}
	bool isRight = isValidSize(maze.size) && static_cast<int>(plan.materials.size()) == count && static_cast<int>(plan.foggy.size()) == count &&
				   static_cast<int>(plan.lights.size()) == count &&
				   static_cast<int>(maze.links.size()) == count && maze.start != maze.exit && haveFloor;
	for (const LockPlan& lock : plan.locks) {
		if (lock.hasKey()) {
			things.push_back(lock.keyCell);
		}
		isRight = isRight && (!lock.hasDoor() || (isInside(lock.cell) && maze.hasLink(lock.cell, lock.direction)));
	}
	for (const DoorPlan& door : plan.doors) {
		// Cada puerta tapa un paso que existe, y no hay dos en el mismo sitio.
		isRight = isRight && isInside(door.cell) && maze.hasLink(door.cell, door.direction) && door == doorAt(maze, door.cell, door.direction, door.isSecret, door.isCracked, door.isAmbush) &&
				  !(door.isCracked && door.isAmbush) && (!door.isSecret || axisOf(door.direction) != 1) &&
				  std::count_if(plan.doors.begin(), plan.doors.end(), [&](const DoorPlan& other) { return other.cell == door.cell && other.direction == door.direction; }) == 1 &&
				  std::none_of(plan.locks.begin(), plan.locks.end(), [&](const LockPlan& lock) { return lock.isAt(maze, door.cell, door.direction); });
	}
	for (const WindowPlan& window : plan.windows) {
		isRight = isRight && isInside(window.cell) && !maze.hasLink(window.cell, window.direction); // donde hay pared
	}
	std::sort(things.begin(), things.end());
	isRight = isRight && std::all_of(things.begin(), things.end(), isInside) &&
			  std::adjacent_find(things.begin(), things.end()) == things.end();
	std::vector<int> homes;
	for (const GuardPlan& guard : plan.guards) {
		homes.push_back(guard.cell);
		isRight = isRight && isInside(guard.cell) && guard.cell != maze.start &&
				  std::all_of(guard.route.begin(), guard.route.end(), isInside);
	}
	std::sort(homes.begin(), homes.end());
	isRight = isRight && std::adjacent_find(homes.begin(), homes.end()) == homes.end() &&
			  homes.size() <= static_cast<std::size_t>(kMaxPlacedGuards);
	// Los objetos, cada uno en una pared en la que quepa.
	const std::vector<Prop> props = propsOf(plan);
	const std::vector<std::uint8_t> airs = listAirs(maze, plan.materials);
	std::vector<int> walls;
	for (const Prop& prop : props) {
		walls.push_back(prop.cell * kDirectionCount + prop.wall);
		isRight = isRight && isInside(prop.cell) && fitsProp(maze, prop, airs) && prop.variant < countVariants(prop.kind);
	}
	std::sort(walls.begin(), walls.end());
	isRight = isRight && std::adjacent_find(walls.begin(), walls.end()) == walls.end();
	// Y los personajes, en celdas distintas en las que quepan.
	const std::vector<CharacterPlan> characters = charactersOf(plan);
	std::vector<int> spots;
	for (const CharacterPlan& character : characters) {
		spots.push_back(character.cell);
		isRight = isRight && isInside(character.cell) && fitsCharacter(plan, character.cell);
	}
	std::sort(spots.begin(), spots.end());
	isRight = isRight && static_cast<int>(spots.size()) <= kMaxCharacters && std::adjacent_find(spots.begin(), spots.end()) == spots.end();
	for (int cell = 0; cell < count && isRight; ++cell) {
		for (int direction = 0; direction < kDirectionCount; ++direction) {
			const int beyond = maze.neighborOf(cell, direction);
			const bool isOpen = maze.hasLink(cell, direction);
			isRight = isRight && (!isOpen || (beyond >= 0 && maze.hasLink(beyond, oppositeOf(direction))));
		}
	}
	return isRight;
}

} // namespace

TEST_CASE("Arrastrar abre un pasillo, y con el botón derecho lo cierra") {
	Desk desk({4, 2, 4});
	desk.draw(Tool::Passage, {desk.at(0, 0, 0), desk.at(1, 0, 0), desk.at(1, 0, 1)});
	CHECK(desk.maze().hasLink(desk.at(0, 0, 0), East));
	CHECK(desk.maze().hasLink(desk.at(1, 0, 0), South));
	CHECK_FALSE(desk.maze().hasLink(desk.at(0, 0, 0), South));
	// Si el ratón se salta celdas, el pasillo sale seguido igual.
	desk.draw(Tool::Passage, {desk.at(0, 0, 3), desk.at(3, 0, 3)});
	CHECK(findPath(desk.maze(), desk.at(0, 0, 3), desk.at(3, 0, 3)).size() == 4);
	// Cambiando de planta a medio trazo, sube.
	desk.draw(Tool::Passage, {desk.at(3, 0, 3), desk.at(3, 1, 3)});
	CHECK(desk.maze().hasLink(desk.at(3, 0, 3), Up));
	desk.draw(Tool::Passage, {desk.at(0, 0, 3), desk.at(2, 0, 3)}, true);
	CHECK(findPath(desk.maze(), desk.at(0, 0, 3), desk.at(3, 0, 3)).empty());
	CHECK(desk.maze().hasLink(desk.at(2, 0, 3), East));
}

TEST_CASE("Una sala entera se abre arrastrando de esquina a esquina, sin puertas dentro, y con el botón derecho se rellena") {
	Desk desk({5, 2, 5});
	desk.draw(Tool::Passage, {desk.at(0, 0, 2), desk.at(2, 0, 2)});
	desk.editor.lock = kNoColor;
	desk.click(Tool::Lock, {desk.at(1, 0, 2), East});
	desk.click(Tool::Lock, {desk.at(0, 0, 2), East});
	REQUIRE(desk.plan().doors.size() == 2);
	const auto countLinks = [&] {
		int links = 0;
		for (int cell = 0; cell < desk.maze().cellCount(); ++cell) {
			links += desk.maze().linkCount(cell);
		}
		return links / 2;
	};
	desk.editor.digsRoom = true;
	desk.editor.tool = Tool::Passage;
	desk.editor.press({desk.at(3, 0, 3), -1}, false);
	CHECK_FALSE(desk.editor.roomArea());
	desk.editor.drag({desk.at(0, 0, 0), -1}); // se pasa de largo...
	desk.editor.drag({desk.at(1, 0, 1), -1}); // ...y vuelve: solo cuenta dónde está el ratón
	CHECK(desk.editor.roomArea() == BlockArea{{1, 0, 1}, 3, 3});
	desk.editor.release();
	CHECK_FALSE(desk.editor.roomArea());
	CHECK(countLinks() == 12 + 1); // los de una sala de 3 × 3, y el pasillo por el que se entra
	REQUIRE(desk.plan().doors.size() == 1); // la de la entrada se queda
	CHECK(desk.plan().findDoor(desk.at(0, 0, 2), East));
	// Un clic junto a una pared la quita, como con los pasillos; en medio de la celda no hace nada.
	desk.click(Tool::Passage, {desk.at(3, 0, 3), East});
	CHECK(desk.maze().hasLink(desk.at(3, 0, 3), East));
	desk.click(Tool::Passage, {desk.at(3, 0, 3), -1});
	CHECK(countLinks() == 14);
	desk.draw(Tool::Passage, {desk.at(1, 0, 1), desk.at(3, 0, 3)}, true);
	CHECK(countLinks() == 0);
	CHECK(desk.plan().doors.empty());
	desk.editor.undo();
	CHECK(countLinks() == 14);
	CHECK(desk.plan().doors.size() == 1);
}

TEST_CASE("Un clic junto a una pared la quita y otro la vuelve a poner; en medio de la celda no hace nada") {
	Desk desk({3, 1, 3});
	const int cell = desk.at(1, 0, 1);
	desk.click(Tool::Passage, {cell, West});
	CHECK(desk.maze().hasLink(cell, West));
	desk.click(Tool::Passage, {cell, West});
	CHECK_FALSE(desk.maze().hasLink(cell, West));
	const int revision = desk.editor.revision();
	desk.editor.undo();
	desk.editor.undo();
	CHECK_FALSE(desk.editor.canUndo());
	desk.click(Tool::Passage, {cell, -1});
	desk.click(Tool::Passage, {desk.at(0, 0, 0), West}); // la pared de fuera no se toca
	CHECK_FALSE(desk.editor.canUndo());
	CHECK(desk.editor.revision() > revision);
}

TEST_CASE("Subidas, cristales y paredes se ponen arrastrando y se quitan igual") {
	Desk desk({4, 2, 2});
	desk.draw(Tool::Hatch, {desk.at(0, 0, 0), desk.at(2, 0, 0)});
	for (int x = 0; x < 3; ++x) {
		CHECK(desk.maze().hasLink(desk.at(x, 0, 0), Up));
	}
	desk.click(Tool::Hatch, {desk.at(3, 1, 0), -1}); // de la última planta no se sube
	CHECK_FALSE(desk.maze().hasLink(desk.at(3, 0, 0), Up));
	desk.click(Tool::Hatch, {desk.at(1, 1, 0), -1}, true); // desde arriba, se quita la bajada
	CHECK_FALSE(desk.maze().hasLink(desk.at(1, 0, 0), Up));

	desk.draw(Tool::Crystal, {desk.at(0, 0, 0), desk.at(3, 0, 0)});
	CHECK(desk.plan().crystals.size() == 3); // en el inicio no
	desk.draw(Tool::Crystal, {desk.at(1, 0, 0), desk.at(2, 0, 0)}, true);
	CHECK(desk.plan().crystals == std::vector<int>{desk.at(3, 0, 0)});

	desk.editor.material = Material::Wood;
	desk.draw(Tool::Material, {desk.at(0, 1, 0), desk.at(0, 1, 1)});
	CHECK(desk.plan().materials[desk.at(0, 1, 1)] == Material::Wood);
	desk.click(Tool::Material, {desk.at(0, 1, 1), -1}, true);
	CHECK(desk.plan().materials[desk.at(0, 1, 1)] == Material::Plain);
}

TEST_CASE("Armas y munición: van con los cristales, y en una celda solo cabe una cosa") {
	Desk desk({5, 1, 2});
	desk.editor.item = ItemKind::Pistol;
	desk.click(Tool::Crystal, {desk.at(1, 0, 0), -1});
	desk.editor.item = ItemKind::Ammo;
	desk.draw(Tool::Crystal, {desk.at(1, 0, 0), desk.at(2, 0, 0), desk.at(3, 0, 0)}); // la primera cambia lo que había
	CHECK(desk.plan().items == std::vector<ItemPlan>{{ItemKind::Ammo, 1}, {ItemKind::Ammo, 2}, {ItemKind::Ammo, 3}});
	desk.editor.item.reset();
	desk.click(Tool::Crystal, {desk.at(2, 0, 0), -1});
	CHECK(desk.plan().items.size() == 2);
	CHECK(desk.plan().crystals == std::vector<int>{2});
	desk.click(Tool::Crystal, {desk.at(3, 0, 0), -1}, true); // el botón derecho quita lo que haya
	desk.click(Tool::Crystal, {desk.at(2, 0, 0), -1}, true);
	CHECK(desk.plan().items == std::vector<ItemPlan>{{ItemKind::Ammo, 1}});
	CHECK(desk.plan().crystals.empty());
	desk.editor.undo();
	CHECK(desk.plan().crystals == std::vector<int>{2});
	desk.editor.resize({2, 1, 2});
	CHECK(desk.plan().items == std::vector<ItemPlan>{{ItemKind::Ammo, 1}});
	CHECK(desk.plan().crystals.empty());
}

TEST_CASE("El inicio se arrastra sin borrar lo que hay por el camino, y encima de la salida se cambian") {
	Desk desk({5, 1, 2});
	desk.click(Tool::Crystal, {desk.at(1, 0, 0), -1});
	desk.click(Tool::Crystal, {desk.at(3, 0, 0), -1});
	desk.draw(Tool::Start, {desk.at(0, 0, 0), desk.at(1, 0, 0), desk.at(2, 0, 0), desk.at(3, 0, 0)});
	CHECK(desk.maze().start == desk.at(3, 0, 0));
	CHECK(desk.plan().crystals == std::vector<int>{desk.at(1, 0, 0)}); // solo desaparece el de su celda
	const int exit = desk.maze().exit;
	desk.click(Tool::Start, {exit, -1});
	CHECK(desk.maze().start == exit);
	CHECK(desk.maze().exit == desk.at(3, 0, 0));
	desk.click(Tool::Exit, {desk.maze().exit, -1}, true); // siempre hay una salida
	desk.click(Tool::Guard, {desk.at(0, 0, 1), -1});
	desk.click(Tool::Start, {desk.at(0, 0, 1), -1}); // donde hay un vigilante, no
	CHECK(desk.maze().start == exit);
	CHECK(isSound(desk.plan()));
}

TEST_CASE("Vigilantes: se ponen, se eligen, se mueven y se les marca la ronda") {
	Desk desk({5, 1, 5});
	Editor& editor = desk.editor;
	desk.click(Tool::Guard, {desk.at(2, 0, 2), -1});
	REQUIRE(desk.plan().guards.size() == 1);
	CHECK(editor.guard() == 0);
	desk.click(Tool::Guard, {desk.at(3, 0, 3), -1}); // el elegido se cambia de sitio
	REQUIRE(desk.plan().guards.size() == 1);
	CHECK(desk.plan().guards[0].cell == desk.at(3, 0, 3));
	editor.selectGuard(1); // uno nuevo
	desk.draw(Tool::Guard, {desk.at(1, 0, 1), desk.at(2, 0, 1), desk.at(3, 0, 1)});
	REQUIRE(desk.plan().guards.size() == 2);
	CHECK(desk.plan().guards[1].cell == desk.at(3, 0, 1));

	editor.setPatrol(Patrol::Route);
	desk.click(Tool::Guard, {desk.at(0, 0, 4), -1});
	desk.draw(Tool::Guard, {desk.at(1, 0, 4), desk.at(2, 0, 4), desk.at(4, 0, 4)}); // el punto se lleva al sitio
	CHECK(desk.plan().guards[1].route == std::vector<int>{desk.at(0, 0, 4), desk.at(4, 0, 4)});
	desk.click(Tool::Guard, {desk.at(0, 0, 4), -1}, true);
	CHECK(desk.plan().guards[1].route == std::vector<int>{desk.at(4, 0, 4)});
	// Pulsar encima de otro lo elige sin cambiar nada; arrastrarlo lo mueve.
	desk.click(Tool::Guard, {desk.at(3, 0, 3), -1});
	CHECK(editor.guard() == 0);
	desk.draw(Tool::Guard, {desk.at(3, 0, 3), desk.at(2, 0, 3)});
	CHECK(desk.plan().guards[0].cell == desk.at(2, 0, 3));
	desk.draw(Tool::Guard, {desk.at(2, 0, 3), desk.at(3, 0, 1)}); // en la celda de otro no cabe
	CHECK(desk.plan().guards[0].cell == desk.at(2, 0, 3));
	desk.click(Tool::Guard, {desk.maze().start, -1}); // y en el inicio tampoco
	CHECK(desk.plan().guards[0].cell == desk.at(2, 0, 3));

	for (int number = 2; number < kMaxPlacedGuards; ++number) {
		editor.selectGuard(number);
		desk.click(Tool::Guard, {number < 7 ? desk.at(4, 0, number - 2) : desk.at(number - 6, 0, 0), -1});
	}
	editor.selectGuard(kMaxPlacedGuards); // no hay más sitio
	desk.click(Tool::Guard, {desk.at(1, 0, 2), -1});
	CHECK(desk.plan().guards.size() == static_cast<std::size_t>(kMaxPlacedGuards));
	desk.click(Tool::Guard, {desk.at(2, 0, 3), -1}, true);
	CHECK(desk.plan().guards.size() == static_cast<std::size_t>(kMaxPlacedGuards) - 1);
	CHECK(isSound(desk.plan()));
}

TEST_CASE("Una puerta va en un lado de la celda y abre el paso; su llave, en el medio") {
	Desk desk({4, 2, 2});
	Editor& editor = desk.editor;
	const int cell = desk.at(1, 0, 0);
	desk.click(Tool::Lock, {cell, East});
	desk.click(Tool::Lock, {cell, -1});
	CHECK(desk.plan().locks[0] == LockPlan{cell, East, cell});
	CHECK(desk.maze().hasLink(cell, East));
	// La misma puerta en otro sitio: se mueve. En la trampilla también vale.
	desk.click(Tool::Lock, {cell, Up});
	CHECK(desk.plan().locks[0].direction == Up);
	CHECK(desk.maze().hasLink(cell, East)); // el paso de antes sigue abierto
	// Otro color, en el mismo sitio desde el otro lado: lo sustituye.
	editor.lock = 2;
	desk.click(Tool::Lock, {desk.at(1, 1, 0), Down});
	CHECK_FALSE(desk.plan().locks[0].hasDoor());
	CHECK(desk.plan().locks[2].hasDoor());
	// Poner una pared se lleva la puerta.
	desk.click(Tool::Hatch, {cell, -1}, true);
	CHECK_FALSE(desk.plan().locks[2].hasDoor());
	// Una llave no quita el inicio ni la salida, y una cosa quita otra.
	desk.click(Tool::Lock, {desk.maze().start, -1});
	CHECK_FALSE(desk.plan().locks[2].hasKey());
	desk.click(Tool::Crystal, {cell, -1});
	CHECK_FALSE(desk.plan().locks[0].hasKey());
	desk.click(Tool::Lock, {cell, -1});
	CHECK(desk.plan().crystals.empty());
	desk.click(Tool::Lock, {cell, -1}, true);
	CHECK_FALSE(desk.plan().locks[2].hasKey());
}

TEST_CASE("Otro clic encima de una llave la cambia por una palanca, otro más le pone tiempo, otro la hace diana y otro la deja como estaba; al arrastrarla, no") {
	Desk desk({3, 1, 3});
	const LockPlan& lock = desk.plan().locks[1];
	desk.editor.lock = 1;
	desk.click(Tool::Lock, {desk.at(1, 0, 1), -1});
	CHECK_FALSE(lock.isLever);
	desk.click(Tool::Lock, {desk.at(1, 0, 1), -1});
	CHECK(lock.isLever);
	desk.draw(Tool::Lock, {desk.at(1, 0, 1), desk.at(2, 0, 1)});
	CHECK(lock.keyCell == desk.at(2, 0, 1));
	CHECK(lock.isLever);
	desk.editor.resize({4, 1, 3});
	CHECK(lock.isLever);
	CHECK_FALSE(lock.isTimed);
	desk.click(Tool::Lock, {desk.at(2, 0, 1), -1});
	CHECK(lock.isLever);
	CHECK(lock.isTimed);
	desk.click(Tool::Lock, {desk.at(2, 0, 1), -1});
	CHECK(lock.isLever);
	CHECK(lock.isTarget);
	CHECK_FALSE(lock.isTimed);
	desk.click(Tool::Lock, {desk.at(2, 0, 1), -1});
	CHECK_FALSE(lock.isTarget);
	CHECK_FALSE(lock.isLever);
	CHECK_FALSE(lock.isTimed);
	desk.click(Tool::Lock, {desk.at(2, 0, 1), -1});
	desk.click(Tool::Crystal, {desk.at(2, 0, 1), -1}); // lo que se pone encima la quita
	CHECK(lock == LockPlan{});
}

TEST_CASE("Objetos: se ponen en la pared que se señala, cambian de modelo y se quitan si se quedan sin ella") {
	Desk desk({3, 2, 3});
	const int cell = desk.at(1, 0, 1);
	desk.editor.prop = PropKind::Barrel;
	CHECK_FALSE(desk.plan().props); // hasta que se toca uno, se reparten solos
	desk.click(Tool::Prop, {cell, West});
	REQUIRE(desk.plan().props);
	REQUIRE(desk.plan().props->size() == 1);
	CHECK(desk.plan().props->front() == Prop{PropKind::Barrel, cell, West, 0});
	desk.click(Tool::Prop, {cell, West});
	CHECK(desk.plan().props->front().variant == 1);
	desk.editor.prop = PropKind::Picture;
	desk.click(Tool::Prop, {cell, West}); // otro encima lo cambia
	CHECK(desk.plan().props->front() == Prop{PropKind::Picture, cell, West, 0});
	desk.click(Tool::Prop, {cell, North});
	CHECK(desk.plan().props->size() == 2);
	CHECK(desk.plan().props->back().variant == 1); // no se repite el dibujo
	// Al abrir la pared, se va. Y al deshacer, vuelve.
	desk.click(Tool::Passage, {cell, West});
	CHECK(desk.plan().props->size() == 1);
	desk.editor.undo();
	CHECK(desk.plan().props->size() == 2);
	// Una planta no cabe sobre una trampilla.
	desk.click(Tool::Hatch, {desk.at(0, 0, 0), -1});
	desk.editor.prop = PropKind::Plant;
	desk.click(Tool::Prop, {desk.at(0, 1, 0), -1});
	CHECK(desk.plan().props->size() == 2);
	desk.click(Tool::Prop, {cell, North}, true);
	desk.click(Tool::Prop, {cell, -1}, true);
	CHECK(desk.plan().props->empty());
	desk.editor.setOwnProps(false);
	CHECK_FALSE(desk.plan().props);
	desk.editor.undo();
	CHECK(desk.plan().props->empty());
}

TEST_CASE("Luz: se pinta arrastrando, y la linterna va en una celda libre") {
	Desk desk({4, 1, 2});
	desk.editor.light = LightOption::Dark;
	desk.draw(Tool::Light, {desk.at(0, 0, 0), desk.at(3, 0, 0)});
	CHECK(std::count(desk.plan().lights.begin(), desk.plan().lights.end(), Light::Dark) == 4);
	desk.click(Tool::Light, {desk.at(1, 0, 0), -1}, true);
	CHECK(desk.plan().lights[desk.at(1, 0, 0)] == Light::Lit);
	desk.editor.light = LightOption::Flashlight;
	desk.click(Tool::Crystal, {desk.at(2, 0, 0), -1});
	desk.click(Tool::Light, {desk.at(2, 0, 0), -1});
	CHECK(desk.plan().flashlight == desk.at(2, 0, 0));
	CHECK(desk.plan().crystals.empty());
	desk.click(Tool::Light, {desk.maze().start, -1}); // el inicio no se quita
	CHECK(desk.plan().flashlight == desk.at(2, 0, 0));
	desk.click(Tool::Crystal, {desk.at(2, 0, 0), -1}); // y al revés igual
	CHECK(desk.plan().flashlight == -1);
}

TEST_CASE("Lámparas y apliques: se ponen con la luz, encendidos o apagados, y otro clic cambia el modelo") {
	Desk desk({3, 2, 3});
	const int cell = desk.at(1, 0, 1);
	desk.editor.setOwnProps(true);
	desk.editor.light = LightOption::Lamp;
	desk.click(Tool::Light, {cell, East}); // se señale lo que se señale, al techo
	const auto only = [&] {
		REQUIRE(desk.plan().props->size() == 1);
		return desk.plan().props->front();
	};
	CHECK(only() == Prop{PropKind::Lamp, cell, Up, 0});
	desk.click(Tool::Light, {cell, -1});
	CHECK(only().variant == 1);
	desk.editor.light = LightOption::LampOff;
	desk.click(Tool::Light, {cell, -1}); // el mismo modelo, apagado
	CHECK(only().variant == 1 + kLampModels);
	desk.click(Tool::Light, {cell, -1});
	CHECK(only().variant == 2 + kLampModels);
	desk.click(Tool::Hatch, {cell, -1}); // sin techo se cae
	CHECK(desk.plan().props->empty());
	desk.click(Tool::Light, {cell, -1});
	CHECK(desk.plan().props->empty());

	desk.editor.light = LightOption::Sconce;
	desk.click(Tool::Light, {cell, West});
	CHECK(only() == Prop{PropKind::Sconce, cell, West, 0});
	desk.click(Tool::Light, {cell, -1}, true);
	CHECK(desk.plan().props->empty());
	desk.editor.prop = PropKind::Drain;
	desk.click(Tool::Prop, {cell, North});
	CHECK(only().wall == Down);
	desk.click(Tool::Prop, {cell, -1}, true);
	CHECK(desk.plan().props->empty());
}

TEST_CASE("Puertas sin llave: tantas como se quiera, en cualquier lado, y ocupan el sitio de las de color") {
	Desk desk({3, 2, 3});
	const int cell = desk.at(1, 0, 1);
	desk.editor.lock = kNoColor;
	desk.click(Tool::Lock, {cell, East});
	desk.click(Tool::Lock, {cell, West});
	desk.click(Tool::Lock, {cell, Up});
	CHECK(desk.plan().doors == std::vector<DoorPlan>{{cell, East}, {desk.at(0, 0, 1), East}, {cell, Up}});
	CHECK(desk.maze().hasLink(cell, West)); // abre el paso, si no lo había
	desk.click(Tool::Lock, {desk.at(2, 0, 1), West}); // la misma, desde el otro lado
	CHECK(desk.plan().doors.size() == 3);
	desk.click(Tool::Lock, {cell, -1}); // sin señalar un lado no pone nada
	CHECK(desk.plan().doors.size() == 3);
	desk.editor.lock = 0;
	desk.click(Tool::Lock, {cell, East});
	CHECK(desk.plan().doors.size() == 2);
	CHECK(desk.plan().locks[0].isAt(desk.maze(), cell, East));
	desk.click(Tool::Lock, {cell, Up}, true);
	CHECK(desk.plan().doors.size() == 1);
	CHECK(desk.maze().hasLink(cell, Up)); // se quita la puerta, no el paso
	desk.click(Tool::Passage, {cell, West}); // y al cerrar el paso, la puerta se va con él
	CHECK(desk.plan().doors.empty());
	CHECK(desk.editor.undo() == desk.at(0, 0, 1));
	CHECK(desk.plan().doors.size() == 1);
}

TEST_CASE("Repetir el número de una herramienta recorre sus opciones y vuelve a la primera") {
	Desk desk({3, 1, 3});
	const std::pair<Tool, int> tools[] = {
		{Tool::Lock, kLockOptionCount}, {Tool::Material, static_cast<int>(std::size(kCellMaterials)) + kCeilingShapeCount - 1}, {Tool::Prop, kPropKindCount - kLampKindCount}, {Tool::Light, kLightOptionCount}, {Tool::Crystal, 1 + kItemKindCount}, {Tool::Hatch, kWayOptionCount}, {Tool::Passage, 2},
	};
	const auto options = [&] { return std::tuple(desk.editor.lock, desk.editor.material, desk.editor.ceiling, desk.editor.prop, desk.editor.light, desk.editor.item, desk.editor.way, desk.editor.digsRoom); };
	for (const auto& [tool, count] : tools) {
		desk.editor.tool = tool;
		desk.editor.light = LightOption::Lit;
		const auto first = options();
		for (int i = 1; i <= count; ++i) {
			desk.editor.chooseNextOption();
			CHECK((options() == first) == (i == count));
		}
		desk.editor.chooseNextOption();
		desk.editor.chooseNextOption(-1);
		CHECK(options() == first);
	}
}

TEST_CASE("Desde dentro se señala lo primero que corta la mirada: una pared, una puerta, el suelo o el techo") {
	Desk desk({4, 2, 3});
	desk.draw(Tool::Passage, {desk.at(0, 0, 1), desk.at(3, 0, 1)});
	const Vec3 eye = {0.5, 0.5, 1.5};
	CHECK(spotAhead(desk.plan(), eye, {1, 0, 0}) == Spot{desk.at(3, 0, 1), East});
	CHECK(spotAhead(desk.plan(), eye, {1, 0, 0}, 1) == Spot{desk.at(0, 0, 1), East}); // un paso abierto, el de su celda
	CHECK(spotAhead(desk.plan(), eye, {0, 0, -1}) == Spot{desk.at(0, 0, 1), North});
	CHECK(spotAhead(desk.plan(), eye, {0, 1, 0}) == Spot{desk.at(0, 0, 1), Up});
	CHECK(spotAhead(desk.plan(), eye, {1, -0.3, 0}) == Spot{desk.at(2, 0, 1), Down}); // el suelo, dos celdas más allá
	CHECK(spotAhead(desk.plan(), eye, {0, 0, 0}) == Spot{});
	desk.editor.lock = kNoColor;
	desk.click(Tool::Lock, {desk.at(1, 0, 1), East});
	CHECK(spotAhead(desk.plan(), eye, {1, 0, 0}) == Spot{desk.at(1, 0, 1), East}); // la puerta
	desk.click(Tool::Hatch, {desk.at(1, 0, 1), -1});
	CHECK(spotAhead(desk.plan(), eye, {1, 0.7, 0}) == Spot{desk.at(1, 1, 1), East}); // por la trampilla, la planta de arriba

	// En cualquier sitio y hacia cualquier lado, siempre hay algo delante, y la mirada llega hasta ahí.
	Random random("miradas");
	desk.editor.shufflePassages("miradas");
	for (int i = 0; i < 2000; ++i) {
		const auto any = [&](double from, double to) { return from + (to - from) * random.next(); };
		const Vec3 from = {any(0.05, 3.95), any(0.05, 1.95), any(0.05, 2.95)};
		const Vec3 aim = {any(-1, 1), any(-1, 1), any(-1, 1)};
		const Spot spot = spotAhead(desk.plan(), from, aim);
		REQUIRE(spot.cell >= 0);
		CHECK((!desk.maze().hasLink(spot.cell, spot.direction) || desk.plan().hasDoor(spot.cell, spot.direction)));
		const Cell cell = desk.maze().cellOf(spot.cell);
		const int axis = axisOf(spot.direction);
		const double reach = (cell[axis] + (signOf(spot.direction) > 0) - from[axis]) / aim[axis];
		CHECK(reach >= 0);
		for (int other = 0; other < 3; ++other) {
			const double at = from[other] + aim[other] * reach;
			CHECK((at > cell[other] - 1e-6 && at < cell[other] + 1 + 1e-6));
		}
	}
}

TEST_CASE("Deshacer y rehacer van trazo a trazo, y saben si queda algo sin guardar") {
	Desk desk({6, 1, 2});
	Editor& editor = desk.editor;
	CHECK_FALSE(editor.hasChanges());
	desk.draw(Tool::Passage, {desk.at(0, 0, 0), desk.at(5, 0, 0)}); // cinco pasos, un solo trazo
	const Blueprint drawn = desk.plan();
	desk.click(Tool::Crystal, {desk.at(2, 0, 0), -1});
	CHECK(editor.hasChanges());
	CHECK(editor.undo() == desk.at(2, 0, 0)); // dice dónde estaba lo deshecho
	CHECK(desk.plan() == drawn);
	editor.undo();
	CHECK_FALSE(editor.hasChanges());
	CHECK_FALSE(editor.canUndo());
	CHECK(editor.undo() == -1);
	editor.redo();
	CHECK(desk.plan() == drawn);
	editor.markSaved();
	editor.redo();
	CHECK(editor.hasChanges());
	editor.undo();
	CHECK_FALSE(editor.hasChanges());
	desk.click(Tool::Crystal, {desk.at(3, 0, 0), -1});
	CHECK_FALSE(editor.canRedo()); // un cambio nuevo olvida lo deshecho
	// Un clic que no cambia nada no cuenta.
	desk.click(Tool::Start, {desk.maze().start, -1});
	CHECK(editor.undo() == desk.at(3, 0, 0));
}

TEST_CASE("Cambiar las medidas conserva lo que cabe y deja el plano en orden") {
	const Blueprint before = createBlueprint({"x", "", "", 6, "medidas", true, false, Material::Mixed, 5, 3, 3});
	Editor editor(before);
	editor.resize({8, 7, 6});
	const Blueprint& plan = editor.blueprint();
	CHECK(isSound(plan));
	CHECK(plan.crystals.size() == before.crystals.size());
	for (int index = 0; index < before.layout.cellCount(); ++index) {
		const int moved = plan.layout.indexOf(before.layout.cellOf(index));
		REQUIRE(plan.layout.links[moved] == before.layout.links[index]);
		REQUIRE(plan.materials[moved] == before.materials[index]);
	}
	editor.resize({6, 6, 6});
	CHECK(plan.layout == before.layout);
	CHECK(plan.locks == before.locks);
	CHECK(plan.guards == before.guards);
	editor.resize({3, 1, 2});
	CHECK(isSound(plan));
	const Blueprint small = plan;
	editor.resize({1, 1, 2}); // no se admite
	CHECK(plan == small);
	editor.undo();
	CHECK(plan.layout == before.layout);
}

TEST_CASE("Los pasillos al azar respetan lo que ya hay puesto, y vaciar solo deja el nombre y las medidas") {
	Desk desk({7, 3, 5});
	Editor& editor = desk.editor;
	editor.setTexts("Prueba", "Un consejo");
	desk.click(Tool::Crystal, {desk.at(3, 1, 2), -1});
	desk.click(Tool::Lock, {desk.at(3, 1, 2), West});
	desk.click(Tool::Lock, {desk.at(1, 0, 0), -1});
	editor.shufflePassages("abc");
	CHECK(isSound(desk.plan()));
	CHECK(desk.plan().crystals.size() == 1);
	CHECK(desk.plan().locks[0].hasDoor());
	CHECK(findPath(desk.maze(), desk.maze().start, desk.maze().exit).size() > 1);
	editor.clear();
	CHECK(desk.plan().name == "Prueba");
	CHECK(desk.plan().crystals.empty());
	CHECK(desk.maze().size == Cell{7, 3, 5});
}

TEST_CASE("Personajes: se ponen, se cambian, se arrastran y se quitan") {
	Desk desk({6, 2, 3});
	desk.draw(Tool::Passage, {desk.at(0, 0, 0), desk.at(5, 0, 0), desk.at(5, 0, 2), desk.at(0, 0, 2)});
	desk.editor.setGravity(true);
	// Empiezan repartidos solos. Al pasar a mano se quedan los mismos.
	const std::vector<CharacterPlan> spread = charactersOf(desk.plan());
	REQUIRE(!spread.empty());
	desk.editor.setOwnCharacters(true);
	REQUIRE(desk.plan().characters);
	CHECK(*desk.plan().characters == spread);
	desk.editor.character = spread[0].kind;
	desk.click(Tool::Guard, {spread[0].cell, -1}, true);
	CHECK(desk.plan().characters->empty());

	const auto at = [&](int x, int z) { return Spot{desk.at(x, 0, z), -1}; };
	desk.editor.character = CharacterKind::Critter;
	desk.click(Tool::Guard, at(2, 0));
	desk.click(Tool::Guard, at(4, 0));
	CHECK(*desk.plan().characters == std::vector<CharacterPlan>{{CharacterKind::Critter, desk.at(2, 0, 0)}, {CharacterKind::Critter, desk.at(4, 0, 0)}});
	CHECK(desk.plan().guards.empty());
	// Encima de otro de otra clase, lo cambia.
	desk.editor.character = CharacterKind::Robot;
	desk.click(Tool::Guard, at(2, 0));
	CHECK(desk.plan().characters->front() == CharacterPlan{CharacterKind::Robot, desk.at(2, 0, 0)});
	// Arrastrarlo lo lleva, sin estropear a los que haya por el camino.
	desk.draw(Tool::Guard, {desk.at(2, 0, 0), desk.at(3, 0, 0), desk.at(4, 0, 0), desk.at(5, 0, 1)});
	CHECK(*desk.plan().characters == std::vector<CharacterPlan>{{CharacterKind::Robot, desk.at(5, 0, 1)}, {CharacterKind::Critter, desk.at(4, 0, 0)}});
	// En el inicio y la salida no caben, y si se les pone algo encima o se les quita el suelo, desaparecen.
	desk.click(Tool::Guard, {desk.maze().start, -1});
	CHECK(desk.plan().characters->size() == 2);
	desk.click(Tool::Crystal, at(5, 1));
	CHECK(*desk.plan().characters == std::vector<CharacterPlan>{{CharacterKind::Critter, desk.at(4, 0, 0)}});
	desk.editor.character = CharacterKind::Explorer;
	desk.click(Tool::Guard, {desk.at(3, 1, 0), -1});
	CHECK(desk.plan().characters->size() == 2);
	desk.click(Tool::Hatch, at(3, 0));
	CHECK(desk.plan().characters->size() == 1);
	desk.editor.undo();
	CHECK(desk.plan().characters->size() == 2);
	// Al encoger, los que quedan fuera se pierden.
	desk.editor.resize({4, 1, 3});
	CHECK(desk.plan().characters->empty());
	desk.editor.undo();
	desk.editor.setOwnCharacters(false);
	CHECK_FALSE(desk.plan().characters);
	CHECK(isSound(desk.plan()));

	// Repetir la tecla pasa por los vigilantes y por cada clase, y vuelve a empezar.
	desk.editor.character.reset();
	desk.editor.tool = Tool::Guard;
	std::vector<int> options;
	for (int i = 0; i < 4; ++i) {
		options.push_back(desk.editor.character ? static_cast<int>(*desk.editor.character) : -1);
		desk.editor.chooseNextOption();
	}
	CHECK(options == std::vector<int>{-1, 0, 1, 2});
	CHECK_FALSE(desk.editor.character);
}

TEST_CASE("Lo que sobra se quita con un clic desde la lista de fallos, y se puede deshacer") {
	Desk desk({5, 1, 5});
	desk.draw(Tool::Passage, {desk.at(0, 0, 0), desk.at(4, 0, 0), desk.at(4, 0, 4)});
	REQUIRE(checkBlueprint(desk.plan()).empty());
	const auto fixAll = [&] { // devuelve cuántos clics han hecho falta
		for (int clicks = 0;; ++clicks) {
			REQUIRE(clicks < 100);
			const std::vector<Problem> problems = checkBlueprint(desk.plan());
			const auto found = std::find_if(problems.begin(), problems.end(), [](const Problem& problem) { return problem.fix != nullptr; });
			if (found == problems.end()) {
				return clicks;
			}
			desk.editor.change(found->fix);
			REQUIRE(isSound(desk.plan()));
		}
	};
	const Blueprint before = desk.plan();
	desk.editor.lock = 0;
	desk.click(Tool::Lock, {desk.at(3, 0, 0), East}); // una puerta sin llave: es grave
	desk.editor.lock = 1;
	desk.click(Tool::Lock, {desk.at(2, 0, 0), -1}); // una llave sin puerta
	desk.click(Tool::Crystal, {desk.at(0, 0, 4), -1}); // dos cristales a los que no se llega: se quitan a la vez
	desk.click(Tool::Crystal, {desk.at(1, 0, 4), -1});
	desk.editor.item = ItemKind::Mask; // y dos caretas sin gas, que también
	desk.click(Tool::Crystal, {desk.at(1, 0, 0), -1});
	desk.click(Tool::Crystal, {desk.at(3, 0, 0), -1}); // antes de la puerta: si no, tampoco se llega
	REQUIRE(checkBlueprint(desk.plan()).size() == 4);
	CHECK(checkBlueprint(desk.plan())[0].isSerious);
	CHECK(fixAll() == 4);
	CHECK(checkBlueprint(desk.plan()).empty());
	CHECK(desk.plan() == before);
	desk.editor.undo();
	CHECK(checkBlueprint(desk.plan()).size() == 1);

	// Con vigilantes, el elegido sigue siendo uno de los que hay, o el siguiente.
	desk.editor.tool = Tool::Guard;
	desk.editor.selectGuard(0);
	desk.click(Tool::Guard, {desk.at(4, 0, 4), -1});
	desk.editor.selectGuard(desk.editor.guard() + 1);
	desk.editor.change([](Blueprint& plan) { plan.guards.clear(); });
	CHECK(desk.editor.guard() == 0);
}

TEST_CASE("Miles de órdenes al azar nunca dejan un plano imposible") {
	for (const char* seed : {"uno", "dos", "tres"}) {
		Random random(seed);
		Editor editor(createEmptyBlueprint({5, 2, 4}));
		for (int step = 0; step < 3000; ++step) {
			const int count = editor.blueprint().layout.cellCount();
			const auto anySpot = [&] { return Spot{random.below(count), random.below(kDirectionCount + 1) - 1}; };
			const int choice = random.below(30);
			if (choice == 0) {
				editor.resize({2 + random.below(6), 1 + random.below(3), 2 + random.below(6)});
			} else if (choice == 1) {
				editor.shufflePassages(std::to_string(step));
			} else if (choice == 2) {
				editor.setPatrol(static_cast<Patrol>(random.below(3)));
			} else if (choice == 24) {
				editor.setOwnProps(random.below(2) == 0);
			} else if (choice == 25) {
				editor.chooseNextOption();
			} else if (choice == 26) {
				editor.setOwnCharacters(random.below(2) == 0);
			} else if (choice == 27) { // copiar, o cortar, lo que se haya elegido con Tool::Block
				editor.tool = Tool::Block;
				if (editor.copySelection() && random.below(3) == 0) {
					editor.wipeSelection();
				}
			} else if (choice == 28) {
				editor.startPasting();
				random.below(2) == 0 ? editor.turnCopy() : editor.mirrorCopy();
			} else if (choice == 29) {
				editor.stopPasting();
			} else if (choice < 5) {
				editor.undo();
			} else if (choice < 7) {
				editor.redo();
			} else {
				editor.tool = static_cast<Tool>(random.below(kToolCount));
				editor.digsRoom = random.below(2) == 0;
				editor.lock = random.below(kLockOptionCount);
				editor.way = random.below(kWayOptionCount);
				editor.material = kCellMaterials[random.below(static_cast<int>(std::size(kCellMaterials)))];
				editor.prop = static_cast<PropKind>(random.below(kPropKindCount));
				editor.light = static_cast<LightOption>(random.below(kLightOptionCount));
				editor.item.reset();
				if (random.below(3) > 0) {
					editor.item = static_cast<ItemKind>(random.below(kItemKindCount));
				}
				editor.selectGuard(random.below(kMaxPlacedGuards + 1));
				editor.setGuardKind(static_cast<GuardKind>(random.below(kGuardKindCount)));
				editor.setGuardPresence(static_cast<Presence>(random.below(kPresenceCount)));
				editor.character.reset();
				if (random.below(2) == 0) {
					editor.character = static_cast<CharacterKind>(random.below(kCharacterKindCount));
				}
				editor.press(anySpot(), random.below(4) == 0);
				for (int i = random.below(5); i > 0; --i) {
					editor.drag(anySpot());
				}
				editor.release();
			}
			CAPTURE(step);
			CAPTURE(choice);
			REQUIRE(isSound(editor.blueprint()));
			if (step % 50 == 0) {
				// Se puede guardar, volver a leer, revisar y poner en marcha.
				std::string error;
				const auto copy = readBlueprint(writeBlueprint(editor.blueprint()), error);
				CAPTURE(error);
				REQUIRE(copy);
				CHECK(writeBlueprint(*copy) == writeBlueprint(editor.blueprint()));
				Editor fixed(*copy); // y todo lo que se puede quitar de un clic se acaba quitando
				for (int click = 0; click < 200; ++click) {
					const std::vector<Problem> problems = checkBlueprint(fixed.blueprint());
					const auto found = std::find_if(problems.begin(), problems.end(), [](const Problem& problem) { return problem.fix != nullptr; });
					if (found == problems.end()) {
						break;
					}
					REQUIRE(click < 199);
					const Blueprint old = fixed.blueprint();
					fixed.change(found->fix);
					CHECK_FALSE(fixed.blueprint() == old);
					REQUIRE(isSound(fixed.blueprint()));
				}
				Session session(*copy);
				session.step({1, 0, false, false}, 1.0 / 120);
			}
		}
		// Deshaciendo todo se vuelve al principio... si no hay más pasos de los que recuerda.
		while (editor.canUndo()) {
			editor.undo();
			REQUIRE(isSound(editor.blueprint()));
		}
	}
}

TEST_CASE("Pulsar un botón a mitad de un trazo lo termina, y se puede deshacer todo") {
	const std::function<void(Editor&)> actions[] = {
		[](Editor& editor) { editor.clear(); },
		[](Editor& editor) { editor.shufflePassages("trazo"); },
		[](Editor& editor) { editor.setGravity(!editor.blueprint().gravity); },
		[](Editor& editor) { editor.setPatrol(Patrol::Still); },
		[](Editor& editor) { editor.setTexts("Otro", ""); },
	};
	for (const auto& act : actions) {
		Desk desk({4, 2, 4});
		desk.click(Tool::Guard, {desk.at(2, 0, 2), -1});
		const Blueprint before = desk.plan();
		desk.editor.tool = Tool::Passage;
		desk.editor.press({desk.at(0, 0, 0), -1}, false);
		desk.editor.drag({desk.at(2, 0, 0), -1});
		act(desk.editor);
		CHECK_FALSE(desk.editor.isDrawing());
		desk.editor.release(); // el ratón se suelta después
		desk.editor.undo();
		REQUIRE(isSound(desk.plan()));
		CHECK(desk.maze().hasLink(0, East)); // primero se deshace el botón y luego el trazo
		desk.editor.undo();
		CHECK(desk.plan() == before);
	}
}

TEST_CASE("Un mueble grande cierra su celda, y al quitarlo se vuelve a abrir") {
	Desk desk({3, 1, 3});
	desk.editor.setGravity(true); // hace falta suelo
	desk.editor.tool = Tool::Passage;
	desk.editor.digsRoom = true;
	desk.editor.press({desk.at(0, 0, 0), -1}, false);
	desk.editor.drag({desk.at(2, 0, 2), -1});
	desk.editor.release();
	const int cell = desk.at(1, 0, 1);
	REQUIRE(desk.maze().linkCount(cell) == 4);
	const auto findCar = [&] {
		const std::vector<Prop> props = propsOf(desk.plan());
		const auto found = std::find_if(props.begin(), props.end(), [&](const Prop& prop) { return prop.cell == cell && prop.kind == PropKind::Car; });
		return found == props.end() ? std::nullopt : std::optional(*found);
	};
	desk.editor.prop = PropKind::Car;
	desk.click(Tool::Prop, {cell, -1});
	REQUIRE(findCar());
	CHECK(desk.maze().linkCount(cell) == 0);
	for (const int direction : {East, West, South, North}) {
		CHECK(desk.maze().hasLowWall(cell, direction));
	}
	const Prop first = *findCar();
	desk.click(Tool::Prop, {cell, -1}); // otro clic, el siguiente modelo
	REQUIRE(findCar());
	CHECK(findCar()->variant != first.variant);
	CHECK(findCar()->wall == first.wall);
	const Prop second = *findCar();
	const int side = second.wall == East ? South : East;
	desk.click(Tool::Prop, {cell, side}); // cerca de otra pared, lo gira
	REQUIRE(findCar());
	CHECK(findCar()->variant == second.variant);
	CHECK(findCar()->wall == side);
	desk.click(Tool::Prop, {desk.at(0, 0, 1), -1}); // y dos pueden ir juntos
	CHECK(desk.maze().linkCount(desk.at(0, 0, 1)) == 0);
	CHECK(isSound(desk.plan()));

	// Se guarda y se lee igual.
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(writeBlueprint(desk.plan()), error);
	INFO(error);
	REQUIRE(copy);
	CHECK(copy->layout.links == desk.maze().links);
	CHECK(propsOf(*copy) == propsOf(desk.plan()));

	desk.click(Tool::Prop, {cell, -1}, true);
	CHECK_FALSE(findCar());
	CHECK(desk.maze().hasLink(cell, East));
	CHECK(desk.maze().hasLowWall(desk.at(0, 0, 1), South)); // el de al lado sigue ahí
	desk.editor.undo();
	CHECK(findCar());
	CHECK(desk.maze().linkCount(cell) == 0);
	// En el inicio no cabe.
	const Blueprint before = desk.plan();
	desk.click(Tool::Prop, {desk.maze().start, -1});
	CHECK(propsOf(desk.plan()) == propsOf(before));
	CHECK(desk.maze().links == before.layout.links);
}

TEST_CASE("Las paredes de habitación se pintan, se guardan y por fuera son de ladrillo") {
	Desk desk({7, 1, 2});
	const Material rooms[] = {Material::Hotel, Material::Marble, Material::Kitchen, Material::Pool, Material::Garage, Material::Gym};
	for (int x = 0; x < 6; ++x) {
		CHECK(isRoom(rooms[x]));
		CHECK(facadeOf(rooms[x]) == Material::Brick);
		desk.editor.material = rooms[x];
		desk.click(Tool::Material, {desk.at(x, 0, 0), -1});
		CHECK(desk.plan().materials[desk.at(x, 0, 0)] == rooms[x]);
	}
	CHECK_FALSE(isRoom(Material::Castle));
	CHECK(facadeOf(Material::Stone) == Material::Stone);
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(writeBlueprint(desk.plan()), error);
	INFO(error);
	REQUIRE(copy);
	CHECK(copy->materials == desk.plan().materials);
}
