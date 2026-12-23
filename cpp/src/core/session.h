#pragma once

#include "core/decor.h"
#include "core/guard.h"
#include "core/level.h"
#include "core/lock.h"
#include "core/look.h"
#include "core/maze.h"
#include "core/movement.h"

#include <vector>

namespace meshmaze {

// Las tres estrellas de un nivel. Son bits, para guardarlas juntas en un número.
enum Star : unsigned { StarExit = 1, StarCrystals = 2, StarTime = 4 };

// Cosas que acaban de pasar. La partida no sabe de sonidos: solo avisa, y la app decide qué suena.
enum class GameEvent { Step, Landed, CrystalTaken, ExitReached, GuardAlerted, Caught, KeyTaken, DoorOpened, DoorBlocked };

struct Crystal {
	int cell = 0;
	bool taken = false;
};

// Una partida en marcha: el laberinto, el jugador, los cristales, los vigilantes, las puertas
// y el reloj.
// Es solo lógica: no dibuja ni lee el teclado, y por eso se puede probar sin abrir una ventana.
class Session {
public:
	explicit Session(const Level& level);

	// Avanza la partida un instante. Conviene que `seconds` sea siempre el mismo (ver App::run).
	void step(const PlayerInput& input, double seconds);
	void turn(double yaw, double pitch);
	// Enseña el camino a la salida unos segundos, a cambio de sumar tiempo.
	void showHint();
	// Devuelve lo ocurrido desde la última vez que se llamó.
	std::vector<GameEvent> takeEvents();

	const Level& level() const { return m_level; }
	// El laberinto tal como está ahora: una puerta cerrada es un paso que falta.
	const Maze& maze() const { return m_maze; }
	// El mismo, con todas las puertas abiertas. Sirve para dibujar las paredes, que no cambian.
	const Maze& layout() const { return m_layout; }
	// De qué material es cada celda.
	const std::vector<Material>& materials() const { return m_materials; }
	const std::vector<Crystal>& crystals() const { return m_crystals; }
	const std::vector<Guard>& guards() const { return m_guards; }
	const std::vector<Lock>& locks() const { return m_locks; }
	// Puerta cerrada que el jugador tiene delante sin su llave, o -1.
	int blockingLock() const { return m_blockingLock; }
	// Camino que enseña la pista: a la próxima llave, a su puerta o a la salida.
	std::vector<int> hintPath() const;

	// ¿Lo persigue algún vigilante?
	bool isChased() const;
	int timesCaught() const { return m_timesCaught; }

	const Look& look() const { return m_look; }
	const Vec3& position() const { return m_position; }
	// Posición intermedia entre el instante anterior (0) y el actual (1), para dibujar sin tirones.
	Vec3 positionAt(double blend) const { return m_previous + (m_position - m_previous) * blend; }

	int currentCell() const { return m_current; }
	bool hasVisited(int cell) const { return m_visited[cell]; }
	// ¿Ha pasado ya el jugador de esa celda a la vecina, o al revés?
	bool hasCrossed(int cell, int direction) const { return (m_crossed[cell] >> direction & 1) != 0; }

	double seconds() const { return m_seconds; }
	// Por debajo de este tiempo se gana la estrella del reloj.
	double targetSeconds() const { return m_targetSeconds; }
	int takenCount() const;
	bool isHintVisible() const { return m_hintLeft > 0; }
	bool isFinished() const { return m_finished; }
	// Estrellas ganadas: suma de Star. Es 0 hasta que se llega a la salida.
	unsigned stars() const;

private:
	void placeCrystals();
	void placeGuards();
	void standAtStart();
	void lookAtOpening();
	void walk(const PlayerInput& input, double seconds);
	void fly(const PlayerInput& input, double seconds);
	void enterCell(int cell);
	void touchThings();
	void touchLocks(double seconds);
	void stepGuards(double seconds);

	Level m_level;
	Maze m_maze;
	Maze m_layout;
	std::vector<Material> m_materials;
	std::vector<Lock> m_locks;
	int m_blockingLock = -1;
	std::vector<Crystal> m_crystals;
	std::vector<Guard> m_guards;
	int m_timesCaught = 0;
	std::vector<GameEvent> m_events;

	Look m_look;
	Vec3 m_position = {0, 0, 0};
	Vec3 m_previous = {0, 0, 0};
	Walker m_walker; // solo se usa con gravedad
	double m_stepDistance = 0;

	int m_current = 0;
	std::vector<bool> m_visited;
	std::vector<std::uint8_t> m_crossed; // un bit por dirección, como Maze::links

	double m_seconds = 0;
	double m_targetSeconds = 0;
	double m_hintLeft = 0;
	bool m_started = false;
	bool m_finished = false;
};

} // namespace meshmaze
