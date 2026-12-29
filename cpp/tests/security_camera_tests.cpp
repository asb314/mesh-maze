// Las cámaras de seguridad: lo que ven, la alarma, cómo se rompen y dónde caben.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/security_camera.h"
#include "core/thing_sound.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr int kCamera = 9;
constexpr int kLength = 14;

// Un pasillo recto de catorce celdas: el inicio en una punta, la salida en la otra y una cámara en medio. En otra fila, aparte
// pero unido por la salida, espera un vigilante quieto.
Blueprint createCorridor() {
	Blueprint plan = createEmptyBlueprint({kLength, 1, 3});
	for (int x = 0; x < kLength - 1; ++x) {
		setLink(plan.layout, x, East, true);
		setLink(plan.layout, kLength + x, East, true);
	}
	plan.layout.exit = kLength - 1;
	setLink(plan.layout, kLength - 1, South, true);
	plan.items.push_back({ItemKind::Camera, kCamera});
	plan.guards.push_back({.cell = kLength, .patrol = Patrol::Still});
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Avanza por el pasillo hasta esa celda y se para.
void walkTo(Session& session, int cell) {
	session.turn(std::numbers::pi / 2 - session.look().yaw, -session.look().pitch);
	const double target = cell + 0.5;
	for (int frame = 0; frame < 120 * 60 && session.position()[0] < target; ++frame) {
		session.step({1, 0, false, false}, kFrame);
	}
}

// Se queda quieto y devuelve lo que ha pasado.
std::vector<GameEvent> wait(Session& session, double seconds) {
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	return session.takeEvents();
}

int count(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

constexpr double kRound = 2 * (kCameraStare + kCameraTurn); // lo que tarda en volver a mirar al mismo sitio, en un pasillo

} // namespace

TEST_CASE("Una cámara mira por turnos a cada pasillo, y mientras gira no ve nada") {
	Blueprint plan = createEmptyBlueprint({3, 1, 3});
	for (const int direction : {East, West, South}) {
		setLink(plan.layout, 4, direction, true);
	}
	SecurityCamera camera(plan.layout, 4);
	std::set<int> seen;
	int blind = 0;
	const int frames = static_cast<int>(3 * (kCameraStare + kCameraTurn) / kFrame);
	Vec3 before = camera.aim();
	for (int frame = 0; frame < frames; ++frame) {
		CHECK(camera.step(false, kFrame) == SecurityCamera::News::None);
		CHECK(length(camera.aim()) == doctest::Approx(1));
		CHECK(length(camera.aim() - before) < 0.05); // gira poco a poco, también al volver a empezar
		before = camera.aim();
		if (camera.direction() < 0) {
			++blind;
		} else {
			seen.insert(camera.direction());
			CHECK(dot(camera.aim(), centerOf(plan.layout.cellOf(plan.layout.neighborOf(4, camera.direction()))) - centerOf(plan.layout.cellOf(4))) == doctest::Approx(1));
		}
	}
	CHECK(seen == std::set<int>{East, West, South});
	CHECK(blind * kFrame == doctest::Approx(3 * kCameraTurn).epsilon(0.03));
}

TEST_CASE("Una cámara avisa antes de dar la alarma, y la repite mientras lo ve") {
	SecurityCamera camera(createCorridor().layout, kCamera);
	CHECK(camera.step(true, kFrame) == SecurityCamera::News::Spotted);
	double seconds = kFrame;
	while (camera.step(true, kFrame) == SecurityCamera::News::None) {
		seconds += kFrame;
		REQUIRE(seconds < 5);
	}
	CHECK(seconds == doctest::Approx(kCameraWarning).epsilon(0.03));
	CHECK(camera.alert() == 1);
	int alarms = 0;
	const double watched = 3.5 * kCameraCall;
	for (int frame = 0; frame < watched / kFrame; ++frame) {
		alarms += camera.step(true, kFrame) == SecurityCamera::News::Alarm;
	}
	CHECK(alarms == 3);
	// Si lo pierde, se queda un momento mirando allí, y luego vuelve a lo suyo.
	const int way = camera.direction();
	CHECK(camera.step(false, kCameraMemory / 2) == SecurityCamera::News::None);
	CHECK(camera.alert() > 0);
	CHECK(camera.direction() == way);
	camera.step(false, kCameraMemory);
	CHECK(camera.alert() == 0);
	CHECK(camera.step(true, kFrame) == SecurityCamera::News::Spotted);
}

TEST_CASE("La alarma de una cámara trae al vigilante, por lejos que esté") {
	Session session(createCorridor());
	const int far = stepsFrom(session.layout(), kCamera - 3)[kLength];
	REQUIRE(far > 15);
	walkTo(session, kCamera - 3);
	const std::vector<GameEvent> events = wait(session, kRound + kCameraWarning);
	CHECK(count(events, GameEvent::CameraSpotted) >= 1);
	CHECK(count(events, GameEvent::CameraAlarm) >= 1);
	wait(session, 6);
	CHECK(stepsFrom(session.layout(), kCamera - 3)[session.layout().indexAt(session.guards()[0].position())] < far - 3);
}

TEST_CASE("Una cámara no ve al jugador debajo de ella, lejos, en el inicio ni si es invisible") {
	Session under(createCorridor());
	Cheats cheats;
	cheats.set(Cheat::God, true);
	under.setCheats(cheats); // para llegar sin que lo vea
	walkTo(under, kCamera);
	under.setCheats({});
	CHECK(under.currentCell() == kCamera);
	CHECK(count(wait(under, 2 * kRound), GameEvent::CameraSpotted) == 0);

	Session far(createCorridor());
	walkTo(far, kCamera - kGuardSight - 1);
	CHECK(count(wait(far, 2 * kRound), GameEvent::CameraSpotted) == 0);
	walkTo(far, kCamera - kGuardSight);
	CHECK(count(wait(far, 2 * kRound), GameEvent::CameraSpotted) > 0);

	Blueprint near = createCorridor();
	near.items = {{ItemKind::Camera, 2}};
	Session start(near);
	CHECK(count(wait(start, 2 * kRound), GameEvent::CameraSpotted) == 0);

	Blueprint hidden = createCorridor();
	hidden.items.push_back({ItemKind::Invisibility, 2});
	Session unseen(hidden);
	walkTo(unseen, kCamera - 2);
	REQUIRE(unseen.hasPower(Power::Invisibility));
	CHECK(count(wait(unseen, kRound), GameEvent::CameraSpotted) == 0);
}

TEST_CASE("A oscuras una cámara solo ve la celda de al lado, y una puerta la tapa") {
	Blueprint dark = createCorridor();
	dark.lights.assign(dark.lights.size(), Light::Dark);
	Session session(dark);
	walkTo(session, kCamera - 2);
	CHECK(count(wait(session, 2 * kRound), GameEvent::CameraSpotted) == 0);
	walkTo(session, kCamera - 1);
	CHECK(count(wait(session, 2 * kRound), GameEvent::CameraSpotted) > 0);

	Blueprint shut = createCorridor();
	shut.doors.push_back({.cell = kCamera - 2, .direction = East});
	Session behind(shut);
	walkTo(behind, kCamera - 4);
	CHECK(count(wait(behind, 2 * kRound), GameEvent::CameraSpotted) == 0);
}

TEST_CASE("Una cámara se rompe de un tiro, se oye, y deja de ver") {
	Blueprint plan = createCorridor();
	plan.items.push_back({ItemKind::Pistol, 1});
	Session session(plan);
	ThingListener listener(session);
	walkTo(session, kCamera - 4);
	REQUIRE(session.weapon() == Weapon::Pistol);
	REQUIRE(session.cameras().size() == 1);
	wait(session, 0.5);
	CHECK(session.isOnTarget());
	listener.listen(session, {});
	session.step({0, 0, false, false, true}, kFrame);
	CHECK(session.cameras()[0].isBroken());
	CHECK(session.cameras()[0].direction() == -1);
	CHECK(session.cameras()[0].alert() == 0);
	CHECK_FALSE(session.isOnTarget());
	const std::vector<HeardThing> sounds = listener.listen(session, {});
	REQUIRE(sounds.size() == 1);
	CHECK(sounds[0].sound == ThingSound::GlassBreak);
	session.takeEvents();
	CHECK(count(wait(session, 2 * kRound), GameEvent::CameraSpotted) == 0);
	CHECK_FALSE(session.isByCamera());
}

TEST_CASE("Una explosión también rompe las cámaras de alrededor") {
	Blueprint plan = createCorridor();
	plan.items.push_back({ItemKind::Pistol, 1});
	plan.items.push_back({ItemKind::Barrel, kCamera - 1});
	Session session(plan);
	walkTo(session, kCamera - 5);
	const Vec3 way = session.barrels()[0].position - session.position();
	session.turn(std::atan2(way[0], -way[2]) - session.look().yaw, 0);
	session.step({0, 0, false, false, true}, kFrame);
	REQUIRE_FALSE(session.cameras()[0].isBroken()); // le ha dado al barril
	wait(session, 3);
	CHECK(session.cameras()[0].isBroken());
}

TEST_CASE("Las cámaras van y vuelven del fichero, con su letra y su leyenda") {
	const Blueprint plan = createCorridor();
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("security camera") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	REQUIRE_MESSAGE(copy, error);
	CHECK(copy->items == plan.items);
	Blueprint without = plan;
	without.items.clear();
	CHECK(writeBlueprint(without).find("camera") == std::string::npos);
	// Donde no hay ningún pasillo que mirar, no cabe.
	Blueprint alone = plan;
	alone.items = {{ItemKind::Camera, 2 * kLength}};
	CHECK_FALSE(readBlueprint(writeBlueprint(alone), error));
	CHECK(error.find("camera") != std::string::npos);
}

TEST_CASE("Una cámara no cabe en el inicio, ni sin techo, ni bajo el agua, ni con una prensa") {
	Blueprint plan = createEmptyBlueprint({4, 2, 1});
	for (const int cell : {0, 1, 2}) {
		setLink(plan.layout, cell, East, true);
	}
	setLink(plan.layout, 3, Up, true);
	CHECK_FALSE(fitsCamera(plan, 0));
	CHECK(fitsCamera(plan, 1));
	CHECK(fitsCamera(plan, 2));
	CHECK_FALSE(fitsCamera(plan, 3)); // por ahí se sube
	CHECK_FALSE(fitsCamera(plan, 5)); // no hay por dónde llegar
	plan.waters[1] = Water::Deep;
	plan.crushers[2] = true;
	CHECK_FALSE(fitsCamera(plan, 1));
	CHECK_FALSE(fitsCamera(plan, 2));
	plan.waters[1] = Water::Pond;
	CHECK(fitsCamera(plan, 1));
}

TEST_CASE("Una lámpara del techo deja su sitio a la cámara") {
	Blueprint plan = createCorridor();
	plan.props = std::vector<Prop>{{PropKind::Lamp, kCamera, Up}, {PropKind::Lamp, 3, Up}};
	const std::vector<Prop> props = propsOf(plan);
	REQUIRE(props.size() == 1);
	CHECK(props[0].cell == 3);
}

TEST_CASE("El editor pone y quita cámaras, y avisa si no hay vigilantes") {
	Editor editor(createCorridor());
	editor.tool = Tool::Crystal;
	editor.item = ItemKind::Camera;
	editor.press({4, -1}, false);
	editor.release();
	CHECK(editor.blueprint().items.size() == 2);
	editor.press({0, -1}, false); // el inicio
	editor.release();
	editor.press({2 * kLength + 3, -1}, false); // donde no hay pasillo
	editor.release();
	CHECK(editor.blueprint().items.size() == 2);
	editor.press({4, -1}, true);
	editor.release();
	CHECK(editor.blueprint().items.size() == 1);

	Blueprint alone = createCorridor();
	const auto isComplaint = [](const Problem& problem) { return problem.text.find("camera") != std::string::npos; };
	std::vector<Problem> problems = checkBlueprint(alone);
	CHECK(std::none_of(problems.begin(), problems.end(), isComplaint));
	alone.guards.clear();
	problems = checkBlueprint(alone);
	CHECK(std::any_of(problems.begin(), problems.end(), isComplaint));
}

TEST_CASE("En la campaña hay cámaras en la prisión, la ventilación, el reactor, el silo y el museo, y en ningún otro nivel") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		CHECK(Session(level).cameras().size() == (level.id == "h42" ? 3 : level.id == "n22" || level.id == "h48" || level.id == "h72" ? 2 : level.id == "h67" ? 1 : 0));
	}
}

