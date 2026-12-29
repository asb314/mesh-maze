#include "view/steering.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr double kMouseTurn = 0.0024; // radianes por punto de ratón, con la velocidad en 5
constexpr double kKeyTurn = 2;		  // radianes por segundo con las flechas

} // namespace

std::string controlOf(Uint8 mouseButton) {
	switch (mouseButton) {
	case SDL_BUTTON_LEFT:
		return "Mouse left";
	case SDL_BUTTON_RIGHT:
		return "Mouse right";
	case SDL_BUTTON_MIDDLE:
		return "Mouse middle";
	default:
		return mouseButton == SDL_BUTTON_X1 ? "Mouse x1" : "Mouse x2";
	}
}

bool isDoing(const std::set<std::string>& held, const Controls& controls, Action action) {
	return std::any_of(held.begin(), held.end(), [&](const std::string& control) { return controls.actionOf(control) == action; });
}

PlayerInput readMove(const std::set<std::string>& held, const Controls& controls) {
	const auto isOn = [&](Action action) { return isDoing(held, controls, action); };
	PlayerInput input;
	input.forward = isOn(Action::Forward) - isOn(Action::Backward);
	input.right = isOn(Action::Right) - isOn(Action::Left);
	input.up = isOn(Action::Up);
	input.down = isOn(Action::Down);
	return input;
}

Look readKeyTurn(const std::set<std::string>& held, const Controls& controls, double seconds) {
	const auto isHeld = [&](const char* control) { return held.contains(control) && controls.isFree(control); };
	const int across = (isHeld("Right") || isHeld("Pad dpright")) - (isHeld("Left") || isHeld("Pad dpleft"));
	return {across * kKeyTurn * seconds, (isHeld("Up") - isHeld("Down")) * kKeyTurn * seconds};
}

Look readMouseTurn(const SDL_MouseMotionEvent& motion, const Settings& settings) {
	const double speed = kMouseTurn * settings.mouseSpeed / 5;
	return {motion.xrel * speed, motion.yrel * speed * (settings.invertMouse ? 1 : -1)};
}

} // namespace meshmaze
