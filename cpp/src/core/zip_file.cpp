#include "core/zip_file.h"

#include <zlib.h>

#include <algorithm>
#include <cstdint>
#include <string_view>

namespace meshmaze {

namespace {

// Un ZIP son los ficheros, uno detrás de otro, con una cabecera delante de cada uno; luego, el índice, y al final un cierre que dice
// dónde empieza el índice. Los números van con el byte pequeño primero.
constexpr std::uint32_t kFileMark = 0x04034b50;
constexpr std::uint32_t kIndexMark = 0x02014b50;
constexpr std::uint32_t kEndMark = 0x06054b50;
constexpr std::size_t kFileHeader = 30;
constexpr std::size_t kIndexHeader = 46;
constexpr std::size_t kEndSize = 22;
constexpr std::size_t kLongestComment = 65535; // el cierre puede llevar uno detrás
constexpr std::uint32_t kStored = 0;		   // tal cual
constexpr std::uint32_t kDeflated = 8;		   // comprimido, como en los PNG
constexpr std::uint32_t kVersion = 20;
constexpr std::uint32_t kUtf8Name = 1u << 11;
constexpr std::uint32_t kEncrypted = 1;
constexpr std::uint32_t kFirstDay = 0x21; // el 1 de enero de 1980: no hay día cero

void put(std::string& out, std::uint32_t value, int bytes) {
	for (int i = 0; i < bytes; ++i) {
		out += static_cast<char>(value >> (8 * i) & 255);
	}
}

// Quien llama ya ha mirado que quepa.
std::uint32_t take(const std::string& bytes, std::size_t at, int count) {
	std::uint32_t value = 0;
	for (int i = 0; i < count; ++i) {
		value |= static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[at + i])) << (8 * i);
	}
	return value;
}

std::uint32_t sumOf(std::string_view data) {
	return static_cast<std::uint32_t>(crc32(0, reinterpret_cast<const Bytef*>(data.data()), static_cast<uInt>(data.size())));
}

// Con -MAX_WBITS, sin la cabecera de zlib: en un ZIP no va.
std::string deflated(const std::string& data) {
	z_stream stream = {};
	deflateInit2(&stream, Z_BEST_COMPRESSION, Z_DEFLATED, -MAX_WBITS, 8, Z_DEFAULT_STRATEGY);
	std::string packed(deflateBound(&stream, static_cast<uLong>(data.size())), '\0');
	stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(data.data()));
	stream.avail_in = static_cast<uInt>(data.size());
	stream.next_out = reinterpret_cast<Bytef*>(packed.data());
	stream.avail_out = static_cast<uInt>(packed.size());
	deflate(&stream, Z_FINISH);
	packed.resize(stream.total_out);
	deflateEnd(&stream);
	return packed;
}

// Tiene que dar justo los bytes que decía el índice.
std::optional<std::string> inflated(std::string_view packed, std::size_t size) {
	std::string data(size + 1, '\0'); // uno de más, para notar si sobra algo
	z_stream stream = {};
	if (inflateInit2(&stream, -MAX_WBITS) != Z_OK) {
		return std::nullopt;
	}
	stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(packed.data()));
	stream.avail_in = static_cast<uInt>(packed.size());
	stream.next_out = reinterpret_cast<Bytef*>(data.data());
	stream.avail_out = static_cast<uInt>(data.size());
	const int result = inflate(&stream, Z_FINISH);
	const bool isRight = result == Z_STREAM_END && stream.total_out == size;
	inflateEnd(&stream);
	data.resize(size);
	return isRight ? std::optional(data) : std::nullopt;
}

} // namespace

