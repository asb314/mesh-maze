#pragma once

#include <SDL3/SDL.h>

#include <optional>
#include <string>

namespace meshmaze {

// La copia de lo que se está editando, por si el editor se cierra de golpe. Se guarda sola al lado del progreso y se borra al guardar el
// nivel o al salir: si al abrir el editor hay una, es que se perdió algo.
// Cada editor abierto tiene la suya: «autosave-1.txt», «autosave-2.txt»... La coge abriendo «autosave-1.lock», que no deja abrirlo a nadie más.
// Si el editor muere, Windows cierra ese fichero, y la copia queda para el siguiente.
class Autosave {
public:
	explicit Autosave(const std::string& folder); // vacía, no se guarda nada
	~Autosave();
	Autosave(const Autosave&) = delete;
	Autosave& operator=(const Autosave&) = delete;

	// La copia que dejó un editor que no llegó a cerrarse bien. Mientras no se decida qué hacer con ella, no se toca.
	bool hasLost() const { return m_hasLost; }
	const std::string& path() const { return m_path; }
	std::string originalPath() const; // de qué fichero era aquel nivel; vacío, si era nuevo
	std::string time() const;		  // cuándo se guardó, como «2026-12-31 14:05»

	void takeLost() { m_hasLost = false; } // ya se ha leído, o no hace falta
	void leaveLost();					   // se queda donde está, para otro día

	void write(const std::string& level, const std::string& originalPath);
	void clear();

private:
	bool claim(int number); // coge esa copia, si no la tiene otro editor
	void letGo();

	std::string m_folder;
	std::string m_path; // vacía, si no hay dónde guardar
	SDL_IOStream* m_lock = nullptr;
	bool m_hasLost = false;
};

} // namespace meshmaze
