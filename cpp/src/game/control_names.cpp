#include "game/control_names.h"

#include "core/language.h"

#include <SDL3/SDL.h>

namespace meshmaze {

std::string nameKey(const std::string& control) {
	const std::pair<const char*, const char*> special[] = {
		{"Space", tr("Space")}, {"Left Shift", tr("Shift")}, {"Right Shift", tr("Right Shift")}, {"Left Ctrl", "Ctrl"}, {"Right Ctrl", tr("Right Ctrl")},
		{"Left Alt", "Alt"}, {"Right Alt", "AltGr"}, {"Return", tr("Enter")}, {"Delete", tr("Del")}, {"Insert", tr("Ins")}, {"Home", tr("Home")}, {"End", tr("End")},
		{"PageUp", tr("Page Up")}, {"PageDown", tr("Page Down")}, {"CapsLock", tr("Caps Lock")}, {"Backspace", "⌫"},
		{"Up", "↑"}, {"Down", "↓"}, {"Left", "←"}, {"Right", "→"},
		{"Mouse left", tr("Click")}, {"Mouse right", tr("Right click")}, {"Mouse middle", tr("Wheel click")}, {"Mouse x1", tr("Mouse 4")}, {"Mouse x2", tr("Mouse 5")},
	};
	for (const auto& [name, text] : special) {
		if (control == name) {
			return text;
		}
	}
	if (control.rfind("Keypad ", 0) == 0) {
		return "Num " + control.substr(7);
	}
	const std::string name = SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_GetScancodeFromName(control.c_str()), SDL_KMOD_NONE, false));
	// Con un acento a medio escribir cuando SDL lee el teclado, a alguna tecla la llama �.
	return name.empty() || name == "\uFFFD" ? control : name;
}

std::string ControlNames::of(Action action) const {
	if (!m_usesGamepad) {
		return nameKey(m_controls.nameOf(action, Device::Keyboard));
	}
	const std::string& button = m_controls.nameOf(action, Device::Gamepad);
	return button.empty() ? m_gamepad.nameMoveStick() : m_gamepad.nameOf(button);
}

std::string ControlNames::fill(std::string text) const {
	struct FixedName {
		const char* mark;
		const char* key;
		const char* button; // vacío es la palanca de mirar
	};
	const FixedName fixed[] = {
		{"{pause}", "Esc", "Pad start"},
		{"{select}", tr("Enter"), "Pad a"}, // en los menús
		{"{back}", "Esc", "Pad b"},
		{"{delete}", tr("Del"), "Pad x"},
		{"{previous}", tr("Page Up"), "Pad leftshoulder"},
		{"{next}", tr("Page Down"), "Pad rightshoulder"},
		{"{stop}", tr("Space"), "Pad a"}, // al ver una grabación
		{"{photo}", "C", "Pad y"},
		{"{look}", tr("Mouse"), ""},
	};
	const auto put = [&](const std::string& mark, const std::string& name) {
		if (const std::size_t place = text.find(mark); place != std::string::npos) {
			text.replace(place, mark.size(), name);
		}
	};
	for (const FixedName& control : fixed) {
		put(control.mark, !m_usesGamepad ? control.key : *control.button ? m_gamepad.nameOf(control.button) : m_gamepad.nameLookStick());
	}
	put("{move}", m_usesGamepad ? m_gamepad.nameMoveStick() : of(Action::Forward) + ' ' + of(Action::Left) + ' ' + of(Action::Backward) + ' ' + of(Action::Right));
	for (std::size_t start = text.find('{'); start != std::string::npos; start = text.find('{', start + 1)) {
		const std::size_t end = text.find('}', start);
		if (const std::optional<Action> action = end == std::string::npos ? std::nullopt : findAction(text.substr(start + 1, end - start - 1))) {
			text.replace(start, end - start + 1, of(*action));
		}
	}
	return text;
}

} // namespace meshmaze
