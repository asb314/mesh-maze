#pragma once

#include "core/maze.h"
#include "render/camera.h"

#include <optional>

namespace meshmaze {

// Cómo se mira el nivel en el 3D del editor: en perspectiva, desde donde se quiera; o plano, como en los dibujos de un arquitecto, donde lo de
// lejos no se ve más pequeño: la planta desde arriba y dos secciones, de frente y de lado, que enseñan todas las plantas a la vez.
enum class LevelView { Free, Top, Front, Side };

// Desde dónde se mira el nivel en el 3D del editor, y por dónde se corta para ver lo que hay dentro.
class LevelCamera {
public:
	// Las medidas del nivel, la planta que se edita y cuánto más ancho que alto es el sitio que tiene en la pantalla.
	void place(const Cell& size, int floor, double aspect);

	// Una maqueta se corta; las líneas se ven enteras.
	bool isModel() const { return m_isModel; }
	void setModel(bool isModel);

	LevelView view() const { return m_view; }
	void setView(LevelView view);
	void reset(); // en perspectiva, y entero

	void turn(double yaw, double pitch);
	// Hacia la derecha y hacia delante o, en una sección, hacia arriba. Con 1, todo lo que se ve de arriba abajo.
	void slide(double right, double up);
	void zoom(double factor); // con menos de 1 se acerca
	bool isNear() const { return m_isCentered || m_zoom < 0.8; } // no se ve entero, o se ha centrado en una celda
	void center(const Cell& cell);
	void approach(const Cell& cell); // lo centra y, si se miraba desde lejos, se acerca
	Cell pivot() const; // la celda del centro

	// Por dónde se corta: por debajo del techo de la planta o, en una sección, por esa fila o esa columna.
	std::optional<Cut> cut() const;
	bool isSection() const { return m_isModel && (m_view == LevelView::Front || m_view == LevelView::Side); }
	int slice() const { return pivot()[cutAxis()]; }
	void moveSlice(int step);

	Camera camera() const;
	double distance() const; // desde dónde se vería lo mismo sin aumento

	// Dónde llega a ese plano lo que se ve en ese punto, de -1 a 1 en los dos sentidos. Vacío si no llega.
	std::optional<Vec3> pointAt(double x, double y, int axis, double place) const;

private:
	int cutAxis() const { return m_view == LevelView::Front ? 2 : m_view == LevelView::Side ? 0 : 1; }
	Vec3 target() const;

	Cell m_size = {1, 1, 1};
	int m_floor = 0;
	double m_aspect = 1;
	bool m_isModel = true;
	LevelView m_view = LevelView::Free;
	bool m_isFlat = false; // al girar una sección se pasa a verla en perspectiva
	Look m_look;
	double m_zoom = 1;			// la distancia, comparada con la de verlo entero
	Vec3 m_offset = {0, 0, 0}; // lo que se ha movido desde el centro del nivel
	bool m_isCentered = false; // en una celda que se ha elegido
};

} // namespace meshmaze
