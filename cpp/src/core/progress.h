#pragma once

#include "core/arena.h"
#include "core/controls.h"
#include "core/descent.h"
#include "core/difficulty.h"
#include "core/language.h"
#include "core/level.h"
#include "core/skill.h"
#include "core/soundscape.h"
#include "core/versus.h"

#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace meshmaze {

// Cómo se ven las paredes. Se cambia en plena partida con la V.
enum class WallView { Mesh, Solid, Doom };
inline constexpr int kWallViewCount = 3;

enum class TextSize { Normal, Large, VeryLarge };
inline constexpr int kTextSizeCount = 3;
double scaleOf(TextSize size); // cuántas veces más grande que lo normal

// El punto de mira. Cuando el tiro va a dar se pone rojo, y por eso ese no se puede elegir.
enum class SightSize { Small, Normal, Large, VeryLarge };
inline constexpr int kSightSizeCount = 4;
double scaleOf(SightSize size);
enum class SightColor { White, Green, Blue, Yellow, Pink };
inline constexpr int kSightColorCount = 5;
inline constexpr int kFaintestSight = 25; // de cien; y de cuánto en cuánto se cambia

struct Settings {
	int volume = 7;		  // de todo el sonido, de 0 a 10
	int music = 5;		  // de 0 a 10; 0, sin música
	int effects = 10;	  // lo que no es música ni voces, de 0 a 10
	int voices = 10;	  // las de las personas, de 0 a 10; lo que dicen sale escrito siempre
	bool soundCaptions = false; // escribir también lo demás que suena, con una flecha hacia donde está (caption.h)
	MusicStyle musicStyle = MusicStyle::Heavy;
	int mouseSpeed = 5;	  // de 1 a 10
	bool invertMouse = false;
	bool fullscreen = false;
	bool keyLights = true; // enseñar en la partida las teclas por las que hay paso
	// Señalar con una etiqueta y una flecha, aunque haya paredes en medio (marks.h). A las personas con las que se juega, siempre.
	bool exitLabel = false;	  // la salida o, mientras falten, el ídolo y las personas a las que hay que rescatar
	bool guardLabels = false; // los vigilantes que van a por el jugador
	SightSize sightSize = SightSize::Normal;
	SightColor sightColor = SightColor::White;
	int sightOpacity = 100;
	WallView view = WallView::Mesh;
	bool wallTextures = true; // ladrillos, juntas, grietas...; si no, cada pared lleva solo el color de su material
	bool cellGrid = false; // en las paredes, el borde de cada celda; si no, solo el de las esquinas. En la malla sale siempre
	bool reflections = true; // en los espejos y los charcos; cada uno es dibujar el laberinto otra vez
	Language language = Language::English;
	TextSize textSize = TextSize::Normal; // lo grande que es el marcador, con sus letras, y las opciones de los menús
	bool is3dMap = false; // el mapa, entero y en 3D; si no, por plantas
	bool showGhost = true; // ver por dónde iba la mejor partida (ghost.h)
	// Los gráficos.
	int windowWidth = 1280; // de la ventana, cuando no está a pantalla completa
	int windowHeight = 720;
	int resolution = 100;	  // a cuántos píxeles se dibuja el laberinto, de cada cien que ocupa
	int smoothing = 4;		  // muestras por píxel, para que los bordes salgan suaves; 0, ninguna
	bool fullFog = true;	  // la niebla y el gas, con jirones que se mueven; si no, lisos: tapan lo mismo
	bool glow = true;		  // un resplandor alrededor de lo que más brilla (bloom.h)
	bool softFlashes = false; // sin golpes de luz en los disparos, las explosiones, los saltos y las lámparas que fallan
	bool dizzySway = true;	  // con el mareo del gas, la vista se balancea; si no, solo se ve doble
	bool lowHealthBlood = true; // con un solo corazón, sangre en los bordes de la vista, y se oye latir
	int brightness = 5;		  // de 0 a 10; con 5 no se cambia nada
	int fieldOfView = 75;	  // en grados, de arriba abajo; solo es para verlo: en la partida no cambia nada
	bool vsync = true;		  // esperar a la pantalla para enseñar cada fotograma
	int frameLimit = 0;		  // fotogramas por segundo, como mucho; 0, sin límite
	bool showFps = false;
	// Con qué se maneja.
	Controls controls = {};
	bool swapSticks = false; // en el mando, andar con la palanca derecha y mirar con la izquierda
	bool crouchToggle = false; // agacharse con una pulsación y levantarse con otra; si no, mientras se tenga la tecla apretada
	bool aimToggle = false;	   // y lo mismo al mirar de cerca o por la mira
	bool rumble = true;		   // el mando vibra al disparar y con los golpes (rumble.h)
	bool levelMusic = true;	 // si un nivel pide una música, o silencio, hacerle caso; si no, siempre la del estilo elegido
};
// Lo que se puede elegir de lo que no vale cualquier número.
inline constexpr int kResolutions[] = {50, 60, 70, 80, 90, 100, 125, 150};
inline constexpr int kSmoothings[] = {0, 2, 4, 8};
inline constexpr int kFrameLimits[] = {0, 30, 60, 120, 144, 240};
inline constexpr int kNarrowestView = 50;
inline constexpr int kWidestView = 95;
// El que está `step` puestos más allá en una de esas listas. Si `value` no está, se cuenta desde el más parecido.
int stepIn(std::span<const int> choices, int value, int step);

