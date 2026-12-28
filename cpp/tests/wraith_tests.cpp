// El espectro, que solo se ve en los espejos.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/cry.h"
#include "render/figure.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr PlayerInput kStay = {0.001, 0, false, false};

// Un pasillo recto, con el espectro al fondo y una pistola al lado del inicio.
Blueprint createCorridor() {
	constexpr int kLength = 6;
	Blueprint plan = createEmptyBlueprint({kLength, 1, 2});
	for (int cell = 0; cell + 1 < kLength; ++cell) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, 1, South, true);
	plan.layout.exit = kLength + 1;
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	plan.guards = {{kLength - 1, Patrol::Still, {}, GuardKind::Wraith}};
	plan.items = {{ItemKind::Pistol, 1}};
	return plan;
}

bool hasEvent(Session& session, GameEvent event) {
	const std::vector<GameEvent> events = session.takeEvents();
	return std::find(events.begin(), events.end(), event) != events.end();
}

} // namespace

TEST_CASE("Un espectro quita un corazón y luego descansa; con el tercero, vuelta al principio") {
	Session session(createCorridor());
	CHECK(session.blueprint().takesHearts());
	REQUIRE(Bot(session).goTo(3));
	std::vector<double> times;
	for (int frame = 0; frame < 30 * 120 && session.timesCaught() == 0; ++frame) {
		session.step(kStay, kFrame);
		if (hasEvent(session, GameEvent::Clawed)) {
			times.push_back(session.seconds());
			CHECK(session.hearts() == kHearts - static_cast<int>(times.size()));
			CHECK(session.guards()[0].isResting());
		}
	}
	REQUIRE(times.size() == 2);
	CHECK(times[1] - times[0] > 2); // da tiempo a irse
	CHECK(session.timesCaught() == 1);
	CHECK(session.hearts() == kHearts);
}

TEST_CASE("A un espectro no se lo ve ni lo delata la mira, pero se le puede dar") {
	Session session(createCorridor());
	REQUIRE(Bot(session).goTo(1));
	REQUIRE(session.weapon());
	session.turn(std::numbers::pi / 2 - session.look().yaw, 0);
	const Guard& wraith = session.guards()[0];
	CHECK(wraith.isUnseen());
	CHECK_FALSE(session.isOnTarget());
	bool wasSeen = false;
	for (int frame = 0; frame < 20 * 120 && wraith.isAlive(); ++frame) {
		session.step({0.001, 0, false, false, true}, kFrame);
		CHECK(wraith.isUnseen() == (wraith.isAlive() && !wraith.isInPain()));
		wasSeen = wasSeen || (wraith.isAlive() && !wraith.isUnseen());
	}
	CHECK(wasSeen); // al darle, se deja ver un momento
	CHECK_FALSE(wraith.isAlive());
	CHECK_FALSE(wraith.isUnseen()); // y al caer, para siempre

	// Los demás no se esconden.
	Blueprint plan = createCorridor();
	plan.guards[0].kind = GuardKind::Plain;
	Session other(plan);
	REQUIRE(Bot(other).goTo(1));
	other.turn(std::numbers::pi / 2 - other.look().yaw, 0);
	CHECK_FALSE(other.guards()[0].isUnseen());
	CHECK(other.isOnTarget());
}

TEST_CASE("Un espectro va en el fichero, y se avisa si no hay dónde verlo") {
	Blueprint plan = createCorridor();
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("wraith 1: still") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> read = readBlueprint(text, error);
	REQUIRE(read);
	CHECK(read->guards[0].kind == GuardKind::Wraith);
	CHECK(writeBlueprint(*read) == text);

	const auto complains = [](const Blueprint& blueprint) {
		const std::vector<Problem> problems = checkBlueprint(blueprint);
		return std::any_of(problems.begin(), problems.end(), [](const Problem& problem) { return problem.text.find("mirror or puddle") != std::string::npos; });
	};
	CHECK(complains(plan));
	plan.props->push_back({PropKind::Mirror, 5, East, kWallMirror});
	CHECK_FALSE(complains(plan));
}

TEST_CASE("Un espectro tiene su voz y su dibujo") {
	Session session(createCorridor());
	CHECK(beastOf(session, 0) == Beast::Wraith);
	CHECK(std::string(planOf(sheetOf({.kind = FigureKind::Wraith})).file) == std::string("monster_") + nameBeast(Beast::Wraith));
	CHECK(sheetOf({.kind = FigureKind::Wraith, .age = 1}) == Sheet::WraithDeath);
	CryListener listener(session);
	REQUIRE(Bot(session).goTo(2));
	std::vector<Cry> cries;
	for (int frame = 0; frame < 8 * 120; ++frame) {
		session.step(kStay, kFrame);
		for (const HeardCry& cry : listener.listen(session, kFrame)) {
			cries.push_back(cry.cry);
		}
	}
	CHECK(std::count(cries.begin(), cries.end(), Cry::Sight) >= 1);
	CHECK(std::count(cries.begin(), cries.end(), Cry::Pain) == 0); // descansar después de dar no le duele
}

TEST_CASE("Los espectros están en la sala de los espejos, en el parque de atracciones y en la casa encantada") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.id);
		const Blueprint blueprint = createBlueprint(level);
		CHECK(blueprint.hasGuard(GuardKind::Wraith) == (level.id == "h35" || level.id == "h63" || level.id == "h71" || level.id == "h75"));
		// El espejo de pared entera solo lo hay donde alguien lo pone.
		const std::vector<Prop> props = propsOf(blueprint);
		const auto count = std::count_if(props.begin(), props.end(), [](const Prop& prop) { return prop.kind == PropKind::Mirror && prop.variant == kWallMirror; });
		CHECK((level.id == "h35" ? count > 15 : count == 0));
		if (level.id == "h35") {
			CHECK(checkBlueprint(blueprint).empty());
		}
	}
}
