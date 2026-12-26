#pragma once

#include "core/recording.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

inline constexpr std::uint64_t kMaxSavedBytes = 24 * 1024 * 1024; // la más larga que se guarda no llega

// Una partida guardada, tal como sale en la lista. El laberinto y las órdenes se leen al abrirla.
struct RecordingFile {
	std::string path;
	std::optional<Recording> header; // vacío, si el fichero no se entiende
	std::int64_t savedAt = 0;
};

// Una carpeta de partidas, con un fichero de texto por cada una (ver Recording::toText): la de «Grabaciones» o la de las guardadas.
class RecordingLibrary {
public:
	// Con la carpeta vacía no se guarda nada.
	explicit RecordingLibrary(const std::string& folder) : m_folder(folder) {}

	const std::string& folder() const { return m_folder; }
	const std::vector<RecordingFile>& files() const { return m_files; }
	void refresh();
	bool isEmpty() const; // sin leerlas

	// Devuelve dónde queda, o vacío si no se ha podido. Sin nombre, le pone el título y la fecha.
	std::string save(const Recording& recording, std::string name = "");
	std::optional<Recording> load(const std::string& path) const;
	void remove(const std::string& path);
	// Al abrirla se ha visto que no vale, aunque la cabecera se entendiera.
	void markUnreadable(const std::string& path);
	const RecordingFile* find(const std::string& path) const;

private:
	std::string m_folder; // acaba en barra
	std::vector<RecordingFile> m_files; // primero, las últimas que se han guardado
};

} // namespace meshmaze
