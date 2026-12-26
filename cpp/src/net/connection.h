#pragma once

#include "net/bytes.h"

#include <memory>
#include <string>
#include <vector>

namespace meshmaze {

// Los puertos, que son UDP: el de jugar y el de contestar a quien busca partidas (ver finder.h).
inline constexpr int kGamePort = 5029;
inline constexpr int kSearchPort = 5030;

// Por qué se corta. Viaja como un número: los nuevos, al final.
enum class Farewell { Lost, Left, Full, OtherVersion, Nonsense, OutOfSync };
inline constexpr Farewell kLastFarewell = Farewell::OutOfSync;

// La conexión de un ordenador con otros: quien crea la partida, con todos; quien se une, solo con el que la ha creado. La lleva ENet, una
// biblioteca pensada para juegos: va por UDP, y a la vez sabe si cada uno sigue ahí, parte los mensajes largos y repite los que no pueden
// faltar. Fuera de este fichero y de datagram.cpp nadie la usa.
class Connection {
public:
	enum class Channel {
		Sure,  // llega siempre, y en orden: para saludarse y mandar el laberinto
		Quick, // puede perderse, pero no hace esperar a los demás: para lo que se hace en cada paso
	};
	struct Event {
		enum class Kind { Joined, Message, Left };
		Kind kind = Kind::Message;
		int peer = 0; // con cuál: un número que no cambia mientras dure
		Channel channel = Channel::Sure;
		Bytes bytes;
		Farewell farewell = Farewell::Lost;
	};

	// Espera a que alguien se una. Con `isLocal`, solo desde este mismo ordenador: para probar sin que pregunte el cortafuegos. Con el
	// puerto 0, el que esté libre. nullptr si no se puede: lo está usando otro programa.
	static std::unique_ptr<Connection> host(int port, bool isLocal);
	// Se une a la que haya en esa dirección. nullptr si no se entiende. Que haya contestado lo dirá un `Joined`.
	static std::unique_ptr<Connection> join(const std::string& address, int port);
	~Connection();

	// Lo que ha pasado desde la última vez. Hay que llamarlo en cada fotograma, porque también manda lo que esté pendiente.
	std::vector<Event> poll();
	void send(int peer, const Bytes& bytes, Channel channel);
	// Corta con uno, y le dice por qué. De él ya no llegará nada.
	void close(int peer, Farewell farewell);

	int port() const;
	int ping(int peer) const; // lo que tardan en ir y volver los mensajes, en milésimas de segundo

private:
	struct Host; // lo de ENet
	Connection(std::unique_ptr<Host> host, bool isHost);

	std::unique_ptr<Host> m_host;
	bool m_isHost;
};

} // namespace meshmaze
