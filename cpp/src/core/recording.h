#pragma once

#include "core/session.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

// La partida avanza siempre a pasos de 1/120 s, vaya como vaya la pantalla. Así el juego se comporta igual en cualquier
// ordenador.
inline constexpr double kStepSeconds = 1.0 / 120;

// Algo que se le manda al jugador. Va en números enteros: así se guarda en un fichero sin perder nada y, al repetirlo, la
// partida sale igual hasta el último decimal.
struct Order {
	enum class Kind {
		Step,		// un paso: `a` y `b`, hacia delante y a la derecha, en centésimas; `c`, los botones; `times`, cuántos seguidos
		Turn,		// girar la cabeza: `a` a los lados y `b` arriba, en cienmilésimas de radián
		Hint,
		Push,
		Flashlight,
		Weapon,		// `a`: 0, coge la siguiente; -1, la anterior; y si no, esa, contando desde 1
		Cheats,		// `a`: un bit por truco
		Check,		// no manda nada: `a`, `b` y `c` dicen dónde tiene que estar, en milésimas (ver giveOrder)
		Throw,		// lanzar el puñal, una botella, una granada...
		Map,		// abrir el mapa: no cambia nada, pero se pierde un reto
		Mask,		// ponerse o quitarse la careta
		Goggles,	// y las gafas de visión nocturna
		Pick,		// elegir lo que se lanza: `a`, 1, lo siguiente, o -1, lo anterior
		Return,		// volver al inicio
		Mark,		// hacer una marca con la tiza, o cambiarla
	};
	Kind kind = Kind::Step;
	int a = 0;
	int b = 0;
	int c = 0;
	int times = 1;

	bool operator==(const Order&) const = default;
};
inline constexpr int kOrderKindCount = 15;

Order stepOrder(const PlayerInput& input);
PlayerInput inputOf(const Order& step); // y al revés
// Gira lo que quepa en números enteros, y se lo resta a `turn`: lo que sobra, para la próxima vez.
Order turnOrder(Look& turn);
Look turnOf(const Order& turn);
Order cheatsOrder(const Cheats& cheats);
// ¿Es una orden que ha podido salir del juego? Un fichero o un mensaje de la red pueden traer cualquier cosa.
bool isSound(const Order& order);
// Cuántos de sus números dicen algo: solo se escriben y se mandan por la red esos.
int countNumbers(Order::Kind kind);

// Cumple esa orden; si es un paso, da solo uno. Devuelve false si es una comprobación y el jugador no está donde estaba al
// grabarla: han cambiado las reglas del juego, y lo que sigue ya no tendría sentido.
bool giveOrder(Session& session, const Order& order);

// Una partida grabada: su laberinto y todo lo que se le mandó al jugador, como las «demos» de DOOM. Para verla se juega otra
// vez sola, con las mismas órdenes. Como en la partida nada depende de la suerte, sale igual.
struct Recording {
	std::string title; // el del marcador
	std::string date;
	double seconds = 0; // lo que marcaba el reloj al acabar
	unsigned stars = 0; // 0 si no llegó a la salida
	std::string player; // el nombre de quien juega; vacío, si no lo ha puesto
	std::string source; // solo en una partida a medias: de qué nivel es (ver App::keepSession)
	Blueprint blueprint;
	PartyRules rules; // aguantando oleadas, cuántas y cuál de las partidas; en un descenso, con qué se llegó; en lo demás no hace falta: es de una persona sola
	std::vector<Order> orders;
	int steps = 0; // los que suman todas las órdenes

	// Los pasos iguales y seguidos van juntos en una orden.
	void add(const Order& order);
	// Hay que llamarla después de cada paso: de vez en cuando apunta dónde está el jugador.
	void check(const Session& session);
	// Lo apunta ahora mismo: al dejar la partida a medias.
	void seal(const Session& session);
	// ¿Es más larga de lo que se guarda?
	bool isTooLong() const;

	std::string toText() const;
	// Nada, si no se entiende o si su laberinto no se puede jugar.
	static std::optional<Recording> fromText(const std::string& text);
	// Solo lo que sale en la lista de grabaciones: ni el laberinto ni las órdenes.
	static std::optional<Recording> readHeader(const std::string& text);
};

// Por dónde va una grabación que se está viendo.
class Playback {
public:
	explicit Playback(const Recording& recording) : m_recording(recording) {}

	const Recording& recording() const { return m_recording; }
	// La siguiente orden, o nullptr si no quedan. Los pasos los da de uno en uno.
	const Order* next();
	void restart();

	bool isOver() const { return m_index >= m_recording.orders.size(); }
	double seconds() const { return m_steps * kStepSeconds; }
	double length() const { return m_recording.steps * kStepSeconds; }

private:
	Recording m_recording;
	std::size_t m_index = 0;
	int m_repeated = 0; // los pasos que ya se han dado de la orden actual
	int m_steps = 0;
};

} // namespace meshmaze
