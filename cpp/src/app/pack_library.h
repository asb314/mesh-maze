#pragma once

#include "core/level_pack.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

// Un paquete de laberintos (level_pack.h), tal como está en su fichero.
struct PackFile {
	std::string path;
	std::optional<LevelPack> pack = {}; // vacío, si no se entiende o alguno de sus laberintos está mal
	std::string error = {};				   // y por qué
	std::vector<std::string> mazeIds = {};
	std::int64_t changedAt = 0;
	std::uint64_t size = 0;
};

// Los paquetes de la carpeta de «Mis niveles»: cada «.zip» es uno.
class PackLibrary {
public:
	// Con la carpeta vacía no hay ninguno ni se guarda nada.
	explicit PackLibrary(const std::string& folder) : m_folder(folder) {}

	const std::vector<PackFile>& files() const { return m_files; }
	// Vuelve a mirar qué hay. Los que no han cambiado no se leen otra vez: pueden llevar cien laberintos.
	void refresh();

	// Guarda el paquete en ese fichero o, si no se da ninguno, en uno nuevo con su título. Devuelve dónde queda, o vacío si no se ha podido.
	std::string save(const LevelPack& pack, const std::string& path = "");
	bool remove(const std::string& path);
	const PackFile* find(const std::string& path) const;
	// El que lleva los mismos laberintos en el mismo orden, o nullptr.
	const PackFile* findSame(const LevelPack& pack) const;
	// El primero que lleva ese laberinto, o nullptr.
	const PackFile* findWith(const std::string& mazeId) const;

private:
	std::string m_folder; // acaba en barra
	std::vector<PackFile> m_files; // por orden alfabético de su título
};

} // namespace meshmaze
