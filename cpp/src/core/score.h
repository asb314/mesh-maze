#pragma once

#include "core/session.h"
#include "core/skill.h"

#include <map>
#include <string>
#include <vector>

namespace meshmaze {

// Los puntos, como en las máquinas recreativas: al acabar un laberinto se escribe el nombre, y a la tabla. No son cuentas ni
// llevan contraseña: un nombre es solo eso.
struct Score {
	std::string player;
	int points = 0;
	double seconds = 0;
	Skill skill = Skill::Normal;
	std::string date;

	bool operator==(const Score&) const = default;
};

inline constexpr int kMostScores = 10; // en la tabla de cada laberinto

// Los de una partida acabada sin trucos. `medals`, los retos que ha ganado de los que cuentan ahí. Aguantando oleadas, los que se han ganado
// en ella (horde.h); y en un descenso, los de todos los pisos (descent.h).
int pointsOf(const Session& session, unsigned medals);

// Las tablas de todos los laberintos. Se guardan en un texto, con una línea por puntuación:
//     score n01 3250 21.40 normal 2026-12-26 Ana
class ScoreTable {
public:
	// Los de un laberinto, de más a menos. `maze` es Level::id o lo que diga App::scoreMaze.
	const std::vector<Score>& scoresOf(const std::string& maze) const;
	// En qué puesto quedaría, desde 0; o -1 si no entra. Con los mismos puntos gana el más rápido y, si no, quien llegó antes.
	int placeOf(const std::string& maze, const Score& score) const;
	// Lo pone en su sitio. Los laberintos de otros días se olvidan al apuntar uno del día.
	void add(const std::string& maze, const Score& score);
	// Los nombres que hay, sin repetir y por orden alfabético.
	std::vector<std::string> players() const;

	// Lo de cada nombre en toda la campaña: su mejor puntuación de cada laberinto, sumadas.
	struct Total {
		std::string player;
		int points = 0;
		int mazes = 0;
	};
	std::vector<Total> totals() const; // de más a menos

	std::string toText() const;
	static ScoreTable fromText(const std::string& text);

private:
	std::map<std::string, std::vector<Score>> m_scores;
};

// Con qué nombre van en la tabla los del laberinto de ese día.
std::string dailyMaze(const std::string& day);

} // namespace meshmaze
