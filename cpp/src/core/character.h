#pragma once

#include "core/maze.h"
#include "core/random.h"
#include "core/traveler.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

// Los personajes que pasean por el laberinto. No hacen daño ni estorban: se apartan para dejar pasar. Con gravedad
// andan y, sin ella, flotan.
enum class CharacterKind {
	Explorer, // al encontrarse con el jugador, le señala por dónde seguir
	Robot,	  // barre el suelo
	Critter,  // sale volando en cuanto alguien se le acerca
};
inline constexpr int kCharacterKindCount = 3;
inline constexpr int kMaxCharacters = 12; // en un nivel
const char* nameCharacter(CharacterKind kind); // en el idioma del jugador

struct CharacterPlan {
	CharacterKind kind = CharacterKind::Explorer;
	int cell = 0; // su sitio: pasea cerca de él

	bool operator==(const CharacterPlan&) const = default;
};

// Las esquinas de cada celda en las que ya hay algo, un bit por esquina (ver cornerBit): ahí no se aparta nadie.
using CornerList = std::vector<std::uint8_t>;
// La esquina de la celda que queda hacia +x (o -x) y hacia +z (o -z).
inline int cornerBit(bool isEast, bool isSouth) {
	return 1 << (static_cast<int>(isEast) + 2 * static_cast<int>(isSouth));
}

class Character {
public:
	// `ground` es el trozo de laberinto por el que pasea: solo tiene los pasos entre sus celdas (ver groundOf, en
	// blueprint.h).
	Character(const CharacterPlan& plan, Maze ground, CornerList takenCorners, bool gravity, const std::string& seed);

	// Avanza un instante. `maze` es el laberinto tal como está ahora: una puerta cerrada no deja ver al jugador.
	void step(const Maze& maze, const Vec3& player, double seconds);
	// Ha bajado una pared entre esas dos celdas, o ha vuelto a subir.
	void setPassage(int cell, int direction, bool isOpen);

	CharacterKind kind() const { return m_kind; }
	int cell() const { return m_ground.indexAt(m_traveler.position()); }
	const Vec3& position() const { return m_traveler.position(); }
	Stance stanceAt(double blend) const { return m_traveler.stanceAt(blend); }
	// Tiene al jugador delante y está pendiente de él.
	bool isMeeting() const { return m_isMeeting; }

	// Hacia dónde señala; vacío si no señala nada. Se le quita solo al separarse.
	void pointAt(const Vec3& direction) { m_pointing = direction; }
	const std::optional<Vec3>& pointing() const { return m_pointing; }

private:
	void stroll(double seconds);
	void stepAside(const Vec3& player, double seconds);
	int findRefuge(const Maze& maze, int playerCell) const;

	CharacterKind m_kind;
	Maze m_ground;
	CornerList m_takenCorners;
	bool m_gravity;
	std::vector<int> m_zone; // las celdas de m_ground a las que llega
	Random m_random;
	Traveler m_traveler;

	int m_target = 0;	// celda a la que va paseando
	double m_pause = 0; // segundos que le quedan quieto
	bool m_isMeeting = false;
	double m_patience = 0; // segundos que seguirá pendiente del jugador aunque ya no esté al lado
	int m_meetingCell = 0; // en la que se ha apartado
	int m_corner = -1;	   // y a qué esquina de ella
	int m_refuge = -1;	   // celda a la que huye, o -1
	std::optional<Vec3> m_pointing;
};

} // namespace meshmaze
