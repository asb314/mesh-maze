#include "base/script.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <sstream>

namespace meshmaze {

namespace {

void pushKey(SDL_Scancode key, bool isDown) {
	SDL_Event event{};
	event.type = isDown ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
	event.key.scancode = key;
	event.key.key = SDL_GetKeyFromScancode(key, SDL_KMOD_NONE, false);
	event.key.down = isDown;
	SDL_PushEvent(&event);
}

void pushMouseButton(const std::string& name, bool isDown, float x, float y) {
	SDL_Event event{};
	event.type = isDown ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
	event.button.button = name == "right" ? SDL_BUTTON_RIGHT : name == "middle" ? SDL_BUTTON_MIDDLE : SDL_BUTTON_LEFT;
	event.button.down = isDown;
	event.button.x = x;
	event.button.y = y;
	SDL_PushEvent(&event);
}

// «Left_Shift» en el guion es «Left Shift» en SDL.
std::string withSpaces(std::string text) {
	std::replace(text.begin(), text.end(), '_', ' ');
	return text;
}

} // namespace

Script::Script(const std::string& text) {
	std::istringstream lines(text);
	std::string line;
	while (std::getline(lines, line)) {
		std::istringstream words(line);
		std::vector<std::string> command;
		for (std::string word; words >> word;) {
			command.push_back(word);
		}
		if (!command.empty() && command[0][0] != '#') {
			command.resize(4); // los datos que falten quedan vacíos
			m_commands.push_back(command);
		}
	}
}

// SDL sabe hacerse pasar por un mando: el juego lo ve como uno de verdad.
void Script::connectGamepad() {
	if (m_joystick) {
		return;
	}
	SDL_VirtualJoystickDesc description;
	SDL_INIT_INTERFACE(&description);
	description.type = SDL_JOYSTICK_TYPE_GAMEPAD;
	description.naxes = SDL_GAMEPAD_AXIS_COUNT;
	description.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
	description.Rumble = [](void*, Uint16 heavy, Uint16 light) { // no hay nada que mover: se escribe, para poder comprobarlo
		std::printf("vibra %.2f %.2f\n", heavy / 65535.0, light / 65535.0);
		return true;
	};
	m_joystick = SDL_OpenJoystick(SDL_AttachVirtualJoystick(&description));
	// Un gatillo suelto está en su mínimo, no en el centro.
	SDL_SetJoystickVirtualAxis(m_joystick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_JOYSTICK_AXIS_MIN);
	SDL_SetJoystickVirtualAxis(m_joystick, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, SDL_JOYSTICK_AXIS_MIN);
}

bool Script::advance(const Actions& actions, double frameSeconds) {
	if (m_waiting > 0) {
		m_waiting -= frameSeconds;
		return true;
	}
	if (m_held != SDL_SCANCODE_UNKNOWN) {
		pushKey(m_held, false);
		m_held = SDL_SCANCODE_UNKNOWN;
	}
	if (m_heldButton != SDL_GAMEPAD_BUTTON_INVALID) {
		SDL_SetJoystickVirtualButton(m_joystick, m_heldButton, false);
		m_heldButton = SDL_GAMEPAD_BUTTON_INVALID;
	}
	if (m_next == m_commands.size()) {
		return false;
	}
	const std::vector<std::string>& command = m_commands[m_next++];
	const std::string& name = command[0];
	const auto x = static_cast<float>(std::atof(command[1].c_str()));
	const auto y = static_cast<float>(std::atof(command[2].c_str()));
	if (name == "key" || name == "hold") {
		m_held = SDL_GetScancodeFromName(withSpaces(command[1]).c_str());
		pushKey(m_held, true);
		m_waiting = name == "hold" ? y : 0;
	} else if (name == "button") {
		connectGamepad();
		m_heldButton = SDL_GetGamepadButtonFromString(command[1].c_str());
		SDL_SetJoystickVirtualButton(m_joystick, m_heldButton, true);
		m_waiting = y;
	} else if (name == "stick") {
		connectGamepad();
		const int axis = command[1] == "left" ? SDL_GAMEPAD_AXIS_LEFTX : SDL_GAMEPAD_AXIS_RIGHTX;
		const double down = std::atof(command[3].c_str());
		SDL_SetJoystickVirtualAxis(m_joystick, axis, static_cast<Sint16>(y * SDL_JOYSTICK_AXIS_MAX));
		SDL_SetJoystickVirtualAxis(m_joystick, axis + 1, static_cast<Sint16>(down * SDL_JOYSTICK_AXIS_MAX));
	} else if (name == "trigger") {
		connectGamepad();
		const int axis = command[1] == "left" ? SDL_GAMEPAD_AXIS_LEFT_TRIGGER : SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
		SDL_SetJoystickVirtualAxis(m_joystick, axis, static_cast<Sint16>(SDL_JOYSTICK_AXIS_MIN + y * (SDL_JOYSTICK_AXIS_MAX - SDL_JOYSTICK_AXIS_MIN)));
	} else if (name == "unplug" && m_joystick) {
		const SDL_JoystickID id = SDL_GetJoystickID(m_joystick);
		SDL_CloseJoystick(m_joystick);
		SDL_DetachVirtualJoystick(id);
		m_joystick = nullptr;
	} else if (name == "turn") {
		// De grados a puntos de ratón, con la velocidad de fábrica (kMouseTurn, en app.cpp).
		const double pointsPerDegree = std::numbers::pi / 180 / 0.0024;
		SDL_Event event{};
		event.type = SDL_EVENT_MOUSE_MOTION;
		event.motion.xrel = static_cast<float>(x * pointsPerDegree);
		event.motion.yrel = static_cast<float>(-y * pointsPerDegree);
		SDL_PushEvent(&event);
	} else if (name == "move" || name == "click") {
		SDL_Event event{};
		event.type = SDL_EVENT_MOUSE_MOTION;
		event.motion.x = x;
		event.motion.y = y;
		SDL_PushEvent(&event);
		m_mouseX = x;
		m_mouseY = y;
		if (name == "click") {
			pushMouseButton(command[3], true, x, y);
			pushMouseButton(command[3], false, x, y);
		}
	} else if (name == "press" || name == "release") {
		pushMouseButton(command[1], name == "press", m_mouseX, m_mouseY);
	} else if (name == "wheel") {
		SDL_Event event{};
		event.type = SDL_EVENT_MOUSE_WHEEL;
		event.wheel.y = x;
		SDL_PushEvent(&event);
	} else if (name == "down" || name == "up") {
		pushKey(SDL_GetScancodeFromName(withSpaces(command[1]).c_str()), name == "down");
	} else if (name == "type") {
		m_typed = withSpaces(command[1]);
		SDL_Event event{};
		event.type = SDL_EVENT_TEXT_INPUT;
		event.text.text = m_typed.c_str();
		SDL_PushEvent(&event);
	} else if (name == "drop") {
		m_typed = command[1];
		SDL_Event event{};
		event.type = SDL_EVENT_DROP_FILE;
		event.drop.data = m_typed.c_str();
		SDL_PushEvent(&event);
	} else if (name == "close") {
		SDL_Event event{};
		event.type = SDL_EVENT_QUIT;
		SDL_PushEvent(&event);
	} else if (name == "wait") {
		m_waiting = x;
	} else if (name == "shot") {
		actions.saveShot(command[1]);
	} else if (name == "print") {
		actions.printState();
	} else if (name == "size") {
		actions.resizeWindow(static_cast<int>(x), static_cast<int>(y));
	} else {
		SDL_Log("Unknown order in the script: %s", name.c_str());
	}
	return true;
}

} // namespace meshmaze
