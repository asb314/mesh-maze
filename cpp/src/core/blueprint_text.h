#pragma once

#include "core/blueprint.h"

#include <optional>
#include <string>

namespace meshmaze {

// Los niveles propios se guardan como texto, dibujados planta a planta, para poder leerlos, retocarlos en
// cualquier editor y compartirlos:
//
//     mesh-maze 1
//     nombre: Dos plantas
//     gravedad: sí
//     vigilante 1: ronda 3,1,2 1,1,2
//
//     planta 1
//     +---+---+---+
//     |I ^| *     |
//     +   +---+-A-+
//     |     1 | a |
//     +---+---+---+
//
//     paredes 1
//     LLP
//     LPP
//
// Cada celda ocupa tres letras, en cualquier orden: lo que hay en ella, el vigilante y si se puede subir.
// La leyenda completa va en cada fichero, como comentario.
std::string writeBlueprint(const Blueprint& blueprint);

// Lo contrario. Si el texto está mal, no devuelve nada y en `error` queda qué pasa y en qué línea.
std::optional<Blueprint> readBlueprint(const std::string& text, std::string& error);

// Un nombre de fichero para un nivel: letras sin acentos, números y guiones.
std::string makeFileName(const std::string& levelName);

// Identifica un nivel por lo que tiene dentro, sin contar el nombre ni el consejo: si se cambia algo, es
// otro nivel y su récord empieza de cero.
std::string levelIdOf(const Blueprint& blueprint);

// Un nivel pequeño con un poco de todo, para ver cómo son los ficheros.
extern const char* const kExampleLevel;

} // namespace meshmaze
