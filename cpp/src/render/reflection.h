#pragma once

#include "core/blueprint.h"
#include "core/maze.h"
#include "core/prop.h"
#include "render/camera.h"

#include <array>
#include <vector>

namespace meshmaze {

// Los reflejos. Lo que se ve en un espejo es lo mismo que vería un ojo metido al otro lado, a la misma distancia del cristal.
// Así se dibujan: el laberinto otra vez, desde ese ojo, en una imagen aparte que luego se pega en el cristal. Un charco es un
// espejo tumbado.

// El cristal de un espejo o el agua de un charco: un rectángulo que mira a lo largo de un eje.
struct Mirror {
	Vec3 center = {0, 0, 0};
	int axis = 2;
	double side = 1; // hacia dónde mira: 1, hacia donde crece el eje; -1, al revés
	double halfAlong = 0; // la mitad de lo que mide a lo largo: en z si el eje es x y, si no, en x
	double halfAcross = 0; // y a lo alto o, en el suelo, en z
	bool isWater = false;
	bool isPond = false;  // la celda entera de un estanque
	bool isToxic = false; // y de agua tóxica
	std::array<Vec3, 4> bends = {}; // en un estanque de paredes torcidas, lo que se aparta cada esquina: noroeste, noreste, suroeste y sureste
	std::array<bool, 4> shores = {}; // en qué lados se acaba, en el orden East, West, South, North
	bool isOval = false;
	bool isBroken = false;
	int variant = 0;  // cuál de los de su clase: cambia la forma de un charco
	double light = 1; // la que hay en su celda
	bool isInSight = false; // no hay nada entre él y el jugador
};
Mirror mirrorOf(const Maze& layout, const Prop& prop);

// El agua de la celda de un estanque. Se acaba donde se pueda pasar a una celda que no la tiene; en lo demás llega a la pared.
// `rise`: cuánto ha subido el agua, de 0 a 1.
Mirror pondIn(const Maze& layout, const std::vector<Water>& waters, int cell, double rise = 0);

// El punto del cristal que está a esa parte (de -1 a 1) de su centro, a lo largo y a lo alto.
Vec3 pointOn(const Mirror& mirror, double along, double across);

// Lo que separa un punto del plano del espejo. Detrás de él, negativo.
double distanceTo(const Mirror& mirror, const Vec3& point);

// Al otro lado del espejo: el punto, y el ojo con su mirada.
Vec3 reflectPoint(const Mirror& mirror, const Vec3& point);
Camera reflectCamera(const Mirror& mirror, const Camera& camera);

// La matriz para dibujar lo reflejado. Cada punto cae donde caería su reflejo visto por la cámara de verdad, así que la imagen
// encaja en el cristal sin más. No dibuja lo que hay detrás del espejo, que quedaría en medio.
Matrix reflectedViewProjection(const Mirror& mirror, const Camera& camera, double aspect);

// Los reflejos que hay que dibujar en un fotograma, del más cercano al más lejano. Los espejos que están en el mismo plano, como
// los charcos de una misma planta, comparten uno.
struct Reflection {
	std::vector<int> mirrors; // cuáles son, por su número en la lista
	Viewport zone;			  // el trozo de pantalla que ocupan entre todos
};
inline constexpr int kMostReflections = 3;
std::vector<Reflection> listReflections(const std::vector<Mirror>& mirrors, const Camera& camera, const Viewport& view);

} // namespace meshmaze
