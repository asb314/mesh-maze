#pragma once

#include "core/maze.h"

namespace meshmaze {

// Lo que el jugador quiere hacer en este instante, venga de donde venga (teclado, mando, pruebas...).
struct PlayerInput {
	double forward = 0; // 1 adelante, -1 atrás; con la palanca del mando, también valores intermedios
	double right = 0;	// 1 a la derecha, -1 a la izquierda
	bool up = false;
	bool down = false;
	bool fire = false;
	bool aim = false; // mira de cerca

	bool isIdle() const { return forward == 0 && right == 0 && !up && !down && !fire; }
};

// La celda mide 1 y la trampilla deja 0,38 de suelo: el que anda tiene que caber ahí.
inline constexpr Body kWalkBody = {0.18, 0.55, 0.12, true};
inline constexpr Body kCrouchBody = {0.18, 0.28, 0.12, true}; // agachado: cabe por un pasadizo bajo (low_passage.h)
inline constexpr Body kFlyBody = {0.18, 0.18, 0.18, false};
inline constexpr Body kSwimBody = {0.18, 0.18, 0.18, true}; // tumbado, pero también por las trampillas

// Estado de quien anda con gravedad. `position` son los ojos.
struct Walker {
	Vec3 position = {0, 0, 0};
	double fallSpeed = 0; // velocidad vertical; negativa si cae
	bool climbing = false;
	bool grounded = false;
	double crouch = 0; // de 0, de pie, a 1, agachado del todo

	Body body() const; // lo que ocupa: agachado, menos a lo alto
	double feet() const { return position[1] - body().below; }
};

// Dónde colocar al que anda en una celda: en el centro o, si hay trampilla, donde queda suelo. En un pasadizo bajo, los ojos quedan
// a la altura de quien va agachado.
Vec3 standIn(const Maze& maze, int index);
// Quien echa a andar con los ojos ahí: de pie o, si no cabe, agachado.
Walker walkerAt(const Maze& maze, const Vec3& position);

bool isOnLadder(const Maze& maze, const Walker& walker);
// ¿La tecla de bajar sirve ahí para agacharse? En una escalera de mano o en un ascensor, lo que hace es bajar.
bool canCrouch(const Maze& maze, const Walker& walker, double platform);

// Avanza un instante andando: cae, salta, trepa y, con `down` en el suelo, se agacha; luego no se levanta hasta que quepa. `walkX` y `walkZ` van de -1 a 1. `platform` es la altura del ascensor que
// tenga debajo: lo para como un suelo.
inline constexpr double kNoPlatform = -1e6;
Walker stepWalk(const Maze& maze, const Walker& walker, double walkX, double walkZ, bool up, bool down, double seconds, double platform = kNoPlatform);

inline constexpr double kFlySpeed = 1.9; // celdas por segundo

// Avanza un instante volando. De `direction` solo importa hacia dónde va; lo rápido que se vuela lo
// dice `strength`, de 0 a 1. Con `throughWalls` no choca, pero tampoco se sale del laberinto.
Vec3 stepFlight(const Maze& maze, const Vec3& position, const Vec3& direction, double strength, double seconds, bool throughWalls = false, const Body& body = kFlyBody);

} // namespace meshmaze
