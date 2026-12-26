#pragma once

#include "core/recording.h"
#include "net/bytes.h"

#include <cstdint>
#include <deque>
#include <optional>
#include <vector>

namespace meshmaze {

// Jugar en red como en DOOM o en Age of Empires. No se manda cómo está el laberinto, sino solo lo que hace cada persona: cada ordenador
// juega la partida entera y, como con las mismas órdenes sale siempre igual, los dos ven lo mismo. Ocupa muy poco y da igual cuántos
// vigilantes haya.
//
// - Lo que se hace ahora vale para unos pasos más adelante (`lead`): lo que tarda en llegarle a la otra persona. La vista, en cambio, gira
//   al instante (`pendingTurn`), que es donde más se notaría.
// - Para dar un paso hace falta saber lo que hacen las dos en él. Si no ha llegado, se espera.
// - Los paquetes van sin garantía de llegar. Cada uno lleva todo lo que la otra persona aún no ha dicho que tiene: si se pierde uno, lo que
//   traía viene en el siguiente, sin tener que pedirlo.
// - Quien va por delante frena un poco, y el margen se ajusta solo a cómo vaya la red.
// - De vez en cuando se compara un resumen de las dos partidas, por si dejaran de ser la misma.
//
// Aquí no hay conexión: solo se dan y se toman los bytes de los paquetes. Así se puede probar con una red de mentira.

// Lo que hace una persona en un paso: lo que ha mandado antes de darlo (girar, empujar, lanzar...) y cómo anda.
struct Deed {
	std::vector<Order> orders;
	Order step;

	bool operator==(const Deed&) const = default;
};

// Un resumen de cómo está la partida. Con que cambie el último decimal de algo, sale otro.
std::uint32_t digestOf(const Session& session);
// El de una partida corta, siempre la misma. Si a los dos ordenadores no les sale igual, es que no tienen la misma versión del juego, o que
// no calculan igual: no pueden jugar juntos.
std::uint32_t digestOfRules();

class Lockstep {
public:
	static constexpr int kLeastLead = 4;
	static constexpr int kFirstLead = 6; // 50 ms
	static constexpr int kMostLead = 30;

	// `me` es cuál de las dos personas se maneja aquí.
	explicit Lockstep(int me) : m_me(me) {}

	int me() const { return m_me; }
	// Algo que ha hecho, aparte de andar.
	void command(const Order& order) { m_orders.push_back(order); }
	// Da los pasos que caben en ese tiempo, y prepara los siguientes. `step` es cómo anda ahora.
	void advance(Session& session, const Order& step, double seconds);

	// Lo que hay que mandar: una vez en cada fotograma.
	Bytes write();
	// Lo que ha llegado. Devuelve false si no se entiende.
	bool read(const Bytes& packet);

	// Lo que ha girado la cabeza y todavía no ha llegado a la partida.
	Look pendingTurn() const;
	// Por dónde va entre un paso y el siguiente, de 0 a 1.
	double blend() const { return m_pending / kStepSeconds; }
	// Los segundos que lleva parada, esperando a la otra persona.
	double waited() const { return m_waited; }
	// Las dos partidas ya no son la misma.
	bool isBroken() const { return m_isBroken; }

	int steps() const { return m_next; }
	int made() const { return m_firstMine + static_cast<int>(m_mine.size()); } // los suyos que ya están preparados
	int lead() const { return m_lead; }
	int stalls() const { return m_stalls; } // cuántos fotogramas ha tenido que esperar, desde que empezó

private:
	void prepare(const Order& step);
	void play(Session& session);
	void measure();
	void tune(int least);
	double pace() const;

	int m_me;
	double m_pending = 0; // tiempo que aún no se ha jugado
	int m_next = 0;		  // el próximo paso que hay que dar

	std::vector<Order> m_orders; // lo que ha hecho y aún no va en ningún paso
	std::deque<Deed> m_mine;	 // sus pasos, desde `m_firstMine`: los que faltan por dar o por llegarle a la otra persona
	int m_firstMine = 0;
	int m_received = 0;			 // hasta cuál ha dicho la otra persona que tiene
	std::deque<Deed> m_theirs;	 // y los de ella, desde `m_next`

	// Cómo va la red. El margen son los pasos de la otra persona que ya han llegado y aún no hacen falta.
	int m_lead = kFirstLead;
	int m_theirLead = kFirstLead;
	double m_margin = kFirstLead;	   // el de aquí, sin los altibajos
	double m_theirMargin = kFirstLead; // y el que dice ella
	int m_least = kMostLead;		   // el menor en este rato; negativo, si se ha parado
	int m_measures = 0;				   // cuántas veces se ha mirado
	int m_lastLeast = 0;			   // el del rato anterior
	int m_window = 0;				   // qué rato era
	int m_theirWindow = 0;
	int m_calm = 0; // cuántos ratos seguidos lleva sobrando margen
	double m_waited = 0;
	int m_stalls = 0;

	// Los resúmenes de los últimos ratos, para compararlos con el que mande ella.
	struct Check {
		int step = 0;
		std::uint32_t digest = 0;
	};
	std::deque<Check> m_checks;
	std::optional<Check> m_theirCheck;
	bool m_isBroken = false;
	void compare();
};

} // namespace meshmaze
