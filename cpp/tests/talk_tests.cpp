#include "bot.h"
#include "core/language.h"
#include "core/talk.h"

#include "doctest/doctest.h"

using namespace meshmaze;

namespace {

constexpr double kFrame = 1.0 / 120;

// Un pasillo recto de catorce celdas: el inicio en una punta, la salida en la otra y el amigo en la nueve.
Blueprint createCorridor() {
	Blueprint plan = createEmptyBlueprint({14, 1, 3});
	for (int x = 0; x < 13; ++x) {
		setLink(plan.layout, x, East, true);
	}
	plan.layout.exit = 13;
	plan.items = {{ItemKind::Friend, 9}};
	plan.props = std::vector<Prop>{};
	plan.characters = std::vector<CharacterPlan>{};
	return plan;
}

// Deja pasar ese tiempo y devuelve todo lo que se ha dicho.
std::vector<Phrase> listenFor(Talk& talk, Session& session, double seconds) {
	std::vector<Phrase> phrases;
	for (int frame = 0; frame < seconds / kFrame; ++frame) {
		session.step({0.001, 0, false, false}, kFrame);
		if (const auto speech = talk.listen(session, session.takeEvents(), kFrame)) {
			phrases.push_back(speech->phrase);
		}
	}
	return phrases;
}

Cheats createGodMode() { // para que no lo manden al principio
	Cheats cheats;
	cheats.set(Cheat::God, true);
	return cheats;
}

} // namespace

TEST_CASE("Las voces: el amigo llama al jugador cuando lo oye cerca, y lo saluda al juntarse") {
	Session session(createCorridor());
	Talk talk;
	CHECK(listenFor(talk, session, 2).empty()); // a nueve pasos no lo oye
	REQUIRE(Bot(session).goTo(3));
	session.takeEvents();
	CHECK(listenFor(talk, session, 7) == std::vector{Phrase::FriendHere});
	CHECK(listenFor(talk, session, 7) == std::vector{Phrase::FriendHere}); // no se cansa, pero tampoco agobia
	REQUIRE(Bot(session).goTo(9));
	CHECK(listenFor(talk, session, 7) == std::vector{Phrase::FriendJoined});
}

TEST_CASE("Las voces: la llamada del amigo viene de donde está él") {
	Session session(createCorridor());
	REQUIRE(Bot(session).goTo(5));
	Talk talk;
	session.turn(-session.look().yaw, 0); // mirando hacia -z: el este queda a la derecha
	const auto speech = talk.listen(session, {}, kFrame);
	REQUIRE(speech);
	CHECK(speech->hearing.right > 2 * speech->hearing.left);
}

TEST_CASE("Las voces: el amigo avisa de un vigilante cercano una sola vez, y no si ya persigue al jugador") {
	Blueprint plan = createCorridor();
	plan.items = {{ItemKind::Friend, 1}};
	// El vigilante está quieto en un callejón: cerca por el camino, pero sin verlo.
	setLink(plan.layout, 6, South, true);
	plan.guards = {{.cell = 6 + 14, .patrol = Patrol::Still}};
	Session session(plan);
	Talk talk;
	REQUIRE(Bot(session).goTo(1));
	CHECK(listenFor(talk, session, 4) == std::vector{Phrase::FriendJoined}); // aún está a seis pasos
	REQUIRE(Bot(session).goTo(3));
	session.takeEvents();
	CHECK(listenFor(talk, session, 20) == std::vector{Phrase::FriendCareful});
}

TEST_CASE("Las voces: el amigo dice que ha disparado, y que ya puede otra vez") {
	Blueprint plan = createCorridor();
	plan.items = {{ItemKind::Friend, 1}};
	plan.guards = {{.cell = 5, .patrol = Patrol::Still}};
	Session session(plan);
	session.setCheats(createGodMode());
	Talk talk;
	REQUIRE(Bot(session).goTo(1));
	const std::vector<Phrase> phrases = listenFor(talk, session, 14);
	CHECK(std::count(phrases.begin(), phrases.end(), Phrase::FriendGo) >= 1);
	CHECK(std::count(phrases.begin(), phrases.end(), Phrase::FriendReady) >= 1);
}

TEST_CASE("Las voces: el amigo celebra la salida, y nadie habla en un laberinto sin personas") {
	Blueprint plan = createCorridor();
	Session session(plan);
	Talk talk;
	REQUIRE(Bot(session).goTo(9));
	session.takeEvents();
	REQUIRE(Bot(session).goTo(13));
	REQUIRE(session.isFinished());
	const auto speech = talk.listen(session, session.takeEvents(), kFrame);
	REQUIRE(speech);
	CHECK(speech->phrase == Phrase::FriendWin);

	plan.items.clear();
	Session lonely(plan);
	Talk silence;
	Bot(lonely).goTo(13);
	CHECK_FALSE(silence.listen(lonely, lonely.takeEvents(), kFrame));
}

TEST_CASE("Las voces: un explorador indica el camino cuando empieza a señalarlo") {
	Blueprint plan = createCorridor();
	plan.items.clear();
	plan.characters = {{CharacterKind::Explorer, 1}};
	Session session(plan);
	Talk talk;
	std::vector<Phrase> phrases;
	for (int second = 0; second < 40 && phrases.empty(); ++second) {
		const std::vector<Phrase> heard = listenFor(talk, session, 1);
		phrases.insert(phrases.end(), heard.begin(), heard.end());
	}
	CHECK(phrases == std::vector{Phrase::ExplorerWay});
}

TEST_CASE("Las voces: cada frase tiene su texto y su fichero en los dos idiomas") {
	for (int i = 0; i < kPhraseCount; ++i) {
		const auto phrase = static_cast<Phrase>(i);
		setLanguage(Language::English);
		const std::string english = phraseText(phrase);
		CHECK(phraseFile(phrase).starts_with("en_"));
		setLanguage(Language::Spanish);
		CHECK(phraseText(phrase) != english);
		CHECK(phraseFile(phrase).starts_with("es_"));
		setLanguage(Language::English);
	}
}
