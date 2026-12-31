#pragma once

#include "base/gl.h"
#include "core/blueprint.h"
#include "core/decor.h"
#include "core/light.h"
#include "core/maze.h"
#include "core/progress.h"
#include "core/window.h"
#include "render/bloom.h"
#include "render/camera.h"
#include "render/figure.h"
#include "render/image_loader.h"
#include "render/reflection.h"
#include "render/texture_maker.h"

#include <array>
#include <optional>
#include <vector>

namespace meshmaze {

using Color3 = std::array<float, 3>; // rojo, verde y azul, de 0 a 1

inline constexpr int kMaxRedLights = 9; // hay otras tantas en shaders.h
inline constexpr int kMaxLooseLamps = 8; // y aquí también
inline constexpr int kMaxBeams = 4;

// Lo que hay que dibujar en un fotograma. La prepara scene_builder.cpp y la pinta Renderer.
struct Scene {
	Camera camera;
	std::optional<WallView> walls; // vacío en el mapa, que no enseña paredes
	Cell mazeSize = {1, 1, 1};
	Cell exitCell = {0, 0, 0};
	double exitLight = 1.5;
	Cell secretCell = {-9, -9, -9}; // la salida secreta, cuando ya se ha visto; si no, fuera del laberinto
	// Luces rojas de los vigilantes y, detrás, de lo que vuela. Alumbran las paredes de alrededor. Las que pasan de
	// kMaxRedLights no se ven.
	struct GuardLight {
		Vec3 position;
		double strength; // con una negativa, la luz es azul: la del plasma
	};
	std::vector<GuardLight> guardLights;
	double flashlight = 0; // fuerza de la linterna del jugador, que alumbra hacia donde mira; 0, apagada
	// Las linternas de los vigilantes y de las demás personas, primero las de más cerca; las que pasan de kMaxBeams no alumbran. No atraviesan las paredes: solo dan luz
	// dentro de la caja que va de `low` a `high`, que son las celdas que tienen delante.
	struct Beam {
		Vec3 from;
		Vec3 aim; // mide 1
		double strength = 1;
		Vec3 low;
		Vec3 high;
	};
	std::vector<Beam> beams;
	double flash = 0;	   // la del fogonazo de un disparo, que alumbra todo alrededor
	double nightVision = 0; // la luz que hay, como poco, en todas partes
	double goggles = 0;		// de 0 a 1: se ve por unas gafas de visión nocturna, en verde
	double scope = 0;		// de 0 a 1: se mira por la mira del rifle, y lo lejano se apaga menos; con 1.25, nada
	double dizziness = 0;	// de 0 a 1: la vista se balancea y se ve doble
	double wound = 0;		// de 0 a 1: sangre en los bordes de la vista
	double blackout = 0;	// y al caer, cuánto se ha apagado, en rojo
	double power = 1;		// con qué fuerza alumbran las lámparas que fallan (powerAt, en light.h)

	// Las lámparas flojas de cerca, que parpadean cada una a su aire. Las que pasan de kMaxLooseLamps alumbran sin parpadear.
	struct LooseLamp {
		int cell = 0;
		Vec3 center;	 // el de su celda
		double power = 1; // con qué fuerza alumbra, de 0 a 1 (loosePowerAt, en light.h)
		int ways = 0;	 // por qué lados sale su luz: un bit por Direction
	};
	std::vector<LooseLamp> looseLamps;

	double focus = 1;	// distancia a la que las líneas miden justo su grosor
	double fade = 0.12; // cuánto se apagan las líneas y los puntos con la distancia

