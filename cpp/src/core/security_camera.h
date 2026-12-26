#pragma once

#include "core/blueprint.h"

#include <vector>

namespace meshmaze {

// Las cámaras de seguridad: cuelgan del techo y miran, por turnos, a lo largo de cada pasillo que sale de su celda. No hacen daño:
// si ven al jugador pitan y, si no se quita de en medio enseguida, dan la alarma, y van a por él todos los vigilantes. Se las
// evita cruzando cuando miran a otro lado o pasando por debajo, donde no ven, o rompiéndolas. En el plano son una cosa más de
// las que hay en una celda (ItemKind::Camera).
inline constexpr double kCameraStare = 2.2;	  // segundos que mira cada pasillo
inline constexpr double kCameraTurn = 0.9;	  // los que tarda en girarse al siguiente: mientras, no ve
inline constexpr double kCameraWarning = 1;	  // los que pasan desde que ve al jugador hasta que da la alarma
inline constexpr double kCameraMemory = 1.5;  // si lo pierde, los que sigue mirando allí por si vuelve
inline constexpr double kCameraCall = 2.5;	  // mientras lo siga viendo, cada cuánto repite dónde está
inline constexpr double kCameraHeight = 0.36; // sobre el centro de su celda
inline constexpr double kCameraRadius = 0.16; // para dispararle

// Una durante la partida.
class SecurityCamera {
public:
	enum class News { None, Spotted, Alarm };

	SecurityCamera(const Maze& layout, int cell);

	// Avanza un instante. `seesPlayer`, si lo tiene delante ahora mismo.
	News step(bool seesPlayer, double seconds);
	void smash() { m_isBroken = true; }

	int cell() const { return m_cell; }
	const Vec3& position() const { return m_position; }
	// Hacia dónde mira (Direction), o -1 si no ve nada: se está girando o está rota.
	int direction() const { return m_isBroken || m_time > kCameraStare ? -1 : m_ways[m_way]; }
	Vec3 aim() const; // lo mismo, como una flecha de largo 1 que gira poco a poco: para dibujarla
	double alert() const { return m_isBroken ? 0 : m_alert; } // de 0, tranquila, a 1, dando la alarma
	bool isBroken() const { return m_isBroken; }

private:
	int m_cell = 0;
	Vec3 m_position;
	std::vector<int> m_ways; // los lados a los que mira, en el orden en que gira
	int m_way = 0;
	double m_time = 0;	// lo que lleva con ese lado
	double m_alert = 0;
	double m_silence = 0; // lo que falta para que pueda volver a dar la alarma
	bool m_isBroken = false;
};

// ¿Cabe una en esa celda? Hace falta el techo entero y algún pasillo que mirar. Ni en el inicio, ni debajo del agua.
bool fitsCamera(const Blueprint& blueprint, int cell);

// Las reparte por donde más se ve, lejos del inicio y unas de otras. Una misma semilla las pone siempre en los mismos sitios.
void placeCameras(Blueprint& blueprint, int count);

} // namespace meshmaze
