#pragma once

#include "core/blueprint.h"
#include "game/pack_library.h"

#include <string>
#include <vector>

namespace meshmaze {

// Un nivel propio, tal como está en su fichero.
struct LevelFile {
	std::string path;
	std::string id;		// para apuntar el récord; cambia si cambia el nivel
	Blueprint blueprint;
	std::string error; // por qué no se puede leer o jugar; vacío si está bien
	bool isReadable = false;
	bool isExtra = false; // viene con el juego: no se borra

	bool isPlayable() const { return error.empty(); }
};

// La carpeta de «Mis niveles»: un fichero de texto por nivel (ver blueprint_text.h) y un ZIP por paquete.
class LevelLibrary {
public:
	// Con la carpeta vacía no hay niveles ni se guarda nada. Si aún no existe, la crea con un ejemplo dentro. En la otra están los niveles
	// de regalo, que se enseñan detrás de los propios.
	LevelLibrary(const std::string& folder, const std::string& extraFolder);

	const std::vector<LevelFile>& files() const { return m_files; }
	// Vuelve a mirar qué hay: los ficheros se pueden copiar o cambiar desde fuera del juego.
	void refresh();

	// Guarda el nivel en ese fichero o, si no se da ninguno, en uno nuevo con su nombre. Devuelve dónde
	// queda, o vacío si no se ha podido.
	std::string save(const Blueprint& blueprint, const std::string& path = "");
	bool remove(const std::string& path);
	const LevelFile* find(const std::string& path) const;
	// El que es igual que este, aunque se llame de otra manera; o nullptr.
	const LevelFile* findSame(const Blueprint& blueprint) const;
	const std::string& folder() const { return m_folder; }

	const PackLibrary& packs() const { return m_packs; }
	std::string savePack(const LevelPack& pack, const std::string& path = "") { return m_packs.save(pack, path); }
	bool removePack(const std::string& path) { return m_packs.remove(path); }

private:
	void addFiles(const std::string& folder);

	std::string m_folder; // acaba en barra, como la otra
	std::string m_extraFolder;
	std::vector<LevelFile> m_files; // por orden alfabético de su nombre; primero, los propios
	PackLibrary m_packs;
};

} // namespace meshmaze
