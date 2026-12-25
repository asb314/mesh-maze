#include "bot.h"
#include "core/ghost.h"
#include "core/level.h"

#include <doctest/doctest.h>

#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo de cinco celdas que va al este.
Blueprint createCorridor() {
	Blueprint plan = createEmptyBlueprint({5, 1, 2});
	plan.gravity = true;
	plan.layout.start = 0;
	plan.layout.exit = 4;
	for (int x = 0; x < 4; ++x) {
		setLink(plan.layout, x, East, true);
	}
	return plan;
}

// Anda hacia el este hasta llegar.
GhostTrack run(Session& session) {
	GhostTrack track;
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	for (int frame = 0; frame < 3000 && !session.isFinished(); ++frame) {
		session.step({1, 0, false, false}, kFrame);
		track.record(session);
	}
	return track;
}

} // namespace

TEST_CASE("El fantasma está donde estaba el jugador cuando su reloj marcaba lo mismo") {
	Session session(createCorridor());
	const GhostTrack track = run(session);
	REQUIRE(session.isFinished());
	const std::optional<Stance> start = track.stanceAt(0);
	REQUIRE(start);
	CHECK(start->position[0] < 0.6);
	CHECK(start->position[1] == doctest::Approx(0.5).epsilon(0.05)); // a media altura, como las demás figuras
	const std::optional<Stance> middle = track.stanceAt(session.seconds() / 2);
	REQUIRE(middle);
	CHECK(middle->position[0] > 1.5);
	CHECK(middle->position[0] < 3.5);
	CHECK(middle->yaw == doctest::Approx(std::numbers::pi / 2).epsilon(0.01));
	CHECK(middle->stride > 0.9);
	CHECK(!track.stanceAt(session.seconds() + 1)); // ya ha llegado
	CHECK(track.seconds() == doctest::Approx(session.seconds()).epsilon(0.05));
}

TEST_CASE("El fantasma se guarda y se lee igual, y solo sale en su laberinto") {
	Session session(createCorridor());
	const GhostTrack track = run(session);
	const std::optional<GhostTrack> loaded = GhostTrack::fromText(track.toText("uno"), "uno");
	REQUIRE(loaded);
	for (double time = 0; time < session.seconds() - 0.2; time += 0.07) {
		CHECK(length(loaded->stanceAt(time)->position - track.stanceAt(time)->position) < 0.02);
	}
	CHECK(!GhostTrack::fromText(track.toText("uno"), "otro"));
	CHECK(!GhostTrack::fromText("", "uno"));
	CHECK(!GhostTrack::fromText("mesh-maze-ghost 1\nuno\n", "uno"));
	CHECK(GhostTrack::fromText("mesh-maze-ghost 1\nuno\n1 2 3 4\n5 x\n", "uno"));
}

TEST_CASE("Con una pista el reloj salta, y el fantasma espera ese rato") {
	Session session(createCorridor());
	GhostTrack track;
	for (int frame = 0; frame < 60; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
		track.record(session);
	}
	session.showHint();
	session.step({0.001, 0, false, false}, kFrame);
	track.record(session);
	REQUIRE(track.stanceAt(10));
	CHECK(track.stanceAt(10)->stride < 0.01);
	CHECK(track.stanceAt(15));
}

TEST_CASE("Entre dos sitios lejanos no se le ve correr por en medio") {
	Blueprint plan = createCorridor();
	setLink(plan.layout, 1, East, false);
	plan.teleports[0] = {1, 2};
	Session session(plan);
	const GhostTrack track = run(session);
	for (double time = 0; time < session.seconds() - 0.2; time += 0.01) {
		const double x = track.stanceAt(time)->position[0];
		CHECK((x < 1.75 || x > 2.2));
	}
}