std::string writeZip(const std::vector<ZipEntry>& entries) {
	std::string out;
	std::string index;
	for (const auto& [name, data] : entries) {
		const std::string packed = deflated(data);
		// Lo que dicen igual la cabecera del fichero y su línea del índice.
		std::string shared;
		put(shared, kVersion, 2);
		put(shared, kUtf8Name, 2);
		put(shared, kDeflated, 2);
		put(shared, 0, 2); // la hora
		put(shared, kFirstDay, 2);
		put(shared, sumOf(data), 4);
		put(shared, static_cast<std::uint32_t>(packed.size()), 4);
		put(shared, static_cast<std::uint32_t>(data.size()), 4);
		put(shared, static_cast<std::uint32_t>(name.size()), 2);
		put(shared, 0, 2); // nada más detrás del nombre

		put(index, kIndexMark, 4);
		put(index, kVersion, 2);
		index += shared;
		put(index, 0, 2); // sin comentario
		put(index, 0, 2); // en el primer disco
		put(index, 0, 2); // y sin nada de particular
		put(index, 0, 4);
		put(index, static_cast<std::uint32_t>(out.size()), 4);
		index += name;

		put(out, kFileMark, 4);
		out += shared + name + packed;
	}
	const std::size_t start = out.size();
	out += index;
	put(out, kEndMark, 4);
	put(out, 0, 4); // un solo disco
	put(out, static_cast<std::uint32_t>(entries.size()), 2);
	put(out, static_cast<std::uint32_t>(entries.size()), 2);
	put(out, static_cast<std::uint32_t>(index.size()), 4);
	put(out, static_cast<std::uint32_t>(start), 4);
	put(out, 0, 2);
	return out;
}

std::optional<std::vector<ZipEntry>> readZip(const std::string& bytes, const ZipLimits& limits) {
	if (bytes.size() < kEndSize) {
		return std::nullopt;
	}
	// El cierre se busca desde el final, que es donde está si no lleva comentario.
	std::size_t end = bytes.size() - kEndSize;
	const std::size_t first = end > kLongestComment ? end - kLongestComment : 0;
	while (take(bytes, end, 4) != kEndMark) {
		if (end == first) {
			return std::nullopt;
		}
		--end;
	}
	const std::size_t count = take(bytes, end + 10, 2);
	if (count > limits.entries) {
		return std::nullopt;
	}
	const auto fits = [&](std::size_t at, std::size_t size) { return at <= bytes.size() && size <= bytes.size() - at; };
	std::vector<ZipEntry> entries;
	std::size_t total = 0;
	std::size_t line = take(bytes, end + 16, 4);
	for (std::size_t i = 0; i < count; ++i) {
		if (!fits(line, kIndexHeader) || take(bytes, line, 4) != kIndexMark) {
			return std::nullopt;
		}
		const std::uint32_t flags = take(bytes, line + 8, 2);
		const std::uint32_t method = take(bytes, line + 10, 2);
		const std::uint32_t sum = take(bytes, line + 16, 4);
		const std::size_t packedSize = take(bytes, line + 20, 4);
		const std::size_t size = take(bytes, line + 24, 4);
		const std::size_t nameSize = take(bytes, line + 28, 2);
		const std::size_t header = take(bytes, line + 42, 4);
		if (!fits(line + kIndexHeader, nameSize)) {
			return std::nullopt;
		}
		std::string name = bytes.substr(line + kIndexHeader, nameSize);
		line += kIndexHeader + nameSize + take(bytes, line + 30, 2) + take(bytes, line + 32, 2);
		std::replace(name.begin(), name.end(), '\\', '/'); // algunos programas de Windows la ponen así
		if (name.ends_with('/')) {
			continue; // una carpeta
		}
		total += size;
		if ((flags & kEncrypted) != 0 || size > limits.entryBytes || total > limits.allBytes) {
			return std::nullopt;
		}
		if (!fits(header, kFileHeader) || take(bytes, header, 4) != kFileMark) {
			return std::nullopt;
		}
		// El nombre puede llevar detrás cosas distintas aquí y en el índice.
		const std::size_t data = header + kFileHeader + take(bytes, header + 26, 2) + take(bytes, header + 28, 2);
		if (!fits(data, packedSize)) {
			return std::nullopt;
		}
		const std::string_view packed = std::string_view(bytes).substr(data, packedSize);
		std::optional<std::string> content;
		if (method == kDeflated) {
			content = inflated(packed, size);
		} else if (method == kStored && packedSize == size) {
			content = std::string(packed);
		}
		if (!content || sumOf(*content) != sum) {
			return std::nullopt;
		}
		entries.push_back({name, *content});
	}
	return entries;
}

} // namespace meshmaze
