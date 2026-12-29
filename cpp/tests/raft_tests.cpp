// Las plataformas que van y vienen.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/pilot.h"
#include "core/raft.h"
#include "editor/block.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false}; // quieto del todo, el reloj no arrancaría
constexpr PlayerInput kAhead = {1, 0, false, false};

// Un pasillo de nueve celdas hacia el este. En las cinco del medio, fuego o agua, y una plataforma que las recorre.
Blueprint createCrossing(Water water = Water::None) {
	Blueprint plan = createEmptyBlueprint({9, 1, 2});
	plan.gravity = true;
	for (int x = 0; x < 8; ++x) {
		setLink(plan.layout, x, East, true);
	}
	for (int x = 2; x < 7; ++x) {
		plan.burning[x] = water == Water::None;
		plan.waters[x] = water;
	}
	plan.rafts = {{2, 6}};
	plan.layout.start = 0;
	plan.layout.exit = 8;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

void play(Session& session, double seconds, const PlayerInput& input = kStay) {
	for (double time = 0; time < seconds; time += kFrame) {
		session.step(input, kFrame);
	}
}

void look(Session& session, double yaw) {
	session.turn(yaw - session.look().yaw, -session.look().pitch);
}

} // namespace

TEST_CASE("Va de una punta a otra, para en cada una y vuelve") {
	const Raft raft = listRafts(createCrossing()).at(0);
	CHECK(raft.row == std::vector<int>{2, 3, 4, 5, 6});
	const double trip = 4 / kRaftSpeed;
	CHECK(raft.secondsPerTurn() == doctest::Approx(2 * (trip + kRaftRest)));
	CHECK(raft.centerAt(0)[0] == doctest::Approx(2.5));
	CHECK(raft.centerAt(kRaftRest)[0] == doctest::Approx(2.5));
	CHECK(raft.centerAt(kRaftRest + trip / 2)[0] == doctest::Approx(4.5));
	CHECK(raft.centerAt(kRaftRest + trip)[0] == doctest::Approx(6.5));
	CHECK(raft.centerAt(2 * kRaftRest + trip)[0] == doctest::Approx(6.5));
	CHECK(raft.centerAt(2 * kRaftRest + 1.5 * trip)[0] == doctest::Approx(4.5));
	CHECK(raft.centerAt(3 * raft.secondsPerTurn())[0] == doctest::Approx(2.5));
	CHECK(raft.centerAt(1)[1] == 0);
	CHECK(raft.centerAt(1)[2] == doctest::Approx(0.5));
}

TEST_CASE("Quien va encima ni se quema ni se mueve de su sitio, y quien cruza a pie pierde un corazón") {
	Session session(createCrossing());
	Bot bot(session);
	const int hearts = session.hearts();
	REQUIRE(bot.goTo(2));
	CHECK(session.isOnRaft());
	const double aside = session.position()[0] - session.rafts()[0].center[0];
	double heat = 0;
	for (int frame = 0; frame < 600; ++frame) {
		session.step(kStay, kFrame);
		heat = std::max(heat, session.heat());
	}
	CHECK(heat == 0);
	CHECK(session.isOnRaft());
	CHECK(session.position()[0] > 4);
	CHECK(session.position()[0] - session.rafts()[0].center[0] == doctest::Approx(aside).epsilon(0.01));
	CHECK(bot.goTo(8));
	CHECK(session.isFinished());
	CHECK(session.hearts() == hearts);

	Session runner(createCrossing());
	look(runner, std::numbers::pi / 2);
	play(runner, 1.2, kAhead); // se cuela antes de que salga, y la deja atrás
	play(runner, 3, kAhead);
	CHECK(runner.hearts() < hearts);
}

TEST_CASE("Encima, se salta y se anda como en el suelo") {
	Session session(createCrossing());
	Bot bot(session);
	REQUIRE(bot.goTo(2));
	while (!session.rafts()[0].isMoving) {
		session.step(kStay, kFrame);
	}
	const double aside = session.position()[0] - session.rafts()[0].center[0];
	session.step({0, 0, true, false}, kFrame);
	double top = 0;
	for (int frame = 0; frame < 90; ++frame) {
		session.step(kStay, kFrame);
		top = std::max(top, session.walker().feet());
	}
	CHECK(top > 0.1);
	CHECK(session.isOnRaft());
	CHECK(session.position()[0] - session.rafts()[0].center[0] == doctest::Approx(aside).epsilon(0.02));
	look(session, -std::numbers::pi / 2); // hacia atrás, hasta caerse
	play(session, 1, kAhead);
	CHECK_FALSE(session.isOnRaft());
}

