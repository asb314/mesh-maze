#pragma once

#include "core/blueprint.h"

#include <vector>

namespace meshmaze {

// Los techos con forma (Blueprint::ceilings): vigas, arcos o una bóveda. Son solo adorno: ni cambian por dónde se pasa ni tapan un disparo. Por eso
// ninguno baja hasta donde pueden llegar los ojos del jugador, ni de pie, ni saltando, ni volando, ni subido a una tarima.
inline constexpr double kBeamDepth = 0.07;
inline constexpr double kBeamPlaces[] = {0.25, 0.75}; // dos por celda, para que la lámpara quede entre ellas
inline constexpr double kRibHalf = 0.045;			  // medio ancho de un arco

// ¿Puede llevar una el techo de esa celda? Bajo techo y con techo: ni con una subida, ni debajo de lo alto de una sala, ni con una prensa o en un
// pasadizo bajo. Lo más alto de una sala sí puede, aunque solo sea aire.
bool fitsCeilingShape(const Blueprint& blueprint, int cell);
bool hasCeilingShapes(const Blueprint& blueprint);

// Un arco, en el paso de una celda a otra. Los de una bóveda son sus nervios; los demás van de pared a pared, aunque haya varias celdas entre ellas.
struct CeilingArch {
	int cell = 0;
	int direction = East; // East o South
	bool isVaulted = false;
	int span = 1;  // celdas que cruza
	int place = 0; // y cuál es esta, desde el oeste o desde el norte
	bool hasRaise = false; // si pasa por encima de un suelo elevado, es más abierto
	// ¿Lleva una pilastra en cada punta? Si ahí hay una pared, y no se mueve.
	bool hasLowPilaster = false;
	bool hasHighPilaster = false;
};

// Dónde va cada cosa, según las paredes que haya alrededor.
class CeilingPlan {
public:
	explicit CeilingPlan(const Blueprint& plan);

	// Hacia dónde es más largo el pasillo o la habitación, East o South. Las vigas y los arcos lo cruzan.
	int runOf(int cell) const;
	bool isWall(int cell, int direction) const; // ¿hay una pared entera?
	// La altura de la bóveda sobre el suelo de la planta, en un punto de la celda. Baja hacia las paredes y hacia las esquinas, y donde se cruzan dos
	// pasillos se cruzan sus bóvedas.
	double vaultAt(int cell, double x, double z) const;
	std::vector<CeilingArch> listArches() const;
	// La de un arco por debajo; `along` va de 0 a 1 por su celda, hacia el este o hacia el sur.
	double archAt(const CeilingArch& arch, double along) const;

private:
	bool isPassage(int cell, int direction) const; // ¿se pasa, o se ve, por ahí? También por una puerta, si no es secreta
	bool isDoorway(int cell, int direction) const;
	int countRun(int cell, int direction, bool stopsAtNarrow) const;
	// La esquina de las celdas: x y z son los de la celda que tiene al sureste.
	bool hasSupport(int x, int floor, int z) const;
	bool hasPendant(int x, int floor, int z) const;
	bool hasPilaster(int x, int floor, int z) const;

	const Blueprint& m_plan;
	std::vector<std::uint8_t> m_airs;
};

} // namespace meshmaze
