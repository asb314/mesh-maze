#include "net/finder.h"

#include "core/letters.h"
#include "core/player.h"
#include "net/bytes.h"
#include "net/connection.h"
#include "net/datagram.h"

#ifdef _WIN32
#include <iphlpapi.h>
#endif

#include <algorithm>
#include <optional>
#include <tuple>

namespace meshmaze {

namespace {

constexpr const char* kQuestion = "mesh-maze? 2";
constexpr const char* kAnswer = "mesh-maze! 2";
constexpr double kAskSeconds = 1;	 // cada cuánto se pregunta
constexpr double kForgetSeconds = 4; // sin contestar en este tiempo, ya no está
constexpr std::size_t kMostGames = 8;

} // namespace

std::vector<LocalNetwork> listNetworks() {
	std::vector<LocalNetwork> networks;
#ifdef _WIN32
	ULONG size = 32 * 1024;
	std::vector<std::uint8_t> memory;
	ULONG result = ERROR_BUFFER_OVERFLOW;
	const ULONG flags = GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
	for (int tries = 0; tries < 3 && result == ERROR_BUFFER_OVERFLOW; ++tries) {
		memory.resize(size); // si no cabe, dice cuánto necesita
		result = GetAdaptersAddresses(AF_INET, flags, nullptr, reinterpret_cast<IP_ADAPTER_ADDRESSES*>(memory.data()), &size);
	}
	if (result != NO_ERROR) {
		return networks;
	}
	for (const auto* adapter = reinterpret_cast<const IP_ADAPTER_ADDRESSES*>(memory.data()); adapter; adapter = adapter->Next) {
		if (adapter->OperStatus != IfOperStatusUp || adapter->IfType == IF_TYPE_SOFTWARE_LOOPBACK) {
			continue;
		}
		for (const auto* place = adapter->FirstUnicastAddress; place; place = place->Next) {
			const auto* address = reinterpret_cast<const sockaddr_in*>(place->Address.lpSockaddr);
			const std::uint32_t host = ntohl(address->sin_addr.s_addr);
			const int prefix = place->OnLinkPrefixLength;
			if (host >> 16 == 0xA9FE || prefix < 1 || prefix > 30) { // 169.254: no está conectado a nada
				continue;
			}
			const ENetAddress here = {address->sin_addr.s_addr, 0};
			const ENetAddress everybody = {htonl(host | (0xFFFFFFFFu >> prefix)), 0};
			networks.push_back({nameOf(here), nameOf(everybody), adapter->FirstGatewayAddress == nullptr});
		}
	}
	std::stable_sort(networks.begin(), networks.end(), [](const LocalNetwork& one, const LocalNetwork& other) { return !one.isIsolated && other.isIsolated; });
#endif
	return networks;
}

// ---------------------------------------------------------------------------------------------
// Quien espera
// ---------------------------------------------------------------------------------------------

struct Beacon::Socket {
	DatagramSocket socket;
};

Beacon::Beacon(const std::string& name, int gamePort, int searchPort, bool isLocal) : m_socket(std::make_unique<Socket>()), m_name(name), m_gamePort(gamePort) {
	m_socket->socket.bind(searchPort, isLocal);
}

Beacon::~Beacon() = default;

int Beacon::port() const {
	return m_socket->socket.port();
}

void Beacon::update() {
	if (port() == 0) {
		return;
	}
	while (const std::optional<Datagram> question = m_socket->socket.receive()) {
		ByteReader reader(question->bytes);
		if (reader.takeText() == kQuestion && reader.isFine() && reader.isOver() && m_people < kMostPlayers) {
			ByteWriter answer;
			answer.addText(kAnswer);
			answer.addText(m_name);
			answer.addNumber(static_cast<std::uint64_t>(m_gamePort));
			answer.addNumber(static_cast<std::uint64_t>(m_people));
			m_socket->socket.send(question->from, answer.bytes());
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Quien busca
// ---------------------------------------------------------------------------------------------

struct Finder::Socket {
	DatagramSocket socket;
};

Finder::Finder(int searchPort, bool isLocal) : m_socket(std::make_unique<Socket>()), m_searchPort(searchPort) {
	if (isLocal) {
		m_targets = {"127.0.0.1"};
		return;
	}
	for (const LocalNetwork& network : listNetworks()) {
		m_targets.push_back(network.broadcast);
	}
}

Finder::~Finder() = default;

bool Finder::update(double seconds) {
	m_wait -= seconds;
	if (m_wait <= 0) {
		m_wait = kAskSeconds;
		ByteWriter question;
		question.addText(kQuestion);
		for (const std::string& target : m_targets) {
			if (const std::optional<ENetAddress> address = addressOf(target, m_searchPort)) {
				m_socket->socket.send(*address, question.bytes());
			}
		}
	}
	for (Game& game : m_games) {
		game.age += seconds;
	}
	bool hasChanged = std::erase_if(m_games, [](const Game& game) { return game.age > kForgetSeconds; }) > 0;
	while (const std::optional<Datagram> answer = m_socket->socket.receive()) {
		ByteReader reader(answer->bytes);
		const bool isAnswer = reader.takeText() == kAnswer;
		const std::string name = cleanName(reader.takeText());
		const std::uint64_t port = reader.takeNumber();
		const std::uint64_t people = reader.takeNumber();
		if (!isAnswer || !reader.isFine() || !reader.isOver() || port == 0 || port > 0xFFFF || people == 0 || people > kMostPlayers) {
			continue;
		}
		const Game game = {name, nameOf(answer->from), static_cast<int>(port), static_cast<int>(people)};
		const auto known = std::find_if(m_games.begin(), m_games.end(), [&](const Game& other) { return std::tie(other.address, other.port) == std::tie(game.address, game.port); });
		if (known != m_games.end()) {
			hasChanged = hasChanged || known->name != game.name || known->people != game.people;
			*known = game;
		} else if (m_games.size() < kMostGames) {
			m_games.push_back(game);
			hasChanged = true;
		}
	}
	return hasChanged;
}

} // namespace meshmaze