TEST_CASE("Por un estanque no moja, ni envenena, ni hace ruido") {
	Session session(createCrossing(Water::ToxicPond));
	Bot bot(session);
	const int hearts = session.hearts();
	REQUIRE(bot.goTo(2));
	double heat = 0;
	bool isWet = false;
	for (int frame = 0; frame < 600; ++frame) {
		session.step(kStay, kFrame);
		heat = std::max(heat, session.heat());
		isWet = isWet || session.isWading();
	}
	CHECK(heat == 0);
	CHECK_FALSE(isWet);
	CHECK(bot.goTo(8));
	CHECK(session.hearts() == hearts);
}

TEST_CASE("La flecha espera con quien tiene que subir, y va quieta con quien va encima") {
	Session session(createCrossing());
	Bot bot(session);
	const auto arrow = [&] { return length(pointAlong(session, findPath(session.maze(), session.currentCell(), 8))); };
	CHECK(session.isByRaft() == false);
	REQUIRE(bot.goTo(1));
	CHECK(session.isByRaft());
	while (session.rafts()[0].center[0] < 4) {
		session.step(kStay, kFrame);
	}
	CHECK(arrow() == 0);
	while (session.rafts()[0].center[0] > 2.55) {
		session.step(kStay, kFrame);
	}
	CHECK(arrow() > 0.9);
	REQUIRE(bot.goTo(2));
	CHECK(arrow() == 0);
	while (session.currentCell() != 6 || session.rafts()[0].isMoving) {
		session.step(kStay, kFrame);
	}
	CHECK(arrow() > 0.9);
}

TEST_CASE("Dónde cabe") {
	const Blueprint good = createCrossing();
	CHECK(fitsRaft(good, {2, 6}));
	CHECK(fitsRaft(good, {5, 3}));
	CHECK_FALSE(fitsRaft(good, {1, 6})); // la primera no quema
	CHECK_FALSE(fitsRaft(good, {2, 2}));
	CHECK_FALSE(fitsRaft(good, {2, 15})); // ni en línea ni con paso
	const auto breaks = [&](auto change) {
		Blueprint plan = createCrossing();
		change(plan);
		return !fitsRaft(plan, {2, 6});
	};
	CHECK(breaks([](Blueprint& plan) { plan.gravity = false; }));
	CHECK(breaks([](Blueprint& plan) { setLink(plan.layout, 3, East, false); }));
	CHECK(breaks([](Blueprint& plan) { plan.doors.push_back(doorAt(plan.layout, 3, East)); }));
	CHECK(breaks([](Blueprint& plan) { plan.lows[4] = true; }));
	CHECK(breaks([](Blueprint& plan) { plan.crushers[4] = true; }));
	CHECK(breaks([](Blueprint& plan) { plan.items.push_back({ItemKind::Barrel, 4}); }));
	CHECK(breaks([](Blueprint& plan) { plan.teleports[0].one = 4; }));
	CHECK_FALSE(breaks([](Blueprint& plan) { plan.crystals.push_back(4); }));
	CHECK_FALSE(breaks([](Blueprint& plan) { plan.burning[4] = false; plan.waters[4] = Water::Pond; }));
}

TEST_CASE("En el fichero va una línea por plataforma, y dice qué está mal") {
	Blueprint plan = createCrossing();
	plan.seed = "x";
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("platform: 3,1,1 7,1,1\n") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE_MESSAGE(read, error);
	CHECK(read->rafts == plan.rafts);
	const auto complain = [&](const std::string& line) {
		std::string other = text;
		other.replace(other.find("platform: 3,1,1 7,1,1"), 21, line);
		return !readBlueprint(other, error) && error.find("Line ") == 0;
	};
	CHECK(complain("platform: 3,1,1"));
	CHECK(complain("platform: 2,1,1 7,1,1"));
	CHECK(complain("platform: 3,1,1 70,1,1"));
	CHECK(complain("platform: 3,1,1 5,1,1\nplatform: 5,1,1 7,1,1"));
	CHECK_FALSE(complain("platform: 3,1,1 4,1,1\nplatform: 5,1,1 7,1,1"));
}

