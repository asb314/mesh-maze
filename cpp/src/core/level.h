#pragma once

#include <string>
#include <vector>

namespace meshmaze {

enum class Material { Plain, Brick, Stone, Metal };
inline constexpr int kMaterialCount = 4;

// Las reglas y el aspecto de un laberinto. De aquí sale todo lo demás.
struct Level {
	std::string id;	  // nombre interno con el que se guarda el progreso: no cambiarlo
	std::string name; // el que ve el jugador
	std::string tip;  // consejo que sale al empezar; {subir}, {mapa}... son teclas (ver app/gamepad.h)
	int size = 5;
	std::string seed;
	bool gravity = false;
	bool longCorridors = false;
	Material material = Material::Brick;
	int crystals = 3;
};

// Los niveles del juego, en orden. Para añadir uno basta con añadir una línea en level.cpp.
const std::vector<Level>& campaignLevels();

} // namespace meshmaze
