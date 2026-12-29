#pragma once

#include "core/player.h"
#include "render/renderer.h"

namespace meshmaze {

// Lo que ve el jugador al morir: su vista baja al suelo, se inclina hacia un lado y se apaga en rojo. En la partida ya está otra vez en el
// principio; por eso se enseña lo último que se dibujó antes, visto desde el suelo.
class DownfallView {
public:
	// `scene` es lo último que vio, y `downfall`, dónde cayó.
	void start(const Scene& scene, const Downfall& downfall, double seconds, bool hasBlood);
	// Devuelve true en el momento en que da en el suelo.
	bool update(double seconds);
	// Para no esperar más. Al principio no hace caso: quien cae suele estar apretando teclas.
	void skip();
	void stop() { m_age = m_length; }

	bool isActive() const { return m_age < m_length; }
	const Scene& scene() const { return m_scene; }
	double flash() const; // el golpe de rojo del principio, de 0 a 1

private:
	Scene m_scene;
	Camera m_from;
	double m_floor = 0;
	bool m_isAdrift = false; // flotando, o bajo el agua: se inclina sin llegar al suelo
	bool m_isBurst = false;
	double m_age = 0;
	double m_length = 0;

	double fallen() const; // de 0, de pie, a 1, en el suelo
	void place();
};

} // namespace meshmaze
