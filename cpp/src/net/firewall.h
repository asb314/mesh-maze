#pragma once

namespace meshmaze {

// Lo que hará el cortafuegos de Windows con quien quiera entrar en una partida creada aquí. Solo lo mira: para cambiarlo hay que ser
// administrador, y eso es cosa de Windows.
struct FirewallReport {
	enum class State {
		Unknown, // no se ha podido mirar, o esto no es Windows
		Unasked, // aún no hay nada decidido sobre este programa: Windows preguntará
		Open,
		Blocked,
	};
	State state = State::Unknown;
	bool isPublic = false; // Windows trata alguna de las redes como la de un bar, y ahí vale otro permiso que en las de casa
};

// Tarda unas centésimas de segundo.
FirewallReport checkFirewall();

} // namespace meshmaze
