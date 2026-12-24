#pragma once

#include "core/editor.h"
#include "render/canvas.h"

#include <vector>

namespace meshmaze {

// Una planta del nivel, dibujada desde arriba, con el norte arriba. Sabe qué celda hay en cada punto.
class PlanView {
public:
	// Lo que se dibuja además del plano.
	struct Marks {
		Spot hover;					  // lo que señala el ratón
		Rgba hoverColor = {1, 1, 1};  // de qué color se marca
		std::vector<Light> lights;	  // la luz de cada celda, contando las lámparas
		std::vector<bool> reachable;  // celdas a las que se llega; las demás salen apagadas
		int guard = -1;				  // vigilante del que se enseña la ronda
		std::vector<int> route;		  // celdas por las que pasa, en orden
		std::vector<bool> zone;		  // o entre las que pasea al azar
		std::vector<int> wayOut;	  // el camino a la salida; vacío si no se enseña
		std::vector<Prop> props;	  // los objetos, puestos a mano o no
		bool arePropsBright = false;  // si no, medio apagados
		bool areLampsBright = false;
		std::vector<CharacterPlan> characters; // los personajes, igual que los objetos
		bool areCharactersBright = false;
	};

	// Encaja el plano en ese rectángulo, con las celdas cuadradas.
	void place(const Rect& area, const Maze& maze);
	const Rect& area() const { return m_area; }

	// Qué hay en ese punto de esa planta. Con `withHatches`, las flechas de subir y bajar también cuentan
	// como lados de la celda.
	Spot spotAt(float x, float y, const Maze& maze, int floor, bool withHatches) const;

	void draw(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const;

private:
	Rect rectOf(const Cell& cell) const;
	Rect sideOf(const Cell& cell, int direction, float length, float thickness) const;
	void drawWalls(Canvas& canvas, const Maze& maze, int floor) const;
	void drawTrail(Canvas& canvas, const Maze& maze, int floor, const std::vector<int>& cells, Rgba color) const;
	void drawPatrol(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const;
	void drawProps(Canvas& canvas, const Maze& maze, int floor, const Marks& marks) const;
	void drawCharacters(Canvas& canvas, const Maze& maze, int floor, const Marks& marks) const;
	void drawDoor(Canvas& canvas, const Maze& maze, int floor, int cell, int direction, const Rgba& color) const;
	void drawThings(Canvas& canvas, const Blueprint& plan, int floor) const;
	void drawHover(Canvas& canvas, const Maze& maze, int floor, const Marks& marks) const;

	Rect m_area;
	float m_left = 0; // esquina de la primera celda
	float m_top = 0;
	float m_side = 1; // lo que mide una celda
};

} // namespace meshmaze
