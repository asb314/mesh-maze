#pragma once

#include "audio/sound_player.h"
#include "base/canvas.h"
#include "base/menu.h"
#include "base/program.h"
#include "base/window_frame.h"
#include "core/caption.h"
#include "core/cheats.h"
#include "core/cry.h"
#include "core/ghost.h"
#include "core/photo_camera.h"
#include "core/progress.h"
#include "core/recording.h"
#include "core/score.h"
#include "core/session.h"
#include "core/talk.h"
#include "core/thing_sound.h"
#include "game/control_names.h"
#include "game/downfall_view.h"
#include "game/floor_map.h"
#include "game/gamepad.h"
#include "game/level_library.h"
#include "game/mask_view.h"
#include "game/notice_board.h"
#include "game/recording_library.h"
#include "game/scope_view.h"
#include "game/video_making.h"
#include "game/wound_pulse.h"
#include "net/company.h"
#include "net/network_test.h"
#include "render/renderer.h"

#include <SDL3/SDL.h>

#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace meshmaze {

struct SightStyle; // game/hud.h

// Donde se guarda lo que se saca del juego para enseñarlo. Acaban en barra.
struct OutputFolders {
	std::string videos;
	std::string photos;
};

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
	Received,  // uno que llega de fuera, pegado o en un fichero: mirarlo antes de guardarlo
	Cheats,
	Graphics, // la ventana, la resolución... Se abre desde Options, como los trucos
	Sound,	  // los volúmenes, la música...
	Controls, // y con qué tecla o con qué botón se hace cada cosa
	Photo,	  // el modo foto: la partida, parada, y la cámara suelta
	Hud,	  // lo que se ve encima de la partida: el tamaño del texto, las etiquetas, el punto de mira
	Recordings,	  // la lista de partidas grabadas
	OneRecording, // una de ellas: verla o borrarla
	Saves,		  // las partidas guardadas: seguir una o, si no caben más, elegir cuál se sustituye
	PlayerName,	  // escribir el nombre: al acabar, para la tabla, o desde el menú principal
	Scores,		  // las tablas de puntuaciones
	Company,	  // jugar con otras personas en red: crear una partida o unirse
	Join,		  // las que hay en la red
	Address,	  // escribir la dirección de una que no sale
	NetworkTest,  // probar la red: qué ordenadores se ven, y cuánto tardan en contestar
	Lobby,		  // esperar a que entren, o a que se elija laberinto; también, por qué se ha cortado
	Exchange,	  // los niveles que ofrecen las demás
	Offering,	  // y elegir cuáles ofrecer
	Arenas,		  // elegir dónde jugar todos contra todos o aguantar oleadas, y hasta cuándo
	Pack,		  // los laberintos de un paquete, para jugarlos en orden
	PackMaking,	  // y elegir los que lleva
	Descent,	  // empezar un descenso, o seguir con el que está a medias
	Boons,		  // elegir la mejora, entre un piso y el siguiente
};

// De dónde ha salido el laberinto que se está jugando.
enum class Origin {
	Campaign,
	Random,
	Daily, // el laberinto del día
	Own,
	Test, // probar el nivel del editor, que es quien ha abierto este programa
	Arena, // todos contra todos, en red
	Horde, // aguantar oleadas, a solas o en red
	Descent, // laberintos al azar seguidos, con una sola vida
};

