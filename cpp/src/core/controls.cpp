#include "core/controls.h"

#include "core/language.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

namespace {

struct ActionTraits {
	const char* id;		// en el fichero del progreso y, entre llaves, en los textos
	const char* key;	// las de fábrica
	const char* button; // vacío: con la palanca de andar
	std::array<const char*, 2> others = {"", ""}; // también valen, mientras nadie las elija
};

// En el orden de Action. Los números son el sitio de cada herramienta en la barra, y Control, la tecla de disparar de DOOM.
constexpr ActionTraits kTraits[] = {
	{"forward", "W", ""},
	{"backward", "S", ""},
	{"left", "A", ""},
	{"right", "D", ""},
	{"up", "Space", "Pad a"},
	{"down", "Left Shift", "Pad b", {"Right Shift", ""}},
	{"fire", "Mouse left", "Pad righttrigger", {"Left Ctrl", "Right Ctrl"}},
	{"zoom", "Mouse right", "Pad dpup", {"Z", ""}},
	{"weapon", "Q", "Pad lefttrigger"},
	{"throw", "R", "Pad leftstick"},
	{"pick", "T", "Pad dpleft"},
	{"push", "E", "Pad rightstick"}, // la de «usar», que en DOOM era el espacio
	{"light", "F", "Pad rightshoulder", {"1", ""}},
	{"map", "Tab", "Pad leftshoulder", {"2", ""}},
	{"hint", "H", "Pad y", {"3", ""}},
	{"view", "V", "Pad x", {"4", ""}},
	{"mask", "X", "Pad dpdown"},
	{"goggles", "N", "Pad back"},
	{"mark", "M", "Pad dpright"},
};
static_assert(std::size(kTraits) == kActionCount);

bool startsWith(const std::string& text, const char* start) {
	return text.rfind(start, 0) == 0;
}

// Las que siempre hacen lo mismo: la pausa y las F, y las que se queda Windows.
bool isReserved(const std::string& control) {
	const bool isFunctionKey = control.size() > 1 && control[0] == 'F' && control[1] >= '0' && control[1] <= '9';
	return control.empty() || isFunctionKey || control == "Escape" || control == "Left GUI" || control == "Right GUI" || control == "PrintScreen" ||
		   control == "Pad start" || control == "Pad guide";
}

} // namespace

const char* nameAction(Action action) {
	const char* names[] = {
		tr("Forwards"), tr("Backwards"), tr("To the left"), tr("To the right"), tr("Go up, climb or jump"), tr("Go down or crouch"), tr("Shoot"), tr("Look closer"),
		tr("Change weapon"), tr("Throw"), tr("Choose what you throw"), tr("Push a wall or pull a lever"), tr("Turn the flashlight on"), tr("Open the map"), tr("Ask for a hint"), tr("Change how the walls look"), tr("Put the gas mask on"), tr("Put the night vision goggles on"), tr("Mark the wall with chalk"),
	};
	static_assert(std::size(names) == kActionCount);
	return names[static_cast<int>(action)];
}

Controls::Controls() {
	for (int i = 0; i < kActionCount; ++i) {
		m_names[i] = {kTraits[i].key, kTraits[i].button};
	}
}

std::optional<Action> Controls::ownerOf(const std::string& control) const {
	for (int i = 0; i < kActionCount && !control.empty(); ++i) {
		if (m_names[i][0] == control || m_names[i][1] == control) {
			return static_cast<Action>(i);
		}
	}
	return std::nullopt;
}

std::optional<Action> Controls::actionOf(const std::string& control) const {
	if (const std::optional<Action> owner = ownerOf(control); owner || control.empty()) {
		return owner;
	}
	const auto found = std::find_if(std::begin(kTraits), std::end(kTraits), [&](const ActionTraits& traits) { return control == traits.others[0] || control == traits.others[1]; });
	return found == std::end(kTraits) ? std::nullopt : std::optional(static_cast<Action>(found - std::begin(kTraits)));
}

bool Controls::assign(Action action, Device device, const std::string& control) {
	std::string& name = m_names[static_cast<int>(action)][static_cast<int>(device)];
	if (isReserved(control) || name.empty() || startsWith(control, "Pad ") != (device == Device::Gamepad)) {
		return false;
	}
	if (const std::optional<Action> owner = ownerOf(control)) {
		m_names[static_cast<int>(*owner)][static_cast<int>(device)] = name;
	}
	name = control;
	return true;
}

std::string Controls::toText() const {
	std::string text;
	for (int i = 0; i < kActionCount; ++i) {
		if (m_names[i][0] != kTraits[i].key) {
			text += std::string("key ") + kTraits[i].id + ' ' + m_names[i][0] + '\n';
		}
		if (m_names[i][1] != kTraits[i].button) {
			text += std::string("button ") + kTraits[i].id + ' ' + m_names[i][1] + '\n';
		}
	}
	return text;
}

// Con assign: si alguien cambia el fichero a mano y repite una tecla, sigue sin haber ninguna acción sin la suya.
void Controls::read(Device device, const std::string& line) {
	const std::size_t space = line.find(' ');
	if (const std::optional<Action> action = findAction(line.substr(0, space)); action && space != std::string::npos) {
		assign(*action, device, line.substr(space + 1));
	}
}

std::optional<Action> findAction(const std::string& id) {
	const auto found = std::find_if(std::begin(kTraits), std::end(kTraits), [&](const ActionTraits& traits) { return id == traits.id; });
	return found == std::end(kTraits) ? std::nullopt : std::optional(static_cast<Action>(found - std::begin(kTraits)));
}

} // namespace meshmaze
