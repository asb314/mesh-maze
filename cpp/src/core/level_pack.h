#pragma once

#include "core/blueprint.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

inline constexpr int kMostPackMazes = 100; // los mismos que en la campaña
inline constexpr int kLongestPackTitle = 30; // en letras
inline constexpr std::size_t kLargestPack = 8 * 1024 * 1024; // en bytes

// Un paquete: varios laberintos que se juegan en orden, como una campaña aparte. Es la idea de los WAD de DOOM, pero en un ZIP normal y
// corriente, que se puede abrir y cambiar con el explorador de archivos:
//
//     pack.txt				el título y quién lo ha hecho
//     01 the-cellar.txt	los laberintos, cada uno como en su fichero (blueprint_text.h), por orden de nombre
//     02 the-tower.txt
//
// También vale un ZIP hecho a mano que solo lleve laberintos.
struct LevelPack {
	std::string title;
	std::string author;
	std::vector<Blueprint> mazes;
};

std::string writePack(const LevelPack& pack);

// ¿Tiene pinta de ser un ZIP?
bool isPack(const std::string& bytes);

// Si está mal, o si alguno de sus laberintos no se puede leer o terminar, no devuelve nada, y en `error` queda por qué. El título puede venir vacío.
std::optional<LevelPack> readPack(const std::string& bytes, std::string& error);

// ¿Va un nombre antes que otro? Con los números por su valor: «2 patio» va antes que «10 torre».
bool isNameBefore(const std::string& a, const std::string& b);

// Lo que identifica a cada laberinto, en orden (ver levelIdOf). Con eso se guardan sus récords: son los mismos que si está suelto.
std::vector<std::string> mazeIdsOf(const LevelPack& pack);

} // namespace meshmaze
