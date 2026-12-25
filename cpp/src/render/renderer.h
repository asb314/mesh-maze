#pragma once

#include "core/blueprint.h"
#include "core/decor.h"
#include "core/light.h"
#include "core/look.h"
#include "core/maze.h"
#include "core/progress.h"
#include "core/window.h"
#include "render/figure.h"
#include "render/gl.h"
#include "render/texture_maker.h"

#include <array>
#include <optional>
#include <vector>

namespace meshmaze {

using Color3 = std::array<float, 3>; // rojo, verde y azul, de 0 a 1

// Matriz de 4 × 4 que lleva un punto del laberinto a la pantalla.
using Matrix = std::array<float, 16>;

struct Camera {
	Vec3 eye = {0, 0, 0};
	Look look;
};

inline constexpr int kMaxRedLights = 6; // hay otras tantas en shaders.h

// Lo que hay que dibujar en un fotograma. La prepara scene_builder.cpp y la pinta Renderer.
struct Scene {
	Camera camera;
	std::optional<WallView> walls; // vacío en el mapa, que no enseña paredes
	Cell mazeSize = {1, 1, 1};
	Cell exitCell = {0, 0, 0};
	double exitLight = 1.5;
	// Luces rojas de los vigilantes y, detrás, de lo que vuela. Alumbran las paredes de alrededor. Las que pasan de
	// kMaxRedLights no se ven.
	struct GuardLight {
		Vec3 position;
		double strength; // con una negativa, la luz es azul: la del plasma
	};
	std::vector<GuardLight> guardLights;
	double flashlight = 0; // fuerza de la linterna del jugador, que alumbra hacia donde mira; 0, apagada
	double flash = 0;	   // la del fogonazo de un disparo, que alumbra todo alrededor
	double nightVision = 0; // la luz que hay, como poco, en todas partes

	double focus = 1;	// distancia a la que las líneas miden justo su grosor
	double fade = 0.12; // cuánto se apagan las líneas y los puntos con la distancia

	void addLine(const Vec3& from, const Vec3& to, const Color3& color, double width);
	void addPoint(const Vec3& position, const Color3& color, double size);
	// Puertas. `openness`, de 0 (cerrada) a 1, es cuánto se han apartado sus dos hojas.
	enum class DoorStyle { Locked = 1, Wood, Metal, Remote }; // los números son los de los sombreadores
	struct Door {
		Panel panel;
		Color3 color;
		double openness = 0;
		DoorStyle style = DoorStyle::Locked;
		double light = 1; // la que hay delante; a las de color no les hace falta
	};
	std::vector<Door> doors;
	// Las puertas secretas, en el orden en que se dieron a setPanels. `openness`, de 0 a 1, es cuánto han subido; una pared
	// agrietada no sube: con 1, queda el boquete.
	struct SecretWall {
		double openness = 0;
		bool isCracked = false;
	};
	std::vector<SecretWall> secrets;
	// Lo que tapa el hueco de cada ventana: el paisaje, si da afuera, y el vidrio.
	struct Pane {
		Panel hole;
		bool isOutside = false;
		Window::Glass glass = Window::Glass::Whole;
		double light = 1; // la que hay delante
	};
	std::vector<Pane> panes;
	Sky sky = Sky::Day;
	std::vector<Figure> figures; // los vigilantes, los personajes, las armas y las chispas
	double time = 0;			 // segundos: mueve lo que flota

	// Las doce aristas de una caja. `half` es la mitad de cada lado.
	void addBox(const Vec3& center, const Vec3& half, const Color3& color, double width);
	// Las de un cubo, girado `angle` radianes sobre sí mismo.
	void addCube(const Vec3& center, double half, double angle, const Color3& color, double width);
	// Un aro alrededor de `center`. `u` y `v` son dos flechas en ángulo recto, tan largas como su radio.
	void addRing(const Vec3& center, const Vec3& u, const Vec3& v, const Color3& color, double width);
	// Una caja maciza.
	void addBlock(const Vec3& center, const Vec3& half, const Color3& color);
	// Una gema de ocho caras que gira.
	void addGem(const Vec3& center, double radius, double angle, const Color3& color);

	// La flecha que señala el camino: maciza, delante de todo y en la parte de arriba de la pantalla. `aim` mide 1.
	void addArrow(const Vec3& aim, const Color3& color);

