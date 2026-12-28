#pragma once

#include "core/blueprint.h"

#include <cstddef>
#include <optional>
#include <string>

namespace meshmaze {

// Un nivel para mandarlo en un mensaje: el texto de su fichero, sin los comentarios, comprimido y escrito solo con letras y números,
// en una línea. Así no lo estropean los programas de mensajes, que quitan espacios y parten las líneas:
//
//     [MESH-MAZE:eNptkMEKwjAMhu97ihzVMeh...]
//
// Lo que llega de fuera puede ser cualquier cosa: solo es texto, no se le hace caso si es demasiado grande, y pasa por las mismas
// comprobaciones que un fichero.

inline constexpr std::size_t kLongestLevelText = 1024 * 1024; // el laberinto más grande ocupa mucho menos

std::string writeLevelCode(const Blueprint& blueprint);

// El nivel que hay en un texto: uno de esos, aunque lleve más cosas alrededor, o el de un fichero tal cual. Si no lo hay o está mal,
// no devuelve nada, y en `error` queda por qué.
std::optional<Blueprint> readLevelCode(const std::string& text, std::string& error);

} // namespace meshmaze
