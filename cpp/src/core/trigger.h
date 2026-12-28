#pragma once

#include "core/light.h"
#include "core/maze.h"
#include "core/soundscape.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace meshmaze {

struct Blueprint;

// Los disparadores, como los de los editores de DOOM y de Quake: cuando pasa algo en una celda, pasa otra cosa, ahí o en otro sitio. Los pone
// quien hace el nivel, no se ven, y cada uno salta una sola vez.

// Cuándo: alguien entra en la celda, coge lo que hay en ella (o tira de su palanca), o cae el vigilante que empieza ahí.
enum class Cause : std::uint8_t { Step, Take, Fall }; // en el orden de sus nombres, en blueprint_text.cpp
inline constexpr int kCauseCount = 3;

// Y qué: se abre una pared de las que se abren solas (ambush.h), baja otra en un paso abierto, sube o baja el agua (flood.h), cambia la luz de
// un sitio, sale un vigilante que hasta entonces no estaba, suena algo o se lee un mensaje.
enum class Effect : std::uint8_t { Open, Close, Flood, Drain, Light, Appear, Ring, Say }; // también en el orden de sus nombres
inline constexpr int kEffectCount = 8;
// ¿Actúa sobre una pared? Entonces hace falta el lado de la celda, además de la celda.
inline bool movesWall(Effect effect) { return effect == Effect::Open || effect == Effect::Close; }
// ¿Cambia por dónde se puede ir? Al buscar el camino, cada uno cuenta como una puerta de color.
inline bool changesWay(Effect effect) { return movesWall(effect) || effect == Effect::Drain; }

const char* nameCause(Cause cause);
const char* nameEffect(Effect effect);

struct TriggerPlan {
	Cause cause = Cause::Step;
	int cell = 0;
	Effect effect = Effect::Open;
	int target = 0;		  // la celda de lo que pasa; la de un mensaje es la misma, y con Flood y Drain, hasta qué planta sube o baja el agua
	int direction = East; // con Open y Close, en qué lado de `target` está la pared, dicho como en doorAt
	int seconds = 0;	  // con Flood y Drain, lo que tarda en llenarse o en vaciarse cada planta
	Light light = Light::Lit; // con Light, la que queda
	Noise noise = Noise::None; // con Ring
	std::string text = {};	   // con Say

	bool operator==(const TriggerPlan&) const = default;
};
inline constexpr int kMaxTriggers = 40;
inline constexpr int kMaxWayTriggers = 6; // los que cambian por dónde se puede ir (changesWay)
inline constexpr int kLongestMessage = 160; // en letras

// ¿Puede pasar eso en esa celda? Hace falta que haya algo que coger, o un vigilante.
bool fitsCause(const Blueprint& blueprint, Cause cause, int cell);
// ¿Puede bajar una pared en ese lado de esa celda? En un paso abierto entre dos celdas de la misma planta, sin puerta ni plataforma que pase.
bool fitsShutter(const Blueprint& blueprint, int cell, int direction);
// Las celdas a las que les cambia la luz el que apunta a esa: las de su planta que se comunican sin puertas y tienen la misma luz que ella en
// el plano. Al aire libre no manda ninguna lámpara: ahí, ninguna.
std::vector<int> listRelit(const Blueprint& blueprint, int cell);
// ¿Tiene todo lo que nombra? El sitio, y la pared, el agua o el vigilante.
bool fitsTrigger(const Blueprint& blueprint, const TriggerPlan& trigger);
// ¿Cabe uno más? No, si ya hay muchos, de todos o de los que cambian el camino, o si a esa pared ya la mueve otro.
bool hasRoomFor(const Blueprint& blueprint, const TriggerPlan& trigger);

// El que abre la pared de ese lado de esa celda, dicho como en doorAt; o nullptr. Y el que la cierra.
const TriggerPlan* findOpener(const Blueprint& blueprint, int cell, int direction);
const TriggerPlan* findCloser(const Blueprint& blueprint, int cell, int direction);
// ¿Seguro que salta, si se llega a su celda? A un vigilante no siempre se lo puede derribar.
inline bool isSure(const TriggerPlan& trigger) { return trigger.cause != Cause::Fall; }
// ¿Espera el vigilante de esa celda a que lo llame uno?
bool isAwaited(const Blueprint& blueprint, int guardCell);

// Uno durante la partida.
struct Trigger {
	TriggerPlan plan;
	bool isSprung = false;
	double age = 0; // segundos desde que ha saltado
};

// Una pared que baja cuando salta el suyo. Espera, casi abajo, a que no haya nadie en medio, y no encierra a nadie: si alguien se quedase sin
// forma de salir, no termina de bajar. Al volver alguien al inicio, sube otra vez.
struct Shutter {
	int cell = 0;
	int direction = East;
	std::size_t trigger = 0; // cuál la cierra, de los de la partida
	double openness = 1;	 // de 0 a 1, como la de una puerta secreta
	bool isShut = false;	 // ya no se cabe por debajo
	double wait = 0;		 // lo que falta para volver a mirar si encierra a alguien
};

// Lo que dura un mensaje en la pantalla: lo que se tarda en leerlo.
double messageSeconds(const std::string& text);

} // namespace meshmaze
