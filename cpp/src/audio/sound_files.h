#pragma once

#include <span>
#include <string_view>

namespace meshmaze {

// El contenido de assets/sounds/<name>.wav, que va dentro del programa. Vacío si no existe. Lo escribe
// cmake/embed_files.cmake al compilar.
std::span<const unsigned char> findSoundFile(std::string_view name);

} // namespace meshmaze
