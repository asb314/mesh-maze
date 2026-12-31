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
	bool isExtra = false; // viene con el juego: no se borra ni se cambia, y sus textos están traducidos

	// Si no se entiende, el título es el nombre del fichero.
	std::string nameTitle() const;
	std::string nameMaze(std::size_t index) const;
};

// Los paquetes de la carpeta de «Mis niveles» y los que vienen con el juego: cada «.zip» es uno.
class PackLibrary {
public:
	// Con la carpeta vacía no hay ninguno propio ni se guarda nada. En la otra están los que vienen con el juego.
	PackLibrary(const std::string& folder, const std::string& extraFolder) : m_folder(folder), m_extraFolder(extraFolder) {}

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
	// Uno de los que vienen con el juego, por el nombre de su fichero, o nullptr.
	const PackFile* findExtra(const std::string& fileName) const { return find(m_extraFolder + fileName); }

private:
	std::vector<PackFile> readFolder(const std::string& folder) const;

	std::string m_folder; // acaba en barra, como la otra
	std::string m_extraFolder;
	std::vector<PackFile> m_files; // por orden alfabético de su título; primero, los propios
};

} // namespace meshmaze
