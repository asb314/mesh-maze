// Los cables rotos y las lámparas flojas.
#include "bot.h"
#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/difficulty.h"
#include "core/hearing.h"
#include "core/light.h"
#include "core/progress.h"
#include "editor/editor.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <set>

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;
constexpr int kLength = 8;
constexpr int kCable = 3;

// Un pasillo recto con un cable en medio: el inicio en una punta y la salida en la otra. Al lado, otra fila cerrada.
//   S . . k . . . E
Blueprint createCorridor() {
	Blueprint plan = createEmptyBlueprint({kLength, 1, 2});
	for (int x = 0; x + 1 < kLength; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = kLength - 1;
	plan.items = {{ItemKind::Cable, kCable}};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

std::vector<GameEvent> wait(Session& session, double seconds) {
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
	}
	return session.takeEvents();
}

int count(const std::vector<GameEvent>& events, GameEvent event) {
	return static_cast<int>(std::count(events.begin(), events.end(), event));
}

// Va a esa celda, y espera allí a que acabe la descarga que haya.
void standAt(Session& session, int cell) {
	REQUIRE(Bot(session).goTo(cell));
	while (session.cables()[0].isLive()) {
		wait(session, kFrame);
	}
	session.takeEvents();
}

} // namespace

TEST_CASE("Un cable roto descansa, avisa cada vez más y da la descarga") {
	double last = 0;
	for (double time = kCableRest + 0.01; time < kCablePeriod; time += 0.05) {
		CHECK(sparkAt(time) >= last);
		last = sparkAt(time);
	}
	CHECK(last == 1);
	CHECK(sparkAt(0) < 0.1);
	CHECK(sparkAt(kCableRest + 0.01) > 2 * sparkAt(kCableRest - 0.01)); // se nota que empieza a avisar
	CHECK(sparkAt(kCableRest + kCableWarning - 0.01) < 1);
	Cable cable{.cell = 0, .reach = {0}};
	CHECK(cable.secondsLeft() == doctest::Approx(kCableRest + kCableWarning));
	cable.step(kCableRest + kCableWarning + 0.01);
	CHECK(cable.isLive());
	CHECK(cable.secondsLeft() == 0);
	cable.step(kCableStrike);
	CHECK_FALSE(cable.isLive());
}

TEST_CASE("Quien se queda debajo pierde un corazón por descarga, y quien está al lado, ninguno") {
	for (const bool gravity : {false, true}) {
		CAPTURE(gravity);
		Blueprint plan = createCorridor();
		plan.gravity = gravity;
		Session session(plan);
		CHECK(session.hasHearts());
		standAt(session, kCable - 1);
		CHECK(count(wait(session, 2 * kCablePeriod), GameEvent::Shocked) == 0);
		standAt(session, kCable);
		CHECK(count(wait(session, kCablePeriod), GameEvent::Shocked) == 1);
		CHECK(session.hearts() == kHearts - 1);
		CHECK(count(wait(session, kCablePeriod), GameEvent::Shocked) == 1);
		CHECK(count(wait(session, kCablePeriod), GameEvent::Electrocuted) == 1);
		CHECK(session.timesCaught() == 1);
		CHECK(session.currentCell() == 0); // vuelve al inicio
	}
}

TEST_CASE("A quien cruza justo después de la descarga no le da, y a quien entra en ella, sí") {
	Session session(createCorridor());
	Bot bot(session);
	REQUIRE(bot.goTo(session.maze().exit)); // espera a que acabe
	CHECK(session.isFinished());
	CHECK(session.hearts() == kHearts);

	Session late(createCorridor());
	standAt(late, kCable - 1);
	while (!late.cables()[0].isLive()) {
		wait(late, kFrame);
	}
	late.turn(std::numbers::pi / 2 - late.look().yaw, -late.look().pitch);
	for (int frame = 0; frame < 0.4 / kFrame; ++frame) { // entra con la descarga empezada
		late.step({1, 0, false, false}, kFrame);
	}
	CHECK(late.currentCell() == kCable);
	CHECK(late.hearts() == kHearts - 1);
}

