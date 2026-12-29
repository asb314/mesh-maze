#pragma once

#include "core/blueprint.h"

#include <optional>
#include <string>

namespace meshmaze {

// Los niveles propios se guardan como texto, dibujados planta a planta, para poder leerlos, retocarlos en
// cualquier editor y compartirlos:
//
//     mesh-maze 1
//     name: Two floors
//     author: Ana
//     gravity: yes
//     guard 1: route 3,1,2 1,1,2
//
//     floor 1
//     +---+---+---+
//     |S ^| *     |
//     +   +---+-A-+
//     |     1 | a |
//     +---+---+---+
//
//     walls 1
//     BBS
//     BSS
//
//     lights 1
//     ..x
//     .-x
//
//     objects
//     picture 1,1,2 west 3
//
// Cada celda ocupa tres letras, en cualquier orden: lo que hay en ella, el vigilante y si se puede subir.
// La leyenda completa va en cada fichero, como comentario. Las luces solo se escriben si hay sitios a oscuras, y los
// objetos, si se han puesto a mano. Los ficheros están siempre en inglés, sea cual
// sea el idioma del juego, para poder compartirlos.
std::string writeBlueprint(const Blueprint& blueprint);

inline constexpr const char* kLevelHeader = "mesh-maze 1"; // cómo empieza

// Lo contrario. Si el texto está mal, no devuelve nada y en `error` queda qué pasa y en qué línea.
std::optional<Blueprint> readBlueprint(const std::string& text, std::string& error);

// Un nombre de fichero para un nivel: letras sin acentos, números y guiones.
std::string makeFileName(const std::string& levelName);

// Identifica un nivel por lo que tiene dentro, sin contar el nombre, ni quién lo ha hecho, ni el consejo, ni la dificultad: si se cambia algo, es
// otro nivel y su récord empieza de cero.
std::string levelIdOf(const Blueprint& blueprint);

// Un nivel pequeño con un poco de todo, para ver cómo son los ficheros.
extern const char* const kExampleLevel;

} // namespace meshmaze
