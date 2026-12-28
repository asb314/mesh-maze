#pragma once

#include "app/control_names.h"
#include "core/progress.h"
#include "core/session.h"
#include "core/sign.h"
#include "render/canvas.h"
#include "render/renderer.h"

#include <array>
#include <string>
#include <vector>

namespace meshmaze {

// El marcador: lo que se escribe encima de la partida.

// «1:05», o «1:05.3» con décimas.
std::string formatTime(double seconds, bool withTenths = false);

// El mejor tiempo de un laberinto o, si no lo hay, por qué.
std::string describeRecord(const LevelRecord& record);

// Tres estrellas seguidas, encendidas las que se hayan ganado. `x` es su centro.
void drawStars(Canvas& canvas, unsigned stars, float size, float x, float y);
// Las medallas ganadas, una debajo de otra, cada una siempre en su sitio.
void drawMedals(Canvas& canvas, unsigned medals, float size, float x, float y);

const char* nameSkill(Skill skill);

// «2 vigilantes · 1 araña», o vacío si no hay.
std::string describeGuards(const Blueprint& blueprint);

// Nombre del nivel, vigilantes, reloj, cristales, llaves y, si hay arañas, corazones, en la parte de arriba. Todos contra todos, lo que queda de
// partida y los corazones; los puntos van aparte (versus_hud.h).
void drawStatus(Canvas& canvas, const Session& session, const std::string& title);

// Etiqueta que señala la salida. Si queda fuera de la pantalla, se pega al borde.
// El destello de un teletransporte: la pantalla se aclara un momento.
void drawJumpFlash(Canvas& canvas, const Session& session, bool isSoft);

// Lo que se está calentando: un resplandor que sube desde abajo.
void drawHeat(Canvas& canvas, const Session& session);
// Bajo el agua, y al salir hasta que respira: el velo azul y el aire que le queda.
void drawAir(Canvas& canvas, const Session& session);

// Lo que se señala con una etiqueta y una flecha, aunque haya paredes en medio.
struct Label {
	std::string name;
	Vec3 body; // su centro
	Rgba color;
	bool isEnemy = false; // su etiqueta no se aclara al apuntarle: dice lo que está haciendo
};

// La salida o, mientras falten, el ídolo o las personas a las que hay que rescatar.
void addGoal(std::vector<Label>& labels, const Session& session);
// Las demás personas, si juegan varias: para no perderse de vista.
void addPartners(std::vector<Label>& labels, const Session& session, const std::vector<std::string>& names, double blend);
// Los vigilantes que van a por el jugador, en rojo; en naranja, los que lo buscan o han oído un disparo.
void addGuards(std::vector<Label>& labels, const Session& session);
// Si dos etiquetas se tapan, se aparta la que va detrás en la lista (ver marks.h).
void drawLabels(Canvas& canvas, const Session& session, const Camera& camera, const std::vector<Label>& labels);
// Debajo de la flecha del truco, a qué lleva y a cuántos pasos está: «llave violeta · a 7 pasos». `way` es el camino de la
// pista, y `aim`, hacia dónde señala. Y de qué color es.
void drawArrowLabel(Canvas& canvas, const Session& session, const std::vector<int>& way, const Vec3& aim);
Rgba arrowColor(const Session& session, const std::vector<int>& way);
// Cómo cambian la vista los poderes, y cuánto les queda.
void drawPowers(Canvas& canvas, const Session& session);
// Lo que le queda a un jefe, arriba, desde que ha visto al jugador.
void drawBossBar(Canvas& canvas, const Session& session);
// En los últimos segundos de la cuenta atrás, o de un todos contra todos, los bordes de la pantalla laten en rojo.
void drawEscapeAlarm(Canvas& canvas, const Session& session);

// Las teclas de moverse, encendidas las que llevan a algún sitio: en blanco si aún no se ha pasado
// por ahí y en verde si ya sí. La que da a una puerta cerrada va hueca, con el borde de su color. Durante una pista, la del
// camino bueno se enciende en dorado.
// `hint` es el camino de la pista, vacío si no se enseña; `labels`, lo que pone en cada tecla (ver moveLabels).
void drawKeyLights(Canvas& canvas, const Session& session, const std::vector<int>& hint, const std::array<std::string, 6>& labels);

// Nombres de las seis teclas de moverse, o sus equivalentes en el mando: adelante, izquierda, atrás,
// derecha, subir y bajar.
std::array<std::string, 6> moveLabels(const ControlNames& names);

// La barra de herramientas, abajo a la derecha: linterna, mapa, pista y vista de las paredes, en el orden de las teclas
// 1 a 4. La linterna sale encendida, apagada o, si aún hay que encontrarla, casi borrada. Encima avisa de si se está a
// salvo de los vigilantes en la oscuridad.
void drawTools(Canvas& canvas, const Session& session, WallView view, const std::array<std::string, 5>& labels);
std::array<std::string, 5> toolLabels(const ControlNames& names);

// Las armas que lleva y su munición, abajo a la izquierda, con la que tiene en la mano encendida; a su lado, las botellas. Y el
// punto de mira, que con la vista acercada abarca más. `labels` son las teclas de disparar, de cambiar de arma y de lanzar una botella.
void drawWeapons(Canvas& canvas, const Session& session, const std::array<std::string, 3>& labels, const Camera& camera);
std::array<std::string, 3> weaponLabels(const ControlNames& names);

// Una frase en una caja, centrada. `y` es su borde de arriba y `opacity` va de 0 a 1.
void drawNotice(Canvas& canvas, const std::string& text, float y, float opacity = 1);
// Lo que pone en un cartel, en las líneas que hagan falta, sobre un fondo como el suyo que acaba en `bottom`. Devuelve dónde empieza.
float drawSign(Canvas& canvas, SignKind kind, const std::string& text, float bottom, float opacity = 1);
// Lo mismo, un mensaje de un disparador.
float drawMessage(Canvas& canvas, const std::string& text, float bottom, float opacity = 1);

// La barra de ver una grabación, abajo: por dónde va, a qué velocidad y las teclas.
struct ReplayStatus {
	double seconds = 0;
	double length = 0;
	bool isStopped = false;
	std::string speed;
	std::string keys;
};
void drawReplayBar(Canvas& canvas, const ReplayStatus& status);

// La forma de esa puerta (Lock::color), que tiene cada una además de su color: un círculo, un triángulo o un cuadrado. Ocupan lo mismo.
void drawLockShape(Canvas& canvas, float x, float y, float radius, int lock, const Rgba& color);
// Lo que abre esa puerta: una llave tumbada, una palanca, con un reloj al lado si es con tiempo, o una diana. Mide 30 unidades de largo por
// `size`. `x` es su izquierda e `y`, su centro.
void drawLockIcon(Canvas& canvas, float x, float y, int lock, const Rgba& color, bool isLever, bool isTimed, bool isTarget, float size = 1);
// Igual de larga, un arma o una caja de munición.
void drawItemIcon(Canvas& canvas, float x, float y, ItemKind kind, const Rgba& color, float size = 1);

} // namespace meshmaze
