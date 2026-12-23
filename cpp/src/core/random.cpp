#include "core/random.h"

namespace meshmaze {

// Convierte el texto en un número (hash FNV-1a).
Random::Random(std::string_view seed) : m_state(2166136261u) {
	for (const char character : seed) {
		m_state = (m_state ^ static_cast<unsigned char>(character)) * 16777619u;
	}
}

// Algoritmo mulberry32: suma una constante y revuelve los bits.
double Random::next() {
	m_state += 0x6d2b79f5u;
	std::uint32_t t = (m_state ^ (m_state >> 15)) * (1u | m_state);
	t = (t + (t ^ (t >> 7)) * (61u | t)) ^ t;
	return (t ^ (t >> 14)) / 4294967296.0;
}

} // namespace meshmaze
