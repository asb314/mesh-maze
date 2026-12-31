#pragma once

#include "core/look.h"

#include <array>

namespace meshmaze {

// Desde dónde se dibuja, y hacia dónde.
struct Camera {
	Vec3 eye = {0, 0, 0};
	Look look;
	double zoom = 1; // con 2 se ve el doble de cerca, y la mitad de lo de alrededor
	double roll = 0; // lo que se inclina hacia la derecha, en radianes
};

// Sus tres flechas, contando lo que se inclina.
Basis axesOf(const Camera& camera);

// Lo que se ve hacia arriba desde el centro de la pantalla, a una celda de distancia.
double halfViewOf(const Camera& camera);

// Solo se dibuja lo que está entre estas dos distancias.
inline constexpr double kNear = 0.02;
inline constexpr double kFar = 200;

// Matriz de 4 × 4 que lleva un punto del laberinto a la pantalla.
using Matrix = std::array<float, 16>;

// Junta en una sola matriz la posición de la cámara, hacia dónde mira y la perspectiva. `aspect` es lo ancha que es la vista
// respecto a lo alta.
Matrix viewProjectionOf(const Camera& camera, double aspect);

// La cambia para que lo más cercano que se dibuje sea ese plano: de lo que hay en esa cámara, solo lo que queda al lado `side` (1 o -1) de
// `place`, en ese eje. La cámara tiene que estar al otro lado.
void clipAt(Matrix& matrix, const Camera& camera, double aspect, int axis, int side, double place);

// Por dónde se corta lo que se dibuja, para ver lo que hay dentro: de ahí en adelante, en ese eje, no se dibuja nada.
struct Cut {
	int axis = 1;
	double place = 0;
};

// En qué punto de la pantalla cae un punto del laberinto: x e y, de -1 a 1, y la distancia hacia delante,
// que es negativa si está detrás de la cámara.
Vec3 projectPoint(const Matrix& viewProjection, const Vec3& point);

// Un trozo de la ventana, en píxeles. `bottom` se cuenta desde abajo, como en OpenGL.
struct Viewport {
	int left = 0;
	int bottom = 0;
	int width = 1;
	int height = 1;

	bool operator==(const Viewport&) const = default;
};

} // namespace meshmaze
