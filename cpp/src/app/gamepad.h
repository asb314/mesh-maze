#pragma once

#include <SDL3/SDL.h>

#include <string>

namespace meshmaze {

// Posición de una palanca, de -1 a 1. Como en la pantalla, la y crece hacia abajo.
struct Stick {
	double x = 0;
	double y = 0;
};

// El mando. Se puede enchufar y quitar en cualquier momento; sin él, todo devuelve cero.
// Los botones se nombran por su sitio (sur, este...) porque cada marca les pone una letra distinta.
class Gamepad {
public:
	Gamepad() = default;
	~Gamepad();
	Gamepad(const Gamepad&) = delete;
	Gamepad& operator=(const Gamepad&) = delete;

	// Atiende solo a si se enchufa o se quita. Devuelve true si se ha perdido el que se usaba.
	bool handleConnection(const SDL_Event& event);

	Stick leftStick() const { return readStick(SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY); }
	Stick rightStick() const { return readStick(SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY); }
	bool isTriggerHeld(SDL_GamepadAxis trigger) const { return readAxis(trigger) > 0.3; }

	// Lo que pone en el botón: «A» en un mando de Xbox, «✕» en uno de PlayStation...
	std::string nameOf(SDL_GamepadButton button) const;
	std::string nameOf(SDL_GamepadAxis trigger) const; // «RT», «R2»...

private:
	double readAxis(SDL_GamepadAxis axis) const;
	Stick readStick(SDL_GamepadAxis x, SDL_GamepadAxis y) const;

	SDL_Gamepad* m_pad = nullptr;
};

// Pone en un texto el nombre de la tecla o del botón que toque. Por ejemplo, «{up}: climb» queda en
// «Space: climb» o, con `useGamepad`, en «A: climb». Los nombres posibles están en gamepad.cpp.
std::string nameControls(std::string text, const Gamepad& gamepad, bool useGamepad);

} // namespace meshmaze