// Junta todas las piezas: recibe el teclado, el ratón y el mando, avanza la partida y manda dibujar.
// Está en dieciocho ficheros: app.cpp (partida, entrada y dibujo), screens.cpp (los menús), level_screens.cpp («Mis niveles»), pack_screens.cpp (sus paquetes), replay_screens.cpp (las
// grabaciones), video_screens.cpp (pasarlas a vídeo), save_screens.cpp (las partidas guardadas), score_screens.cpp (los nombres y las puntuaciones) company_screens.cpp (jugar
// con otras personas), exchange_screens.cpp (intercambiar niveles con ellas), versus_screens.cpp (jugar contra ellas), horde_screens.cpp (aguantar oleadas), descent_screens.cpp (el descenso), graphics_screen.cpp (los ajustes de la pantalla), sound_screen.cpp (los del sonido), hud_screen.cpp (los de lo que se dibuja encima), controls_screen.cpp (con qué se maneja) y photo_screen.cpp (el modo foto). El editor de niveles es otro programa: editor/editor_app.h.
class App : public Program {
public:
	// `savePath` es el fichero del progreso; los niveles propios van en una carpeta a su lado. Vacío, no se
	// guarda nada. Con `isLocal`, solo se juega en compañía dentro de este ordenador
	// (ver Connection::host).
	App(SDL_Window* window, ImageLoader images, const std::string& savePath, const OutputFolders& folders, bool isLocal = false);

	// Para probar el nivel de ese fichero, sin pasar por los menús: así lo abre el editor. Al salir de la partida se cierra el programa. Con
	// `isFlying`, con el vuelo guiado. Si no se puede leer, lanza una excepción que lo cuenta.
	void startTest(const std::string& path, bool isFlying);

	void handleEvent(const SDL_Event& event) override;
	void update(double seconds) override;
	void draw() override;
	bool isRunning() const override { return m_isRunning; }
	void finish() override;
	int frameLimit() const override { return m_progress.settings.frameLimit; }
	bool isBusy() const override { return m_video != nullptr; } // un vídeo se hace también con la ventana minimizada
	bool needsRealTime() const override { return m_company || m_finder || m_networkTest; }
	std::string describe() const override;

private:
	// app.cpp
	void save() const;
	void handleKey(SDL_Scancode key, bool isRepeat);
	void press(const std::string& control);
	bool skipDownfall(bool isRepeat = false);
	void start(Action action);
	bool isCtrlHeld() const { return m_held.contains("Left Ctrl") || m_held.contains("Right Ctrl"); }
	void typeCode(SDL_Keycode key);
	void toggleFlashlight();
	void changeWeapon(int step = 1);
	void pickThrowable(int step = 1);
	void changeView(int step);
	void handleMouseMove(const SDL_MouseMotionEvent& motion);
	void handleButton(SDL_GamepadButton button, bool isDown);
	void readTriggers();
	void readSticks(double seconds);
	double zoomFactor() const; // cuántas veces más cerca se ve ahora
	bool holdsScope() const;   // lleva en la mano un arma con mira telescópica
	void drawScope();
	void look(double yaw, double pitch);
	void captureMouse();
	void zoomMap(double steps);
	PlayerInput readInput() const;
	bool wantsToAim() const;
	void standUp();
	void playEvents(double seconds);
	void closeMap();
	void playRecordings(const std::vector<GameEvent>& events, double seconds);
	void playVersus();
	void updateAmbience();
	void hear(const std::string& text, const Hearing& hearing);
	void writeAmbience(const Ambience& ambience);
	void updateCaptions(double seconds);
	void drawHeard(float left, float top);
	void updateMusic();
	void applyMusic();
	static SDL_DateTime now();
	static std::string today();
	static std::string createSeed();
	void startLevel(int levelIndex);
	void startFreeMaze();
	void startDailyMaze();
	void startOwnLevel();
	Blueprint atChosenSkill(Blueprint level) const;
	LevelRecord ownRecordOf(const std::string& id, const Blueprint& level) const;
	void startSession(const Blueprint& blueprint);
	void prepareSession(const Blueprint& blueprint, int players = 1, int me = 0, const PartyRules& rules = {});
	void listenAnew();
	void command(const Order& order);
	void playSoundOf(const Order& order);
	bool obey(const Order& order);
	void applyTurn();
	void pause();
	void finishSession();
	void restartSession();
	void goBack();
	void applySettings();
	void play(double seconds);
	Look shownLook() const;
	bool seesWholeMap() const;
	bool isMenuScreen() const;
	bool isInControl() const;
	bool isOver() const;
	std::string campaignId() const;
	bool areLevelsOpen() const;
	std::vector<int> listedLevels(int chapter) const;
	int countChapters() const;
	std::string ghostPath() const;
	void loadGhost();
	void saveGhost() const;
	std::string sessionTitle() const;
	bool hasOurTexts() const;
	std::string nameText(const std::string& text) const;
	std::string titleWithSkill() const;
	std::string nameControls(const std::string& text) const;
	ControlNames controlNames() const { return {m_progress.settings.controls, m_gamepad, m_usesGamepad}; }
	void drawGame(int width, int height);
	Camera drawWorld(int width, int height, const std::vector<int>& hint);
	void turnArrow(const std::vector<int>& way);
	void drawPlaying(const Camera& camera, const std::vector<int>& hint);
	void drawMap(const std::vector<int>& hint);
	void drawNotices();
	void updateSign(double seconds);
	void updateWound(double seconds);
	bool isStill() const;
	bool updateDownfall(double seconds);
	void startDownfall();

