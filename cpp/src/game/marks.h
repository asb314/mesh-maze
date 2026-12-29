#pragma once

#include "render/camera.h"

#include <vector>

namespace meshmaze {

// Dónde va, en la pantalla, la etiqueta de algo que se señala: la salida, un vigilante o una de las personas con las que se juega. Aquí solo
// se echan las cuentas; las dibuja drawLabels (hud.h).
//
// Si se tiene delante, la etiqueta va encima y lo señala. Si no, se pega al borde del lado hacia el que hay que girar, y su
// flecha apunta hacia allí: a la derecha, a la derecha; detrás, abajo. Las medidas son las de Canvas: la pantalla mide 720 de alto.
struct Mark {
	float x = 0; // el centro de la etiqueta
	float y = 0;
	float width = 0;
	bool isAhead = false; // se tiene delante, aunque haya una pared en medio
	float aimX = 0;		  // hacia dónde señala la flecha: mide uno en total
	float aimY = 1;
};

inline constexpr float kMarkHeight = 24;
inline constexpr float kMarkArrow = 10; // de su centro a la punta

// `body` es el centro de lo que se señala; `screenWidth`, lo ancha que es la pantalla, y `width`, la etiqueta.
Mark placeMark(const Camera& camera, float screenWidth, const Vec3& body, float width);

// Aparta las que se tapan, para que se lean todas. Las primeras se quedan donde están.
void spreadMarks(std::vector<Mark>& marks, float screenWidth);

} // namespace meshmaze
