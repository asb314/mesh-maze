#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace meshmaze {

using Bytes = std::vector<std::uint8_t>;

// Escribe los datos de un mensaje, uno detrás de otro. Un número pequeño ocupa un solo byte (y uno grande, los que hagan falta):
// casi todos lo son.
class ByteWriter {
public:
	ByteWriter() { m_bytes.reserve(64); } // casi todos los mensajes caben sin pedir más memoria

	void add(std::uint8_t byte) { m_bytes.push_back(byte); }
	void addNumber(std::uint64_t value) {
		while (value >= 0x80) {
			add(static_cast<std::uint8_t>(value | 0x80)); // el primer bit dice que sigue
			value >>= 7;
		}
		add(static_cast<std::uint8_t>(value));
	}
	// Los negativos, intercalados con los positivos: 0, -1, 1, -2, 2... Así también son cortos.
	void addSigned(std::int64_t value) { addNumber((static_cast<std::uint64_t>(value) << 1) ^ static_cast<std::uint64_t>(value >> 63)); }
	void addText(const std::string& text) {
		addNumber(text.size());
		m_bytes.insert(m_bytes.end(), text.begin(), text.end());
	}

	const Bytes& bytes() const { return m_bytes; }

private:
	Bytes m_bytes;
};

// Y los lee. De la red puede llegar cualquier cosa: si falta algo o no cuadra, `isFine` pasa a ser false y lo demás sale vacío.
class ByteReader {
public:
	explicit ByteReader(const Bytes& bytes) : m_bytes(bytes) {}

	std::uint8_t take() {
		if (m_next >= m_bytes.size()) {
			m_isFine = false;
			return 0;
		}
		return m_bytes[m_next++];
	}
	std::uint64_t takeNumber() {
		std::uint64_t value = 0;
		for (int shift = 0; shift < 64; shift += 7) {
			const std::uint8_t byte = take();
			value |= static_cast<std::uint64_t>(byte & 0x7F) << shift;
			if (byte < 0x80) {
				return value;
			}
		}
		m_isFine = false;
		return 0;
	}
	std::int64_t takeSigned() {
		const std::uint64_t value = takeNumber();
		return static_cast<std::int64_t>(value >> 1) ^ -static_cast<std::int64_t>(value & 1);
	}
	std::string takeText() {
		const std::uint64_t size = takeNumber();
		if (!m_isFine || size > m_bytes.size() - m_next) {
			m_isFine = false;
			return "";
		}
		const auto from = m_bytes.begin() + static_cast<std::ptrdiff_t>(m_next);
		m_next += static_cast<std::size_t>(size);
		return std::string(from, from + static_cast<std::ptrdiff_t>(size));
	}

	Bytes rest() const { return Bytes(m_bytes.begin() + static_cast<std::ptrdiff_t>(m_next), m_bytes.end()); }

	bool isFine() const { return m_isFine; }
	bool isOver() const { return m_next == m_bytes.size(); }

private:
	const Bytes& m_bytes;
	std::size_t m_next = 0;
	bool m_isFine = true;
};

} // namespace meshmaze