	void addLine(const Vec3& from, const Vec3& to, const Color3& color, double width);
	void addPoint(const Vec3& position, const Color3& color, double size);
	// Puertas. `openness`, de 0 (cerrada) a 1, es cuánto se han apartado sus dos hojas.
	enum class DoorStyle { Locked = 1, Wood, Metal, Remote, Timed, Target }; // los números son los de los sombreadores
	struct Door {
		Panel panel;
		Color3 color;
		double openness = 0;
		DoorStyle style = DoorStyle::Locked;
		double light = 1; // la que hay delante; a las de color no les hace falta
		int shape = 0; // y estas, además del color, tienen una forma: 0, un círculo; 1, un triángulo; 2, un cuadrado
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
	Land land = Land::Meadow;
	bool hasOutdoors = false; // con zonas al aire libre (core/outdoors.h) hay que dibujar el cielo
	double ground = -3;		  // a qué altura está el suelo del paisaje
	std::vector<Figure> figures; // los vigilantes, los personajes, las armas y las chispas
	std::vector<Mirror> mirrors; // los espejos y los charcos
	bool hasReflections = true;	 // con false, un espejo es solo una chapa que brilla
	// Lo que solo se ve en ellos: el propio jugador, y los espectros con su luz.
	std::vector<Figure> reflectedFigures;
	std::vector<GuardLight> reflectedLights;
	// Al dibujar un reflejo, el plano de su espejo: lo que se separa de él un punto es `x·a + y·b + z·c + d`. Si no, ceros.
	std::array<float, 4> mirrorPlane = {0, 0, 0, 0};
	std::optional<Cut> cut;		 // en una maqueta, por dónde se corta el laberinto
	double time = 0;			 // segundos: mueve lo que flota

	// Las doce aristas de una caja. `half` es la mitad de cada lado.
	void addBox(const Vec3& center, const Vec3& half, const Color3& color, double width);
	// Las de un cubo, girado `angle` radianes sobre sí mismo.
	void addCube(const Vec3& center, double half, double angle, const Color3& color, double width);
	// Un aro alrededor de `center`. `u` y `v` son dos flechas en ángulo recto, tan largas como su radio.
	void addRing(const Vec3& center, const Vec3& u, const Vec3& v, const Color3& color, double width);
	// Una caja maciza.
	void addBlock(const Vec3& center, const Vec3& half, const Color3& color);
	// Y girada como se quiera: `axes` va del centro a tres de sus caras.
	void addTurnedBlock(const Vec3& center, const std::array<Vec3, 3>& axes, const Color3& color);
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

// Cuánto alumbran las linternas un punto, de 0 a 1. La misma cuenta que en los sombreadores (flashlightAt, en
// shaders.h).
double flashlightAt(const Scene& scene, const Vec3& point);

// Cómo se dibuja: lo que se elige en Opciones, Gráficos.
struct DrawQuality {
	double scale = 1; // a cuántos píxeles, por cada uno de los que ocupa: con 0.5, la mitad a lo ancho y a lo alto
	int samples = 4;  // por píxel, para suavizar los bordes
	double gamma = 1; // con más de 1, lo oscuro se aclara
	bool hasFullFog = true; // la niebla, con jirones; si no, lisa
	bool hasGlow = true;	// el resplandor (bloom.h)
	bool canSway = true;	// con el mareo, la vista se balancea; si no, solo se ve doble
	bool hasGrid = false;	// en las paredes, el borde de cada celda; si no, solo el de las esquinas. En la malla sale siempre
	std::vector<Color3> wallColors; // uno por Material, para pintar cada pared de un solo color; vacío, con su textura
};

// Dibuja el mundo en 3D. Los menús y el texto van aparte, en Canvas.
class Renderer {
public:
	explicit Renderer(ImageLoader images);

