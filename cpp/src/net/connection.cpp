#include "net/connection.h"

#include "net/enet_library.h"

#include <utility>

namespace meshmaze {

namespace {

constexpr std::size_t kPeers = 2;			  // a la segunda persona que llame hay que contestarle que ya no cabe
constexpr std::size_t kChannels = 2;
constexpr std::size_t kLargest = 1 << 20;	  // un mensaje; el laberinto más grande ocupa mucho menos
constexpr enet_uint32 kPatience[] = {10'000, 20'000}; // sin noticias en este tiempo, se da por perdida. Mover la ventana ya para el juego

} // namespace

struct Connection::Host {
	EnetLibrary library;
	ENetHost* host = nullptr;
	ENetPeer* peer = nullptr; // la otra persona

	~Host() {
		if (host) {
			enet_host_destroy(host);
		}
	}
};

Connection::Connection(std::unique_ptr<Host> host) : m_host(std::move(host)) {
	m_host->host->maximumPacketSize = kLargest;
	m_host->host->maximumWaitingData = 4 * kLargest;
}

Connection::~Connection() {
	close(Farewell::Left);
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
	enet_socket_get_address(host->host->socket, &host->host->address);
	return std::unique_ptr<Connection>(new Connection(std::move(host)));
}

std::unique_ptr<Connection> Connection::join(const std::string& address, int port) {
	auto host = std::make_unique<Host>();
	ENetAddress there = {0, static_cast<enet_uint16>(port)};
	host->host = enet_host_create(nullptr, 1, kChannels, 0, 0);
	if (address.empty() || !host->host || enet_address_set_host(&there, address.c_str()) != 0) {
		return nullptr;
	}
	host->peer = enet_host_connect(host->host, &there, kChannels, 0);
	if (!host->peer) {
		return nullptr;
	}
	return std::unique_ptr<Connection>(new Connection(std::move(host)));
}

std::vector<Connection::Event> Connection::poll() {
	std::vector<Event> events;
	ENetEvent event;
	while (enet_host_service(m_host->host, &event, 0) > 0) {
		const bool isOther = m_host->peer && event.peer != m_host->peer;
		switch (event.type) {
		case ENET_EVENT_TYPE_CONNECT:
			if (isOther) {
				enet_peer_disconnect(event.peer, static_cast<enet_uint32>(Farewell::Full));
				break;
			}
			m_host->peer = event.peer;
			enet_peer_timeout(event.peer, 0, kPatience[0], kPatience[1]);
			// Si la red va mal, ENet deja de mandar a propósito parte de lo que puede perderse. Aquí no: es muy poco, y hace falta todo.
			enet_peer_throttle_configure(event.peer, ENET_PEER_PACKET_THROTTLE_INTERVAL, ENET_PEER_PACKET_THROTTLE_SCALE, 0);
			events.push_back({Event::Kind::Joined, {}, {}, {}});
			break;
		case ENET_EVENT_TYPE_RECEIVE:
			if (!isOther) {
				const enet_uint8* data = event.packet->data;
				events.push_back({Event::Kind::Message, static_cast<Channel>(event.channelID), Bytes(data, data + event.packet->dataLength)});
			}
			enet_packet_destroy(event.packet);
			break;
		case ENET_EVENT_TYPE_DISCONNECT:
			if (!isOther) {
				m_host->peer = nullptr;
				const bool isKnown = event.data <= static_cast<enet_uint32>(Farewell::OutOfSync);
				events.push_back({Event::Kind::Left, {}, {}, isKnown ? static_cast<Farewell>(event.data) : Farewell::Nonsense});
			}
			break;
		case ENET_EVENT_TYPE_NONE:
			break;
		}
	}
	return events;
}

void Connection::send(const Bytes& bytes, Channel channel) {
	if (!m_host->peer) {
		return;
	}
	ENetPacket* packet = enet_packet_create(bytes.data(), bytes.size(), channel == Channel::Sure ? ENET_PACKET_FLAG_RELIABLE : 0);
	if (!packet || enet_peer_send(m_host->peer, static_cast<enet_uint8>(channel), packet) != 0) {
		if (packet) {
			enet_packet_destroy(packet);
		}
		return;
	}
	enet_host_flush(m_host->host); // sale ya, sin esperar al próximo fotograma
}

void Connection::close(Farewell farewell) {
	if (m_host->peer) {
		enet_peer_disconnect_now(m_host->peer, static_cast<enet_uint32>(farewell));
		m_host->peer = nullptr;
	}
}

int Connection::port() const {
	return m_host->host->address.port;
}

int Connection::ping() const {
	return m_host->peer ? static_cast<int>(m_host->peer->roundTripTime) : 0;
}

} // namespace meshmaze
