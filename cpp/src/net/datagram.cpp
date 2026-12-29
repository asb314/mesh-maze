#include "net/datagram.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr std::size_t kLargest = 200; // bytes

} // namespace

DatagramSocket::DatagramSocket() : m_socket(enet_socket_create(ENET_SOCKET_TYPE_DATAGRAM)) {
	if (m_socket != ENET_SOCKET_NULL) {
		keepPrivate(m_socket);
		enet_socket_set_option(m_socket, ENET_SOCKOPT_NONBLOCK, 1);
		enet_socket_set_option(m_socket, ENET_SOCKOPT_BROADCAST, 1);
	}
}

DatagramSocket::~DatagramSocket() {
	if (m_socket != ENET_SOCKET_NULL) {
		enet_socket_destroy(m_socket);
	}
}

bool DatagramSocket::bind(int port, bool isLocal) {
	ENetAddress address = {ENET_HOST_ANY, static_cast<enet_uint16>(port)};
	if (isLocal) {
		enet_address_set_host_ip(&address, "127.0.0.1");
	}
	if (m_socket == ENET_SOCKET_NULL || enet_socket_bind(m_socket, &address) != 0 || enet_socket_get_address(m_socket, &address) != 0) {
		return false;
	}
	m_port = address.port;
	return true;
}

void DatagramSocket::send(const ENetAddress& address, const Bytes& bytes) {
	if (m_socket == ENET_SOCKET_NULL) {
		return;
	}
	Bytes copy = bytes;
	ENetBuffer buffer;
	buffer.data = copy.data();
	buffer.dataLength = copy.size();
	enet_socket_send(m_socket, &address, &buffer, 1);
}

std::optional<Datagram> DatagramSocket::receive() {
	if (m_socket == ENET_SOCKET_NULL) {
		return std::nullopt;
	}
	Datagram datagram;
	datagram.bytes.resize(kLargest);
	ENetBuffer buffer;
	buffer.data = datagram.bytes.data();
	buffer.dataLength = datagram.bytes.size();
	const int size = enet_socket_receive(m_socket, &datagram.from, &buffer, 1);
	if (size <= 0) {
		return std::nullopt;
	}
	datagram.bytes.resize(static_cast<std::size_t>(size));
	return datagram;
}

void DatagramSocket::wait(const DatagramSocket& one, const DatagramSocket& other, int milliseconds) {
	ENetSocketSet sockets;
	ENET_SOCKETSET_EMPTY(sockets);
	ENetSocket highest = 0;
	for (const DatagramSocket* each : {&one, &other}) {
		if (each->m_port != 0) {
			ENET_SOCKETSET_ADD(sockets, each->m_socket);
			highest = std::max(highest, each->m_socket);
		}
	}
	enet_socketset_select(highest, &sockets, nullptr, static_cast<enet_uint32>(milliseconds));
}

std::string nameOf(const ENetAddress& address) {
	char text[64] = {};
	return enet_address_get_host_ip(&address, text, sizeof text) == 0 ? text : "";
}

std::optional<ENetAddress> addressOf(const std::string& name, int port) {
	ENetAddress address = {0, static_cast<enet_uint16>(port)};
	if (enet_address_set_host_ip(&address, name.c_str()) != 0) {
		return std::nullopt;
	}
	return address;
}

} // namespace meshmaze
