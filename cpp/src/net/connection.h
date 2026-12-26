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

// La conexión entre dos ordenadores. La lleva ENet, una biblioteca pensada para juegos: va por UDP, y a la vez sabe si la otra persona sigue
// ahí, parte los mensajes largos y repite los que no pueden faltar. Fuera de este fichero y de finder.cpp nadie la usa.
class Connection {
public:
	enum class Channel {
		Sure,  // llega siempre, y en orden: para saludarse y mandar el laberinto
		Quick, // puede perderse, pero no hace esperar a los demás: para lo que se hace en cada paso
	};
	struct Event {
		enum class Kind { Joined, Message, Left };
		Kind kind = Kind::Message;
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
	void send(const Bytes& bytes, Channel channel);
	void close(Farewell farewell);

	int port() const;
	int ping() const; // lo que tardan en ir y volver los mensajes, en milésimas de segundo

private:
	struct Host; // lo de ENet
	explicit Connection(std::unique_ptr<Host> host);

	std::unique_ptr<Host> m_host;
};

} // namespace meshmaze