TEST_CASE("La armadura para la descarga una vez, y el traje y el truco, siempre") {
	Blueprint plan = createCorridor();
	plan.items.push_back({ItemKind::Armor, 1});
	Session armored(plan);
	standAt(armored, kCable);
	CHECK(count(wait(armored, kCablePeriod), GameEvent::Shocked) == 0);
	CHECK(armored.hearts() == kHearts);
	CHECK(count(wait(armored, kCablePeriod), GameEvent::Shocked) == 1);

	plan.items.back().kind = ItemKind::Suit;
	Session suited(plan);
	standAt(suited, kCable);
	REQUIRE(suited.hasPower(Power::Suit));
	CHECK(count(wait(suited, kCablePeriod), GameEvent::Shocked) == 0);
	CHECK(suited.hearts() == kHearts);

	Session cheater(createCorridor());
	Cheats cheats;
	cheats.set(Cheat::God, true);
	cheater.setCheats(cheats);
	standAt(cheater, kCable);
	CHECK(count(wait(cheater, 2 * kCablePeriod), GameEvent::Shocked) == 0);
	CHECK(cheater.hearts() == kHearts);
}

TEST_CASE("Sobre un estanque, la descarga llega a toda su agua, y solo a esa") {
	Blueprint plan = createCorridor();
	plan.gravity = true;
	for (const int cell : {2, 3, 4, 6, kLength + 3}) { // el de la 6 es otro, y el de la fila de al lado también: hay pared
		plan.waters[cell] = Water::Pond;
	}
	Session session(plan);
	const std::vector<int>& reach = session.cables()[0].reach;
	CHECK(std::set<int>(reach.begin(), reach.end()) == std::set<int>{2, 3, 4});
	standAt(session, 4);
	CHECK(count(wait(session, kCablePeriod), GameEvent::Shocked) == 1);
	standAt(session, 5); // fuera del agua
	CHECK(count(wait(session, kCablePeriod), GameEvent::Shocked) == 0);
	standAt(session, 6);
	CHECK(count(wait(session, kCablePeriod), GameEvent::Shocked) == 0);
}

TEST_CASE("Con varias personas, una descarga le quita un corazón a cada una de las que pilla, y a nadie más") {
	Blueprint plan = createCorridor();
	plan.gravity = true;
	for (const int cell : {2, 3, 4}) {
		plan.waters[cell] = Water::Pond;
	}
	constexpr int kPeople = 3;
	constexpr int kPlaces[kPeople] = {2, 3, 1}; // dos en el agua y una en seco
	Session session(plan, kPeople);
	for (int who = 0; who < kPeople; ++who) {
		session.watch(who);
		session.turn(std::numbers::pi / 2 - session.look().yaw, -session.look().pitch);
	}
	while (!session.cables()[0].isLive()) {
		session.stepAll(std::vector<PlayerInput>(kPeople), kFrame);
	}
	while (session.cables()[0].isLive()) {
		session.stepAll(std::vector<PlayerInput>(kPeople), kFrame);
	}
	const double start = session.cables()[0].time;
	while (session.cables()[0].time < start + kCablePeriod - 0.02) { // van justo después de una, y esperan a la siguiente
		std::vector<PlayerInput> inputs(kPeople);
		for (int who = 0; who < kPeople; ++who) {
			session.watch(who);
			inputs[who].forward = session.position()[0] < kPlaces[who] + 0.5 ? 1 : 0;
		}
		session.stepAll(inputs, kFrame);
	}
	for (int who = 0; who < kPeople; ++who) {
		session.watch(who);
		CHECK(session.currentCell() == kPlaces[who]);
		CHECK(session.hearts() == (kPlaces[who] == 1 ? kHearts : kHearts - 1));
	}
}

