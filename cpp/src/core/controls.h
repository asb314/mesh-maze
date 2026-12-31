#pragma once

#include <array>
#include <optional>
#include <string>

namespace meshmaze {

// Lo que se hace en la partida con una tecla o con un botón. Mirar va aparte: con el ratón, las flechas o una palanca.
enum class Action { Forward, Backward, Left, Right, Up, Down, Fire, Zoom, Weapon, Throw, Pick, Push, Light, Map, Hint, View, Mask, Goggles, Mark };
inline constexpr int kActionCount = 19;
const char* nameAction(Action action);

enum class Device { Keyboard, Gamepad }; // el ratón cuenta con el teclado

// Con qué se hace cada cosa. Aquí una tecla es su nombre en SDL: «W», «Left Shift»... Los botones del ratón y del mando llevan
// delante de qué son: «Mouse left», «Pad a», «Pad lefttrigger».
class Controls {
public:
	Controls(); // las de fábrica

	// La tecla o el botón de esa acción. Vacío, si con el mando se hace con una palanca.
	const std::string& nameOf(Action action, Device device) const { return m_names[static_cast<int>(action)][static_cast<int>(device)]; }
	// Lo que hace esa tecla. Además de la elegida, valen otras fijas, como el 1 para la linterna, mientras nadie las quiera
	// para otra cosa.
	std::optional<Action> actionOf(const std::string& control) const;
	// Nadie la ha elegido: puede seguir con lo suyo, como las flechas, que giran la vista.
	bool isFree(const std::string& control) const { return !ownerOf(control); }

	// La pone en esa acción. Si era de otra, se las cambian, para que ninguna se quede sin nada. False si no se puede elegir.
	bool assign(Action action, Device device, const std::string& control);

	// Lo que ha cambiado, en líneas como «key light G», para el fichero del progreso. Y una de esas líneas, sin la primera palabra.
	std::string toText() const;
	void read(Device device, const std::string& line);

	bool operator==(const Controls&) const = default;

private:
	std::optional<Action> ownerOf(const std::string& control) const;

	std::array<std::array<std::string, 2>, kActionCount> m_names; // [acción][aparato]
};

// En los textos, una acción va entre llaves: «{light}». Da cuál es, o nada si no es ninguna.
std::optional<Action> findAction(const std::string& id);

} // namespace meshmaze
