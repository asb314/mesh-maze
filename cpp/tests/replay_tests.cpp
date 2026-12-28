#include "core/blueprint_text.h"
#include "core/level.h"
#include "core/random.h"
#include "core/recording.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <numbers>
#include <string>

using namespace meshmaze;

namespace {

// Juega un rato mandando cosas al azar: andar, girar, disparar, empujar paredes, encender la linterna...
Recording playWildly(const Blueprint& blueprint, int seconds, const Cheats& cheats = {}) {
	Recording recording;
	recording.title = "Prueba · " + blueprint.name;
	recording.date = "2026-12-25";
	recording.blueprint = blueprint;
	Session session(blueprint);
	Random random("grabación:" + blueprint.seed);
	const auto give = [&](const Order& order) {
		recording.add(order);
		giveOrder(session, order);
	};
	give(cheatsOrder(cheats));
	for (int part = 0; part < seconds * 4; ++part) {
		Look turn = {(random.below(2001) - 1000) * 0.0011, (random.below(2001) - 1000) * 0.0003};
		give(turnOrder(turn));
		const int choice = random.below(20);
		if (choice < 4) {
			const Order::Kind kinds[] = {Order::Kind::Push, Order::Kind::Flashlight, Order::Kind::Weapon, Order::Kind::Hint, Order::Kind::Throw};
			give({kinds[choice]});
		}
		const PlayerInput input = {random.below(5) == 0 ? -0.37 : 1.0, (random.below(3) - 1) * 0.5, random.below(4) == 0, random.below(6) == 0, random.below(5) == 0};
		for (int step = 0; step < 30; ++step) {
			give(stepOrder(input));
			recording.check(session);
		}
	}
	recording.seconds = session.seconds();
	recording.stars = session.stars();
	return recording;
}

// La repite entera. `session` queda como al acabarla; devuelve false si en algún momento no cuadra.
bool replay(const Recording& recording, Session& session) {
	Playback playback(recording);
	bool isSame = true;
	while (const Order* order = playback.next()) {
		isSame = giveOrder(session, *order) && isSame;
	}
	return isSame;
}

} // namespace

TEST_CASE("Todos los niveles: una partida grabada sale igual al repetirla, también desde su fichero") {
	Cheats strong;
	strong.set(Cheat::God, true);
	strong.set(Cheat::Ammo, true);
	strong.set(Cheat::Keys, true);
	for (std::size_t i = 0; i < campaignLevels().size(); ++i) {
		const Level& level = campaignLevels()[i];
		CAPTURE(level.name);
		Blueprint blueprint = createBlueprint(level);
		blueprint.skill = static_cast<Skill>(i % kSkillCount); // de paso, las cuatro dificultades
		const Recording recording = playWildly(blueprint, 40, i % 2 == 0 ? Cheats{} : strong);
		Session first(recording.blueprint);
		REQUIRE(replay(recording, first));
		CHECK(first.seconds() == recording.seconds);
		CHECK(first.stars() == recording.stars);

		const std::optional<Recording> loaded = Recording::fromText(recording.toText());
		REQUIRE(loaded);
		CHECK(writeBlueprint(loaded->blueprint) == writeBlueprint(recording.blueprint));
		CHECK(loaded->orders == recording.orders);
		CHECK(loaded->steps == 40 * 120);
		Session second(loaded->blueprint);
		REQUIRE(replay(*loaded, second));
		CHECK(second.position() == first.position()); // hasta el último decimal
		CHECK(second.look().yaw == first.look().yaw);
		CHECK(second.seconds() == first.seconds());
		CHECK(second.timesCaught() == first.timesCaught());
		CHECK(second.killCount() == first.killCount());
		CHECK(second.hearts() == first.hearts());
		for (std::size_t guard = 0; guard < first.guards().size(); ++guard) {
			CHECK(second.guards()[guard].position() == first.guards()[guard].position());
		}
	}
}

