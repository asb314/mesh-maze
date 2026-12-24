#pragma once

#include "app/editor_screen.h"
#include "app/gamepad.h"
#include "app/level_library.h"
#include "app/menu.h"
#include "audio/sound_player.h"
#include "core/cheats.h"
#include "core/progress.h"
#include "core/session.h"
#include "render/canvas.h"
#include "render/renderer.h"

#include <SDL3/SDL.h>

#include <memory>
#include <set>
#include <string>

namespace meshmaze {

// En qué parte del juego se está. Solo hay una pantalla activa a la vez.
enum class Screen {
	Title,
	Levels,
	FreeMaze, // elegir cómo será un laberinto al azar
	Options,
	Help,
	Playing,
	Map,
	Paused,
	Won,
	Review, // el laberinto entero, después de ganar
	OwnLevels, // la lista de «Mis niveles»
	OwnLevel,  // uno de ellos: jugarlo, cambiarlo, copiarlo o borrarlo
	Editor,
	EditorExit, // salir del editor con cambios sin guardar
	Cheats,
};

// De dónde ha salido el laberinto que se está jugando.
enum class Origin {
	Campaign,
	Random,
	Own,
	Test, // probar el nivel del editor
};

// Junta todas las piezas: recibe el teclado, el ratón y el mando, avanza la partida y manda dibujar.
// Está en dos ficheros: app.cpp (partida, entrada y dibujo) y screens.cpp (los menús). El editor de niveles
// va aparte, en EditorScreen.
class App {
public:
	// `savePath` es el fichero del progreso; los niveles propios van en una carpeta a su lado. Vacío, no se
	// guarda nada.
	App(SDL_Window* window, const std::string& savePath);

	// El bucle principal (main.cpp) llama a estas tres en cada fotograma, en este orden.
	void handleEvent(const SDL_Event& event);
	void update(double seconds);
	void draw();

	bool isRunning() const { return m_isRunning; }
	// Estado en una línea, para las pruebas con guion.
	std::string describe() const;

private:
	// app.cpp
	void handleKey(SDL_Scancode key, bool isRepeat);
	void typeCode(SDL_Keycode key);
	void toggleFlashlight();
	void changeView(int step);
	void handleMouseMove(const SDL_MouseMotionEvent& motion);
	SDL_FPoint toCanvas(float x, float y) const;
	void handleButton(SDL_GamepadButton button, bool isDown);
	void readSticks(double seconds);
	void look(double yaw, double pitch);
	void zoomMap(double steps);
	PlayerInput readInput() const;
	bool handleEditorEvent(const SDL_Event& event);
	void answerEditor();
	void playEvents();
	void updateAmbience();
	void startLevel(int levelIndex);
	void startFreeMaze();
	void startOwnLevel();
	void openEditor(const Blueprint& blueprint, const std::string& path);
	bool saveEditor();
	void closeEditor();
	void startSession(const Blueprint& blueprint);
	void finishSession();
	void restartSession();
	void goBack();
	void save() const;
	void applySettings();
	bool isMenuScreen() const;
	std::string sessionTitle() const;
	std::string nameControls(const std::string& text) const;

	// screens.cpp
	void openScreen(Screen screen);
	void openAside(Screen screen);
	void buildMenu();
	void buildOptionsMenu();
	void buildCheatsMenu();
	void buildFreeMazeMenu();
	void buildWonMenu();
	void buildPausedMenu();
	void buildOwnLevelsMenu();
	void buildOwnLevelMenu();
	void openOwnLevel(const std::string& path);
	void buildEditorExitMenu();
	void createLevel();
	void saveMaze();
	void showBackdrop();
	void drawScreen();
	void drawTitle();
	void drawLevels();
	void drawHelp();
	void drawCheats();
	void drawWon();
	void drawOwnLevels();
	void drawOwnLevel();

	SDL_Window* m_window;
	std::string m_savePath;
	Renderer m_renderer;
	Canvas m_canvas;
	SoundPlayer m_sounds;
	Progress m_progress;
	LevelLibrary m_library;

	Screen m_screen = Screen::Title;
	Screen m_optionsFrom = Screen::Title; // a dónde se vuelve desde Opciones y Ayuda
	Menu m_menu;
	bool m_isRunning = true;
	double m_time = 0;		 // segundos desde que se abrió el juego
	double m_screenTime = 0; // segundos en la pantalla actual

	std::unique_ptr<Session> m_session;	 // la partida; vacía mientras no se juega
	std::unique_ptr<Session> m_backdrop; // el laberinto que gira detrás de los menús
	Origin m_origin = Origin::Campaign;
	int m_levelIndex = -1;				 // con Origin::Campaign, qué nivel es; si no, -1
	std::string m_ownPath;				 // el fichero del nivel propio elegido
	std::unique_ptr<EditorScreen> m_editor; // el editor; vacío si no se está cambiando ningún nivel
	bool m_isQuitting = false;			 // al salir del editor hay que cerrar el juego
	int m_ownPage = 0;					 // la lista va por páginas
	bool m_isRemoving = false;			 // se ha pulsado «Borrar» una vez: falta confirmarlo
	bool m_isMazeSaved = false;			 // el laberinto al azar ya está en «Mis niveles»
	bool m_isRecord = false;
	// Los trucos valen hasta que se quitan o se cierra el juego: no se guardan.
	Cheats m_cheats;
	CheatCodeReader m_codeReader;
	std::string m_codeNotice;			 // lo que ha hecho el último código escrito
	double m_codeNoticeLeft = 0;		 // segundos que le quedan en pantalla
	double m_flashlightNoticeLeft = 0; // lo que queda del aviso de que ha encontrado la linterna
	double m_caughtLeft = 0;			 // segundos que queda en pantalla el aviso de que lo han atrapado
	double m_foundLeft = 0;			 // y el de que ha encontrado la linterna
	double m_darkLeft = 0;			 // y el de cómo se enciende, a oscuras
	double m_sessionTime = 0;			 // segundos reales desde que empezó, para quitar el consejo
	int m_band = 0;						 // alto de las bandas de arriba y abajo, en píxeles (ver draw)
	double m_pending = 0;				 // tiempo que aún no se ha simulado (ver update)
	std::set<SDL_Scancode> m_heldKeys;

	Gamepad m_gamepad;
	// Para no hacer caso al ratón en un menú hasta que se mueva de verdad (ver handleMouseMove).
	bool m_isMouseAwake = false;
	float m_restX = -1;
	float m_restY = -1;

	bool m_usesGamepad = false;							// lo último que se ha tocado es el mando
	SDL_Scancode m_stickKey = SDL_SCANCODE_UNKNOWN; // flecha hacia la que apunta la palanca izquierda

	Look m_mapLook;
	double m_mapDistance = 10;
};

} // namespace meshmaze
