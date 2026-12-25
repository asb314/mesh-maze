#include "bot.h"
#include "render/prop_maker.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto de ladrillo, con ese objeto al fondo, una pistola en la segunda celda y el inicio en una punta.
Blueprint createGallery(PropKind kind, Material material = Material::Brick) {
	Blueprint plan = createEmptyBlueprint({8, 1, 3});
	for (int x = 0; x < 6; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = 6;
	plan.materials.assign(plan.materials.size(), material);
	plan.props = {{kind, 5, North, 0}};
	plan.items = {{ItemKind::Pistol, 1}};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Va a por la pistola, apunta a ese punto y dispara una vez.
std::vector<GameEvent> shootAt(Session& session, const Vec3& target) {
	REQUIRE(Bot(session).goTo(1));
	const Vec3 way = target - session.position();
	session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, -session.look().pitch);
	session.takeEvents();
	session.step({.fire = true}, kFrame);
	return session.takeEvents();
}

int count(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

} // namespace

TEST_CASE("Se rompen: un tiro deshace una caja, un barril de madera o un jarrón") {
	for (const PropKind kind : {PropKind::Crate, PropKind::Barrel, PropKind::Vase}) {
		Session session(createGallery(kind));
		REQUIRE(session.fragileProps().size() == 1);
		CHECK(count(shootAt(session, session.fragileProps()[0].position), GameEvent::PropBroken) == 1);
		CHECK(session.fragileProps()[0].isBroken);
		// Roto ya no para las balas: el siguiente tiro no lo rompe otra vez.
		for (int frame = 0; frame < 120; ++frame) {
			session.step({}, kFrame);
		}
		CHECK(count(shootAt(session, session.fragileProps()[0].position), GameEvent::PropBroken) == 0);
	}
}

TEST_CASE("Se rompen: ni un bidón de metal ni una planta") {
	CHECK(Session(createGallery(PropKind::Barrel, Material::Metal)).fragileProps().empty());
	CHECK(Session(createGallery(PropKind::Crate, Material::Metal)).fragileProps().empty());
	CHECK(Session(createGallery(PropKind::Vase, Material::Metal)).fragileProps().size() == 1);
	CHECK(Session(createGallery(PropKind::Plant)).fragileProps().empty());
}

TEST_CASE("Se rompen: hay que darles, y una bala que va a un vigilante no la para un jarrón") {
	Session session(createGallery(PropKind::Vase));
	CHECK(count(shootAt(session, centerOf(session.maze().cellOf(6))), GameEvent::PropBroken) == 0); // al fondo del pasillo

	Blueprint plan = createGallery(PropKind::Vase);
	plan.guards = {{.cell = 6, .patrol = Patrol::Still}};
	Session guarded(plan);
	const std::vector<GameEvent> events = shootAt(guarded, guarded.guards()[0].position());
	CHECK(count(events, GameEvent::EnemyHurt) == 1);
	CHECK(count(events, GameEvent::PropBroken) == 0);
}

TEST_CASE("Se rompen: un espejo, si se le da en el cristal, y detrás no hay nada") {
	Blueprint plan = createGallery(PropKind::Mirror);
	REQUIRE(Session(plan).reflectors() == *plan.props);
	const Prop mirror = plan.props->front();
	const double half = mirrorShapeOf(mirror.variant).halfWidth;
	for (const auto& [across, isHit] : {std::pair{0.0, true}, {-half + 0.03, true}, {half - 0.03, true}, {-half - 0.06, false}, {half + 0.06, false}}) {
		CAPTURE(across);
		Session session(plan);
		CHECK(count(shootAt(session, {5.5 + across, 0.5, 0.0}), GameEvent::PropBroken) == (isHit ? 1 : 0));
		CHECK(session.fragileProps()[0].isBroken == isHit);
		CHECK(session.items().size() == 1); // solo la pistola: no ha caído nada
	}
	// Uno ovalado, en la esquina de su marco, no.
	CHECK(isOnMirror(plan.layout, mirror, {5.5 + 0.9 * half, 0.5 + 0.13, 0.01}));
	const Prop oval = {PropKind::Mirror, 5, North, 2};
	const MirrorShape shape = mirrorShapeOf(oval.variant);
	CHECK(isOnMirror(plan.layout, oval, {5.5, shape.middle + 0.9 * shape.halfHeight, 0.01}));
	CHECK_FALSE(isOnMirror(plan.layout, oval, {5.5 + 0.9 * shape.halfWidth, shape.middle + 0.9 * shape.halfHeight, 0.01}));
	CHECK_FALSE(isOnMirror(plan.layout, oval, {5.5, shape.middle, 0.5})); // lejos de la pared

	plan.items.push_back({ItemKind::Barrel, 5});
	Session session(plan);
	shootAt(session, session.barrels()[0].position);
	for (int frame = 0; frame < 120; ++frame) {
		session.step({}, kFrame);
	}
	CHECK(session.fragileProps()[0].isBroken); // también con una explosión
}

TEST_CASE("Se rompen: también con un barril que explota al lado") {
	Blueprint plan = createGallery(PropKind::Crate);
	plan.items.push_back({ItemKind::Barrel, 5});
	Session session(plan);
	shootAt(session, session.barrels()[0].position);
	for (int frame = 0; frame < 120; ++frame) {
		session.step({}, kFrame);
	}
	CHECK(session.barrels()[0].state == Barrel::State::Gone);
	CHECK(session.fragileProps()[0].isBroken);
}

TEST_CASE("Se rompen: en el suelo quedan los trozos, pegados al suelo y dentro de la celda") {
	for (const PropKind kind : {PropKind::Crate, PropKind::Vase}) {
		const Blueprint plan = createGallery(kind);
		const std::vector<float> whole = buildProps(plan);
		const std::vector<float> values = buildProps(plan, *plan.props);
		CHECK(whole != values);
		REQUIRE_FALSE(values.empty());
		constexpr std::size_t kValues = 10; // de cada vértice
		REQUIRE(values.size() % kValues == 0);
		for (std::size_t i = 0; i < values.size(); i += kValues) {
			CHECK(values[i] > 5);
			CHECK(values[i] < 6);
			CHECK(values[i + 1] >= 0);
			CHECK(values[i + 1] < 0.08);
			CHECK(values[i + 2] > 0);
			CHECK(values[i + 2] < 1);
		}
	}
	// De un espejo queda también el marco, en su sitio.
	const Blueprint plan = createGallery(PropKind::Mirror);
	const std::vector<float> whole = buildProps(plan);
	const std::vector<float> values = buildProps(plan, *plan.props);
	REQUIRE(values.size() > whole.size());
	CHECK(std::equal(whole.begin(), whole.end(), values.end() - static_cast<std::ptrdiff_t>(whole.size())));
}
