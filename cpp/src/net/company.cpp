#include "net/company.h"

#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/letters.h"
#include "core/level.h"

#include <algorithm>
#include <utility>

namespace meshmaze {

namespace {

constexpr double kJoinSeconds = 6; // sin respuesta en este tiempo, ahí no hay nadie
constexpr int kHostPeer = 0;	   // quien se une solo tiene una conexión

enum class Message { Hello = 1, People, Maze, Stop, Steps };

ByteWriter startMessage(Message message) {
	ByteWriter bytes;
	bytes.add(static_cast<std::uint8_t>(message));
	return bytes;
}

// Los nombres y, entre ellos, cuál es el de quien lo recibe.
void addNames(ByteWriter& bytes, const std::vector<std::string>& names, int place) {
	bytes.addNumber(static_cast<std::uint64_t>(place));
	bytes.addNumber(names.size());
	for (const std::string& name : names) {
		bytes.addText(name);
	}
}

// Devuelve false si no puede ser. Quien se une nunca es la primera.
bool takeNames(ByteReader& bytes, std::vector<std::string>& names, int& place) {
	const std::uint64_t which = bytes.takeNumber();
	const std::uint64_t count = bytes.takeNumber();
	if (count < 2 || count > kMostPlayers || which < 1 || which >= count) {
		return false;
	}
	names.clear();
	for (std::uint64_t i = 0; i < count; ++i) {
		names.push_back(cleanName(bytes.takeText()));
	}
	place = static_cast<int>(which);
	return bytes.isFine();
}

// Cómo se juega. La ronda no hace falta: ya va en el mensaje.
constexpr std::uint8_t kFriendlyFireBit = 1;
constexpr std::uint8_t kVersusBit = 2;
constexpr std::uint64_t kMostGoal = 99;
constexpr std::uint64_t kMostMinutes = 60;

void addRules(ByteWriter& bytes, const PartyRules& rules) {
	bytes.add(static_cast<std::uint8_t>((rules.hasFriendlyFire ? kFriendlyFireBit : 0) | (rules.isVersus ? kVersusBit : 0)));
	bytes.addNumber(static_cast<std::uint64_t>(rules.goal));
	bytes.addNumber(static_cast<std::uint64_t>(rules.minutes));
}

// Devuelve false si no puede ser.
bool takeRules(ByteReader& bytes, PartyRules& rules) {
	const std::uint8_t bits = bytes.take();
	rules.hasFriendlyFire = (bits & kFriendlyFireBit) != 0;
	rules.isVersus = (bits & kVersusBit) != 0;
	const std::uint64_t goal = bytes.takeNumber();
	const std::uint64_t minutes = bytes.takeNumber();
	if (goal < 1 || goal > kMostGoal || minutes > kMostMinutes) {
		return false;
	}
	rules.goal = static_cast<int>(goal);
	rules.minutes = static_cast<int>(minutes);
	return bytes.isFine();
}

} // namespace

Company::Company(const std::string& name, bool isHost) : m_name(name), m_isHost(isHost), m_rules(digestOfRules()) {}

std::unique_ptr<Company> Company::host(const std::string& name, const Ports& ports) {
	std::unique_ptr<Company> company(new Company(name, true));
	company->m_people = {name};
	company->m_connection = Connection::host(ports.game, ports.isLocal);
	if (!company->m_connection) {
		company->finish(End::PortBusy);
		return company;
	}
	company->m_beacon = std::make_unique<Beacon>(name, company->m_connection->port(), ports.search, ports.isLocal);
	return company;
}

std::unique_ptr<Company> Company::join(const std::string& name, const std::string& address, int port) {
	std::unique_ptr<Company> company(new Company(name, false));
	company->m_state = State::Joining;
	company->m_connection = Connection::join(address, port);
	if (!company->m_connection) {
		company->finish(End::BadAddress);
	}
	return company;
}

void Company::finish(End end) {
	m_state = State::Over;
	m_end = end;
	m_beacon.reset();
	m_connection.reset();
	m_game.reset();
	m_news.reset();
}

int Company::ping() const {
	int worst = m_isHost || !m_connection ? 0 : m_connection->ping(kHostPeer);
	for (const Guest& guest : m_guests) {
		worst = std::max(worst, m_connection->ping(guest.peer));
	}
	return worst;
}

void Company::update(double seconds) {
	if (!m_connection) {
		return;
	}
	if (m_beacon) {
		m_beacon->setPeople(static_cast<int>(m_people.size()));
		m_beacon->update();
	}
	for (const Connection::Event& event : m_connection->poll()) {
		handle(event);
		if (!m_connection) {
			return;
		}
	}
	if (m_isHost) {
		std::vector<std::pair<int, Farewell>> leaving;
		for (Guest& guest : m_guests) {
			guest.age += guest.isIn ? 0 : seconds;
			if (guest.age > kJoinSeconds) {
				leaving.emplace_back(guest.peer, Farewell::Nonsense); // ha llamado y no dice nada: que deje sitio
			} else if (m_game && guest.number > 0 && m_game->isBroken(guest.number)) {
				leaving.emplace_back(guest.peer, Farewell::OutOfSync);
			}
		}
		for (const auto& [peer, farewell] : leaving) {
			dismiss(peer, farewell);
		}
	} else if (m_game && m_game->isBroken(0)) {
		m_connection->close(kHostPeer, Farewell::OutOfSync);
		finish(End::OutOfSync);
	} else if (m_state == State::Joining) {
		m_age += seconds;
		if (m_age > kJoinSeconds) {
			finish(End::NobodyThere);
		}
	}
}

void Company::send() {
	if (!m_connection || !m_game) {
		return;
	}
	const auto sendTo = [&](int peer, int number) {
		ByteWriter bytes = startMessage(Message::Steps);
		bytes.addNumber(static_cast<std::uint64_t>(m_round));
		Bytes packet = bytes.bytes();
		const Bytes steps = m_game->write(number);
		packet.insert(packet.end(), steps.begin(), steps.end());
		m_connection->send(peer, packet, Connection::Channel::Quick);
	};
	if (!m_isHost) {
		sendTo(kHostPeer, 0);
	}
	for (const Guest& guest : m_guests) {
		if (guest.number > 0) {
			sendTo(guest.peer, guest.number);
		}
	}
}

void Company::handle(const Connection::Event& event) {
	Guest* guest = m_isHost ? findGuest(event.peer) : nullptr;
	switch (event.kind) {
	case Connection::Event::Kind::Joined:
		if (!m_isHost) { // se presenta: qué versión del juego tiene y quién es
			ByteWriter bytes = startMessage(Message::Hello);
			bytes.addNumber(m_rules);
			bytes.addText(m_name);
			m_connection->send(kHostPeer, bytes.bytes(), Connection::Channel::Sure);
		} else if (m_guests.size() + 1 >= kMostPlayers) {
			m_connection->close(event.peer, Farewell::Full);
		} else {
			m_guests.push_back({.peer = event.peer, .name = {}});
		}
		break;
	case Connection::Event::Kind::Message:
		if (guest && !hearGuest(*guest, event.bytes)) {
			dismiss(event.peer, Farewell::Nonsense);
		} else if (!m_isHost && !hearHost(event.bytes)) {
			m_connection->close(kHostPeer, Farewell::Nonsense);
			finish(End::Nonsense);
		}
		break;
	case Connection::Event::Kind::Left:
		if (m_isHost) {
			lose(event.peer);
			break;
		}
		switch (event.farewell) {
		case Farewell::Lost:
			finish(m_state == State::Joining ? End::NobodyThere : End::Lost);
			break;
		case Farewell::Left:
			finish(End::Left);
			break;
		case Farewell::Full:
			finish(End::Full);
			break;
		case Farewell::OtherVersion:
			finish(End::OtherVersion);
			break;
		case Farewell::Nonsense:
			finish(End::Nonsense);
			break;
		case Farewell::OutOfSync:
			finish(End::OutOfSync);
			break;
		}
		break;
	}
}

// ---------------------------------------------------------------------------------------------
// Quien ha creado la partida
// ---------------------------------------------------------------------------------------------

Company::Guest* Company::findGuest(int peer) {
	const auto found = std::find_if(m_guests.begin(), m_guests.end(), [&](const Guest& guest) { return guest.peer == peer; });
	return found == m_guests.end() ? nullptr : &*found;
}

// Lo que dice alguien que se ha unido. Devuelve false si no se entiende o no toca: entonces se corta con él.
bool Company::hearGuest(Guest& guest, const Bytes& bytes) {
	ByteReader reader(bytes);
	const auto message = static_cast<Message>(reader.take());
	if (message == Message::Hello && !guest.isIn) {
		welcome(guest, reader);
		return true;
	}
	if (message != Message::Steps || !guest.isIn) {
		return false;
	}
	const std::uint64_t round = reader.takeNumber();
	if (!m_game || round != static_cast<std::uint64_t>(m_round)) {
		return true; // de otro laberinto
	}
	return guest.number > 0 && m_game->read(guest.number, reader.rest());
}

void Company::welcome(Guest& guest, ByteReader& reader) {
	const std::uint64_t rules = reader.takeNumber();
	const std::string name = cleanName(reader.takeText());
	if (!reader.isFine() || rules != m_rules) { // si su versión saluda de otra manera, tampoco se entenderá
		dismiss(guest.peer, Farewell::OtherVersion);
		return;
	}
	guest.name = name;
	guest.isIn = true;
	tellPeople();
}

// Corta con alguien.
void Company::dismiss(int peer, Farewell farewell) {
	m_connection->close(peer, farewell);
	lose(peer);
}

// Alguien ya no está. Si jugaba, la partida sigue sin él.
void Company::lose(int peer) {
	const Guest* guest = findGuest(peer);
	if (!guest) {
		return;
	}
	const bool wasIn = guest->isIn;
	if (m_game && guest->number > 0) {
		m_game->drop(guest->number);
	}
	std::erase_if(m_guests, [&](const Guest& other) { return other.peer == peer; });
	if (wasIn) {
		tellPeople();
	}
}

// Apunta quiénes están y se lo dice a todas: cada vez que cambia, y al empezar y dejar un laberinto.
void Company::tellPeople() {
	m_people = {m_name};
	for (const Guest& guest : m_guests) {
		if (guest.isIn) {
			m_people.push_back(guest.name);
		}
	}
	m_isPlaying = m_game.has_value();
	m_state = m_people.size() > 1 || m_isPlaying ? State::Together : State::Waiting;
	int place = 0;
	for (const Guest& guest : m_guests) {
		if (guest.isIn) {
			ByteWriter bytes = startMessage(Message::People);
			bytes.add(m_isPlaying ? 1 : 0);
			addNames(bytes, m_people, ++place);
			m_connection->send(guest.peer, bytes.bytes(), Connection::Channel::Sure);
		}
	}
}

std::optional<Company::SharedMaze> Company::start(const SharedMaze& maze) {
	const std::string text = writeBlueprint(maze.blueprint);
	std::string error;
	const std::optional<Blueprint> blueprint = readBlueprint(text, error);
	if (!m_isHost || !m_connection || !blueprint || !isPlayable(*blueprint)) {
		return std::nullopt;
	}
	m_playing = m_people;
	m_game.emplace(0, static_cast<int>(m_playing.size()));
	++m_round;
	int number = 0;
	for (Guest& guest : m_guests) {
		if (guest.isIn) {
			guest.number = ++number;
			ByteWriter bytes = startMessage(Message::Maze);
			bytes.addNumber(static_cast<std::uint64_t>(m_round));
			addNames(bytes, m_playing, number);
			bytes.addSigned(maze.level);
			addRules(bytes, maze.rules);
			bytes.addText(text);
			m_connection->send(guest.peer, bytes.bytes(), Connection::Channel::Sure);
		}
	}
	tellPeople();
	SharedMaze shared = {maze.level, *blueprint, maze.rules};
	shared.rules.round = m_round;
	return shared;
}

void Company::stop() {
	if (!m_isHost || !m_game) {
		return;
	}
	m_game.reset();
	for (Guest& guest : m_guests) {
		if (guest.isIn) {
			guest.number = -1;
			m_connection->send(guest.peer, startMessage(Message::Stop).bytes(), Connection::Channel::Sure);
		}
	}
	tellPeople();
}

// ---------------------------------------------------------------------------------------------
// Quien se une
// ---------------------------------------------------------------------------------------------

// Lo que dice quien ha creado la partida. Devuelve false si no se entiende o no toca.
bool Company::hearHost(const Bytes& bytes) {
	ByteReader reader(bytes);
	const auto message = static_cast<Message>(reader.take());
	if (message == Message::People) {
		return takePeople(reader);
	}
	if (message == Message::Steps) { // van por otro canal: los primeros pueden llegar antes que el laberinto, y los últimos, después
		const bool isThisOne = reader.takeNumber() == static_cast<std::uint64_t>(m_round);
		return !m_game || !isThisOne || m_game->read(0, reader.rest());
	}
	if (m_state != State::Together) {
		return false;
	}
	if (message == Message::Stop) {
		m_game.reset();
		m_news.reset();
		m_hasStopped = true;
		return true;
	}
	return message == Message::Maze && readMaze(reader);
}

// Quiénes están. La primera vez quiere decir, además, que le han dejado entrar.
bool Company::takePeople(ByteReader& reader) {
	m_isPlaying = reader.take() != 0;
	if (!takeNames(reader, m_people, m_place) || !reader.isOver()) {
		return false;
	}
	m_state = State::Together;
	return true;
}

bool Company::readMaze(ByteReader& reader) {
	SharedMaze maze;
	std::vector<std::string> names;
	int me = 0;
	const auto round = static_cast<int>(reader.takeNumber() & 0xFFFFFF);
	if (!takeNames(reader, names, me)) {
		return false;
	}
	const std::int64_t level = reader.takeSigned();
	maze.level = level >= 0 && level < static_cast<std::int64_t>(campaignLevels().size()) ? static_cast<int>(level) : -1;
	const bool hasRules = takeRules(reader, maze.rules);
	maze.rules.round = round;
	std::string error;
	const std::optional<Blueprint> blueprint = readBlueprint(reader.takeText(), error);
	if (!hasRules || !reader.isFine() || !reader.isOver() || !blueprint || !isPlayable(*blueprint)) {
		return false;
	}
	maze.blueprint = *blueprint;
	m_round = round;
	m_playing = names;
	m_game.emplace(me, static_cast<int>(names.size()));
	m_news = maze;
	m_hasStopped = false;
	return true;
}

std::optional<Company::SharedMaze> Company::takeMaze() {
	return std::exchange(m_news, std::nullopt);
}

bool Company::takeStop() {
	return std::exchange(m_hasStopped, false);
}

} // namespace meshmaze