// La calidad: los ajustes que más trabajo dan a la tarjeta gráfica, todos de una vez.
enum class Quality { Low, Medium, High, Custom }; // Custom, cuando no coinciden con ninguna de las otras
inline constexpr int kQualityCount = 3;			  // las que se pueden elegir
const char* nameQuality(Quality quality);
Quality qualityOf(const Settings& settings);
void setQuality(Settings& settings, Quality quality);

struct LevelRecord {
	unsigned stars = 0;	   // suma de Star (session.h)
	double bestSeconds = 0; // 0 si aún no se ha terminado
	unsigned medals = 0;   // suma de Medal
};

// El último laberinto del día terminado (daily.h), y cuántos días seguidos lleva.
struct DailyRecord {
	std::string day; // vacío si aún no ha terminado ninguno
	LevelRecord record;
	int streak = 0;
	int bestStreak = 0;
};

// Con qué nombre se guarda lo hecho en un nivel: `n01`, o `n01-nightmare` si no es la dificultad normal. En los propios, en vez de `n01` va levelIdOf.
std::string recordIdOf(const std::string& levelId, Skill skill);

// Lo que se guarda entre partidas. Es un texto con una cosa por línea, fácil de leer y de arreglar:
//     level n01 7 23.4 4
//     volume 7
struct Progress {
	std::map<std::string, LevelRecord> levels; // por Level::id
	DailyRecord daily;
	std::string player; // el último nombre que se ha puesto (score.h)
	std::string partnerAddress; // la última que se ha escrito para unirse a una partida
	PartyRules party; // cómo se juega en las partidas en compañía que cree
	std::string arena = "ring"; // para jugar todos contra todos: su id (arena.h), kRandomArena o el nombre de uno de sus niveles
	ArenaSize arenaSize = ArenaSize::Medium; // el de las que salen al azar
	std::optional<Descent> descent; // el que está a medias
	Settings settings;
	Skill skill = Skill::Normal; // la de la campaña: cada una tiene sus propias estrellas y sus tiempos
	Difficulty difficulty = Difficulty::Medium; // la de los laberintos al azar
	// Con Difficulty::Custom, cómo los quiere el jugador.
	Level freeMaze = {"libre", "Custom", "", 5, "", false, false, Material::Mixed, 3};

	LevelRecord recordOf(const std::string& levelId) const;
	// La de ese nivel de la campaña, en la dificultad elegida.
	LevelRecord campaignRecordOf(int levelIndex) const;
	// Apunta una partida terminada: suma las estrellas y las medallas, y se queda con el mejor tiempo.
	// Devuelve true si es un récord.
	bool addResult(const std::string& levelId, unsigned stars, double seconds, unsigned medals = 0);
	// Lo mismo, con el laberinto de ese día. Si ya ha terminado el de un día posterior, no cuenta.
	bool addDailyResult(const std::string& day, unsigned stars, double seconds, unsigned medals = 0);
	// Lo hecho en el de ese día: nada, si el último terminado es otro.
	LevelRecord dailyRecordOf(const std::string& day) const;
	// Los días seguidos que lleva, vistos ese día: si ayer no terminó ninguno, ha perdido la cuenta.
	int streakOn(const std::string& day) const;
	// Apunta una partida terminada con trucos: abre el nivel siguiente, pero el tiempo no cuenta.
	void markFinished(const std::string& levelId);
	// Ha llegado a la salida secreta que lleva a ese nivel oculto: desde ahora sale en la lista.
	void markFound(const std::string& levelId);
	bool isFinished(const std::string& levelId) const; // en cualquier dificultad
	// ¿Sale en la lista? Los ocultos, cuando se han encontrado, en cualquier dificultad.
	bool isListed(int levelIndex) const;
	// El primer nivel está siempre abierto; los demás, al terminar el anterior o uno posterior, en cualquier dificultad. Los
	// hechos a mano no cierran el paso: con terminar el generado de antes, basta.
	bool isUnlocked(int levelIndex) const;
	// En un paquete (level_pack.h), dados sus laberintos en orden: hasta cuál se puede llegar. Se abren igual, al terminar el anterior o uno posterior, en
	// cualquier dificultad.
	int lastOpenOf(const std::vector<std::string>& mazeIds) const;
	// Primer nivel sin terminar en la dificultad elegida, o el último si están todos. Los ocultos no cuentan.
	int nextLevel() const;
	int starTotal() const;
	int medalTotal() const;
	int mostStars() const; // las que hay en los niveles que salen en la lista

	std::string toText() const;
	// Las líneas que no entiende se las salta: un fichero estropeado no impide jugar.
	static Progress fromText(const std::string& text);
};

} // namespace meshmaze