TEST_CASE("A un vigilante solo le da la descarga si va detrás del jugador") {
	Blueprint plan = createCorridor();
	plan.guards = {{.cell = kCable, .patrol = Patrol::Still}};
	plan.items.push_back({ItemKind::Invisibility, 1});
	Session calm(plan);
	standAt(calm, 1); // invisible: no lo ve
	CHECK(calm.guards()[0].health() == kGuardHealth);
	wait(calm, kCablePeriod);
	CHECK(calm.guards()[0].health() == kGuardHealth);

	// Lo persigue por debajo del cable: alguna de las veces le da.
	plan.items.pop_back();
	plan.guards[0].cell = kCable + 2;
	bool isHurt = false;
	for (int delay = 0; delay < 8 && !isHurt; ++delay) {
		Session chased(plan);
		wait(chased, 0.5 * delay);
		REQUIRE(Bot(chased).goTo(1));
		for (int frame = 0; frame < 6 / kFrame && !isHurt; ++frame) {
			chased.step({0.001, 0, false, false}, kFrame);
			isHurt = chased.guards()[0].health() < kGuardHealth;
		}
	}
	CHECK(isHurt);
}

TEST_CASE("Se avisa al acercarse a un cable, y suena más cuando va a dar") {
	Session session(createCorridor());
	standAt(session, kCable - 1);
	CHECK(session.isByCable());
	double calm = 0;
	double loud = 0;
	for (int frame = 0; frame < kCablePeriod / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
		const CableHearing heard = hearCables(session);
		CHECK(heard.hearing.left + heard.hearing.right > 0);
		double& loudest = session.cables()[0].isLive() ? loud : calm;
		loudest = std::max(loudest, heard.hearing.left + heard.hearing.right);
	}
	CHECK(loud > 1.2 * calm);
	Blueprint silent = createCorridor();
	silent.items.clear();
	CHECK(hearCables(Session(silent)).hearing.left == 0);
}

TEST_CASE("Los cables van y vuelven del fichero, con su letra y su leyenda, y solo donde caben") {
	const Blueprint plan = createCorridor();
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("# k a broken cable") != std::string::npos);
	std::string error;
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	REQUIRE_MESSAGE(copy, error);
	CHECK(copy->items == plan.items);
	Blueprint without = plan;
	without.items.clear();
	CHECK(writeBlueprint(without).find("cable") == std::string::npos);

	Blueprint tall = createEmptyBlueprint({4, 2, 2});
	for (const int cell : {0, 1, 2}) {
		setLink(tall.layout, cell, East, true);
	}
	setLink(tall.layout, 3, Up, true);
	CHECK_FALSE(fitsCable(tall, 0)); // el inicio
	CHECK(fitsCable(tall, 1));
	CHECK(fitsCable(tall, 2));
	CHECK_FALSE(fitsCable(tall, 3)); // por ahí se sube
	CHECK_FALSE(fitsCable(tall, 5)); // no hay por dónde llegar
	tall.waters[1] = Water::Deep;
	tall.crushers[2] = true;
	CHECK_FALSE(fitsCable(tall, 1));
	CHECK_FALSE(fitsCable(tall, 2));
	tall.waters[1] = Water::Pond;
	CHECK(fitsCable(tall, 1));
	tall.items = {{ItemKind::Cable, 2}};
	CHECK_FALSE(readBlueprint(writeBlueprint(tall), error));
	CHECK_MESSAGE(error.find("broken cable") != std::string::npos, error);
}

