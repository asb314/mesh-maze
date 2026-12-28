#pragma once

#include <string>

namespace meshmaze {

// Lo que se escribe con el teclado. En UTF-8 una letra puede ocupar varios bytes.

inline constexpr int kLongestName = 16; // el de quien juega, en letras

// ¿Empieza una letra en este byte?
bool startsLetter(char byte);
void removeLastLetter(std::string& text);
// Un nombre listo para guardar en una línea de texto: sin espacios de sobra ni saltos, y sin pasar de esas letras.
std::string cleanName(const std::string& name, int longest = kLongestName);

} // namespace meshmaze