	// screens.cpp
	void openScreen(Screen screen);
	void openAside(Screen screen);
	void openChapter(int chapter, int maze);
	bool moveInLevels(int columns, int rows);
	void buildMenu();
	void buildOptionsMenu();
	std::function<void(int)> changeSetting(std::function<void(Settings&, int)> change);
	void placeSettings(float top, float width);
	void buildCheatsMenu();
	void buildFreeMazeMenu();
	void buildWonMenu();
	void buildPausedMenu();
	MenuItem skillItem();
	MenuItem returnItem();
	MenuItem viewItem();
	MenuItem ownLevelsItem();
	void addHotelItem(std::vector<MenuItem>& items);
	MenuItem nameItem();
	MenuItem scoresItem();
	void showBackdrop();
	void drawScreen();
	void drawTitle();
	void drawLevels();
	void drawHelp();
	void drawCheats();
	void drawWon();
	unsigned challengesHere() const;
	void drawChallenges(float y);
	bool showsMazeAside() const;
	void addFileCards(std::vector<MenuItem>& items, const std::vector<std::string>& paths, const std::string& folder, const std::function<void(const std::string&)>& open);
	void drawFileCards(const std::function<bool(const std::string&, const Rect&)>& drawFile);
	MenuItem removeItem(const std::function<void()>& remove);

	// level_screens.cpp
	void buildOwnLevelsMenu();
	void buildOwnLevelMenu();
	void openOwnLevels();
	void openOwnLevel(const std::string& path);
	static bool hasEditor();
	void openEditor(const std::string& path);
	bool canKeepMaze() const;
	MenuItem keepItem();
	void keepMaze();
	bool hasOwnClipboard() const;
	void copyLevel();
	void pasteLevel();
	bool canReceiveLevels() const;
	void receiveFile(const std::string& path);
	void receiveLevel(const std::optional<std::string>& text, const std::string& file = "");
	void receivePack(const std::string& bytes, const std::string& file);
	void buildReceivedMenu();
	void keepReceived();
	void leaveReceived(const std::string& savedPath);
	void drawPackCard(const PackFile& file, const Rect& rect);
	void drawOwnLevels();
	void drawOwnLevel();
	void drawReceived();

	// pack_screens.cpp
	std::string describePack(const LevelPack& pack) const;
	void openPack(const std::string& path);
	void buildPackMenu();
	bool isPackMazeOpen(int index) const;
	void startPackMaze(int index);
	const PackFile* packInPlay() const;
	void addNextInPack(std::vector<MenuItem>& items);
	void drawPack();
	void openPackMaking(const std::string& path);
	void buildPackMakingMenu();
	void pickForPack(const std::string& id);
	void typePackTitle(const std::string& text);
	void erasePackTitle();
	void savePack();
	void leavePackMaking();
	void drawPackMaking();

