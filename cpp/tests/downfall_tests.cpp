// Caer: dónde queda quien muere, cómo se ve y el aviso de que solo le queda un corazón.
#include "bot.h"
#include "core/blueprint_text.h"
#include "core/session.h"
#include "game/wound_pulse.h"
#include "render/figure.h"
#include "render/picture.h"
#include "render/sprite_files.h"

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

TEST_CASE("Con un barril o una prensa se revienta; con lo demás, no") {
	Blueprint plan = createCorridor();
	plan.crushers[5] = true;
	Session session(plan, 2);
	session.watch(0);
	REQUIRE(Bot(session).goTo(5));
	for (int frame = 0; frame < 1200 && session.timesCaught() == 0; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK(session.player(0).downfall.isBurst);

	plan.crushers[5] = false;
	plan.guards = {{8, Patrol::Still}};
	Session other(plan);
	walkUntilCaught(other);
	CHECK_FALSE(other.player(0).downfall.isBurst);
}

TEST_CASE("Quien pierde un corazón se duele un momento, y quien muere no vuelve doliéndose") {
	Blueprint plan = createCorridor();
	plan.guards = {{8, Patrol::Still, {}, GuardKind::Spider}};
	Session session(plan);
	REQUIRE(Bot(session).goTo(5));
	CHECK(session.player(0).hurtAge > 1000);
	int hearts = session.hearts();
	for (int frame = 0; frame < 3600 && session.timesCaught() == 0; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
		if (session.hearts() < hearts) {
			CHECK(session.player(0).hurtAge < 2 * kFrame);
		}
		hearts = session.hearts();
	}
	REQUIRE(session.timesCaught() == 1);
	CHECK(session.player(0).hurtAge > 1000);
}

TEST_CASE("Una persona que muere pasa por todos sus dibujos, acaba en el suelo y ocupa poco más que de pie") {
	Figure figure{.kind = FigureKind::Player, .variant = 1};
	figure.stance.position = {0.5, 0.5, 0.5};
	const Vec3 eye = {0.5, 0.55, 2.5};
	CHECK(sheetOf(figure) == Sheet::Explorer);
	figure.isInPain = true;
	CHECK(placeBoard(figure, 1, eye, {}, 0).row == planOf(Sheet::Explorer).steps + 1);
	for (const bool isBurst : {false, true}) {
		CAPTURE(isBurst);
		figure.isBurst = isBurst;
		figure.age = 0;
		const Sheet sheet = sheetOf(figure);
		CHECK(sheet == (isBurst ? Sheet::ExplorerBurst : Sheet::ExplorerDeath));
		const SheetPlan& plan = planOf(sheet);
		const Picture picture = readPng(findSpriteFile(plan.file));
		const double aspect = static_cast<double>(picture.width) / plan.columns / (static_cast<double>(picture.height) / plan.rows);
		CHECK(plan.height * aspect / 2 < (isBurst ? 0.36 : 0.26)); // lo que se aparta de las paredes (ver addDownfalls)
		int previous = 0;
		for (; figure.age < 4; figure.age += 0.05) {
			const Board board = placeBoard(figure, aspect, eye, {}, 0);
			CHECK((board.column == previous || board.column == previous + 1));
			CHECK(board.row == 0);
			previous = board.column;
		}
		CHECK(previous == plan.columns - 1);
		// En el último dibujo ya no hay nada de la mitad para arriba: está en el suelo.
		int highest = picture.height;
		for (int y = picture.height - 1; y >= 0; --y) {
			for (int x = picture.width / plan.columns * previous; x < picture.width; ++x) {
				highest = picture.at(x, y)[3] > 127 ? y : highest;
			}
		}
		CHECK(highest > picture.height / 2);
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
