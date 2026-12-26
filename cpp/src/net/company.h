#pragma once

#include "core/blueprint.h"
#include "net/connection.h"
#include "net/finder.h"
#include "net/lockstep.h"

#include <memory>
#include <optional>
#include <string>

namespace meshmaze {

// Dos personas que juegan juntas, cada una en su ordenador. Una crea la partida y elige los laberintos; la otra se une. La primera es
// siempre la persona 0 de la Session, y la que se une, la 1.
class Company {
public:
	enum class State {
		Waiting,  // a que alguien se una
		Joining,  // llamando a la otra persona
		Together, // conectadas: jugando o eligiendo laberinto
		Over,
	};
	// Por qué ha acabado.
	enum class End { None, PortBusy, BadAddress, NobodyThere, Full, OtherVersion, Left, Lost, Nonsense, OutOfSync };

	struct Ports {
		int game = kGamePort;
		int search = kSearchPort;
		bool isLocal = false; // solo en este ordenador (ver Connection::host)
	};

	static std::unique_ptr<Company> host(const std::string& name, const Ports& ports);
	static std::unique_ptr<Company> join(const std::string& name, const std::string& address, int port);

	// Una vez en cada fotograma, antes de avanzar la partida: recibe lo que haya llegado.
	void update(double seconds);
	// Y otra después: manda lo que se ha hecho.
	void send();

	State state() const { return m_state; }
	End end() const { return m_end; }
	bool isHost() const { return m_isHost; }
	int me() const { return m_isHost ? 0 : 1; }
	const std::string& partner() const { return m_partner; }
	int port() const { return m_connection ? m_connection->port() : 0; }
	int searchPort() const { return m_beacon ? m_beacon->port() : 0; }
	int ping() const { return m_connection ? m_connection->ping() : 0; }

	// Un laberinto para las dos. Al mandarlo pasa por texto, igual que al guardarlo; quien lo manda juega también lo que sale de ese
	// texto, para que no haya ninguna diferencia.
	struct SharedMaze {
		int level = -1; // cuál es de la campaña, o -1: así cada una ve el título en su idioma
		Blueprint blueprint;
	};
	// Solo quien ha creado la partida. Empieza de cero, aunque estuvieran con otro.
	std::optional<SharedMaze> start(const SharedMaze& maze);
	// Deja el laberinto, sin cortar la conexión: van a elegir otro.
	void stop();
	// Lo que ha hecho mientras tanto la otra persona. Cada cosa se devuelve una sola vez.
	std::optional<SharedMaze> takeMaze();
	bool takeStop();

	// La partida que se está jugando, o nullptr.
	Lockstep* game() { return m_game ? &*m_game : nullptr; }
	const Lockstep* game() const { return m_game ? &*m_game : nullptr; }

private:
	Company(const std::string& name, bool isHost);
	void finish(End end);
	void greet();
	void handle(const Connection::Event& event);
	void hear(const Bytes& bytes);
	void begin(int round);

	std::string m_name;
	bool m_isHost;
	std::uint32_t m_rules;
	State m_state = State::Waiting;
	End m_end = End::None;
	double m_age = 0;	   // segundos esperando a que conteste
	bool m_hasCaller = false; // alguien ha llamado y aún no se ha presentado
	std::unique_ptr<Connection> m_connection;
	std::unique_ptr<Beacon> m_beacon;
	std::string m_partner;

	int m_round = 0; // qué laberinto es, contando desde que se juntaron: los paquetes del anterior ya no valen
	std::optional<Lockstep> m_game;
	std::optional<SharedMaze> m_news;
	bool m_hasStopped = false;
};

} // namespace meshmaze
