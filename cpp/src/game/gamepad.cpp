#include "game/gamepad.h"

#include "core/language.h"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace meshmaze {

namespace {

// Una palanca suelta nunca queda en el centro exacto: por debajo de esto se toma como quieta.
constexpr double kDeadZone = 0.2;
constexpr std::string_view kPrefix = "Pad "; // delante de los nombres de SDL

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

void Gamepad::shake(const Rumble& rumble) {
	const auto powerOf = [](double share) { return static_cast<Uint16>(std::clamp(share, 0.0, 1.0) * 65535); };
	if (m_pad && rumble.strength() > 0) {
		SDL_RumbleGamepad(m_pad, powerOf(rumble.heavy), powerOf(rumble.light), static_cast<Uint32>(rumble.seconds * 1000));
	}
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

std::string Gamepad::nameMoveStick() const {
	return m_areSwapped ? tr("Right stick") : tr("Left stick");
}

std::string Gamepad::nameLookStick() const {
	return m_areSwapped ? tr("Left stick") : tr("Right stick");
}

std::string Gamepad::nameOf(const std::string& control) const {
	const std::string name = control.substr(std::min(control.size(), kPrefix.size()));
	switch (SDL_GetGamepadButtonLabel(m_pad, SDL_GetGamepadButtonFromString(name.c_str()))) {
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
	struct ButtonName {
		const char* name;
		const char* xbox;
		const char* playStation;
	};
	constexpr ButtonName kNames[] = {
		{"a", "A", "✕"}, {"b", "B", "○"}, {"x", "X", "□"}, {"y", "Y", "△"}, // sin mando enchufado no hay etiquetas
		{"leftshoulder", "LB", "L1"}, {"rightshoulder", "RB", "R1"}, {"lefttrigger", "LT", "L2"}, {"righttrigger", "RT", "R2"},
		{"leftstick", "LS", "L3"}, {"rightstick", "RS", "R3"}, // pulsar la palanca
		{"dpup", "✚↑", "✚↑"}, {"dpdown", "✚↓", "✚↓"}, {"dpleft", "✚←", "✚←"}, {"dpright", "✚→", "✚→"}, // la cruceta
		{"start", "Start", "Options"}, {"back", "Back", "Share"},
	};
	const SDL_GamepadType type = SDL_GetGamepadType(m_pad);
	const bool isPlayStation = type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5;
	for (const ButtonName& button : kNames) {
		if (name == button.name) {
			return isPlayStation ? button.playStation : button.xbox;
		}
	}
	return name; // uno de los que solo llevan algunos mandos
}

std::string controlOf(SDL_GamepadButton button) {
	const char* name = SDL_GetGamepadStringForButton(button);
	return std::string(kPrefix) + (name ? name : "");
}

std::string controlOf(SDL_GamepadAxis trigger) {
	const char* name = SDL_GetGamepadStringForAxis(trigger);
	return std::string(kPrefix) + (name ? name : "");
}

} // namespace meshmaze
