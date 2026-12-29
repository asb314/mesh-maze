#include "core/talk.h"

#include "core/language.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

namespace {

constexpr double kPhraseSeconds = 2.5; // entre una frase y la siguiente, salvo que haya prisa
constexpr double kCallSeconds = 8;
constexpr double kHushSeconds = 20;
constexpr int kHushSteps = 2; // a estos pasos, quien se esconde pide silencio
constexpr double kWarningSeconds = 15;
constexpr double kExplorerSeconds = 10;
constexpr double kVoiceRange = 12; // a los pasos a los que ya no se oye a nadie
constexpr double kCompanionVoice = 0.7; // quien va al lado: se le oye siempre igual de bien

struct PhrasePlan {
	const char* file;
	const char* text;
};
// tools/make_sounds.py las lee de aquí para grabarlas, y la traducción, de language.cpp.
constexpr PhrasePlan kPhrases[] = {
	{"friend_here", "Hey! Over here!"},
	{"friend_joined", "At last! I'm coming with you."},
	{"friend_careful", "Careful. There is one nearby."},
	{"friend_listen", "Quiet. I hear something."},
	{"friend_go", "Got it! Run, now!"},
	{"friend_ready", "I can shoot again."},
	{"friend_again", "That was close. Let's try again."},
	{"friend_secret", "Wow! How did you know?"},
	{"friend_win", "We made it!"},
	{"explorer_way", "This way!"},
	{"explorer_go", "That is the way."},
	{"survivor_here", "Help! Get me out of here!"},
	{"survivor_joined", "Thank you! I'm right behind you."},
	{"survivor_all", "That's all of us. Let's get out!"},
	{"survivor_scared", "Don't leave me here!"},
	{"survivor_win", "We're out! Thank you!"},
	{"bystander_hide", "Quiet! Don't bring them here."},
	{"bystander_help", "Help! It has seen me!"},
};
static_assert(std::size(kPhrases) == kPhraseCount);

bool contains(const std::vector<GameEvent>& events, std::initializer_list<GameEvent> wanted) {
	return std::find_first_of(events.begin(), events.end(), wanted.begin(), wanted.end()) != events.end();
}

// ¿Hay algún vigilante a pocos pasos? Los aturdidos no cuentan.
bool hasGuardNear(const Session& session) {
	const std::vector<int> steps = stepsFrom(session.layout(), session.currentCell());
	return std::any_of(session.guards().begin(), session.guards().end(), [&](const Guard& guard) {
		return guard.isAlive() && !guard.isResting() && steps[session.layout().indexAt(guard.position())] <= kFriendWarning;
	});
}

} // namespace

const char* phraseText(Phrase phrase) {
	return tr(kPhrases[static_cast<int>(phrase)].text);
}

std::string phraseFile(Phrase phrase) {
	return std::string(chosenLanguage() == Language::Spanish ? "es_" : "en_") + kPhrases[static_cast<int>(phrase)].file;
}

Speaker speakerOf(Phrase phrase) {
	return phrase < Phrase::ExplorerWay ? Speaker::Friend : phrase < Phrase::SurvivorHere ? Speaker::Explorer : phrase < Phrase::BystanderHide ? Speaker::Survivor : Speaker::Bystander;
}

std::optional<Speech> Talk::listen(const Session& session, const std::vector<GameEvent>& events, double seconds) {
	for (double* wait : {&m_silence, &m_callWait, &m_warningWait, &m_explorerWait, &m_helpWait, &m_hushWait}) {
		*wait = std::max(0.0, *wait - seconds);
	}
	std::optional<Speech> speech = hearFriend(session, events);
	if (!speech) {
		speech = hearSurvivors(session, events);
	}
	if (!speech) {
		speech = hearBystanders(session, events);
	}
	if (!speech) {
		speech = hearExplorers(session);
	}
	if (speech) {
		m_silence = kPhraseSeconds;
	}
	return speech;
}

