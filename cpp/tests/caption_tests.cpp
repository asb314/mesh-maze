#include "bot.h"
#include "core/caption.h"

#include "doctest/doctest.h"

#include <numbers>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto hacia el este, con el inicio en el centro y un vigilante quieto en esa celda.
Blueprint createCorridor(int guard) {
	Blueprint plan = createEmptyBlueprint({21, 1, 3});
	for (int x = 0; x < 20; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.start = 10;
	plan.layout.exit = 20;
	plan.guards = {{.cell = guard, .patrol = Patrol::Still}};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

Bearing bearingFor(const Session& session, const Hearing& hearing) {
	return bearingOf(hearing.way, basisOf({session.look().yaw, 0}));
}

std::vector<std::string> textsOf(const CaptionBoard& board) {
	std::vector<std::string> texts;
	for (const Caption& caption : board.captions()) {
		texts.push_back(caption.text);
	}
	return texts;
}

} // namespace

TEST_CASE("Los sonidos escritos: la flecha dice hacia dónde ir, y gira con la cabeza") {
	Session session(createCorridor(14));
	const Hearing hum = hearGuards(session);
	REQUIRE(strengthOf(hum) > 0.05);
	CHECK(hum.way[0] == doctest::Approx(1).epsilon(0.05)); // al este
	const auto turnTo = [&](double yaw) { session.turn(yaw - session.look().yaw, 0); };
	// De frente, a la derecha, detrás y a la izquierda: el mismo sonido, según hacia dónde se mire.
	std::set<std::pair<int, int>> sides;
	for (int quarter = 0; quarter < 4; ++quarter) {
		turnTo(quarter * std::numbers::pi / 2);
		const Hearing heard = hearGuards(session);
		const Bearing bearing = bearingFor(session, heard);
		CHECK(bearing.hasArrow());
		CHECK(std::hypot(bearing.right, bearing.ahead) == doctest::Approx(1));
		CHECK((bearing.right > 0.5) == (heard.right > 1.5 * heard.left)); // lo mismo que dicen los oídos
		CHECK((bearing.right < -0.5) == (heard.left > 1.5 * heard.right));
		sides.insert({static_cast<int>(std::lround(bearing.right)), static_cast<int>(std::lround(bearing.ahead))});
	}
	CHECK(sides == std::set<std::pair<int, int>>{{0, 1}, {1, 0}, {0, -1}, {-1, 0}});
}

TEST_CASE("Los sonidos escritos: con varios vigilantes se señala el que más se oye") {
	Blueprint plan = createCorridor(5);
	plan.guards.push_back({.cell = 13, .patrol = Patrol::Still});
	const Session session(plan);
	CHECK(hearGuards(session).way[0] > 0.9); // el del este está más cerca
}

TEST_CASE("Los sonidos escritos: lo de otra planta no lleva flecha, sino encima o debajo") {
	const Basis basis = basisOf({0.7, 0});
	CHECK(bearingOf({0, 1, 0}, basis).level == 1);
	CHECK(bearingOf({0.2, -0.97, 0}, basis).level == -1);
	CHECK_FALSE(bearingOf({0, 1, 0}, basis).hasArrow());
	const Bearing slanted = bearingOf({0.8, 0.6, 0}, basis);
	CHECK(slanted.level == 0);
	CHECK(slanted.hasArrow());
	// Lo que suena por todas partes, o en el mismo sitio, no viene de ningún lado.
	CHECK_FALSE(bearingOf({}, basis).hasArrow());
	CHECK(bearingOf({}, basis).level == 0);
}

TEST_CASE("Los sonidos escritos: cada uno está un rato en su línea, y lo que se repite no ocupa otra") {
	CaptionBoard board;
	board.hear("golpe", {0.3, 0.3});
	board.update(1);
	board.hear("puerta", {0.1, 0.4, {1, 0, 0}});
	CHECK(textsOf(board) == std::vector<std::string>{"golpe", "puerta"});
	board.update(1);
	board.hear("golpe", {0.5, 0.5}); // otra vez: sigue el primero, y vuelve a empezar su tiempo
	CHECK(textsOf(board) == std::vector<std::string>{"golpe", "puerta"});
	board.update(1.6);
	CHECK(textsOf(board) == std::vector<std::string>{"golpe"});
	board.update(1);
	CHECK(board.captions().empty());
}

TEST_CASE("Los sonidos escritos: lo que no para sigue mientras se oiga, y lo que apenas se oye no se escribe") {
	CaptionBoard board;
	for (int frame = 0; frame < 600; ++frame) {
		board.update(kFrame);
		board.hearSteady("fuego", {0.2, 0.2});
		board.hearSteady("fuente", {0.02, 0.02});
		REQUIRE(textsOf(board) == std::vector<std::string>{"fuego"});
	}
	board.update(0.5);
	CHECK(board.captions().size() == 1); // no parpadea si calla un momento
	board.update(0.5);
	CHECK(board.captions().empty());
}

TEST_CASE("Los sonidos escritos: si no caben, se quedan los que más se oyen") {
	CaptionBoard board;
	for (int i = 0; i < kMostCaptions; ++i) {
		board.hear("sonido " + std::to_string(i), {0.2 + 0.1 * i, 0.2});
	}
	board.hear("flojo", {0.1, 0.1});
	CHECK(board.captions().size() == kMostCaptions);
	CHECK(board.captions().front().text == "sonido 0");
	board.hear("fuerte", {0.6, 0.6});
	CHECK(board.captions().size() == kMostCaptions);
	CHECK(board.captions().front().text == "sonido 1");
	CHECK(board.captions().back().text == "fuerte");
}

TEST_CASE("Los sonidos escritos: hay un texto para cada grito y para cada cosa") {
	std::set<std::string> cries;
	for (int beast = 0; beast < kBeastCount; ++beast) {
		for (int cry = 0; cry < kCryCount; ++cry) {
			cries.insert(captionOf(static_cast<Beast>(beast), static_cast<Cry>(cry)));
		}
	}
	CHECK(cries.size() == static_cast<std::size_t>((kBeastCount - kPlainBeasts - kZombieBeasts + 2) * kCryCount)); // los tres corrientes comparten el suyo, y los tres zombis, otro
	CHECK_FALSE(cries.contains(""));
	std::set<std::string> things;
	for (int sound = 0; sound < kThingSoundCount; ++sound) {
		things.insert(captionOf(static_cast<ThingSound>(sound)));
	}
	CHECK(things.size() == static_cast<std::size_t>(kThingSoundCount));
	CHECK_FALSE(things.contains(""));
}
