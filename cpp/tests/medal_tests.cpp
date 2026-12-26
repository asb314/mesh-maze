// Los retos: cuáles tiene cada laberinto, cómo se pierden y cómo se guardan las medallas.
#include "bot.h"
#include "core/recording.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <string>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr int kLength = 12;

// Un pasillo recto, con el inicio en una punta y la salida casi en la otra. En la última celda se puede poner un vigilante quieto.
Blueprint createCorridor() {
	Blueprint plan = createEmptyBlueprint({kLength, 1, 1});
	for (int x = 0; x < kLength - 1; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = kLength - 2;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

Blueprint createWatchedCorridor() {
	Blueprint plan = createCorridor();
	plan.guards.push_back({.cell = kLength - 1, .patrol = Patrol::Still});
	return plan;
}

const Level& findLevel(const std::string& id) {
	return *std::find_if(campaignLevels().begin(), campaignLevels().end(), [&](const Level& level) { return level.id == id; });
}

} // namespace

TEST_CASE("Cada laberinto tiene los retos que tienen mérito en él") {
	CHECK(Session(createCorridor()).challenges() == MedalByHeart); // sin peligros, solo la memoria

	Blueprint plan = createCorridor();
	plan.burning[4] = true;
	CHECK(Session(plan).challenges() == (MedalUnhurt | MedalByHeart));

	plan = createWatchedCorridor();
	CHECK(Session(plan).challenges() == (MedalUnseen | MedalUnhurt | MedalByHeart));
	plan.guards[0].kind = GuardKind::Boss; // hay que derribarlo, y se entera
	CHECK(Session(plan).challenges() == (MedalUnhurt | MedalByHeart));
}

TEST_CASE("El reto de que no lo vean se pierde en cuanto lo ve un vigilante, y el de no hacerse daño, cuando lo atrapa") {
	Session session(createWatchedCorridor());
	Bot bot(session);
	REQUIRE(bot.goTo(3)); // a ocho celdas: no llega a verlo
	CHECK(session.medals() == session.challenges());
	REQUIRE(bot.goTo(7));
	for (int frame = 0; frame < 60 && session.timesCaught() == 0; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	CHECK(session.medals() == (MedalUnhurt | MedalByHeart));
	for (int frame = 0; frame < 120 * 20 && session.timesCaught() == 0; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK(session.medals() == MedalByHeart);
}

TEST_CASE("Quemarse también es hacerse daño, y la armadura lo evita") {
	Blueprint plan = createCorridor();
	plan.burning[4] = true;
	Session session(plan);
	REQUIRE(Bot(session).goTo(4));
	for (int frame = 0; frame < 120 * 10 && session.hearts() == kHearts; ++frame) {
		CHECK(session.medals() == (MedalUnhurt | MedalByHeart));
		session.step({0.001, 0, false, false}, kFrame);
	}
	REQUIRE(session.hearts() < kHearts);
	CHECK(session.medals() == MedalByHeart);

	plan = createWatchedCorridor();
	plan.items.push_back({ItemKind::Armor, 2});
	Session armored(plan);
	REQUIRE(Bot(armored).goTo(7));
	for (int frame = 0; frame < 120 * 20 && armored.hasArmor(); ++frame) {
		armored.step({0.001, 0, false, false}, kFrame);
	}
	REQUIRE_FALSE(armored.hasArmor());
	CHECK((armored.medals() & MedalUnhurt) != 0);
}

TEST_CASE("El reto de la memoria se pierde con una pista o con el mapa, y con trucos no hay medallas") {
	Session hinted(createCorridor());
	hinted.showHint();
	CHECK(hinted.medals() == 0);

	Session mapped(createCorridor());
	giveOrder(mapped, {Order::Kind::Map});
	CHECK(mapped.medals() == 0);
	CHECK(mapped.seconds() == 0); // abrir el mapa no cuesta tiempo

	Session cheated(createCorridor());
	Cheats cheats;
	cheats.set(Cheat::God, true);
	cheated.setCheats(cheats);
	cheated.step({1, 0, false, false}, kFrame);
	CHECK(cheated.medals() == 0);
}

TEST_CASE("Una partida a medias se acuerda de que se ha abierto el mapa") {
	Recording recording;
	recording.blueprint = createBlueprint(campaignLevels()[0]);
	recording.add({Order::Kind::Map});
	recording.add(stepOrder({1, 0, false, false}));
	const std::optional<Recording> loaded = Recording::fromText(recording.toText());
	REQUIRE(loaded);
	CHECK(loaded->orders == recording.orders);
	Session session(loaded->blueprint);
	for (const Order& order : loaded->orders) {
		REQUIRE(giveOrder(session, order));
	}
	CHECK(session.medals() == 0);
}

TEST_CASE("En la prisión se pueden ganar las tres medallas de una vez, esperando") {
	Session session(findLevel("h42"));
	REQUIRE(Bot(session).play("wait wait wait wait 2,0,4 wait wait wait wait wait wait wait wait wait wait wait wait 3,0,2 5,0,3 wait wait wait wait wait wait wait wait "
							  "6,0,5 4,0,6 1,0,6 1,1,6 0,0,6 wait wait wait wait 2,1,6 2,1,3 0,1,3 3,1,3 6,1,3 wait wait wait wait 6,1,6 wait wait wait wait 3,1,6 0,1,6 2,0,6 "
							  "wait wait wait wait 5,0,6 wait 6,0,4 8,0,3 10,0,3 open 10,0,4 11,0,4 11,0,6"));
	CHECK(session.isFinished());
	CHECK(session.medals() == (MedalUnseen | MedalUnhurt | MedalByHeart));
}

TEST_CASE("Donde no hay forma de que no lo vean, ese reto no sale") {
	CHECK_FALSE(findLevel("h31").canHide(Skill::Calm)); // no hay por dónde rodearlos
	CHECK(findLevel("h04").canHide(Skill::Normal));
	CHECK_FALSE(findLevel("h04").canHide(Skill::Nightmare));
	CHECK(findLevel("h42").canHide(Skill::Nightmare));
}
