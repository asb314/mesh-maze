#pragma once

#include "app/gamepad.h"
#include "app/menu.h"
#include "audio/sound_player.h"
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
};

// Junta todas las piezas: recibe el teclado, el ratón y el mando, avanza la partida y manda dibujar.
// Está en dos ficheros: app.cpp (partida, entrada y dibujo) y screens.cpp (los menús).
class App {
public:
	// `savePath` es el fichero del progreso; vacío, no se guarda nada.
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
	void handleMouseMove(const SDL_MouseMotionEvent& motion);
	SDL_FPoint toCanvas(float x, float y) const;
	void handleButton(SDL_GamepadButton button, bool isDown);
	void readSticks(double seconds);
	void look(double yaw, double pitch);
	void zoomMap(double steps);
	PlayerInput readInput() const;
	void playEvents();
	void updateAmbience();
	void startLevel(int levelIndex);
	void startFreeMaze();
	void startSession(const Level& level);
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
	void buildMenu();
	void buildOptionsMenu();
	void buildFreeMazeMenu();
	void buildWonMenu();
	void drawScreen();
	void drawTitle();
	void drawLevels();
	void drawHelp();
	void drawWon();

	SDL_Window* m_window;
	std::string m_savePath;
	Renderer m_renderer;
	Canvas m_canvas;
	SoundPlayer m_sounds;
	Progress m_progress;

	Screen m_screen = Screen::Title;
	Screen m_optionsFrom = Screen::Title; // a dónde se vuelve desde Opciones y Ayuda
	Menu m_menu;
	bool m_isRunning = true;
	double m_time = 0;		 // segundos desde que se abrió el juego
	double m_screenTime = 0; // segundos en la pantalla actual

	std::unique_ptr<Session> m_session;	 // la partida; vacía mientras no se juega
	std::unique_ptr<Session> m_backdrop; // el laberinto que gira detrás de los menús
	int m_levelIndex = -1;				 // -1 en un laberinto al azar
	bool m_isRecord = false;
	double m_caughtLeft = 0;			 // segundos que queda en pantalla el aviso de que lo han atrapado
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