	// replay_screens.cpp
	MenuItem recordingItem();
	void saveRecording();
	void watch(const Recording& recording);
	void leaveReplay();
	void updateReplay(double seconds);
	void seekReplay(double seconds);
	bool handleReplayKey(SDL_Scancode key);
	void drawReplayBar();
	void buildRecordingsMenu();
	void buildOneRecordingMenu();
	void drawRecordings();
	void drawOneRecording();

	// video_screens.cpp
	void makeVideo();
	void stopVideo(bool isFinished, const std::string& news);
	void advanceVideo();
	bool addVideoFrame();
	void handleVideoEvent(const SDL_Event& event);
	void drawVideo(int width, int height);

	// save_screens.cpp
	std::string sourceOf() const;
	bool canSaveGame() const;
	Recording sealGame() const;
	MenuItem saveItem();
	MenuItem loadItem();
	void saveGame();
	void storeGame();
	std::string savedGamePath() const;
	void readSavedGame();
	bool canKeepSession() const;
	void keepSession();
	void resumeGame();
	bool readSource(const std::string& source);
	bool resumeFrom(const std::optional<Recording>& saved);
	std::vector<const RecordingFile*> listSaves() const;
	void openSaves(bool isReplacing);
	void buildSavesMenu();
	void pickSave(const std::string& path);
	void removeSave();
	void drawSaves();

	// score_screens.cpp
	std::string scoresPath() const;
	std::string scoreMaze() const;
	void openResult();
	void startTyping();
	void updateTyping();
	void typeName(const std::string& text);
	bool handleNameKey(SDL_Scancode key);
	void acceptName();
	void buildNameMenu();
	void drawName();
	std::vector<std::string> listScoreMazes() const;
	std::string nameScoreMaze(const std::string& maze) const;
	void openScores(const std::string& maze);
	void buildScoresMenu();
	void drawScores();
	void drawScoreRows(const std::vector<Score>& scores, int marked, float top);

	// graphics_screen.cpp
	void rememberWindow();
	void applyGraphics();
	void changeWindowSize(int step);
	void countFrame();
	void buildGraphicsMenu();
	void drawGraphics();
	void drawFps();

	// sound_screen.cpp
	void applySound();
	void buildSoundMenu();
	void drawSound();
	void buildHudMenu();
	void drawHudOptions();
	SightStyle sightStyle() const;
	bool canTakePhotos() const;
	MenuItem photoItem();
	void openPhotoMode();
	void leavePhotoMode();
	void updatePhotoMode(double seconds);
	void pressInPhotoMode(Action action);
	void savePhoto(int width, int height);
	void drawPhotoMode();
	void shake(const Rumble& rumble);

	// company_screens.cpp
	bool isTogether() const;
	bool isInCompany() const;
	void hostCompany();
	void joinCompany(const std::string& address, int port);
	void startNetworkTest();
	void updateCompany(double seconds);
	void beginTogether(const Company::SharedMaze& maze);
	void playTogether(double seconds, bool wasOver);
	void leaveCompany();
	bool isLeftAlone() const;
	std::string namePerson(const std::string& name, int number) const;
	std::string nameInGame(int number) const;
	std::vector<std::string> namesInGame() const;
	std::string listOthers() const;
	void typeAddress(const std::string& text);
	bool handleAddressKey(SDL_Scancode key);
	void acceptAddress();
	MenuItem partItem();
	void drawPeople(float top);
	void buildCompanyMenu();
	void buildJoinMenu();
	void buildAddressMenu();
	void buildLobbyMenu();
	void buildTogetherTitleMenu();
	void buildTogetherPausedMenu();
	void buildTogetherWonMenu();
	std::string describeEnd() const;
	void drawHeading(const std::string& title, const std::vector<std::string>& lines);
	void drawCompany();
	void drawJoin();
	void drawAddress();
	void drawNetworkTest();
	void drawLobby();

