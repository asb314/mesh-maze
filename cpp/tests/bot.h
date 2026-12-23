#pragma once

#include "core/session.h"

#include <algorithm>

namespace meshmaze {

// Un jugador automático para las pruebas: lleva la partida de celda en celda con las mismas
// órdenes que daría una persona (girar, andar, subir y bajar).
class Bot {
public:
	explicit Bot(Session& session) : m_session(session) {}

	// Va hasta la celda por el camino más corto. Devuelve false si se atasca.
	bool goTo(int cell) {
		const std::vector<int> path = findPath(m_session.maze(), m_session.currentCell(), cell);
		for (std::size_t i = 1; i < path.size() && !m_session.isFinished(); ++i) {
			if (!(m_session.level().gravity ? walkTo(path[i - 1], path[i]) : flyTo(path[i]))) {
				return false;
			}
		}
		return true;
	}

private:
	static constexpr double kFrame = 1.0 / 120;

	// Repite `play` hasta que `isDone` se cumpla. Diez segundos sin lograrlo es un atasco.
	template <typename Play, typename Done>
	bool repeat(Play play, Done isDone) {
		for (int frame = 0; frame < 1200; ++frame) {
			if (isDone() || m_session.isFinished()) {
				return true;
			}
			m_session.step(play(), kFrame);
		}
		return false;
	}

	// Mira hacia un punto (solo en horizontal) y devuelve a qué distancia está.
	double face(double x, double z) {
		const double dx = x - m_session.position()[0];
		const double dz = z - m_session.position()[2];
		m_session.turn(std::atan2(dx, -dz) - m_session.look().yaw, -m_session.look().pitch);
		return std::hypot(dx, dz);
	}

	bool flyTo(int cell) {
		const Vec3 target = centerOf(m_session.maze().cellOf(cell));
		return repeat(
			[&] {
				PlayerInput input;
				const double rise = target[1] - m_session.position()[1];
				input.forward = face(target[0], target[2]) > 0.03 ? 1 : 0;
				input.up = rise > 0.03;
				input.down = rise < -0.03;
				return input;
			},
			[&] { return length(target - m_session.position()) < 0.06; }
		);
	}

	double feet() const { return m_session.position()[1] - kWalkBody.below; }

	bool walkToPoint(double x, double z, bool up = false) {
		return repeat(
			[&] {
				PlayerInput input;
				input.forward = std::min(1.0, face(x, z) / 0.03);
				input.up = up;
				return input;
			},
			[&] { return std::hypot(x - m_session.position()[0], z - m_session.position()[2]) < 0.01; }
		);
	}

	bool walkTo(int from, int to) {
		const Cell before = m_session.maze().cellOf(from);
		const Cell cell = m_session.maze().cellOf(to);
		if (cell[1] > before[1]) {
			const bool ok = walkToPoint(cell[0] + kHatchCenter, cell[2] + kHatchCenter, true) &&
							repeat([] { return PlayerInput{0, 0, true, false}; }, [&] { return feet() >= cell[1]; });
			if (!ok) {
				return false;
			}
		} else if (cell[1] < before[1]) {
			// Se pone sobre la trampilla, cae y se agarra a la altura del suelo, por si hay otra debajo.
			const bool ok = repeat(
								[&] {
									PlayerInput input;
									input.forward = std::min(0.7, face(cell[0] + kHatchCenter, cell[2] + kHatchCenter) * 10);
									return input;
								},
								[&] { return feet() < cell[1] + 0.4; }
							) &&
							repeat(
								[&] { return PlayerInput{0, 0, feet() < cell[1], feet() > cell[1] + 0.02}; },
								[&] { return feet() >= cell[1] && feet() <= cell[1] + 0.03; }
							);
			if (!ok) {
				return false;
			}
		}
		// La esquina donde siempre hay suelo. Primero un eje y luego el otro, para rodear la trampilla.
		const double x = cell[0] + 0.2;
		return walkToPoint(x, m_session.position()[2]) && walkToPoint(x, cell[2] + 0.2);
	}

	Session& m_session;
};

} // namespace meshmaze
