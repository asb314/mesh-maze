#pragma once

#include "core/rumble.h"

#include <SDL3/SDL.h>

#include <string>

namespace meshmaze {

// Posición de una palanca, de -1 a 1. Como en la pantalla, la y crece hacia abajo.
struct Stick {
	double x = 0;
	double y = 0;
};

// La tecla con la que se abre el modo foto al ver una grabación.
inline constexpr SDL_Scancode kPhotoKey = SDL_SCANCODE_C;

// El mando. Se puede enchufar y quitar en cualquier momento; sin él, todo devuelve cero.
class Gamepad {
public:
	Gamepad() = default;
	~Gamepad();
	Gamepad(const Gamepad&) = delete;
	Gamepad& operator=(const Gamepad&) = delete;

	// Atiende solo a si se enchufa o se quita. Devuelve true si se ha perdido el que se usaba.
	bool handleConnection(const SDL_Event& event);

	// Se anda con la izquierda y se mira con la derecha; con las palancas cambiadas, al revés.
	void swapSticks(bool areSwapped) { m_areSwapped = areSwapped; }
	Stick moveStick() const { return m_areSwapped ? rightStick() : leftStick(); }
	Stick lookStick() const { return m_areSwapped ? leftStick() : rightStick(); }
	std::string nameMoveStick() const;
	std::string nameLookStick() const;
	// Lo sacude, si tiene motores. Una sacudida nueva sustituye a la de antes.
	void shake(const Rumble& rumble);
	bool isTriggerHeld(SDL_GamepadAxis trigger) const { return readAxis(trigger) > 0.3; }

	// Lo que pone en ese botón o gatillo, que aquí se llama como en controls.h: con «Pad a», «A» en un mando de Xbox y «✕» en uno
	// de PlayStation.
	std::string nameOf(const std::string& control) const;

private:
	Stick leftStick() const { return readStick(SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY); }
	Stick rightStick() const { return readStick(SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY); }
	double readAxis(SDL_GamepadAxis axis) const;
	Stick readStick(SDL_GamepadAxis x, SDL_GamepadAxis y) const;

	SDL_Gamepad* m_pad = nullptr;
	bool m_areSwapped = false;
};

// Cómo se llaman aquí ese botón y ese gatillo: «Pad a», «Pad lefttrigger»...
std::string controlOf(SDL_GamepadButton button);
std::string controlOf(SDL_GamepadAxis trigger);

} // namespace meshmaze