	// exchange_screens.cpp
	struct OfferedCard {
		std::string key; // la de su casilla
		const Company::Offer* offer;
		const Company::OfferedLevel* level;
	};
	std::vector<OfferedCard> listOffered() const;
	MenuItem exchangeItem();
	void offerLevels();
	void buildExchangeMenu();
	void buildOfferingMenu();
	void drawExchange();
	void drawOffering();

	// controls_screen.cpp
	void buildControlsMenu();
	void finishRebinding(const std::string& control);
	void drawControls();

	// versus_screens.cpp
	PartyMode arenaMode() const;
	std::vector<std::string> listArenaIds() const;
	Blueprint createChosenArena() const;
	void openArenas();
	void startArena();
	void buildArenasMenu();
	void buildVersusPausedMenu();
	void buildVersusWonMenu();
	void drawArenas();
	void drawVersusResult();

	// horde_screens.cpp
	std::string hordeTable() const;
	static std::vector<std::pair<std::string, std::string>> listHordeTables();
	Skill hordeSkill() const;
	MenuItem hordeSkillItem();
	void playHorde();
	void watchPartner();
	void buildHordePausedMenu();
	void buildHordeWonMenu();
	void drawHordeResult();

	// descent_screens.cpp
	std::string describeDescent(const Descent& descent) const;
	void startDescent();
	void enterFloor();
	void finishFloor();
	void buildDescentMenu();
	void drawDescent();
	void buildBoonsMenu();
	void drawBoons();
	void buildDescentPausedMenu();
	void buildDescentWonMenu();
	void drawDescentResult();
	static constexpr const char* kDescentTable = "descent"; // su tabla de puntuaciones: una para todos

	static constexpr int kFileColumns = 5; // las casillas de «Mis niveles» y de «Grabaciones»
	static constexpr int kFilesPerPage = 14; // caben veinte: las otras seis son botones

	SDL_Window* m_window;
	std::string m_savePath;
	OutputFolders m_folders;
	// El modo foto, mientras está abierto (photo_screen.cpp).
	struct PhotoMode {
		PhotoCamera camera;
		bool isAsked = false; // guardar lo próximo que se dibuje
		bool hasHelp = true;
		std::string news = {};
		double newsLeft = 0; // segundos que les quedan a la noticia y al destello
		double flashLeft = 0;
	};
	std::optional<PhotoMode> m_photo;
	Renderer m_renderer;
	Canvas m_canvas;
	MaskView m_mask;
	ScopeView m_scope;
	SoundPlayer m_sounds;
	Progress m_progress;
	LevelLibrary m_library;
	RecordingLibrary m_recordings;
	RecordingLibrary m_saves; // las partidas guardadas, que son grabaciones sin acabar
	ScoreTable m_scores;

	Screen m_screen = Screen::Title;
	Screen m_optionsFrom = Screen::Title; // a dónde se vuelve desde Opciones, Ayuda, el nombre, las partidas guardadas y las puntuaciones
	Menu m_menu;
	bool m_isRunning = true;
	bool m_hasFocus = true; // su ventana es la que se está usando
	double m_time = 0;		 // segundos desde que se abrió el juego
	double m_screenTime = 0; // segundos en la pantalla actual

