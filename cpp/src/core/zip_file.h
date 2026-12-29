#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

// Un fichero de los que lleva dentro un ZIP. El nombre va en UTF-8, con las carpetas separadas por «/».
struct ZipEntry {
	std::string name;
	std::string data;
};

// Lo que se acepta al leer uno que viene de fuera: unos pocos bytes podrían dar gigas.
struct ZipLimits {
	std::size_t entries = 1000;
	std::size_t entryBytes = 1024 * 1024;
	std::size_t allBytes = 16 * 1024 * 1024;
};

// Con el mismo contenido salen siempre los mismos bytes: no lleva la fecha.
std::string writeZip(const std::vector<ZipEntry>& entries);

// Los ficheros de dentro, sin las carpetas. Todo se queda en memoria: aquí los nombres no abren ni crean nada en el disco. Nada si no es un ZIP, si
// está dañado, si lleva contraseña o si se pasa de los límites.
std::optional<std::vector<ZipEntry>> readZip(const std::string& bytes, const ZipLimits& limits = {});

} // namespace meshmaze
