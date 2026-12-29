#include "net/connection.h"

#include "core/player.h"
#include "net/enet_library.h"

#include <utility>

namespace meshmaze {

namespace {

constexpr std::size_t kPeers = kMostPlayers;  // sin contarse a sí misma, una de más: a la que ya no cabe hay que contestarle
constexpr std::size_t kChannels = 2;
constexpr std::size_t kLargest = 1 << 20;	  // un mensaje; el laberinto más grande ocupa mucho menos
constexpr enet_uint32 kPatience[] = {10'000, 20'000}; // sin noticias en este tiempo, se da por perdida. Mover la ventana ya para el juego

} // namespace

struct Connection::Host {
	EnetLibrary library;
	ENetHost* host = nullptr;
	std::vector<bool> isOpen; // con cuáles se habla

	~Host() {
		if (host) {
			enet_host_destroy(host);
		}
	}
	int numberOf(const ENetPeer* peer) const { return static_cast<int>(peer - host->peers); }
};

Connection::Connection(std::unique_ptr<Host> host, bool isHost) : m_host(std::move(host)), m_isHost(isHost) {
	m_host->isOpen.resize(m_host->host->peerCount, false);
	m_host->host->maximumPacketSize = kLargest;
	m_host->host->maximumWaitingData = 4 * kLargest;
}

Connection::~Connection() {
	for (std::size_t peer = 0; peer < m_host->isOpen.size(); ++peer) {
		close(static_cast<int>(peer), Farewell::Left);
	}
}

std::unique_ptr<Connection> Connection::host(int port, bool isLocal) {
	auto host = std::make_unique<Host>();
	ENetAddress address = {ENET_HOST_ANY, static_cast<enet_uint16>(port)};
	if (isLocal) {
		enet_address_set_host_ip(&address, "127.0.0.1");
	}
	host->host = enet_host_create(&address, kPeers, kChannels, 0, 0);
	if (!host->host) {
		return nullptr;
	}
	keepPrivate(host->host->socket);
	enet_socket_get_address(host->host->socket, &host->host->address);
	return std::unique_ptr<Connection>(new Connection(std::move(host), true));
}

std::unique_ptr<Connection> Connection::join(const std::string& address, int port) {
	auto host = std::make_unique<Host>();
	ENetAddress there = {0, static_cast<enet_uint16>(port)};
	host->host = enet_host_create(nullptr, 1, kChannels, 0, 0);
	if (address.empty() || !host->host || enet_address_set_host(&there, address.c_str()) != 0) {
		return nullptr;
	}
	keepPrivate(host->host->socket);
	if (!enet_host_connect(host->host, &there, kChannels, 0)) {
		return nullptr;
	}
	return std::unique_ptr<Connection>(new Connection(std::move(host), false));
}

std::vector<Connection::Event> Connection::poll() {
	std::vector<Event> events;
	ENetEvent event;
	while (enet_host_service(m_host->host, &event, 0) > 0) {
		if (event.type == ENET_EVENT_TYPE_NONE) {
			break;
		}
		Event news;
		news.peer = m_host->numberOf(event.peer);
		const bool wasOpen = m_host->isOpen[news.peer];
		switch (event.type) {
		case ENET_EVENT_TYPE_CONNECT:
			enet_peer_timeout(event.peer, 0, kPatience[0], kPatience[1]);
			// Si la red va mal, ENet deja de mandar a propósito parte de lo que puede perderse. Aquí no: es muy poco, y hace falta todo.
			enet_peer_throttle_configure(event.peer, ENET_PEER_PACKET_THROTTLE_INTERVAL, ENET_PEER_PACKET_THROTTLE_SCALE, 0);
			m_host->isOpen[news.peer] = true;
			news.kind = Event::Kind::Joined;
			events.push_back(news);
			break;
		case ENET_EVENT_TYPE_RECEIVE:
			news.channel = static_cast<Channel>(event.channelID);
			news.bytes.assign(event.packet->data, event.packet->data + event.packet->dataLength);
			enet_packet_destroy(event.packet);
			if (wasOpen) {
				events.push_back(std::move(news));
			}
			break;
		case ENET_EVENT_TYPE_DISCONNECT:
			// Quien se une se entera siempre: sin haber llegado a abrirse, es que ahí no había nadie. A quien crea la partida, los que no
			// han llegado a entrar no le importan.
			m_host->isOpen[news.peer] = false;
			news.kind = Event::Kind::Left;
			news.farewell = event.data <= static_cast<enet_uint32>(kLastFarewell) ? static_cast<Farewell>(event.data) : Farewell::Nonsense;
			if (wasOpen || !m_isHost) {
				events.push_back(news);
			}
			break;
		case ENET_EVENT_TYPE_NONE:
			break;
		}
	}
	return events;
}

void Connection::send(int peer, const Bytes& bytes, Channel channel) {
	if (!m_host->isOpen[peer]) {
		return;
	}
	ENetPacket* packet = enet_packet_create(bytes.data(), bytes.size(), channel == Channel::Sure ? ENET_PACKET_FLAG_RELIABLE : 0);
	if (!packet || enet_peer_send(&m_host->host->peers[peer], static_cast<enet_uint8>(channel), packet) != 0) {
		if (packet) {
			enet_packet_destroy(packet);
		}
		return;
	}
	enet_host_flush(m_host->host); // sale ya, sin esperar al próximo fotograma
}

void Connection::close(int peer, Farewell farewell) {
	if (m_host->isOpen[peer]) {
		enet_peer_disconnect_now(&m_host->host->peers[peer], static_cast<enet_uint32>(farewell)); // sale ya: puede que esto se cierre a continuación
		m_host->isOpen[peer] = false;
	}
}

int Connection::port() const {
	return m_host->host->address.port;
}

int Connection::ping(int peer) const {
	return m_host->isOpen[peer] ? static_cast<int>(m_host->host->peers[peer].roundTripTime) : 0;
}

} // namespace meshmaze
