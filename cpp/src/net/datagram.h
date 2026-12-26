#pragma once

// Solo para los .cpp de esta carpeta, como enet_library.h.
#include "net/bytes.h"
#include "net/enet_library.h"

#include <optional>
#include <string>

namespace meshmaze {

struct Datagram {
	ENetAddress from = {};
	Bytes bytes;
};

// Paquetes sueltos, sin conexión: para preguntar quién hay (finder.cpp) y para probar la red (network_test.cpp). Puede mandar uno a todos los
// ordenadores de una red a la vez.
class DatagramSocket {
public:
	DatagramSocket();
	~DatagramSocket();
	DatagramSocket(const DatagramSocket&) = delete;
	DatagramSocket& operator=(const DatagramSocket&) = delete;

	// Para recibir en ese puerto; con el 0, en el que esté libre. Con `isLocal`, solo de este mismo ordenador. Devuelve si se ha podido: si no,
	// es que lo usa otro programa.
	bool bind(int port, bool isLocal);
	int port() const { return m_port; } // 0 si no tiene
	void send(const ENetAddress& address, const Bytes& bytes);
	std::optional<Datagram> receive(); // el siguiente, sin esperar

	// Espera a que llegue algo a cualquiera de los dos, como mucho ese tiempo.
	static void wait(const DatagramSocket& one, const DatagramSocket& other, int milliseconds);

private:
	EnetLibrary m_library;
	ENetSocket m_socket;
	int m_port = 0;
};

std::string nameOf(const ENetAddress& address); // «192.168.1.20»
// Al revés. Nada si no es una dirección con números: buscar un nombre puede tardar segundos.
std::optional<ENetAddress> addressOf(const std::string& name, int port);

} // namespace meshmaze
