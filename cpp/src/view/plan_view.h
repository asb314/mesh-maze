#pragma once

#include "base/canvas.h"
#include "core/blueprint.h"
#include "core/session.h"
#include "core/soundscape.h"
#include "core/spot.h"

#include <optional>
#include <vector>

namespace meshmaze {

// La señal de un techo con forma, para el plano y para su botón: dos vigas, que cruzan la dirección `run`, un arco, o dos, que son una bóveda.
void drawCeilingMark(Canvas& canvas, const Rect& cell, CeilingShape shape, int run, const Rgba& color);

// Una planta del nivel, dibujada desde arriba, con el norte arriba. Sabe qué celda hay en cada punto. La usan el editor y
// el mapa de la partida (FloorMap).
class PlanView {
public:
	// Alguien que está en un sitio y mira hacia un lado.
	struct Arrow {
		Vec3 position;
		double yaw = 0; // como Look::yaw
		Rgba color;
	};

	// Lo que se dibuja además del plano.
	struct Marks {
		Spot hover;					  // lo que señala el ratón
		Rgba hoverColor = {1, 1, 1};  // de qué color se marca
		std::optional<BlockArea> selection; // el trozo elegido, o el sitio en el que se va a pegar
		std::vector<Light> lights;	  // la luz de cada celda, contando las lámparas
		std::vector<bool> reachable;  // celdas a las que se llega; las demás salen apagadas
		int guard = -1;				  // vigilante del que se enseña la ronda
		std::vector<int> route;		  // celdas por las que pasa, en orden
		std::vector<bool> zone;		  // o entre las que pasea al azar
		std::vector<int> wayOut;	  // el camino a la salida; vacío si no se enseña
		Rgba wayColor = {0.2f, 0.9f, 0.53f};
		std::vector<Prop> props;	  // los objetos, puestos a mano o no
		bool arePropsBright = false;  // si no, medio apagados
		bool areLampsBright = false;
		std::vector<CharacterPlan> characters; // los personajes, igual que los objetos
		bool areCharactersBright = false;
		bool areSignsBright = false;
		bool areCornersShown = false;			   // las esquinas movidas, con un punto
		std::optional<std::array<int, 2>> corner; // la que se señala
		std::optional<WallLine> guide;			   // la línea que las va a poner en fila
		bool areTriggersBright = false; // solo entonces se ven los hilos
		int triggerCell = -1;			// el que se está poniendo: dónde salta, y de qué color es
		Rgba triggerColor = {1, 1, 1};
		std::vector<int> reached;		// a qué celdas llega el agua o la luz que cambian: el número del Effect, o -1; vacío si no se enseña
		std::optional<SoundOption> sounds; // con la herramienta de los sonidos, lo que pone: solo entonces se ven del todo
		std::vector<bool> heard;		   // hasta dónde se oye el que se señala
		// Solo en el mapa de una partida:
		const Session* session = nullptr; // de aquí sale lo que ha descubierto y por dónde ha pasado; en el editor, vacío
		bool isRestShown = false;		  // lo que no ha descubierto, en gris; si no, no sale
		std::vector<Arrow> arrows;
	};

	// Encaja el plano en ese rectángulo, con las celdas cuadradas.
	void place(const Rect& area, const Maze& maze);
	const Rect& area() const { return m_area; }

	// Qué hay en ese punto de esa planta. Con `withHatches`, las flechas de subir y bajar también cuentan
	// como lados de la celda.
	Spot spotAt(float x, float y, const Maze& maze, int floor, bool withHatches) const;

	// Lo mismo, con el punto exacto. Vale también un poco más allá del borde.
	Spot pointAt(float x, float y, const Maze& maze, int floor) const;

	std::array<float, 2> placeOf(const Vec3& point) const; // dónde cae en la pantalla un punto, que va en celdas

	void draw(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const;

private:
	void fillCell(Canvas& canvas, const Maze& maze, const Cell& cell, const Rgba& color) const; // entera, sea recta o torcida
	void fillWall(Canvas& canvas, const Maze& maze, const Cell& cell, int direction, float length, float thickness, const Rgba& color) const;
	void bendCell(Canvas& canvas, const Maze& maze, const Cell& cell) const; // lo que se dibuje después se tuerce como ella
	void drawCorners(Canvas& canvas, const Maze& maze, const Marks& marks) const;
	Rect rectOf(const Cell& cell) const;
	Rect sideOf(const Cell& cell, int direction, float length, float thickness) const;
	void drawWalls(Canvas& canvas, const Maze& maze, int floor, const Marks& marks) const;
	void drawRoute(Canvas& canvas, const Maze& maze, int floor, const Session& session) const;
	void drawArrow(Canvas& canvas, const Arrow& arrow) const;
	void drawChalk(Canvas& canvas, const Session& session, int floor) const;
	void drawTrail(Canvas& canvas, const Maze& maze, int floor, const std::vector<int>& cells, Rgba color) const;
	void drawPatrol(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const;
	void drawProps(Canvas& canvas, const Maze& maze, int floor, const Marks& marks) const;
	void drawSigns(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const;
	void drawTriggers(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const;
	void drawThread(Canvas& canvas, const Cell& from, const Cell& to, int side, const Rgba& color) const;
	void drawSounds(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const;
	void drawCharacters(Canvas& canvas, const Maze& maze, int floor, const Marks& marks) const;
	void drawDoor(Canvas& canvas, const Maze& maze, int floor, int cell, int direction, const Rgba& color, int lock = -1) const; // `lock`, si es una de color: también se ve su forma
	void drawWindows(Canvas& canvas, const Blueprint& plan, int floor) const;
	void drawCrusher(Canvas& canvas, const Rect& cell) const;
	void drawLow(Canvas& canvas, const Rect& cell) const;
	void drawHall(Canvas& canvas, const Rect& cell, bool isHollow) const;
	void drawRaise(Canvas& canvas, const Rect& cell, int raise) const;
	void drawDrop(Canvas& canvas, const Rect& cell, int drop) const;
	void drawStair(Canvas& canvas, const Rect& cell, int direction, bool isRamp, const Rgba& color) const;
	void drawCurrent(Canvas& canvas, const Rect& cell, int direction) const;
	void drawTraps(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const;
	void drawRafts(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const;
	void drawThings(Canvas& canvas, const Blueprint& plan, int floor, const Marks& marks) const;
	void drawSelection(Canvas& canvas, const Maze& maze, int floor, const BlockArea& area) const;
	void drawHover(Canvas& canvas, const Maze& maze, int floor, const Marks& marks) const;

	Rect m_area;
	float m_left = 0; // esquina de la primera celda
	float m_top = 0;
	float m_side = 1; // lo que mide una celda
};

} // namespace meshmaze
