// La campaña del hotel: los laberintos de `packs/hotel-of-the-dead`, que van con el juego en un paquete.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/language.h"
#include "core/level_pack.h"
#include "core/outdoors.h"
#include "core/prop.h"
#include "core/skill.h"
#include "core/zip_file.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>

using namespace meshmaze;

namespace {

// Como lo hace tools/export_levels.cpp.
LevelPack readHotel() {
	std::vector<ZipEntry> entries;
	for (const auto& file : std::filesystem::directory_iterator(std::filesystem::path(MESH_MAZE_SOURCES) / "../packs/hotel-of-the-dead")) {
		std::ifstream text(file.path(), std::ios::binary);
		entries.push_back({file.path().filename().string(), {std::istreambuf_iterator<char>(text), {}}});
	}
	std::string error;
	const std::optional<LevelPack> pack = readPack(writeZip(entries), error);
	INFO(error);
	REQUIRE(pack);
	return *pack;
}

// Coge todos los cristales y sale, con quien haya que rescatar.
bool playAll(Session& session) {
	Bot bot(session);
	for (int i = 0; i < 2; ++i) { // al abrir puertas aparecen más
		bot.hunt(120);
		bot.settle();
		if (!bot.openDoors()) {
			return false;
		}
	}
	for (const Crystal& crystal : session.crystals()) {
		if (!crystal.taken && !bot.sneakTo(crystal.cell)) {
			return false;
		}
	}
	for (int i = 0; i < 20 && session.needsRescue(); ++i) { // si se asusta alguien, a por esa persona otra vez
		if (!bot.sneakTo(session.goal())) {
			return false;
		}
	}
	return bot.sneakTo(session.maze().exit);
}

void checkHotel(Skill skill) {
	for (Blueprint maze : readHotel().mazes) {
		CAPTURE(maze.name);
		maze.skill = skill;
		Session session(planToPlay(maze));
		CHECK(playAll(session));
		CHECK(session.isFinished());
		CHECK((skill != Skill::Stroll || session.stars() == 7)); // las tres, sin nadie que moleste
	}
}

} // namespace

TEST_CASE("El hotel son siete laberintos sin fallos, y en todos hay zombis") {
	const LevelPack hotel = readHotel();
	CHECK(hotel.title == "Hotel of the dead");
	REQUIRE(hotel.mazes.size() == 7);
	CHECK(hotel.mazes.front().name == "Late arrival");
	CHECK(hotel.mazes.back().name == "Check-out time");
	for (const Blueprint& maze : hotel.mazes) {
		CAPTURE(maze.name);
		CHECK(checkBlueprint(maze).empty());
		CHECK(std::any_of(maze.guards.begin(), maze.guards.end(), [](const GuardPlan& guard) { return guard.kind == GuardKind::Zombie; }));
		CHECK(std::any_of(maze.materials.begin(), maze.materials.end(), isRoom));
	}
}

TEST_CASE("Lo que hay en el hotel cabe donde está") {
	std::set<PropKind> kinds;
	std::set<Material> rooms;
	for (const Blueprint& maze : readHotel().mazes) {
		CAPTURE(maze.name);
		const std::vector<std::uint8_t> airs = listAirs(maze.layout, maze.materials);
		for (const Prop& prop : propsOf(maze)) {
			CAPTURE(static_cast<int>(prop.kind));
			CAPTURE(prop.cell);
			CHECK(fitsProp(maze.layout, prop, airs));
			kinds.insert(prop.kind);
			if (isRoom(maze.materials[prop.cell])) {
				rooms.insert(maze.materials[prop.cell]);
			}
		}
	}
	for (const PropKind kind : {PropKind::Bed, PropKind::Sofa, PropKind::Cabinet, PropKind::Curtain, PropKind::Cooker, PropKind::Rack, PropKind::Rug, PropKind::Marking, PropKind::Barrier, PropKind::Car, PropKind::Furniture, PropKind::Machine}) {
		CAPTURE(static_cast<int>(kind));
		CHECK(kinds.contains(kind));
	}
	CHECK(rooms.size() == 6); // de las seis clases de habitación
}

TEST_CASE("Los textos del hotel están traducidos") {
	const LevelPack hotel = readHotel();
	std::set<std::string> texts = {hotel.title};
	for (const Blueprint& maze : hotel.mazes) {
		texts.insert({maze.name, maze.tip});
		for (const SignPlan& sign : maze.signs) {
			texts.insert(sign.text);
		}
		for (const TriggerPlan& trigger : maze.triggers) {
			if (!trigger.text.empty()) {
				texts.insert(trigger.text);
			}
		}
	}
	CHECK(texts.size() > 40); // que de verdad los encuentra
	setLanguage(Language::Spanish);
	for (const std::string& text : texts) {
		CAPTURE(text);
		CHECK(tr(text) != text);
	}
	setLanguage(Language::English);
}

TEST_CASE("Paseo: el hotel se puede terminar con las tres estrellas") {
	checkHotel(Skill::Stroll);
}

TEST_CASE("Tranquila: el hotel se puede terminar") {
	checkHotel(Skill::Calm);
}

TEST_CASE("Normal: el hotel se puede terminar") {
	checkHotel(Skill::Normal);
}

TEST_CASE("Pesadilla: el hotel se puede terminar") {
	checkHotel(Skill::Nightmare);
}
