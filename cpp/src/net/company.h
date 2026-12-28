#pragma once

#include "core/blueprint.h"
#include "core/player.h"
#include "core/versus.h"
#include "net/connection.h"
#include "net/finder.h"
#include "net/lockstep.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

// Hasta cuatro personas que juegan juntas o todas contra todas, cada una en su ordenador. Una crea la partida y elige los laberintos; las demás se unen, y sus
// ordenadores solo hablan con el de ella. Si alguien se va, las demás siguen; si se va quien la ha creado, se acaba para todas.
//
// Se puede entrar en cualquier momento, pero a jugar se empieza con el siguiente laberinto: el que ya está a medias no cambia de número de
// personas, salvo porque alguien se vaya.
class Company {
public:
	enum class State {
		Waiting,  // a que alguien se una
		Joining,  // llamando a quien ha creado la partida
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
	// Cómo se llaman las que están, empezando por quien ha creado la partida. Vacío, si no lo ha dicho.
	const std::vector<std::string>& people() const { return m_people; }
	int place() const { return m_place; } // cuál de ellas es la de aquí
	// ¿Hay un laberinto en marcha? Quien acaba de entrar espera a que acabe.
	bool isPlaying() const { return m_isPlaying; }
	int port() const { return m_connection ? m_connection->port() : 0; }
	int searchPort() const { return m_beacon ? m_beacon->port() : 0; }
	int ping() const; // el de la que peor va

	// Un laberinto para todas. Al mandarlo pasa por texto, igual que al guardarlo; quien lo manda juega también lo que sale de ese
	// texto, para que no haya ninguna diferencia.
	struct SharedMaze {
		int level = -1; // cuál es de la campaña, o -1: así cada una ve el título en su idioma
		Blueprint blueprint;
		PartyRules rules = {};
		bool isRandom = false; // ha salido al azar: no lo ha hecho nadie
	};
	// Solo quien ha creado la partida. Empieza de cero, aunque estuvieran con otro, y juegan las que estén en este momento.
	std::optional<SharedMaze> start(const SharedMaze& maze);
	// Deja el laberinto, sin cortar la conexión: van a elegir otro.
	void stop();
	// Lo que ha hecho mientras tanto quien ha creado la partida. Cada cosa se devuelve una sola vez.
	std::optional<SharedMaze> takeMaze();
	bool takeStop();

	// Los niveles que cada persona deja a las demás, para que se los queden las que quieran. Valen hasta que se va, también mientras se
	// juega. Los manda todos a la vez, sin que se los pidan: son unos pocos miles de letras.
	static constexpr std::size_t kMostOffered = 10; // cada una
	struct OfferedLevel {
		std::string name;
		std::string author;
		std::string code; // ver level_code.h. No se comprueba hasta que alguien lo abre

		bool operator==(const OfferedLevel&) const = default;
	};
	struct Offer {
		int from = 0; // de quién es: un número que no cambia aunque se vayan otras. Quien ha creado la partida es el 0
		std::string person; // y cómo se llama
		std::vector<OfferedLevel> levels;
	};
	// Lo que ofrece la de aquí, en lugar de lo que ofreciera antes.
	void offer(const std::vector<OfferedLevel>& levels);
	// Y las demás.
	const std::vector<Offer>& offers() const { return m_offers; }
	bool takeOfferNews(); // ¿ha cambiado? Se dice una sola vez

	// La partida que se está jugando, o nullptr. Sus personas son las que había al empezar, por el mismo orden.
	Lockstep* game() { return m_game ? &*m_game : nullptr; }
	const Lockstep* game() const { return m_game ? &*m_game : nullptr; }
	const std::string& nameInGame(int number) const { return m_playing[number]; }

private:
	// Alguien que se ha conectado con quien ha creado la partida.
	struct Guest {
		int peer = 0;
		bool isIn = false; // ya se ha presentado
		double age = 0;	   // segundos que lleva sin hacerlo
		std::string name;
		int number = -1; // qué persona es en la partida, si está en ella
	};

	Company(const std::string& name, bool isHost);
	void finish(End end);
	void handle(const Connection::Event& event);
	void welcome(Guest& guest, ByteReader& reader);
	void dismiss(int peer, Farewell farewell);
	void lose(int peer);
	void tellPeople();
	bool hearGuest(Guest& guest, const Bytes& bytes);
	bool hearHost(const Bytes& bytes);
	bool takePeople(ByteReader& reader);
	bool readMaze(ByteReader& reader);
	bool takeOffer(ByteReader& reader, int from, const std::string& person);
	void sendOffer(const Offer& offer, int peer);
	void spreadOffer(const Offer& offer);
	Guest* findGuest(int peer);

	std::string m_name;
	bool m_isHost;
	std::uint32_t m_rules;
	State m_state = State::Waiting;
	End m_end = End::None;
	double m_age = 0; // segundos esperando a que conteste
	std::unique_ptr<Connection> m_connection;
	std::unique_ptr<Beacon> m_beacon;
	std::vector<Guest> m_guests; // solo los tiene quien ha creado la partida
	std::vector<std::string> m_people;
	int m_place = 0;
	bool m_isPlaying = false;

	int m_round = 0; // qué laberinto es, contando desde que se creó la partida: los paquetes del anterior ya no valen
	std::optional<Lockstep> m_game;
	std::vector<std::string> m_playing; // las de m_game
	std::optional<SharedMaze> m_news;
	bool m_hasStopped = false;

	std::vector<OfferedLevel> m_ownLevels; // los que ofrece la de aquí
	std::vector<Offer> m_offers;
	bool m_hasOfferNews = false;
};

} // namespace meshmaze
