#include "app/gamepad.h"

#include "core/language.h"

#include <algorithm>
#include <cmath>

namespace meshmaze {

namespace {

// Una palanca suelta nunca queda en el centro exacto: por debajo de esto se toma como quieta.
constexpr double kDeadZone = 0.2;

} // namespace

Gamepad::~Gamepad() {
	SDL_CloseGamepad(m_pad);
}

// SDL avisa también, al arrancar, de los mandos que ya estaban enchufados. Se usa el primero.
bool Gamepad::handleConnection(const SDL_Event& event) {
	if (event.type == SDL_EVENT_GAMEPAD_ADDED && !m_pad) {
		m_pad = SDL_OpenGamepad(event.gdevice.which);
	} else if (event.type == SDL_EVENT_GAMEPAD_REMOVED && m_pad && SDL_GetGamepadID(m_pad) == event.gdevice.which) {
		SDL_CloseGamepad(m_pad);
		m_pad = nullptr;
		// Si hay otro enchufado, se pasa a ese.
		SDL_JoystickID* others = SDL_GetGamepads(nullptr); // lista acabada en cero
		if (others && others[0] != 0) {
			m_pad = SDL_OpenGamepad(others[0]);
		}
		SDL_free(others);
		return true;
	}
	return false;
}

double Gamepad::readAxis(SDL_GamepadAxis axis) const {
	return m_pad ? std::max(-1.0, SDL_GetGamepadAxis(m_pad, axis) / 32767.0) : 0;
}

Stick Gamepad::readStick(SDL_GamepadAxis x, SDL_GamepadAxis y) const {
	const Stick stick = {readAxis(x), readAxis(y)};
	const double size = std::hypot(stick.x, stick.y);
	if (size < kDeadZone) {
		return {};
	}
	// Se reparte de nuevo de 0 a 1, para que al salir de la zona muerta no arranque de golpe.
	const double scale = std::min(1.0, (size - kDeadZone) / (1 - kDeadZone)) / size;
	return {stick.x * scale, stick.y * scale};
}

std::string Gamepad::nameOf(SDL_GamepadButton button) const {
	switch (SDL_GetGamepadButtonLabel(m_pad, button)) {
	case SDL_GAMEPAD_BUTTON_LABEL_A:
		return "A";
	case SDL_GAMEPAD_BUTTON_LABEL_B:
		return "B";
	case SDL_GAMEPAD_BUTTON_LABEL_X:
		return "X";
	case SDL_GAMEPAD_BUTTON_LABEL_Y:
		return "Y";
	case SDL_GAMEPAD_BUTTON_LABEL_CROSS:
		return "✕";
	case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE:
		return "○";
	case SDL_GAMEPAD_BUTTON_LABEL_SQUARE:
		return "□";
	case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE:
		return "△";
	default:
		break;
	}
	const SDL_GamepadType type = SDL_GetGamepadType(m_pad);
	const bool isPlayStation = type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5;
	if (button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) {
		return isPlayStation ? "L1" : "LB";
	}
	if (button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) {
		return isPlayStation ? "R1" : "RB";
	}
	if (button == SDL_GAMEPAD_BUTTON_RIGHT_STICK) { // pulsar la palanca
		return isPlayStation ? "R3" : "RS";
	}
	if (button == SDL_GAMEPAD_BUTTON_LEFT_STICK) {
		return isPlayStation ? "L3" : "LS";
	}
	if (button == SDL_GAMEPAD_BUTTON_DPAD_DOWN) { // la cruceta, hacia abajo
		return "✚↓";
	}
	return isPlayStation ? "Options" : "Start";
}

std::string Gamepad::nameOf(SDL_GamepadAxis trigger) const {
	const SDL_GamepadType type = SDL_GetGamepadType(m_pad);
	const bool isPlayStation = type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5;
	if (trigger == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) {
		return isPlayStation ? "R2" : "RT";
	}
	return isPlayStation ? "L2" : "LT";
}

std::string nameControls(std::string text, const Gamepad& gamepad, bool useGamepad) {
	struct ControlName {
		const char* mark;
		const char* key;
		SDL_GamepadButton button; // INVALID es la palanca derecha o, si se dice cuál, un gatillo
		SDL_GamepadAxis trigger = SDL_GAMEPAD_AXIS_INVALID;
	};
	const ControlName controls[] = {
		{"{up}", tr("Space"), SDL_GAMEPAD_BUTTON_SOUTH},
		{"{down}", tr("Shift"), SDL_GAMEPAD_BUTTON_EAST},
		{"{view}", "V", SDL_GAMEPAD_BUTTON_WEST},
		{"{hint}", "H", SDL_GAMEPAD_BUTTON_NORTH},
		{"{map}", "Tab", SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
		{"{light}", "F", SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
		{"{push}", "E", SDL_GAMEPAD_BUTTON_RIGHT_STICK},
		{"{throw}", "R", SDL_GAMEPAD_BUTTON_LEFT_STICK},
		{"{mask}", "X", SDL_GAMEPAD_BUTTON_DPAD_DOWN},
		{"{fire}", tr("Click"), SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER},
		{"{weapon}", "Q", SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_AXIS_LEFT_TRIGGER},
		{"{pause}", "Esc", SDL_GAMEPAD_BUTTON_START},
		{"{select}", tr("Enter"), SDL_GAMEPAD_BUTTON_SOUTH},
		{"{back}", "Esc", SDL_GAMEPAD_BUTTON_EAST},
		{"{delete}", tr("Del"), SDL_GAMEPAD_BUTTON_WEST},
		{"{look}", tr("Mouse"), SDL_GAMEPAD_BUTTON_INVALID},
	};
	for (const ControlName& control : controls) {
		const std::size_t place = text.find(control.mark);
		if (place == std::string::npos) {
			continue;
		}
		std::string name = control.key;
		if (useGamepad) {
			const bool isTrigger = control.trigger != SDL_GAMEPAD_AXIS_INVALID;
			const bool isStick = !isTrigger && control.button == SDL_GAMEPAD_BUTTON_INVALID;
			name = isTrigger ? gamepad.nameOf(control.trigger) : isStick ? tr("Right stick") : gamepad.nameOf(control.button);
		}
		text.replace(place, std::string(control.mark).size(), name);
	}
	return text;
}

} // namespace meshmaze
