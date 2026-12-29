#pragma once

#include <SDL3/SDL.h>

#include <functional>
#include <memory>
#include <string>

namespace meshmaze {

// Un programa con su ventana. Cada uno dice qué hace con lo que se pulsa y qué dibuja (game/app.h y editor/editor_app.h). runProgram abre la
// ventana y repite, sesenta veces por segundo o las que dé la pantalla: leer el teclado, el ratón y el mando, avanzar y dibujar.
class Program {
public:
	virtual ~Program() = default;

	// En cada fotograma, en este orden.
	virtual void handleEvent(const SDL_Event& event) = 0;
	virtual void update(double seconds) = 0;
	virtual void draw() = 0;

	virtual bool isRunning() const = 0;
	virtual void finish() {} // al cerrar, con la ventana aún abierta
	virtual int frameLimit() const { return 0; } // fotogramas por segundo, como mucho; 0, sin límite
	virtual bool isBusy() const { return false; } // tiene algo que hacer: minimizado, no va más despacio
	virtual bool needsRealTime() const { return false; } // hay alguien al otro lado: un guion no puede ir más deprisa que el reloj
	virtual std::string describe() const = 0; // cómo está, en una línea, para los guiones
};

struct ProgramOptions {
	std::string title;		// lo que pone en la ventana
	std::string scriptPath; // para probarlo con un guion (script.h), con la ventana escondida y sin sonido; vacío, si se usa de verdad
};

// Devuelve lo que tiene que devolver main. Si algo falla lo dice en un aviso o, con un guion, solo en la consola.
int runProgram(const ProgramOptions& options, const std::function<std::unique_ptr<Program>(SDL_Window*)>& create);

} // namespace meshmaze
