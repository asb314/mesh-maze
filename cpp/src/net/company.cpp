#include "net/company.h"

#include "core/blueprint_check.h"
#include "core/blueprint_text.h"
#include "core/letters.h"
#include "core/level.h"

#include <utility>

namespace meshmaze {

namespace {

constexpr double kJoinSeconds = 6; // sin respuesta en este tiempo, ahí no hay nadie

enum class Message { Hello = 1, Maze, Stop, Steps };

ByteWriter startMessage(Message message) {
	ByteWriter bytes;
	bytes.add(static_cast<std::uint8_t>(message));
	return bytes;
}

} // namespace

Company::Company(const std::string& name, bool isHost) : m_name(name), m_isHost(isHost), m_rules(digestOfRules()) {}

std::unique_ptr<Company> Company::host(const std::string& name, const Ports& ports) {
	std::unique_ptr<Company> company(new Company(name, true));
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

void Company::update(double seconds) {
	if (!m_connection) {
		return;
	}
	if (m_beacon) {
		m_beacon->update();
	}
	for (const Connection::Event& event : m_connection->poll()) {
		handle(event);
		if (!m_connection) {
			return;
		}
	}
	if (m_game && m_game->isBroken()) {
		m_connection->close(Farewell::OutOfSync);
		finish(End::OutOfSync);
		return;
	}
	if (m_state == State::Joining || m_hasCaller) {
		m_age += seconds;
		if (m_age > kJoinSeconds && m_state == State::Joining) {
			finish(End::NobodyThere);
		} else if (m_age > kJoinSeconds) {
			m_connection->close(Farewell::Nonsense); // ha llamado y no dice nada: que pase otra
			m_hasCaller = false;
		}
	}
}

void Company::send() {
	if (!m_connection || !m_game) {
		return;
	}
	ByteWriter bytes = startMessage(Message::Steps);
	bytes.addNumber(static_cast<std::uint64_t>(m_round));
	Bytes packet = bytes.bytes();
	const Bytes steps = m_game->write();
	packet.insert(packet.end(), steps.begin(), steps.end());
	m_connection->send(packet, Connection::Channel::Quick);
}

// Quién es y qué versión del juego tiene.
void Company::greet() {
	ByteWriter bytes = startMessage(Message::Hello);
	bytes.addNumber(m_rules);
	bytes.addText(m_name);
	m_connection->send(bytes.bytes(), Connection::Channel::Sure);
}

void Company::handle(const Connection::Event& event) {
	switch (event.kind) {
	case Connection::Event::Kind::Joined:
		m_age = 0;
		if (m_isHost) {
			m_hasCaller = true; // que se presente ella primero
		} else {
			greet();
		}
		break;
	case Connection::Event::Kind::Message:
		hear(event.bytes);
		break;
	case Connection::Event::Kind::Left:
		m_hasCaller = false;
		if (m_state == State::Waiting) {
			break; // no había llegado a entrar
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

// Lo que dice la otra persona. Si no se entiende o no toca, se corta.
void Company::hear(const Bytes& bytes) {
	ByteReader reader(bytes);
	const auto message = static_cast<Message>(reader.take());
	if (message == Message::Hello && m_state != State::Together) {
		const std::uint64_t rules = reader.takeNumber();
		m_partner = cleanName(reader.takeText());
		if (!reader.isFine() || rules != m_rules) { // si su versión saluda de otra manera, tampoco se entenderá
			m_connection->close(Farewell::OtherVersion);
			m_hasCaller = false;
			if (!m_isHost) {
				finish(End::OtherVersion);
			}
			return;
		}
		if (m_isHost) {
			greet();
			m_beacon.reset(); // ya no hace falta que la encuentre nadie más
		}
		m_hasCaller = false;
		m_state = State::Together;
		return;
	}
	bool isFine = m_state == State::Together;
	if (isFine && message == Message::Maze && !m_isHost) {
		SharedMaze maze;
		const auto round = static_cast<int>(reader.takeNumber() & 0xFFFFFF);
		const std::int64_t level = reader.takeSigned();
		maze.level = level >= 0 && level < static_cast<std::int64_t>(campaignLevels().size()) ? static_cast<int>(level) : -1;
		std::string error;
		const std::optional<Blueprint> blueprint = readBlueprint(reader.takeText(), error);
		isFine = reader.isFine() && reader.isOver() && blueprint && isPlayable(*blueprint);
		if (isFine) {
			maze.blueprint = *blueprint;
			begin(round);
			m_news = maze;
			m_hasStopped = false;
		}
	} else if (isFine && message == Message::Stop && !m_isHost) {
		m_game.reset();
		m_news.reset();
		m_hasStopped = true;
	} else if (isFine && message == Message::Steps) {
		const std::uint64_t round = reader.takeNumber();
		if (m_game && round == static_cast<std::uint64_t>(m_round)) { // si no, es de otro laberinto
			isFine = m_game->read(reader.rest());
		}
	} else {
		isFine = false;
	}
	if (!isFine) {
		m_connection->close(Farewell::Nonsense);
		finish(End::Nonsense);
	}
}

void Company::begin(int round) {
	m_round = round;
	m_game.emplace(me());
}

std::optional<Company::SharedMaze> Company::start(const SharedMaze& maze) {
	const std::string text = writeBlueprint(maze.blueprint);
	std::string error;
	const std::optional<Blueprint> blueprint = readBlueprint(text, error);
	if (!m_isHost || m_state != State::Together || !blueprint || !isPlayable(*blueprint)) {
		return std::nullopt;
	}
	begin(m_round + 1);
	ByteWriter bytes = startMessage(Message::Maze);
	bytes.addNumber(static_cast<std::uint64_t>(m_round));
	bytes.addSigned(maze.level);
	bytes.addText(text);
	m_connection->send(bytes.bytes(), Connection::Channel::Sure);
	return SharedMaze{maze.level, *blueprint};
}

void Company::stop() {
	if (m_isHost && m_game && m_connection) {
		m_connection->send(startMessage(Message::Stop).bytes(), Connection::Channel::Sure);
	}
	m_game.reset();
}

std::optional<Company::SharedMaze> Company::takeMaze() {
	return std::exchange(m_news, std::nullopt);
}

bool Company::takeStop() {
	return std::exchange(m_hasStopped, false);
}

} // namespace meshmaze
