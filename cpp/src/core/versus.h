#pragma once

#include "core/weapon.h"

namespace meshmaze {

// Cómo juegan varias personas. Lo elige quien ha creado la partida, y va con el laberinto a los demás ordenadores.
//
// Todos contra todos es el «deathmatch» de DOOM. Quien derriba a otra persona gana un punto; quien cae por su culpa, o por la del
// laberinto, lo pierde. Se vuelve enseguida, lejos de las demás y con una pistola. Lo que se coge del suelo vuelve a salir al rato.
struct PartyRules {
	bool hasFriendlyFire = true; // cuando juegan juntas: lo que dispara una también hiere a las demás
	bool isVersus = false;		 // todos contra todos
	int goal = 10;				 // gana quien llegue a estos puntos...
	int minutes = 10;			 // ...o quien más tenga pasado este tiempo; 0, sin límite. Con un empate, se sigue hasta que alguien puntúe
	int round = 0;				 // cuál de las partidas es: al repetir la misma arena, no se aparece donde la otra vez

	bool operator==(const PartyRules&) const = default;
};
// Lo que se puede elegir.
inline constexpr int kGoals[] = {5, 10, 15, 20, 30};
inline constexpr int kMinutes[] = {0, 5, 10, 15, 20};

inline constexpr int kVersusHearts = 5; // más que contra los vigilantes: aquí hieren todos los disparos
// Entre un corazón perdido y el siguiente. Es menos que jugando juntas (ver Session::shootPartner): si no, todas las armas serían igual de lentas.
inline constexpr double kVersusTruce = 0.3;
inline constexpr int kDeadliestShot = 3;	// los que se pierden, como mucho, con un solo disparo
inline constexpr double kShieldSeconds = 2; // al aparecer no se le puede hacer daño, hasta que dispare
inline constexpr double kBlameSeconds = 5;	// quien la ha herido hace menos que esto gana el punto, aunque la remate el laberinto
inline constexpr double kFallSeconds = 6;	// lo que se recuerda cada caída, para contarla en la pantalla

// Alguien ha caído.
struct Fall {
	int victim = 0;
	int culprit = 0;				   // quien la ha derribado, o ella misma
	ItemKind weapon = ItemKind::Pistol; // y con qué: un arma o un barril
	double age = 0;					   // en segundos
};

// Lo que tarda en volver a salir algo que ha cogido alguien.
inline double secondsToReturn(ItemKind kind) {
	return isWeapon(kind) ? 15 : isPower(kind) || kind == ItemKind::Heart ? 45 : 20;
}
inline constexpr double kBarrelReturn = 30; // y un barril que ha reventado

} // namespace meshmaze