	// Los datos, ya en el orden que esperan los sombreadores.
	std::vector<float> lines;	// desde(3), hasta(3), rgb(3), grosor
	std::vector<float> points;	// posición(3), rgb(3), tamaño
	std::vector<float> solids;	// posición(3), rgb(3); cada tres vértices, un triángulo
	std::vector<float> front;	// lo mismo, para lo que va delante de todo

private:
	void addTurnedBox(const Vec3& center, const Vec3& half, double angle, const Color3& color, double width);
};

// En qué punto de la pantalla cae un punto del laberinto: x e y, de -1 a 1, y la distancia hacia delante,
// que es negativa si está detrás de la cámara.
Vec3 projectPoint(const Matrix& viewProjection, const Vec3& point);

// Un trozo de la ventana, en píxeles. `bottom` se cuenta desde abajo, como en OpenGL.
struct Viewport {
	int left = 0;
	int bottom = 0;
	int width = 1;
	int height = 1;
};

// Cuánto alumbra la linterna un punto, de 0 a 1. La misma cuenta que en los sombreadores (flashlightAt, en
// shaders.h).
double flashlightAt(const Scene& scene, const Vec3& point);

// Dibuja el mundo en 3D. Los menús y el texto van aparte, en Canvas.
class Renderer {
public:
	Renderer();

	// Al empezar un laberinto: sube sus paredes a la tarjeta gráfica. `looks` lleva el aspecto de cada una, `lights`, la
	// luz que le llega, y `glows`, las lámparas que tiene. Las puertas secretas son paredes como las demás, pero van al
	// final: se dibujan aparte, porque se mueven (ver Scene::secrets). Las que tienen ventana llevan su hueco.
	void setPanels(
		const std::vector<Panel>& panels,
		const std::vector<PanelLook>& looks,
		const std::vector<PanelLight>& lights,
		const std::vector<PanelGlow>& glows
	);
	// Lo mismo con sus objetos: barriles, plantas, cuadros... Hay que repetirlo cuando se rompe alguno.
	void setProps(const Blueprint& plan, const std::vector<Prop>& broken = {});
	// Y con la niebla. `lights` es la luz que hay de verdad en cada celda.
	void setFog(const Blueprint& plan, const std::vector<Light>& lights);
	// Borra la ventana y dibuja en ese trozo. `lineScale` son los píxeles por unidad de grosor.
	void draw(const Scene& scene, const Viewport& view, float lineScale);

	static Matrix viewProjection(const Camera& camera, double aspect);

private:
	void createTextures();
	void createSheets();
	void setDoors(const std::vector<Scene::Door>& doors);
	void setPanes(const std::vector<Scene::Pane>& panes);
	void setLights(const ShaderProgram& program, const Scene& scene, bool hasFog = true) const;
	void drawWalls(const Scene& scene, const Matrix& matrix, int mode);
	void drawProps(const Scene& scene, const Matrix& matrix);
	void drawPanes(const Scene& scene, const Matrix& matrix, bool isGlass);
	void drawFigures(const Scene& scene, const Matrix& matrix, bool isOnFace);
	void drawGuides(const Scene& scene, const Matrix& matrix, int width, int height, float lineScale, bool hasFog);

	ShaderProgram m_wallProgram;
	ShaderProgram m_lineProgram;
	ShaderProgram m_pointProgram;
	ShaderProgram m_solidProgram;
	ShaderProgram m_propProgram;
	ShaderProgram m_figureProgram;
	ShaderProgram m_paneProgram;
	VertexList m_walls;
	VertexList m_doors; // doce vértices por puerta: dos hojas de dos triángulos
	VertexList m_lines;
	VertexList m_points;
	VertexList m_solids;
	VertexList m_props;
	VertexList m_panes; // dos triángulos por ventana
	VertexList m_boards; // las láminas de las figuras: seis vértices cada una
	struct SheetTexture {
		GLuint texture = 0;
		double aspect = 1; // lo ancho que es cada dibujo respecto a lo alto
	};
	std::array<SheetTexture, kSheetCount> m_sheets;
	// Todos los materiales juntos: cada textura es una pila de imágenes, una por material.
	GLuint m_colorMap = 0;
	GLuint m_normalMap = 0;
	// La niebla: una imagen en 3D con un punto por celda. Sin ella, las medidas son 0.
	GLuint m_fogMap = 0;
	Cell m_fogSize = {0, 0, 0};
};

} // namespace meshmaze
