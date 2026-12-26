#pragma once

#include <memory>
#include <string>
#include <vector>

namespace meshmaze {

// Encontrar partidas en la red de casa sin escribir ninguna dirección. Quien busca pregunta a todos los ordenadores a la vez, y le
// contestan los que tengan una esperando.

// Este ordenador, en cada red a la que está conectado: su dirección y la que vale para todos los de esa red.
struct LocalNetwork {
	std::string address;
	std::string broadcast;
	bool isIsolated = false; // no sale a otras redes: suele ser de una máquina virtual
};
// Las que salen a otras redes, delante.
std::vector<LocalNetwork> listNetworks();

// Contesta a quien busca, mientras quepa alguien más.
class Beacon {
public:
	Beacon(const std::string& name, int gamePort, int searchPort, bool isLocal);
	~Beacon();
	void setPeople(int count) { m_people = count; } // cuántas personas hay ya
	void update();
	int port() const; // 0 si no se ha podido: aún se puede entrar escribiendo la dirección

private:
	struct Socket;
	std::unique_ptr<Socket> m_socket;
	std::string m_name;
	int m_gamePort;
	int m_people = 1;
};

// Y quien busca.
class Finder {
public:
	struct Game {
		std::string name; // de quien la ha creado
		std::string address;
		int port = 0;
		int people = 1; // las que hay ya
		double age = 0; // segundos desde que contestó por última vez
	};

	// Con `isLocal`, solo mira en este ordenador.
	Finder(int searchPort, bool isLocal);
	~Finder();
	// Devuelve si ha cambiado la lista.
	bool update(double seconds);
	const std::vector<Game>& games() const { return m_games; }

private:
	struct Socket;
	std::unique_ptr<Socket> m_socket;
	std::vector<std::string> m_targets; // a dónde se pregunta
	int m_searchPort;
	double m_wait = 0; // hasta la próxima vez
	std::vector<Game> m_games;
};

} // namespace meshmaze
