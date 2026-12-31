#pragma once

#include "core/blueprint.h"

#include <optional>
#include <string>

namespace meshmaze {

// Los ficheros de quien juega que usan tanto el juego como el editor.

// El del progreso, que también lleva los ajustes, si no se dice otro. En Windows está dentro de %APPDATA%. Vacío si no se puede guardar nada.
std::string findProgressFile();

// La carpeta de «Mis niveles», que está al lado del progreso. Acaba en barra; vacía, si no se guarda nada.
std::string levelFolderOf(const std::string& progressPath);

// Los niveles que vienen con el juego, en la carpeta `levels` de al lado de los programas: una copia de los de la campaña, para verlos con
// el editor, y los de regalo (`extra`), que salen con los propios. No se cambian ahí: con la versión siguiente se perderían.
std::string extraLevelFolder(); // acaba en barra
bool isBundledLevel(const std::string& path);

// Un nivel, de su fichero (ver core/blueprint_text.h). Vacío si no se puede leer; `error` dice por qué, y en qué línea.
std::optional<Blueprint> loadLevel(const std::string& path, std::string& error);

bool saveLevel(const Blueprint& blueprint, const std::string& path);

// Lo guarda en esa carpeta, en un fichero nuevo que se llama como él. Devuelve dónde queda, o vacío si no se ha podido.
std::string saveNewLevel(const Blueprint& blueprint, const std::string& folder);

} // namespace meshmaze