TEST_CASE("Una partida a medias se guarda, y al seguirla acaba como si no se hubiera dejado") {
	for (const char* id : {"h07", "h25", "h41"}) {
		CAPTURE(id);
		const auto level = std::find_if(campaignLevels().begin(), campaignLevels().end(), [&](const Level& other) { return other.id == id; });
		REQUIRE(level != campaignLevels().end());
		const Recording whole = playWildly(createBlueprint(*level), 40);
		Session once(whole.blueprint);
		REQUIRE(replay(whole, once));

		// La primera mitad, a un fichero.
		Recording half;
		half.blueprint = whole.blueprint;
		half.source = std::string("campaign ") + id;
		Session before(whole.blueprint);
		Playback playback(whole);
		while (playback.seconds() < 17) {
			const Order order = *playback.next();
			half.add(order.kind == Order::Kind::Step ? Order{order.kind, order.a, order.b, order.c} : order);
			giveOrder(before, order);
		}
		half.seal(before);
		const std::optional<Recording> kept = Recording::fromText(half.toText());
		REQUIRE(kept);
		CHECK(kept->source == half.source);
		CHECK(Recording::readHeader(half.toText())->source == half.source);

		// Y la otra, después de cargarla.
		Session after(kept->blueprint);
		REQUIRE(replay(*kept, after));
		while (const Order* order = playback.next()) {
			CHECK(giveOrder(after, *order));
		}
		CHECK(after.position() == once.position());
		CHECK(after.seconds() == once.seconds());
		CHECK(after.hearts() == once.hearts());
	}
	CHECK(playWildly(createBlueprint(campaignLevels()[0]), 5).toText().find("source") == std::string::npos); // solo en las que están a medias
}

TEST_CASE("De la grabación se lee aparte lo que sale en la lista") {
	const Recording recording = playWildly(createBlueprint(campaignLevels()[2]), 5);
	const std::optional<Recording> header = Recording::readHeader(recording.toText());
	REQUIRE(header);
	CHECK(header->title == recording.title);
	CHECK(header->date == "2026-12-25");
	CHECK(header->seconds == doctest::Approx(recording.seconds).epsilon(0.001));
	CHECK(header->orders.empty());
}

TEST_CASE("Los pasos iguales van juntos, y se dan de uno en uno") {
	Recording recording;
	recording.add(stepOrder({1, 0}));
	recording.add(stepOrder({1, 0}));
	recording.add(stepOrder({1, -0.5, true}));
	recording.add({Order::Kind::Push});
	recording.add(stepOrder({1, -0.5, true}));
	CHECK(recording.orders.size() == 4);
	CHECK(recording.steps == 4);
	Playback playback(recording);
	int steps = 0;
	int others = 0;
	while (const Order* order = playback.next()) {
		(order->kind == Order::Kind::Step ? steps : others) += 1;
	}
	CHECK(steps == 4);
	CHECK(others == 1);
	CHECK(playback.isOver());
	CHECK(playback.seconds() == doctest::Approx(playback.length()));
	playback.restart();
	CHECK(playback.seconds() == 0);
	CHECK(playback.next() != nullptr);
}

TEST_CASE("Girar poco a poco no pierde nada por el redondeo") {
	const Blueprint blueprint = createBlueprint(campaignLevels()[0]);
	Session session(blueprint);
	const double before = session.look().yaw;
	Look turn;
	for (int i = 0; i < 10'000; ++i) {
		turn.yaw += 0.000123456;
		giveOrder(session, turnOrder(turn));
	}
	CHECK(session.look().yaw - before == doctest::Approx(1.23456).epsilon(0.0001));
}

TEST_CASE("Se nota si la grabación ya no cuadra con el juego") {
	Recording recording = playWildly(createBlueprint(campaignLevels()[4]), 30);
	for (Order& order : recording.orders) {
		if (order.kind == Order::Kind::Step) {
			order.a = -order.a; // como si ahora se anduviera de otra forma
		}
	}
	Session session(recording.blueprint);
	CHECK(!replay(recording, session));
}

TEST_CASE("Un fichero estropeado no se abre, y no rompe nada") {
	const std::string good = playWildly(createBlueprint(campaignLevels()[1]), 2).toText();
	CHECK(Recording::fromText(good));
	CHECK(!Recording::fromText(""));
	CHECK(!Recording::readHeader("otra cosa"));
	CHECK(!Recording::fromText(good.substr(0, good.find("level\n"))));
	CHECK(!Recording::fromText(good.substr(0, good.find("floor 1"))));
	const auto replaceOrder = [&](const std::string& order) {
		const std::size_t place = good.find("orders\n") + 7;
		return good.substr(0, place) + order + "\n" + good.substr(place);
	};
	CHECK(Recording::fromText(replaceOrder("s 100 0 0 5")));
	CHECK(!Recording::fromText(replaceOrder("s 900 0 0 5")));
	CHECK(!Recording::fromText(replaceOrder("s 100 0 0 -5")));
	CHECK(!Recording::fromText(replaceOrder("s 100 0 0 2000000000")));
	CHECK(!Recording::fromText(replaceOrder("s 100")));
	CHECK(!Recording::fromText(replaceOrder("x 1 2")));
	CHECK(!Recording::fromText(replaceOrder("t 99999999999 0")));
	// Cortado por cualquier sitio, o se abre o no, pero no se cuelga.
	for (std::size_t size = 0; size < good.size(); size += 37) {
		Recording::fromText(good.substr(0, size));
	}
}
