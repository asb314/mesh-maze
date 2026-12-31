#pragma once

#include "audio/sound_player.h"
#include "base/canvas.h"
#include "base/child_program.h"
#include "base/menu.h"
#include "base/program.h"
#include "base/window_frame.h"
#include "base/window_size.h"
#include "core/progress.h"
#include "editor/autosave.h"
#include "editor/editor_screen.h"
#include "render/renderer.h"

#include <SDL3/SDL.h>

#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace meshmaze {

// El editor de niveles, como programa: abre y guarda los ficheros, pregunta antes de perder los cambios y abre el juego para probar el nivel.
// Lo que se ve y se maneja mientras se edita está en EditorScreen.
class EditorApp : public Program {
public:
	static constexpr const char* kTitle = "Mesh Maze Editor";

	// `progressPath` es el fichero del progreso del juego: de ahí salen los ajustes, y al lado están los niveles. Vacío, no hay. `levelPath`, el
	// nivel que se edita; vacío, uno nuevo.
	EditorApp(SDL_Window* window, ImageLoader images, const std::string& progressPath, const std::string& levelPath);

	void handleEvent(const SDL_Event& event) override;
	void update(double seconds) override;
	void draw() override;
	bool isRunning() const override { return m_isRunning; }
	void finish() override;
	int frameLimit() const override { return m_settings.frameLimit; }
	std::string describe() const override;

private:
	// Lo que es solo del editor, y no de los ajustes del juego. Va en su propio fichero, al lado del progreso.
	struct Habits {
		WindowSize size;
		bool isFullscreen;
		WallView view; // cómo se ven las paredes dentro del nivel
		EditorScreen::ViewHabits outside; // y cómo es el 3D de fuera
	};

	void readSettings();
	void readHabits();
	void toggleFullscreen();

	void open(const Blueprint& blueprint, const std::string& path);
	void openNew();
	void openFile(const std::string& path);
	bool save(const std::string& path);
	void saveAs(std::string path);
	void test(bool isFlying);
	void leave(const std::function<void()>& next);
	void saveCopy(bool isNow);
	void offerLost();
	void recoverLost();
	void ask(const std::string& title, const std::string& detail, const std::vector<MenuItem>& answers);
	bool isAsking() const { return !m_question.items().empty(); }

	void showFileDialog(bool isSaving);
	static void SDLCALL receiveFile(void* app, const char* const* files, int filter);
	void takeChosenFile();
	void answer();
	void handleKey(const SDL_KeyboardEvent& event);
	void handleMouse(const SDL_Event& event);
	void answerQuestion(const SDL_Event& event);
	void captureInput();
	void updateSounds();
	void updateTitle();
	bool isMoving() const { return m_screen->isInside() && !m_screen->isTyping() && !isAsking(); }
	bool isCtrlHeld() const { return m_held.contains("Left Ctrl") || m_held.contains("Right Ctrl"); }
	bool isShiftHeld() const { return m_held.contains("Left Shift") || m_held.contains("Right Shift"); }

	SDL_Window* m_window;
	std::string m_progressPath;
	std::string m_levelFolder; // la de «Mis niveles»; ahí se guardan los nuevos
	Settings m_settings;
	std::string m_player; // quien juega firma los niveles que hace
	Habits m_habits;

	Canvas m_canvas;
	Renderer m_renderer;
	SoundPlayer m_sounds;
	WindowFrame m_frame;
	std::string m_title; // lo que pone ahora en la ventana
	bool m_isRunning = true;
	double m_time = 0;
	std::set<std::string> m_held; // las teclas y los botones pulsados, por su nombre

	std::unique_ptr<EditorScreen> m_screen;
	Autosave m_autosave;
	int m_copiedRevision = 0; // hasta qué cambio del nivel llega la copia
	double m_copiedTime = 0;
	int m_raisedRevision = -1; // de qué cambio del nivel son las paredes subidas a la tarjeta gráfica; -1, de ninguno
	const Session* m_raisedWalls = nullptr; // y de qué laberinto: con sus techos, o sin ellos para la maqueta
	ChildProgram m_test; // el juego, abierto para probar el nivel

	// Una pregunta o un aviso, encima de todo. Sin respuestas que elegir, no hay ninguna.
	Menu m_question;
	std::string m_questionTitle;
	std::string m_questionDetail;

	// La ventana de Windows para elegir un fichero. Contesta desde otro hilo, y update recoge lo que diga.
	enum class Choosing { Nothing, ToOpen, ToSave };
	Choosing m_choosing = Choosing::Nothing;
	std::mutex m_chosenLock;
	std::optional<std::string> m_chosen; // vacío mientras está abierta; sin letras, si se ha cancelado
};

} // namespace meshmaze