	std::string m_song; // la semilla de la música: la del último nivel jugado
	Tune m_tune = Tune::Usual; // la que pide el sitio en el que se está, y cuál de las de su estilo
	int m_tuneSong = 0;
	std::optional<SignPlan> m_sign; // el cartel que se está leyendo, y cuánto se ve, de 0 a 1
	double m_signShare = 0;
	WoundPulse m_wound;
	CaptionBoard m_captions; // lo que suena, escrito
	bool m_staysCrouched = false; // agacharse y mirar de cerca con una sola pulsación: si ahora toca
	bool m_staysAiming = false;
	Scene m_lastScene;		// lo último que se ha dibujado de la partida
	DownfallView m_downfall; // si acaba de caer, lo que ve
	double m_downfallAge = 0; // cuánto hacía de su última caída la última vez que se miró
	double m_tuneSince = 0; // la última vez, en segundos de partida, que el sitio pedía la que suena
	std::unique_ptr<Session> m_session;	 // la partida; vacía mientras no se juega
	Blueprint m_maze;					 // su laberinto entero, con los vigilantes que no están en esta dificultad
	std::unique_ptr<Session> m_backdrop; // el laberinto que gira detrás de los menús
	GhostTrack m_track;					 // por dónde va la partida
	std::vector<double> m_smoke;		 // el humo que tiene ya la tarjeta gráfica (Session::smoke)
	std::optional<GhostTrack> m_ghost;	 // y por dónde fue la mejor, si está guardada
	Look m_turn;						 // lo que hay que girar la cabeza antes del próximo paso
	Recording m_recording;				 // la partida, que se va grabando sola
	int m_savedSteps = -1;				 // por qué paso iba cuando se guardó la grabación
	int m_gameSteps = -1;				 // y cuando se guardó la partida
	bool m_isReplacingSave = false;		 // la lista de partidas es para elegir cuál se sustituye
	std::string m_removingPath;			 // la que se borra si se vuelve a pulsar
	std::optional<Recording> m_savedGame; // la partida a medias, si hay: solo lo que sale en el menú
	std::optional<Playback> m_replay;	 // la grabación que se está viendo, si se está viendo alguna
	std::unique_ptr<Session> m_kept;	 // mientras tanto, la partida que se acaba de jugar
	Look m_replayLook;					 // hacia dónde se mira en ella, sin tirones
	int m_replaySpeed = 0;
	bool m_isReplayPaused = false;
	bool m_isReplayBroken = false;		 // no cuadra: es de otra versión del juego
	std::unique_ptr<VideoMaking> m_video; // el vídeo que se está haciendo, si se está haciendo
	std::string m_videoNews;			 // cómo ha ido el último, para decirlo en la ficha de la grabación
	std::string m_tapePath;				 // la grabación elegida en la lista
	std::optional<Recording> m_tape;	 // y lo que hay dentro; vacío, si no se entiende
	Origin m_origin = Origin::Campaign;
	int m_levelIndex = -1;				 // con Origin::Campaign, qué nivel es; si no, -1
	std::string m_day;					 // con Origin::Daily, de qué día es
	std::string m_ownPath;				 // el fichero del nivel propio elegido
	std::string m_packPath;				 // el del paquete elegido
	Screen m_packFrom = Screen::OwnLevels; // y desde dónde se ha abierto, para volver
	int m_packIndex = -1;				 // con Origin::Own, cuál de sus laberintos es; o -1, si va suelto
	// El paquete que se está haciendo.
	struct PackDraft {
		struct Choice {
			std::string id;
			Blueprint maze;
			bool isChanged = false; // el del paquete era otro: se ha cambiado después en «Mis niveles»
		};
		std::string path; // vacío, si es nuevo
		std::string title;
		std::string author;
		std::vector<Choice> choices;	 // entre los que se elige
		std::vector<std::string> chosen; // los elegidos, en orden
		std::string error;				 // por qué no se ha guardado
		bool isTitleFresh = false;		 // aún no se ha tocado: lo que se escriba lo sustituye
		bool hasChanges = false;
	};
	PackDraft m_draft;
	std::optional<Score> m_newScore;	 // la de la partida que se acaba de terminar, mientras se escribe el nombre
	std::string m_typedName;
	bool m_isNameFresh = false;			 // aún no se ha tocado: lo que se escriba lo sustituye
	bool m_canType = false;
	std::string m_scoreMaze;			 // de qué laberinto es la tabla que se ve; vacío, la de todos
	int m_chapter = 0;					 // qué nivel, de diez laberintos, se ve en «Elegir nivel»
	int m_page = 0;						 // las listas de ficheros van por páginas
	bool m_isRemoving = false;			 // se ha pulsado «Borrar» una vez: falta confirmarlo
	bool m_isCopied = false;			 // el nivel de la ficha se acaba de copiar como texto
	std::string m_clipboard;			 // el portapapeles de los guiones (ver hasOwnClipboard)
	// Un nivel que llega de fuera.
	struct ReceivedLevel {
		std::optional<Blueprint> blueprint;
		std::optional<LevelPack> pack; // o un paquete entero
		std::string error; // por qué no se puede leer, jugar o guardar
		std::string file;  // cómo se llama el fichero, si venía en uno
		bool isSaved = false; // ya está en «Mis niveles»
	};
	std::vector<ReceivedLevel> m_received; // los que faltan por mirar; se enseña el primero
	void showReceived(const ReceivedLevel& level);
	Screen m_receivedFrom = Screen::Title; // dónde se estaba
	int m_receivedOption = 0;			   // y en qué opción
	std::set<std::string> m_offered;	   // los ficheros de los niveles que se ofrecen en compañía
	std::set<std::string> m_ownedCards;	   // de los que ofrecen las demás, los que ya se tienen
	bool m_isRecord = false;
	// Los trucos valen hasta que se quitan o se cierra el juego: no se guardan.
	Cheats m_cheats;
	CheatCodeReader m_codeReader;
	NoticeBoard m_notices;
	bool m_isLocal;						 // solo dentro de este ordenador
	std::unique_ptr<Company> m_company;	 // las demás personas, si se juega en compañía
	std::unique_ptr<Finder> m_finder;	 // mientras se buscan partidas en la red
	std::unique_ptr<NetworkTest> m_networkTest; // mientras se prueba
	std::string m_ownAddresses;			 // las de este ordenador, para que se las diga
	std::string m_typedAddress;
	std::string m_arenaSeed;			 // la de la próxima arena al azar: la que se ve al elegirla
	int m_fallsSeen = 0;				 // de las caídas de quien juega aquí, las que ya se han contado
	std::vector<int> m_stridesHeard;	 // cuántos pasos se le han oído a cada persona
	Talk m_talk;							// quién habla
	std::optional<CryListener> m_cries;		// quién grita
	std::optional<ThingListener> m_things; // y qué puertas, ascensores y objetos suenan
	int m_frames = 0; // los dibujados desde m_framesSince
	Uint64 m_framesSince = 0;
	int m_framesPerSecond = 0;
	double m_sendWait = 0; // lo que falta para mandar algo a las demás personas
	WindowFrame m_frame;
	double m_pending = 0;				 // tiempo que aún no se ha simulado (ver update)
	Vec3 m_arrow = {0, 0, 0};			 // hacia dónde señala la flecha del truco; 0, si no se ve
	Color3 m_arrowColor = {0, 0, 0};
	double m_arrowTime = 0;				 // y cuándo se movió por última vez
	std::set<std::string> m_held; // las teclas y los botones que se están pulsando, con su nombre (controls.h)
	std::set<std::string> m_triggers; // y los gatillos, también en los menús
	// Lo que se está cambiando en «Controles»: la próxima tecla, o el próximo botón, es para eso.
	struct Rebinding {
		Action action;
		Device device;
	};
	std::optional<Rebinding> m_rebinding;

	Gamepad m_gamepad;
	// Para no hacer caso al ratón en un menú hasta que se mueva de verdad (ver handleMouseMove).
	bool m_isMouseAwake = false;
	float m_restX = -1;
	float m_restY = -1;

	bool m_usesGamepad = false;							// lo último que se ha tocado es el mando
	double m_zoom = 0;									// de 0, como siempre, a 1, lo más cerca
	bool m_isFirePending = false;						// un clic tan corto que aún no ha llegado a la partida
	SDL_Scancode m_stickKey = SDL_SCANCODE_UNKNOWN; // flecha hacia la que apunta la palanca de andar

	FloorMap m_floorMap; // el mapa por plantas
	Look m_mapLook;		 // desde dónde se mira el mapa en 3D
	double m_mapDistance = 10;
};

} // namespace meshmaze
