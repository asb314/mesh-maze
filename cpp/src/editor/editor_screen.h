#pragma once

#include "base/canvas.h"
#include "core/blueprint_check.h"
#include "core/hearing.h"
#include "core/progress.h"
#include "core/session.h"
#include "editor/contents.h"
#include "editor/editor.h"
#include "editor/level_camera.h"
#include "render/renderer.h"
#include "view/plan_view.h"

#include <SDL3/SDL.h>

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace meshmaze {

// La pantalla del editor de niveles: a la izquierda las herramientas, en medio el plano de una planta y a
// la derecha el nivel entero en 3D y sus ajustes. Aquí están los botones, el ratón y el teclado; lo que
// hace cada herramienta está en editor/editor.h. Todas las posiciones van en unidades de Canvas.
class EditorScreen {
public:
	// Lo que pide a EditorApp, que es quien puede hacerlo.
	enum class Request { None, New, Open, Save, SaveAs, Test, Fly }; // Fly: probarlo con el vuelo guiado

	// `path` es el fichero del nivel, o vacío si es nuevo. `copiedBlock`, lo que se copió la última vez.
	EditorScreen(const Blueprint& blueprint, const std::string& path, const std::optional<Blueprint>& copiedBlock);

	void handleKey(SDL_Scancode key, bool isCtrl, bool isShift);
	void handleText(const std::string& text);
	void pressMouse(float x, float y, bool isRight);
	// Con el botón de en medio, desde cualquier sitio: gira el 3D o lo lleva a un lado. Si se suelta sin moverlo, lo centra ahí.
	void grabView(float x, float y, bool isMoving);
	void moveMouse(float x, float y);
	void releaseMouse();
	// Termina el trazo y da por bueno el texto a medias. Antes de guardar, de probar o de dejar el nivel.
	void finishInput();
	void turnWheel(double steps);

	// Dentro del nivel, volando a través de las paredes: las herramientas actúan sobre lo que se tiene delante. EditorApp le pasa los
	// giros y las teclas de moverse.
	bool isInside() const { return m_isInside; }
	void turnInside(double yaw, double pitch);
	void moveInside(const PlayerInput& input, double seconds);
	int revision() const { return m_editor.revision(); }
	const Session& preview() const { return *m_preview; } // el nivel tal como está, sin empezar a jugarlo

	// Lo mismo con el teclado: cuánto se gira y hacia dónde se va, de -1 a 1.
	void handleView(const Look& turn, double right, double forward, double seconds);
	// Cómo gusta ver el 3D. El programa se acuerda de una vez para otra.
	struct ViewHabits {
		bool hasModel = true;		 // una maqueta, con sus paredes y sus cosas; o solo líneas
		bool zoomsOnClick = false; // con un clic se acerca, en vez de editar
	};
	ViewHabits viewHabits() const { return {m_camera.isModel(), m_zoomsOnClick}; }
	void setViewHabits(const ViewHabits& habits);
	// El laberinto cuyas paredes hay que levantar para dibujar lo que se ve ahora, o nullptr si no hacen falta.
	const Session* shownWalls() const;

	// Lo que se oye: dentro, lo que haya donde se está; en el plano, solo con la herramienta de los sonidos.
	Tune tune() const;
	std::array<Hearing, kNoiseCount> noises() const;

	// Lo que ha pedido el último clic o la última tecla. Al leerlo se borra.
	Request takeRequest() { return std::exchange(m_request, Request::None); }
	bool isTyping() const { return m_field != Field::None; }
	bool hasChanges() const { return m_editor.hasChanges(); }
	bool isDrawing() const { return m_editor.isDrawing(); }
	void markUnsaved() { m_editor.markUnsaved(); } // lo que se acaba de abrir no es lo que hay en su fichero
	const Blueprint& blueprint() const { return m_editor.blueprint(); }
	const std::string& path() const { return m_path; }
	const std::optional<Blueprint>& copiedBlock() const { return m_editor.copiedBlock(); }
	// El nivel para probarlo; con F6, empezando en la celda que señalaba el ratón.
	Blueprint testBlueprint() const;
	// Avisa de cómo ha ido el guardado: dónde ha quedado, o vacío si no se ha podido, y lo que se dice si ha ido bien.
	void finishSave(const std::string& path, const std::string& message);

	void notify(const std::string& text, const Rgba& color); // un aviso, unos segundos

	// Primero se colocan las piezas, con todo ya al día; luego se dibuja el 3D en viewRect() y, encima, lo demás.
	void place(float width);
	const Rect& viewRect() const { return m_view; }
	Scene buildScene(double time, const Settings& settings) const;
	void draw(Canvas& canvas, double time);

	std::string describe() const;

private:
	enum class Field { None, Name, Tip, Sign, Message };

	struct Button {
		Rect rect;
		std::string label;
		std::function<void()> press;
		bool isOn = false;
		bool isEnabled = true;
		bool isCheck = false; // una casilla: se marca o se quita
		Rgba color = {0, 0, 0, 0}; // una muestra a la izquierda; transparente, sin ella
		bool keepsText = false; // se puede pulsar mientras se escribe un cartel, sin darlo por terminado
		std::function<void(Canvas&, const Rect&)> icon = {}; // en vez del nombre, un dibujo; el nombre sale en m_iconName
		std::string help = {}; // sale abajo al señalarlo
		std::vector<std::string> lines = {}; // en vez del nombre, un texto de varias líneas
	};

	void addButton(const Rect& rect, const std::string& label, std::function<void()> press, bool isOn = false, bool isEnabled = true);
	void placeTools();
	void placeToolOptions(float x, float y, float width);
	void placeOptionList(float x, float y, float width);
	void placeItemOptions(float x, float y, float width);
	void placePropOptions(float x, float y, float width);
	void placeBlockOptions(float x, float y, float width);
	void placeGuardOptions(float x, float y, float width);
	void placeGuardTraits(const GuardPlan& guard, float x, float y, float width);
	static const char* namePresence(const GuardPlan& guard);
	std::string nameWits(const GuardPlan& guard) const;
	std::string nameEyes(const GuardPlan& guard) const;
	std::string nameToughness(const GuardPlan& guard) const;
	std::string namePace(const GuardPlan& guard) const;
	void placeSoundOptions(float x, float y, float width);
	void placeTriggerOptions(float x, float y, float width);
	void placeSettings(float x, float y, float width);
	void placeViewButtons();
	void placeList(float x, float y, float width);
	void selectTool(int tool);
	void selectFloor(int floor);
	void copySelection(bool isCut);
	void startPasting();
	void toggleInside();
	int cellInside() const;
	Spot spotInside(bool isErasing) const;
	Scene buildInside(double time, const Settings& settings) const;
	Scene buildModel(double time) const;
	Scene buildLines(double time) const;
	void markEdits(Scene& scene) const;
	void markHover(Scene& scene) const;
	void markSpotOnCut(Scene& scene, const Spot& spot, const Color3& color) const;
	void markTrail(Scene& scene, const std::vector<int>& cells, const Color3& color) const;
	void markUnfinished(Scene& scene) const;
	void markSounds(Scene& scene) const;
	void markSigns(Scene& scene) const;
	void markTriggers(Scene& scene) const;
	const SoundPlan* findSound(int cell) const; // el de esa celda, o nullptr
	void showCell(int cell);
	void showNextProblem();
	void find(int cell);
	void requestTest(bool isFromHere);
	void requestFlight();
	void startTyping(Field field);
	void openSign(const Spot& spot);
	void clickTrigger(const Spot& spot);
	bool click(const Spot& spot);
	void finishTyping(bool isKept);
	int viewedCell() const;
	void approachMouse(bool isStep);
	double viewX(float x) const { return 2 * (x - m_view.x) / m_view.w - 1; } // ese punto de la pantalla, en el 3D: de -1 a 1
	double viewY(float y) const { return 1 - 2 * (y - m_view.y) / m_view.h; }
	bool isRock(int cell) const;
	Spot spotOnModel(float x, float y) const;
	Spot spotOnSection(float x, float y) const;
	Spot spotAt(float x, float y) const;
	int pickCell(float x, float y) const;
	void refresh();
	void fillMarks(PlanView::Marks& marks, const Blueprint& plan) const;
	bool isWriting() const { return m_field == Field::Sign || m_field == Field::Message; } // algo que se leerá en la partida
	bool isPlacingBlock() const { return m_editor.isPasting() && m_marks.hover.cell >= 0; }
	std::string helpText() const;
	std::string describeTriggers(int cell) const;
	std::vector<int> listReached() const;
	void drawButtons(Canvas& canvas) const;
	void drawSlice(Canvas& canvas) const;
	void drawStatus(Canvas& canvas, double time);
	void drawOpenSign(Canvas& canvas, double time) const;
	void drawField(Canvas& canvas, const Rect& rect, Field field, const std::string& value, const char* hint, double time);

	Editor m_editor;
	std::string m_path;
	Request m_request = Request::None;

	// Lo que se calcula a partir del plano. Se rehace cuando cambia.
	int m_revision = -1;
	std::unique_ptr<Session> m_preview;
	std::unique_ptr<Session> m_model; // el mismo nivel, sin los techos que taparían la maqueta; vacío si no se enseña
	std::vector<Problem> m_problems;
	std::vector<int> m_wayOut; // vacío si no se puede terminar
	std::vector<Content> m_contents;
	PlanView::Marks m_marks;
	std::size_t m_problem = 0; // el que se enseña abajo
	int m_found = -1;		   // la celda que se ha buscado, marcada hasta que se haga otra cosa

	int m_floor = 0;
	bool m_isViewLarge = false; // el 3D en medio y el plano a la derecha
	LevelCamera m_camera; // desde dónde se mira el 3D
	bool m_zoomsOnClick = false;
	bool m_isWayShown = false;	// se enseña el camino a la salida
	bool m_isListOpen = false;	// a la derecha, los fallos y lo que hay, en vez de los ajustes
	int m_listFirst = 0;		// por qué fila se ha bajado
	enum class Grab { None, Turn, Slide };
	Grab m_grab = Grab::None; // qué se hace con el 3D al mover el ratón
	std::optional<std::array<float, 2>> m_viewClick; // dónde se ha pulsado para centrar el 3D, mientras no se mueva el ratón de ahí
	bool m_isHelpOpen = false; // la hoja de ayuda, encima de todo (help_sheet.h)
	bool m_isInside = false;
	Vec3 m_eye = {0, 0, 0};	  // dentro, desde dónde se mira
	Look m_insideLook = {};
	bool m_hasLight = false; // y si se lleva la linterna encendida
	int m_testCell = -1;	  // desde dónde se prueba; -1, desde el inicio
	double m_noiseUntil = 0;	  // hasta cuándo se oye el sonido que se acaba de elegir
	bool m_isTuneHeard = false; // la música que se oye es la que se ha elegido para una zona, y no la del nivel

	float m_mouseX = -1;
	float m_mouseY = -1;
	Field m_field = Field::None;
	std::string m_text; // lo que se está escribiendo
	SignPlan m_sign;	// y, con Field::Sign, en qué cartel
	TriggerPlan m_message; // o, con Field::Message, en qué mensaje
	std::string m_notice;
	Rgba m_noticeColor = {1, 1, 1};
	double m_noticeUntil = 0;
	double m_time = 0;

	float m_width = 960;
	PlanView m_plan;
	Rect m_view;
	Rect m_nameRect;
	Rect m_tipRect;
	Rect m_problemRect;
	Rect m_listRect = {};
	Rect m_listBar = {}; // y su barra, si no cabe entera
	std::vector<Button> m_buttons;
	struct Label {
		Rect rect;
		std::string text;
	};
	std::vector<Label> m_labels;
	Rect m_iconName = {}; // debajo de los dibujos: el nombre del que tiene el ratón encima o, si no, del elegido
};

} // namespace meshmaze
