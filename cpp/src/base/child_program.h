#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace meshmaze {

// Otro programa de los que van en la misma carpeta que este: el editor abre el juego para probar un nivel, y el juego, el editor.
class ChildProgram {
public:
	ChildProgram() = default;
	~ChildProgram();
	ChildProgram(const ChildProgram&) = delete;
	ChildProgram& operator=(const ChildProgram&) = delete;

	// ¿Está en la carpeta? `name` va sin «.exe».
	static bool exists(const std::string& name);

	// Lo abre y sigue a lo suyo. False si no puede. Del que hubiera abierto antes deja de ocuparse: sigue por su cuenta, también cuando se cierre
	// este.
	bool open(const std::string& name, const std::vector<std::string>& arguments);
	// Lo cierra, si sigue abierto, sin avisarle: solo para los que no tienen nada que perder.
	void close();

private:
	void release();

	SDL_Process* m_process = nullptr;
};

} // namespace meshmaze
