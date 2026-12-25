#pragma once

#include <array>
#include <optional>
#include <string>

namespace meshmaze {

// Los trucos. Se ponen y se quitan en Opciones o, en plena partida, escribiendo su código, como en DOOM.
enum class Cheat {
	God,	// los vigilantes no lo atrapan ni las arañas le pican
	Walls,	// atraviesa paredes y puertas
	Keys,	// tiene todas las llaves
	Hint,	// la pista está siempre puesta y no cuesta tiempo
	Map,	// el mapa lo enseña todo
	Levels, // todos los niveles abiertos
	Ammo,	// tiene todas las armas y no gasta munición
	Flight, // vuela solo hasta la salida, sin que nadie lo vea (pilot.h)
	Arrow,	// una flecha le señala por dónde ir
};
inline constexpr int kCheatCount = 9;

inline constexpr int kSlowest = 50;
inline constexpr int kFastest = 200;

struct Cheats {
	std::array<bool, kCheatCount> active = {};
	int speed = 100; // a qué velocidad va el juego, en tanto por ciento

	bool has(Cheat cheat) const { return active[static_cast<int>(cheat)]; }
	void set(Cheat cheat, bool isActive) { active[static_cast<int>(cheat)] = isActive; }
	// ¿Hay alguno que cambie la partida? Abrir los niveles no la cambia.
	bool changeGame() const;
};

const char* nameCheat(Cheat cheat);
const char* describeCheat(Cheat cheat);
const char* codeOf(Cheat cheat); // en minúsculas: «iddqd»

// Reconoce los códigos según se escriben, letra a letra.
class CheatCodeReader {
public:
	// Devuelve el truco si con esta letra se acaba su código.
	std::optional<Cheat> type(char letter);

private:
	std::string m_typed; // las últimas letras
};

} // namespace meshmaze