TEST_CASE("El editor pone y quita cables, y quita el que ya no cabe") {
	Editor editor(createCorridor());
	const auto click = [&](int cell, int side, bool isErasing = false) {
		editor.press({cell, side}, isErasing);
		editor.release();
	};
	editor.tool = Tool::Crystal;
	editor.item = ItemKind::Cable;
	click(5, -1);
	CHECK(editor.blueprint().items.size() == 2);
	click(0, -1); // el inicio
	click(kLength + 3, -1); // donde no se llega
	CHECK(editor.blueprint().items.size() == 2);
	click(5, -1, true);
	CHECK(editor.blueprint().items.size() == 1);
	CHECK(checkBlueprint(editor.blueprint()).empty());
	Blueprint plan = createCorridor();
	plan.items.push_back({ItemKind::Suit, 5});
	CHECK(checkBlueprint(plan).empty()); // el traje sirve
	plan.items.erase(plan.items.begin());
	CHECK(checkBlueprint(plan).size() == 1);
	// Una lámpara del techo le deja el sitio.
	plan = createCorridor();
	plan.props = std::vector<Prop>{{PropKind::Lamp, kCable, Up}, {PropKind::Lamp, 5, Up}};
	const std::vector<Prop> props = propsOf(plan);
	REQUIRE(props.size() == 1);
	CHECK(props[0].cell == 5);
}

TEST_CASE("Los cables al azar caben, dejan sitio para esperar, están lejos del inicio y no mueven lo demás") {
	int found = 0;
	for (int number = 0; number < 100; ++number) {
		CAPTURE(number);
		Level level = createRandomLevel(static_cast<Difficulty>(1 + number % 4), "cables" + std::to_string(number));
		CHECK((level.cables >= 0 && level.cables <= kMaxCables));
		level.cables = number % (kMaxCables + 1);
		level.grenades = level.bystanders = 0; // van detrás
		const Blueprint plan = createBlueprint(level);
		CHECK(createBlueprint(level).items == plan.items);
		level.cables = 0;
		const Blueprint without = createBlueprint(level);
		REQUIRE(plan.items.size() >= without.items.size());
		CHECK(std::equal(without.items.begin(), without.items.end(), plan.items.begin()));
		CHECK(plan.guards.size() == without.guards.size());
		const std::vector<int> steps = stepsFrom(layoutWithoutSecrets(plan), plan.layout.start);
		for (std::size_t i = without.items.size(); i < plan.items.size(); ++i) {
			const int cell = plan.items[i].cell;
			REQUIRE(plan.items[i].kind == ItemKind::Cable);
			CHECK(fitsCable(plan, cell));
			CHECK(steps[cell] >= 4);
			CHECK_FALSE(without.isTaken(cell));
			CHECK_FALSE(plan.burning[cell]);
			++found;
		}
		CHECK(checkBlueprint(plan).size() <= checkBlueprint(without).size());
		std::string error;
		CHECK_MESSAGE(readBlueprint(writeBlueprint(plan), error), error);
	}
	CHECK(found > 100);

	Progress progress;
	progress.freeMaze.cables = 3;
	CHECK(Progress::fromText(progress.toText()).freeMaze.cables == 3);
}

TEST_CASE("Con cables al azar se llega a la salida sin que dé ninguno") {
	int total = 0;
	for (int number = 0; number < 10; ++number) {
		CAPTURE(number);
		Level level = createRandomLevel(Difficulty::Hard, "calambre" + std::to_string(number));
		level.guards = level.spiders = level.ambushes = level.shooters = level.hunters = level.fires = level.weapons = 0;
		level.hasFriend = false;
		level.cables = kMaxCables;
		Session session(level);
		total += static_cast<int>(session.cables().size());
		Bot bot(session);
		REQUIRE(bot.openDoors());
		REQUIRE(bot.sneakTo(session.maze().exit));
		CHECK(session.isFinished());
		const std::vector<GameEvent> events = session.takeEvents();
		CHECK(count(events, GameEvent::Shocked) == 0);
		CHECK(session.timesCaught() == 0);
	}
	CHECK(total > 20);
}

TEST_CASE("En la campaña hay cables en la fábrica, en la ventilación y en la central eléctrica, y en ningún otro nivel") {
	for (const Level& level : campaignLevels()) {
		CAPTURE(level.name);
		CHECK(Session(level).cables().size() == (level.id == "h40" || level.id == "n22" ? 2 : level.id == "h64" ? 3 : 0));
	}
}

