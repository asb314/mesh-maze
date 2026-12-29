#pragma once

#include "core/controls.h"
#include "game/gamepad.h"

#include <string>

namespace meshmaze {

// Cómo se llama en la pantalla una tecla o un botón del ratón: «W», «Espacio», «Clic»... Las letras, según el teclado que haya:
// donde uno español tiene la W, uno francés tiene la Z.
std::string nameKey(const std::string& control);

// Los nombres de lo que hay que pulsar, del teclado o del mando, según lo último que se haya tocado.
class ControlNames {
public:
	ControlNames(const Controls& controls, const Gamepad& gamepad, bool usesGamepad) : m_controls(controls), m_gamepad(gamepad), m_usesGamepad(usesGamepad) {}

	bool usesGamepad() const { return m_usesGamepad; }
	std::string of(Action action) const;
	// Cambia lo que va entre llaves: «{up}: climb» queda en «Space: climb» o, con el mando, en «A: climb». Vale cualquier acción
	// (controls.cpp) y, además, lo que no se puede cambiar: ver control_names.cpp.
	std::string fill(std::string text) const;

private:
	const Controls& m_controls;
	const Gamepad& m_gamepad;
	bool m_usesGamepad;
};

} // namespace meshmaze