TEST_CASE("En el editor, un clic donde quema pone la más larga que cabe, y otro la gira") {
	Blueprint plan = createEmptyBlueprint({6, 1, 5});
	plan.gravity = true;
	const auto at = [&](int x, int z) { return plan.layout.indexOf({x, 0, z}); };
	for (int z = 0; z < 5; ++z) {
		for (int x = 0; x < 6; ++x) {
			if (x < 5) {
				setLink(plan.layout, at(x, z), East, true);
			}
			if (z < 4) {
				setLink(plan.layout, at(x, z), South, true);
			}
			plan.burning[at(x, z)] = x > 0 && x < 5 && z > 0 && z < 4;
		}
	}
	Editor editor(plan);
	editor.tool = Tool::Hatch;
	editor.way = kRaftWay;
	const auto click = [&](int cell, bool isErasing = false) {
		editor.press({cell, -1}, isErasing);
		editor.release();
	};
	click(at(2, 2));
	CHECK(editor.blueprint().rafts == std::vector<RaftPlan>{{at(1, 2), at(4, 2)}});
	click(at(2, 2));
	CHECK(editor.blueprint().rafts == std::vector<RaftPlan>{{at(2, 1), at(2, 3)}});
	click(at(3, 1)); // esta la corta: se va la otra
	CHECK(editor.blueprint().rafts == std::vector<RaftPlan>{{at(1, 1), at(4, 1)}});
	click(at(0, 0)); // aquí no quema
	CHECK(editor.blueprint().rafts.size() == 1);
	editor.way = kFireWay;
	click(at(2, 1), true);
	CHECK(editor.blueprint().rafts.empty());
	editor.undo();
	CHECK(editor.blueprint().rafts.size() == 1);
	editor.way = kRaftWay;
	click(at(4, 1), true);
	CHECK(editor.blueprint().rafts.empty());
	editor.undo();
	editor.resize({7, 1, 5});
	CHECK(editor.blueprint().rafts.size() == 1);
	CHECK(fitsRaft(editor.blueprint(), editor.blueprint().rafts.at(0)));
	editor.resize({3, 1, 5});
	CHECK(editor.blueprint().rafts.empty());
}

TEST_CASE("Con agua tóxica de sobra, la plataforma quita el aviso") {
	Blueprint plan = createEmptyBlueprint({14, 1, 2});
	plan.gravity = true;
	for (int x = 0; x < 13; ++x) {
		setLink(plan.layout, x, East, true);
	}
	for (int x = 1; x < 12; ++x) {
		plan.waters[x] = Water::ToxicPond;
	}
	plan.layout.exit = 13;
	const auto warns = [&] {
		const std::vector<Problem> problems = checkBlueprint(plan);
		return std::any_of(problems.begin(), problems.end(), [](const Problem& problem) { return problem.text.find("toxic water") != std::string::npos; });
	};
	CHECK(warns());
	plan.rafts = {{1, 11}};
	CHECK_FALSE(warns());
}

TEST_CASE("En los laberintos al azar hay algunas, y se puede acabar sin perder un corazón por ellas") {
	int rafts = 0;
	for (int number = 0; number < 12; ++number) {
		Level level;
		level.id = "balsa" + std::to_string(number);
		level.size = 8;
		level.gravity = true;
		level.longCorridors = true;
		level.rafts = kMaxRafts;
		const Blueprint plan = createBlueprint(level);
		CAPTURE(number);
		CHECK(createBlueprint(level).rafts == plan.rafts);
		for (const RaftPlan& raft : plan.rafts) {
			CHECK(fitsRaft(plan, raft));
			CHECK(listRow(plan.layout, raft).size() >= 3);
		}
		rafts += static_cast<int>(plan.rafts.size());
		Session session(plan);
		const int hearts = session.hearts();
		Bot bot(session);
		CHECK(bot.goTo(session.maze().exit));
		CHECK(session.isFinished());
		CHECK(session.hearts() == hearts);
	}
	CHECK(rafts > 12);
}