TEST_CASE("Una lámpara floja se apaga a ratos, nunca más de tres veces en un segundo, y cada una a su aire") {
	constexpr double kStep = 1.0 / 240;
	std::set<std::string> rhythms;
	for (int cell = 0; cell < 40; ++cell) {
		CAPTURE(cell);
		std::vector<double> falls;
		std::string rhythm;
		double last = loosePowerAt(0, cell);
		double lit = 0;
		for (double time = 0; time < 60; time += kStep) {
			const double power = loosePowerAt(time, cell);
			CHECK((power >= 0 && power <= 1));
			lit += power > 0.8 ? kStep : 0;
			if (power < 0.5 && last >= 0.5) {
				falls.push_back(time);
				const bool isSpaced = falls.size() < 4 || time - falls[falls.size() - 4] >= 1;
				CHECK(isSpaced); // cuatro seguidas no caben en un segundo
			}
			if (std::fmod(time, 0.25) < kStep) {
				rhythm += power > 0.5 ? '#' : '.';
			}
			last = power;
		}
		CHECK(falls.size() > 8);
		CHECK(lit > 30); // más encendida que apagada
		rhythms.insert(rhythm);
		// Con los destellos suaves, sube y baja despacio.
		for (double time = 0; time < 10; time += kStep) {
			CHECK(std::abs(softLoosePowerAt(time + kStep, cell) - softLoosePowerAt(time, cell)) < 0.01);
		}
	}
	CHECK(rhythms.size() == 40);
}

TEST_CASE("Una lámpara floja alumbra para las reglas como las demás, y viene en el fichero y en el editor") {
	Blueprint plan = createCorridor();
	plan.lights.assign(plan.layout.links.size(), Light::Dark);
	plan.props = std::vector<Prop>{{PropKind::Lamp, 5, Up, 1}, {PropKind::Sconce, 6, North, 2}};
	const Session steady(plan);
	CHECK(steady.looseLamps().empty());
	for (Prop& prop : *plan.props) {
		prop.variant += 2 * kLampModels;
		CHECK(isLoose(prop));
		CHECK(isLit(prop));
	}
	const Session loose(plan);
	CHECK(loose.looseLamps() == std::vector<int>{5, 6});
	CHECK(loose.lights() == steady.lights());
	std::string error;
	const std::string text = writeBlueprint(plan);
	CHECK(text.find("lamp 6,1,1 up 8") != std::string::npos);
	const std::optional<Blueprint> copy = readBlueprint(text, error);
	REQUIRE_MESSAGE(copy, error);
	CHECK(copy->props == plan.props);

	Editor editor(createCorridor());
	editor.tool = Tool::Light;
	editor.light = LightOption::LooseLamp;
	const auto click = [&] {
		editor.press({5, -1}, false);
		editor.release();
		return editor.blueprint().props->front();
	};
	CHECK(click() == Prop{PropKind::Lamp, 5, Up, 2 * kLampModels});
	CHECK(click().variant == 2 * kLampModels + 1); // el modelo siguiente
	editor.light = LightOption::Lamp;
	CHECK(click().variant == 1); // la arregla, sin cambiar de modelo
}

TEST_CASE("Solas salen algunas flojas, siempre las mismas, y ninguna donde ya fallan todas") {
	int lamps = 0;
	int looses = 0;
	for (const Level& level : campaignLevels()) {
		const Blueprint plan = createBlueprint(level);
		if (plan.props) {
			continue; // puestas a mano
		}
		const std::vector<Prop> props = propsOf(plan);
		CHECK(propsOf(plan) == props);
		for (const Prop& prop : props) {
			lamps += isLit(prop);
			looses += isLoose(prop);
			CHECK_FALSE((isLoose(prop) && plan.lights[prop.cell] == Light::Flickering));
		}
	}
	CHECK(looses > lamps / 8);
	CHECK(looses < lamps / 2);
}
