#include "core/controls.h"

#include "core/progress.h"

#include "doctest/doctest.h"

#include <set>

using namespace meshmaze;

namespace {

// Ninguna acción se queda sin su tecla, y ninguna tecla está dos veces. Con el mando se anda con una palanca, sin botón.
void checkWhole(const Controls& controls) {
	std::set<std::string> names;
	int count = 0;
	for (int i = 0; i < kActionCount; ++i) {
		const auto action = static_cast<Action>(i);
		CHECK_FALSE(controls.nameOf(action, Device::Keyboard).empty());
		CHECK(controls.nameOf(action, Device::Gamepad).empty() == (action <= Action::Right));
		for (const Device device : {Device::Keyboard, Device::Gamepad}) {
			if (const std::string& name = controls.nameOf(action, device); !name.empty()) {
				CHECK(controls.actionOf(name) == action);
				names.insert(name);
				++count;
			}
		}
	}
	CHECK(static_cast<int>(names.size()) == count);
}

} // namespace

TEST_CASE("Los controles de fábrica: cada tecla hace lo suyo, y algunas fijas también valen") {
	const Controls controls;
	checkWhole(controls);
	CHECK(controls.actionOf("W") == Action::Forward);
	CHECK(controls.actionOf("Pad a") == Action::Up);
	CHECK(controls.actionOf("Left Ctrl") == Action::Fire); // la de DOOM
	CHECK(controls.actionOf("1") == Action::Light);
	CHECK(controls.actionOf("2") == Action::Map);
	CHECK(controls.actionOf("N") == Action::Goggles);
	CHECK_FALSE(controls.actionOf("P"));
	CHECK_FALSE(controls.actionOf(""));
	CHECK(controls.isFree("Left")); // las flechas giran la vista
	CHECK(controls.toText().empty());
}

TEST_CASE("Al elegir una tecla que ya se usa, las dos acciones se las cambian") {
	Controls controls;
	CHECK(controls.assign(Action::Light, Device::Keyboard, "G")); // libre
	CHECK(controls.actionOf("G") == Action::Light);
	CHECK_FALSE(controls.actionOf("F"));
	CHECK(controls.assign(Action::Map, Device::Keyboard, "G")); // y ahora, no
	CHECK(controls.actionOf("G") == Action::Map);
	CHECK(controls.actionOf("Tab") == Action::Light);
	CHECK(controls.assign(Action::Map, Device::Keyboard, "G")); // la misma
	CHECK(controls.actionOf("G") == Action::Map);
	CHECK(controls.assign(Action::Fire, Device::Gamepad, "Pad a"));
	CHECK(controls.actionOf("Pad righttrigger") == Action::Up);
	checkWhole(controls);
}

TEST_CASE("Una tecla fija deja de hacer lo suyo si se elige para otra cosa") {
	Controls controls;
	CHECK(controls.assign(Action::Forward, Device::Keyboard, "Up")); // andar con las flechas
	CHECK_FALSE(controls.isFree("Up"));
	CHECK(controls.assign(Action::Throw, Device::Keyboard, "1"));
	CHECK(controls.actionOf("1") == Action::Throw);
	CHECK(controls.actionOf("F") == Action::Light);
	checkWhole(controls);
}

TEST_CASE("Hay teclas que no se pueden elegir, ni un botón del mando para el teclado") {
	Controls controls;
	for (const char* name : {"Escape", "F1", "F12", "Left GUI", "", "Pad a"}) {
		CAPTURE(name);
		CHECK_FALSE(controls.assign(Action::Light, Device::Keyboard, name));
	}
	for (const char* name : {"Pad start", "G", "Mouse left"}) {
		CAPTURE(name);
		CHECK_FALSE(controls.assign(Action::Light, Device::Gamepad, name));
	}
	CHECK_FALSE(controls.assign(Action::Forward, Device::Gamepad, "Pad a")); // con la palanca
	CHECK(controls.assign(Action::Light, Device::Keyboard, "Mouse x1"));
	CHECK(controls == [] { Controls other; other.assign(Action::Light, Device::Keyboard, "Mouse x1"); return other; }());
}

TEST_CASE("Los controles se guardan con el progreso, aunque se hayan cambiado varios entre sí") {
	Progress progress;
	CHECK(progress.toText().find("key ") == std::string::npos);
	Controls& controls = progress.settings.controls;
	controls.assign(Action::Down, Device::Keyboard, "Right Shift");
	controls.assign(Action::Light, Device::Keyboard, "Tab");
	controls.assign(Action::Map, Device::Keyboard, "H"); // tres en corro: la linterna, el mapa y la pista
	controls.assign(Action::Forward, Device::Keyboard, "Up");
	controls.assign(Action::Fire, Device::Gamepad, "Pad rightshoulder");
	progress.settings.swapSticks = true;
	checkWhole(controls);
	const Progress loaded = Progress::fromText(progress.toText());
	CHECK(loaded.settings.controls == controls);
	CHECK(loaded.settings.swapSticks);
	CHECK(loaded.settings.controls.nameOf(Action::Down, Device::Keyboard) == "Right Shift"); // con su espacio

	// Un fichero tocado a mano: lo que no vale se salta, y no hay ninguna repetida.
	const Progress odd = Progress::fromText("key light W\nkey fly G\nkey map\nkey hint Escape\nbutton light G\nkey\nvolume 3\n");
	CHECK(odd.settings.controls.actionOf("W") == Action::Light);
	CHECK(odd.settings.controls.actionOf("F") == Action::Forward);
	CHECK(odd.settings.volume == 3);
	checkWhole(odd.settings.controls);
}

TEST_CASE("Las acciones se llaman por su nombre entre llaves") {
	CHECK(findAction("light") == Action::Light);
	CHECK(findAction("backward") == Action::Backward);
	CHECK_FALSE(findAction("select"));
	CHECK_FALSE(findAction(""));
}
