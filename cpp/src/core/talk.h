#pragma once

#include "core/hearing.h"
#include "core/session.h"

#include <optional>
#include <string>
#include <vector>

namespace meshmaze {

// Lo que dicen las personas del laberinto: el amigo del jugador, los exploradores, las que hay que rescatar y las que se esconden. Cada frase está
// grabada en los dos idiomas (assets/sounds) y, a la vez, sale escrita.
enum class Phrase {
	FriendHere, FriendJoined, FriendCareful, FriendListen, FriendGo, FriendReady, FriendAgain, FriendSecret, FriendWin,
	ExplorerWay, ExplorerGo,
	SurvivorHere, SurvivorJoined, SurvivorAll, SurvivorScared, SurvivorWin,
	BystanderHide, BystanderHelp,
};
inline constexpr int kPhraseCount = 18;
enum class Speaker { Friend, Explorer, Survivor, Bystander };

const char* phraseText(Phrase phrase); // en el idioma del jugador
std::string phraseFile(Phrase phrase); // su grabación en ese idioma: "es_friend_here"
Speaker speakerOf(Phrase phrase);

// A cuántos pasos llaman al jugador el amigo y las personas atrapadas, mientras lo esperan.
inline constexpr int kFriendCall = 7;

struct Speech {
	Phrase phrase = Phrase::FriendHere;
	Hearing hearing; // por dónde se oye
};

// Decide quién habla y cuándo. Mira la partida desde fuera, sin cambiarla.
class Talk {
public:
	// Hay que llamarla en cada fotograma, con lo que acaba de pasar. Devuelve la frase que empieza ahora, si la hay.
	std::optional<Speech> listen(const Session& session, const std::vector<GameEvent>& events, double seconds);

private:
	std::optional<Speech> hearFriend(const Session& session, const std::vector<GameEvent>& events);
	std::optional<Speech> hearSurvivors(const Session& session, const std::vector<GameEvent>& events);
	std::optional<Speech> hearBystanders(const Session& session, const std::vector<GameEvent>& events);
	std::optional<Speech> hearExplorers(const Session& session);

	// Segundos que faltan para poder decir algo más, para volver a llamar, para otro aviso, para que hable otro explorador y para otro grito de
	// socorro. Y para que alguien escondido vuelva a pedir silencio.
	double m_silence = 0;
	double m_callWait = 0;
	double m_warningWait = 0;
	double m_explorerWait = 0;
	double m_helpWait = 0;
	double m_hushWait = 0;
	bool m_wasNear = false;	 // ya había un vigilante cerca
	bool m_isReloading = false;
	bool m_wasGuided = false; // ya había un explorador señalando
	int m_warnings = 0;		 // los avisos y las indicaciones se van turnando
	int m_directions = 0;
};

} // namespace meshmaze
