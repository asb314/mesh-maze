#pragma once

#include <optional>
#include <string>

namespace meshmaze {

// Lee un fichero de texto entero. Nada si no existe o si es demasiado grande para ser de este juego.
std::optional<std::string> loadText(const std::string& path);

// Lo escribe aparte y luego le cambia el nombre: si se va la luz a medias, lo que había sigue entero.
bool saveText(const std::string& path, const std::string& text);

} // namespace meshmaze