std::optional<Speech> Talk::hearFriend(const Session& session, const std::vector<GameEvent>& events) {
	const std::optional<Friend>& companion = session.companion();
	if (!companion) {
		return {};
	}
	if (!session.hasCompanion()) {
		// Todavía espera en su sitio: llama al jugador cuando lo oye cerca.
		if (m_callWait > 0 || m_silence > 0) {
			return {};
		}
		const Maze& layout = session.layout();
		if (stepsFrom(layout, session.currentCell())[layout.indexAt(companion->position())] > kFriendCall) {
			return {};
		}
		m_callWait = kCallSeconds;
		return Speech{Phrase::FriendHere, hearPoint(session, layout, companion->position(), kVoiceRange)};
	}
	const auto say = [](Phrase phrase) { return Speech{phrase, {kCompanionVoice, kCompanionVoice}}; };
	// Lo que acaba de pasar corta lo que estuviera diciendo.
	if (contains(events, {GameEvent::ExitReached})) {
		return say(Phrase::FriendWin);
	}
	if (contains(events, {GameEvent::Caught, GameEvent::BlownUp, GameEvent::BurnedUp, GameEvent::ShotDown, GameEvent::Dissolved, GameEvent::Suffocated, GameEvent::TimeOut, GameEvent::Returned})) {
		return say(Phrase::FriendAgain);
	}
	if (contains(events, {GameEvent::FriendJoined})) {
		return say(Phrase::FriendJoined);
	}
	if (contains(events, {GameEvent::FriendFired})) {
		m_isReloading = true;
		return say(Phrase::FriendGo);
	}
	if (contains(events, {GameEvent::SecretFound})) {
		return say(Phrase::FriendSecret);
	}
	// Lo demás, solo si está callado.
	if (m_silence > 0) {
		return {};
	}
	if (m_isReloading && companion->readiness() >= 1) {
		m_isReloading = false;
		return say(Phrase::FriendReady);
	}
	const bool isNear = hasGuardNear(session);
	const bool isNews = isNear && !m_wasNear && m_warningWait <= 0 && !session.isChased(); // si ya lo persiguen, llega tarde
	m_wasNear = isNear;
	if (!isNews) {
		return {};
	}
	m_warningWait = kWarningSeconds;
	return say(m_warnings++ % 2 == 0 ? Phrase::FriendCareful : Phrase::FriendListen);
}

std::optional<Speech> Talk::hearSurvivors(const Session& session, const std::vector<GameEvent>& events) {
	const std::vector<Survivor>& survivors = session.survivors();
	const auto say = [](Phrase phrase) { return Speech{phrase, {kCompanionVoice, kCompanionVoice}}; };
	if (survivors.empty()) {
		return {};
	}
	if (contains(events, {GameEvent::ExitReached})) {
		return say(Phrase::SurvivorWin);
	}
	if (contains(events, {GameEvent::SurvivorJoined})) {
		return say(session.needsRescue() ? Phrase::SurvivorJoined : Phrase::SurvivorAll);
	}
	// De las que no lo siguen, la que está más cerca.
	const Maze& layout = session.layout();
	const std::vector<int> steps = stepsFrom(layout, session.currentCell());
	const Survivor* nearest = nullptr;
	int fewest = kFriendCall + 1;
	for (const Survivor& survivor : survivors) {
		if (const int away = steps[layout.indexAt(survivor.position())]; !survivor.isFollowing() && away < fewest) {
			nearest = &survivor;
			fewest = away;
		}
	}
	const bool isNews = contains(events, {GameEvent::SurvivorScared});
	if (!nearest || (!isNews && (m_helpWait > 0 || m_silence > 0))) {
		return {};
	}
	m_helpWait = kCallSeconds;
	return Speech{nearest->isScared() ? Phrase::SurvivorScared : Phrase::SurvivorHere, hearPoint(session, layout, nearest->position(), kVoiceRange)};
}

// La que acaban de descubrir grita; y una escondida, si el jugador se le acerca, le pide que no haga ruido.
std::optional<Speech> Talk::hearBystanders(const Session& session, const std::vector<GameEvent>& events) {
	const bool isNews = contains(events, {GameEvent::BystanderSeen});
	if (!isNews && (m_hushWait > 0 || m_silence > 0)) {
		return {};
	}
	const Maze& layout = session.layout();
	const std::vector<int> steps = stepsFrom(layout, session.currentCell());
	const Bystander* nearest = nullptr;
	int fewest = isNews ? static_cast<int>(kVoiceRange) : kHushSteps + 1;
	for (const Bystander& person : session.bystanders()) {
		if (const int away = steps[person.cell()]; person.isAlive() && person.isFleeing() == isNews && away < fewest) {
			nearest = &person;
			fewest = away;
		}
	}
	if (!nearest) {
		return {};
	}
	m_hushWait = kHushSeconds;
	return Speech{isNews ? Phrase::BystanderHelp : Phrase::BystanderHide, hearPoint(session, layout, nearest->position(), kVoiceRange)};
}

std::optional<Speech> Talk::hearExplorers(const Session& session) {
	const std::vector<Character>& characters = session.characters();
	const auto guide = std::find_if(characters.begin(), characters.end(), [](const Character& character) { return character.pointing().has_value(); });
	const bool isGuided = guide != characters.end();
	const bool isNews = isGuided && !m_wasGuided && m_explorerWait <= 0 && m_silence <= 0;
	m_wasGuided = isGuided && (m_wasGuided || isNews);
	if (!isNews) {
		return {};
	}
	m_explorerWait = kExplorerSeconds;
	const Phrase phrase = m_directions++ % 2 == 0 ? Phrase::ExplorerWay : Phrase::ExplorerGo;
	return Speech{phrase, hearPoint(session, session.layout(), guide->position(), kVoiceRange)};
}

} // namespace meshmaze