TEST_CASE("En la prisión, a quien va derecho lo pilla alguna cámara, salga cuando salga") {
	const auto level = std::find_if(campaignLevels().begin(), campaignLevels().end(), [](const Level& l) { return l.id == "h42"; });
	REQUIRE(level != campaignLevels().end());
	for (int delay = 0; delay < 12; ++delay) {
		CAPTURE(delay);
		Session session(*level);
		for (int frame = 0; frame < delay * 120; ++frame) {
			session.step({0.001, 0, false, false}, 1.0 / 120); // apenas se mueve: solo para que corra el tiempo
		}
		Bot bot(session);
		int alarms = 0;
		for (int leg = 0; leg < 200 && alarms == 0 && !session.isFinished(); ++leg) {
			const std::vector<int> path = session.hintPath();
			bot.goTo(path.size() > 1 ? path[1] : session.currentCell());
			for (const GameEvent event : session.takeEvents()) {
				alarms += event == GameEvent::CameraAlarm;
			}
		}
		CHECK(alarms > 0);
	}
}

TEST_CASE("Las cámaras al azar caben, ven bastante, están lejos del inicio y no mueven lo demás") {
	int found = 0;
	for (int number = 0; number < 120; ++number) {
		Level level = createRandomLevel(static_cast<Difficulty>(1 + number % 4), "camaras" + std::to_string(number));
		CHECK((level.cameras == 0 || level.guards + level.spiders > 0));
		level.cameras = number % (kMaxCameras + 1);
		level.gases = level.cables = level.grenades = level.bystanders = 0; // la careta, los cables y las granadas van detrás
		const Blueprint plan = createBlueprint(level);
		CHECK(createBlueprint(level).items == plan.items);
		level.cameras = 0;
		const Blueprint without = createBlueprint(level);
		REQUIRE(plan.items.size() >= without.items.size());
		CHECK(std::equal(without.items.begin(), without.items.end(), plan.items.begin()));
		const std::vector<int> steps = stepsFrom(layoutWithoutSecrets(plan), plan.layout.start);
		std::vector<int> cells;
		for (std::size_t i = without.items.size(); i < plan.items.size(); ++i) {
			const int cell = plan.items[i].cell;
			REQUIRE(plan.items[i].kind == ItemKind::Camera);
			CHECK(fitsCamera(plan, cell));
			CHECK(steps[cell] >= 5);
			CHECK(std::none_of(without.items.begin(), without.items.end(), [&](const ItemPlan& item) { return item.cell == cell; }));
			for (const int other : cells) {
				CHECK(stepsFrom(layoutWithoutSecrets(plan), other)[cell] >= 5);
			}
			cells.push_back(cell);
			++found;
		}
		CHECK(static_cast<int>(cells.size()) <= number % (kMaxCameras + 1));
		std::string error;
		CHECK_MESSAGE(readBlueprint(writeBlueprint(plan), error), error);
	}
	CHECK(found > 100);
}
