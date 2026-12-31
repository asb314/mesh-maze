#pragma once

#include <SDL3/SDL.h>

#include <functional>
#include <string>
#include <vector>

namespace meshmaze {

// Un guion: juega solo y hace capturas, sin ventana a la vista. Sirve para probar el juego de verdad,
// porque sus teclas entran por el mismo sitio que las del teclado. Una orden por línea:
//     key Return        pulsa y suelta una tecla
//     hold W 0.8        la mantiene 0,8 segundos
//     turn 90 -20       gira la vista esos grados (derecha y arriba)
//     move 640 300      mueve el ratón a ese punto de la ventana
//     click 640 300     y pincha; con «right» al final, con el botón derecho, y con «middle», con el de en medio
//     press left        pulsa un botón del ratón sin soltarlo, donde esté el ratón
//     release left      y lo suelta
//     wheel 1           gira la rueda
//     down Left_Ctrl    pulsa una tecla sin soltarla
//     up Left_Ctrl      y la suelta
//     type My_level     escribe un texto
//     button a 0.5      pulsa un botón de un mando simulado (a, b, x, y, start, leftshoulder, dpup...)
//     stick left 0 -1   pone así una palanca (left o right), hasta nueva orden
//     trigger right 1   aprieta así un gatillo (left o right), de 0 a 1, hasta nueva orden
//     unplug            desenchufa el mando
//     drop nivel.txt    suelta ese fichero encima de la ventana
//     wait 0.5          espera
//     shot foto.bmp     guarda lo que se ve
//     print             escribe el estado de la partida
//     size 960 1000     cambia el tamaño de la ventana
//     close             pide cerrar la ventana, como la X
class Script {
public:
	// Lo que el guion no puede hacer solo. Se lo da program.cpp.
	struct Actions {
		std::function<void(const std::string& path)> saveShot;
		std::function<void()> printState;
		std::function<void(int width, int height)> resizeWindow;
	};

	explicit Script(const std::string& text);

	// Antes de cada fotograma: manda los eventos que toquen. Devuelve false al terminar.
	bool advance(const Actions& actions, double frameSeconds);

private:
	void connectGamepad();

	std::vector<std::vector<std::string>> m_commands; // cada orden, partida en palabras
	std::size_t m_next = 0;
	double m_waiting = 0;
	SDL_Scancode m_held = SDL_SCANCODE_UNKNOWN;
	float m_mouseX = 0;
	float m_mouseY = 0;
	std::string m_typed; // SDL no copia el texto que se le manda, ni el nombre del fichero: hay que conservarlo
	SDL_Joystick* m_joystick = nullptr; // el mando simulado; se enchufa la primera vez que hace falta
	int m_heldButton = SDL_GAMEPAD_BUTTON_INVALID;
};

} // namespace meshmaze