	// Al empezar un laberinto: sube sus paredes a la tarjeta gráfica. `looks` lleva el aspecto de cada una, `lights`, la
	// luz que le llega, y `glows`, las lámparas que tiene. Las puertas secretas son paredes como las demás, pero van al
	// final: se dibujan aparte, porque se mueven (ver Scene::secrets). Las que tienen ventana llevan su hueco.
	void setPanels(
		const Maze& layout,
		const std::vector<Panel>& panels,
		const std::vector<PanelLook>& looks,
		const std::vector<PanelLight>& lights,
		const std::vector<PanelGlow>& glows,
		Land land // de él depende cómo son la hierba y los setos
	);
	// Lo mismo con sus objetos: barriles, plantas, cuadros... Hay que repetirlo cuando se rompe alguno.
	void setProps(const Blueprint& plan, const std::vector<Prop>& broken = {});
	// Y con la niebla. `lights` es la luz que hay de verdad en cada celda, y `smoke`, el humo de las bombas (Session::smoke).
	void setFog(const Blueprint& plan, const std::vector<Light>& lights, const std::vector<double>& smoke = {}); // y el agua
	void setQuality(const DrawQuality& quality) { m_quality = quality; }
	// Borra la ventana y dibuja en ese trozo. `lineScale` son los píxeles por unidad de grosor.
	void draw(const Scene& scene, const Viewport& view, float lineScale);

private:
	void createTextures(ImageLoader& images);
	void createSheets(ImageLoader& images);
	void setDoors(const std::vector<Scene::Door>& doors);
	void setPanes(const Scene& scene);
	void setMirrors(const std::vector<Mirror>& mirrors);
	void setLights(const ShaderProgram& program, const Scene& scene, bool hasFog = true) const;
	void drawWalls(const Scene& scene, const Matrix& matrix, int mode, bool isDepthOnly = false);
	void drawProps(const Scene& scene, const Matrix& matrix);
	void drawPanes(const Scene& scene, const Matrix& matrix, bool isGlass);
	void drawFigures(const Scene& scene, const Matrix& matrix, bool isOnFace);
	void drawGuides(const Scene& scene, const Matrix& matrix, const Viewport& view, float lineScale, bool hasFog);
	void drawMirrors(const Scene& scene, const Matrix& matrix, const std::vector<Reflection>& reflections);
	void drawReflection(const Scene& scene, const Reflection& reflection, const Viewport& view, float lineScale);
	void drawWorld(const Scene& scene, const Matrix& matrix, const Viewport& view, float lineScale, const std::vector<Reflection>& reflections);

	ShaderProgram m_wallProgram;
	ShaderProgram m_lineProgram;
	ShaderProgram m_pointProgram;
	ShaderProgram m_solidProgram;
	ShaderProgram m_propProgram;
	ShaderProgram m_figureProgram;
	ShaderProgram m_paneProgram;
	ShaderProgram m_mirrorProgram;
	ShaderProgram m_screenProgram;
	VertexList m_walls;
	VertexList m_doors; // doce vértices por puerta: dos hojas de dos triángulos
	VertexList m_lines;
	VertexList m_points;
	VertexList m_solids;
	VertexList m_props;
	VertexList m_vaults; // igual que los objetos
	VertexList m_panes; // dos triángulos por ventana
	VertexList m_mirrors; // y por espejo o charco
	VertexList m_boards; // las láminas de las figuras: seis vértices cada una
	struct SheetTexture {
		GLuint texture = 0;
		GLuint relief = 0; // su volumen (render/relief.h); 0, si es plana
		double aspect = 1; // lo ancho que es cada dibujo respecto a lo alto
	};
	std::array<SheetTexture, kSheetCount> m_sheets;
	// Todos los materiales juntos: cada textura es una pila de imágenes, una por material.
	GLuint m_colorMap = 0;
	GLuint m_normalMap = 0;
	// La niebla: una imagen en 3D con un punto por celda. Sin ella, las medidas son 0.
	GLuint m_fogMap = 0;
	Cell m_fogSize = {0, 0, 0};
	bool m_hasDeepWater = false;
	OffscreenCanvas m_reflections{kMostReflections}; // donde se dibujan los reflejos, cada uno en su imagen
	OffscreenCanvas m_picture{1};					 // y la vista entera, antes de llevarla a la ventana
	Bloom m_bloom;
	GLuint m_empty = 0;								 // para dibujar algo que no necesita vértices
	DrawQuality m_quality;
};

} // namespace meshmaze
