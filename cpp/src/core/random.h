#pragma once

#include <cstdint>
#include <string_view>

namespace meshmaze {

// Números al azar a partir de un texto (la semilla): el mismo texto da siempre los mismos números.
// No se usa <random> porque sus repartos cambian de un compilador a otro. Además, este da lo mismo
// que la versión web, así que una semilla crea el mismo laberinto en las dos.
class Random {
public:
	explicit Random(std::string_view seed);

	// Entre 0 (incluido) y 1 (sin llegar).
	double next();

	// Entero entre 0 y count - 1.
	int below(int count) { return static_cast<int>(next() * count); }

private:
	std::uint32_t m_state;
};

} // namespace meshmaze
