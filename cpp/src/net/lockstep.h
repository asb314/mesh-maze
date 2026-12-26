#pragma once

#include "core/recording.h"
#include "net/bytes.h"

#include <cstdint>
#include <deque>
#include <optional>
#include <vector>

namespace meshmaze {

// Jugar en red como en DOOM o en Age of Empires. No se manda cómo está el laberinto, sino solo lo que hace cada persona: cada ordenador
// juega la partida entera y, como con las mismas órdenes sale siempre igual, todos ven lo mismo. Ocupa muy poco y da igual cuántos
// vigilantes haya.
//
// - Quien ha creado la partida es la persona 0. Las demás solo hablan con ella, y ella les pasa lo de todas.
// - Lo que se hace ahora vale para unos pasos más adelante (`lead`): lo que tarda en llegarles a los demás. La vista, en cambio, gira
//   al instante (`pendingTurn`), que es donde más se notaría.
// - Para dar un paso hace falta saber lo que hace cada persona en él. Si falta algo, se espera.
// - Los paquetes van sin garantía de llegar. Cada uno lleva todo lo que el otro ordenador aún no ha dicho que tiene: si se pierde uno, lo
//   que traía viene en el siguiente, sin tener que pedirlo.
// - Quien va por delante frena un poco, y el margen lo ajusta la persona 0, para todas igual, a cómo vaya la red.
// - De vez en cuando se compara un resumen de las partidas, por si dejaran de ser la misma.
//
// Aquí no hay conexión: solo se dan y se toman los bytes de los paquetes. Así se puede probar con una red de mentira.

// Lo que hace una persona en un paso: lo que ha mandado antes de darlo (girar, empujar, lanzar...) y cómo anda.
struct Deed {
	std::vector<Order> orders = {};
	Order step = {};
	bool isGone = false; // ya no está: es el primer paso sin ella

	bool operator==(const Deed&) const = default;
};

// Un resumen de cómo está la partida. Con que cambie el último decimal de algo, sale otro.
std::uint32_t digestOf(const Session& session);
// El de una partida corta, siempre la misma. Si a dos ordenadores no les sale igual, es que no tienen la misma versión del juego, o que
// no calculan igual: no pueden jugar juntos.
std::uint32_t digestOfRules();

class Lockstep {
public:
	static constexpr int kLeastLead = 4;
	static constexpr int kFirstLead = 6; // 50 ms
	static constexpr int kMostLead = 30;

	// `me` es cuál de las `players` personas se maneja aquí.
	Lockstep(int me, int players);

	int me() const { return m_me; }
	int players() const { return static_cast<int>(m_deeds.size()); }
	// Algo que ha hecho, aparte de andar.
	void command(const Order& order) { m_orders.push_back(order); }
	// Da los pasos que caben en ese tiempo, y prepara los siguientes. `step` es cómo anda ahora.
	void advance(Session& session, const Order& step, double seconds);

	// Lo que hay que mandarle a esa persona, una vez en cada fotograma. La 0 le escribe a cada una; las demás, solo a ella.
	Bytes write(int to) const;
	// Lo que ha llegado de esa persona. Devuelve false si no se entiende.
	bool read(int from, const Bytes& packet);
	// Esa persona se ha ido, y los demás siguen. Solo lo decide la 0.
	void drop(int number);

	// Lo que ha girado la cabeza y todavía no ha llegado a la partida.
	Look pendingTurn() const;
	// Por dónde va entre un paso y el siguiente, de 0 a 1.
	double blend() const { return m_pending / kStepSeconds; }
	// Los segundos que lleva parada, esperando a los demás.
	double waited() const { return m_waited; }
	// A quién se espera, o -1 si a nadie. Quien se une no sabe cuál de las demás falta: se lo dice la 0.
	int missing() const;
	// La partida de esa persona ya no es la misma que la de aquí.
	bool isBroken(int number) const { return m_links[number].isBroken; }

	int steps() const { return m_next; }
	int made() const { return end(m_me); } // los suyos que ya están preparados
	int lead() const { return m_lead; }
	int stalls() const { return m_stalls; } // cuántos fotogramas ha tenido que esperar, desde que empezó

private:
	struct Check {
		int step = 0;
		std::uint32_t digest = 0;
	};
	// Cómo va la cosa con cada ordenador con el que se habla.
	struct Link {
		bool isOpen = false;
		bool isBroken = false;
		int received = 0;				   // hasta qué paso ha dicho que tiene lo que se le manda
		int made = 0;					   // hasta cuál tiene preparado lo suyo quien está ahí
		int lead = kFirstLead;
		double margin = kFirstLead;		   // cuántos pasos suyos sobran aquí, sin los altibajos
		double theirMargin = kFirstLead;   // y de los de aquí, allí
		int missing = -1;				   // a quién se espera allí
		int window = 0;					   // el último rato del que ha dado cuenta (ver measure)
		std::optional<Check> check;		   // su último resumen, si aún no se ha comparado
	};

	int end(int number) const { return m_first + static_cast<int>(m_deeds[number].size()); }
	int readyFor(int who) const;
	void prepare(const Order& step);
	void play(Session& session);
	void forget();
	void measure();
	void tune();
	double pace() const;
	void compare(Link& link);

	int m_me;
	double m_pending = 0; // tiempo que aún no se ha jugado
	int m_next = 0;		  // el próximo paso que hay que dar

	std::vector<Order> m_orders;		  // lo que ha hecho y aún no va en ningún paso
	std::vector<std::deque<Deed>> m_deeds; // los pasos de cada persona, desde `m_first`: los que faltan por dar o por llegarle a alguien
	int m_first = 0;
	std::vector<Link> m_links; // el de cada persona; están abiertos los de aquellas con las que se habla
	std::vector<bool> m_isGone;

	int m_lead = kFirstLead;
	int m_least = kMostLead; // cuántos pasos quedaban listos en el peor momento de este rato; negativo, si se ha parado
	int m_measures = 0;		 // cuántas veces se ha mirado
	int m_window = 0;		 // cuántos ratos van
	int m_lastLeast = 0;	 // y el peor momento del anterior
	int m_worst = kMostLead; // solo la persona 0: el de todas
	int m_calm = 0;			 // y cuántos ratos seguidos les lleva sobrando margen
	double m_waited = 0;
	int m_stalls = 0;
	std::deque<Check> m_checks; // los resúmenes de aquí de los últimos ratos
};

} // namespace meshmaze
