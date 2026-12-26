#pragma once

#include "net/connection.h"
#include "net/firewall.h"

#include <memory>
#include <string>
#include <vector>

namespace meshmaze {

struct NetworkPorts {
	int game = kGamePort;
	int search = kSearchPort;
};

// Probar la red antes de jugar. Se abre en todos los ordenadores a la vez: se buscan unos a otros y se mandan diez mensajes por segundo, por
// los mismos puertos que el juego, para medir cuánto tardan y cuántos se pierden. Va en su propio hilo: si no, se mediría también lo que
// tarda el juego en dibujar.
class NetworkTest {
public:
	struct Computer {
		std::string name = {}; // de quien juega en él
		std::string address = {};
		bool isSameVersion = true;
		bool isMeasuring = true; // aún no se sabe si contesta
		int ping = -1;			 // milésimas de segundo en ir y volver, lo normal; -1 si se le oye pero no contesta
		int slowest = -1;		 // y cuando va mal: uno de cada veinte tarda más
		int lost = 0;			 // de cada cien mensajes
	};

	// Además de a su red, pregunta en `address`, si no está vacía. Con `isLocal`, solo en este ordenador.
	NetworkTest(const std::string& name, const std::string& address, bool isLocal, const NetworkPorts& ports = {});
	~NetworkTest();

	std::vector<Computer> computers() const; // los demás, por orden de llegada
	FirewallReport firewall() const;		 // lo vuelve a mirar cada poco: puede que se esté cambiando ahora
	bool arePortsFree() const;				 // si no, los usa otro programa: seguramente, otra ventana del juego
	NetworkPorts ports() const;				 // los que usa de verdad

private:
	struct Worker;
	std::unique_ptr<Worker> m_worker;
};

// Qué tal se jugará con ese ordenador.
enum class NetworkQuality { Measuring, OtherVersion, Silent, Good, Fair, Poor };
NetworkQuality rateNetwork(const NetworkTest::Computer& computer);

} // namespace meshmaze
