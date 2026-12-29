// Caer: dónde queda quien muere, cómo se ve y el aviso de que solo le queda un corazón.
#include "bot.h"
#include "core/blueprint_text.h"
#include "core/session.h"
#include "game/wound_pulse.h"
#include "render/figure.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

Blueprint createCorridor(bool hasGravity = true) {
	Blueprint plan = createEmptyBlueprint({12, 1, 3});
	for (int x = 0; x < 11; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = 11;
	plan.gravity = hasGravity;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Anda hacia el este hasta que lo atrapan. Devuelve dónde estaban sus pies y sus ojos justo antes.
Vec3 walkUntilCaught(Session& session) {
	Vec3 body = {0, 0, 0};
	for (int frame = 0; frame < 2400 && session.timesCaught() == 0; ++frame) {
		body = session.bodyAt(session.watched(), 1);
		session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
		session.step({1, 0, false, false}, kFrame);
	}
	REQUIRE(session.timesCaught() == 1);
	return body;
}

} // namespace

TEST_CASE("Quien muere deja apuntado dónde ha caído, aunque ya esté en el principio") {
	for (const bool hasGravity : {true, false}) {
		CAPTURE(hasGravity);
		Blueprint plan = createCorridor(hasGravity);
		plan.guards = {{8, Patrol::Still}};
		Session session(plan, 2);
		session.watch(0);
		CHECK(session.player(0).downfall.age > 1000); // nadie ha caído aún
		const Vec3 body = walkUntilCaught(session);
		const Downfall& downfall = session.player(0).downfall;
		CHECK(session.player(0).cell == 0);
		CHECK(length(downfall.body - body) < 0.1);
		CHECK(downfall.yaw == doctest::Approx(std::numbers::pi / 2));
		CHECK(downfall.age < 2 * kFrame);
		CHECK(downfall.isAdrift == !hasGravity);
		CHECK(session.player(1).downfall.age > 1000);
		for (int frame = 0; frame < 120; ++frame) {
			session.step({}, kFrame);
		}
		CHECK(session.player(0).downfall.age == doctest::Approx(1).epsilon(0.02));
	}
}

TEST_CASE("Si se acaba el tiempo se vuelve al principio, pero nadie cae") {
	Blueprint plan = createCorridor();
	plan.items = {{ItemKind::Idol, 5}};
	plan.escapeSeconds = 5;
	Session session(plan);
	REQUIRE(Bot(session).goTo(5));
	for (int frame = 0; frame < 720; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK(session.player(0).downfall.age > 1000);
}

TEST_CASE("Solo está malherido quien pierde corazones y no le queda más que uno") {
	Blueprint plan = createCorridor();
	CHECK_FALSE(Session(plan).isBadlyWounded()); // aquí no hay corazones
	plan.guards = {{8, Patrol::Still, {}, GuardKind::Spider}};
	Session session(plan);
	REQUIRE(session.hasHearts());
	REQUIRE(Bot(session).goTo(5));
	int lowest = session.hearts();
	for (int frame = 0; frame < 3600 && session.timesCaught() == 0; ++frame) { // se deja picar
		CHECK(session.isBadlyWounded() == (session.hearts() == 1));
		lowest = std::min(lowest, session.hearts());
		session.step({0.001, 0, false, false}, kFrame);
	}
	CHECK(lowest == 1);
	CHECK(session.timesCaught() == 1);
	CHECK_FALSE(session.isBadlyWounded()); // vuelve con todos
}

TEST_CASE("Una persona que cae se tumba de lado sobre sus pies, sin hundirse ni salirse de su celda") {
	constexpr double kAspect = 60.0 / 57;
	Figure figure{.kind = FigureKind::Player, .variant = 1};
	figure.stance.position = {0.5, 0.5, 0.5};
	// El medio de su cuerpo, a esa altura. Lo que asoma por los lados del dibujo es transparente.
	const auto middleOf = [&](double age, const Vec3& eye) {
		figure.age = age;
		Vec3 middle = {0, 0, 0};
		for (const Vec3& corner : placeBoard(figure, kAspect, eye, {}, 0).corners) {
			CHECK(corner[1] < 0.98);
			CHECK(std::hypot(corner[0] - 0.5, corner[2] - 0.5) < 0.72);
			middle = middle + corner * 0.25;
		}
		return middle;
	};
	for (int step = 0; step < 16; ++step) {
		const double angle = step * std::numbers::pi / 8;
		const Vec3 eye = Vec3{0.5, 0.55, 0.5} + Vec3{std::sin(angle), 0, std::cos(angle)} * 2;
		const Vec3 standing = middleOf(-1, eye);
		CHECK(length(middleOf(0, eye) - standing) < 0.01);
		const Vec3 lying = middleOf(2, eye);
		CHECK(lying[1] < standing[1] - 0.05);
		CHECK(lying[1] > 0.2); // lo que mide su cuerpo hacia cada lado
		CHECK(middleOf(0.2, eye)[1] > lying[1]);
		CHECK(std::hypot(lying[0] - 0.5, lying[2] - 0.5) < 0.15);
	}
}

TEST_CASE("El latido avisa enseguida, se repite, se va quedando de fondo y se calla al curarse") {
	WoundPulse pulse;
	CHECK_FALSE(pulse.update(false, kFrame));
	CHECK(pulse.strength(false) == 0);
	CHECK(pulse.update(true, kFrame));
	const double first = pulse.loudness();
	int beats = 0;
	double least = 1;
	double most = 0;
	for (int frame = 0; frame < 1200; ++frame) {
		beats += pulse.update(true, kFrame);
		if (frame > 120) {
			least = std::min(least, pulse.strength(false));
			most = std::max(most, pulse.strength(false));
			CHECK(pulse.strength(true) == doctest::Approx(0.8)); // con los destellos suaves no late
		}
	}
	CHECK(beats == 9); // en diez segundos
	CHECK(pulse.loudness() < first / 2);
	CHECK(least > 0.65);
	CHECK(most <= 1);
	CHECK(most > least + 0.2);
	for (int frame = 0; frame < 120; ++frame) {
		CHECK_FALSE(pulse.update(false, kFrame));
	}
	CHECK(pulse.strength(false) == 0);
}
