#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

// Lee un fichero de texto entero. Nada si no existe o si es demasiado grande para ser de este juego.
std::optional<std::string> loadText(const std::string& path, std::uint64_t maxBytes = 1024 * 1024);

// Lo escribe aparte y luego le cambia el nombre: si se va la luz a medias, lo que había sigue entero.
bool saveText(const std::string& path, const std::string& text);

// Lo que no es texto. Si no hay nada que escribir, no lo crea.
bool saveBytes(const std::string& path, const std::vector<std::uint8_t>& bytes);

// La carpeta de un fichero, con su barra; vacía si es la actual.
std::string folderOf(const std::string& path);

// Las carpetas de los niveles y de las grabaciones. La ruta acaba en barra; vacía, no hay carpeta.
// Todos sus ficheros que acaban así, sin los de las carpetas de dentro.
std::vector<std::string> listFiles(const std::string& folder, const std::string& ending = ".txt");
// Dónde guardar uno nuevo: «nombre.txt» o, si ya está, «nombre-2.txt».
std::string findFreePath(const std::string& folder, const std::string& name, const std::string& ending = ".txt");
// La enseña en el explorador de archivos.
void openFolder(const std::string& folder);

} // namespace meshmaze
