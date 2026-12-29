#pragma once

// Solo para los .cpp de esta carpeta: arrastra las cabeceras de Windows, que definen media docena de nombres corrientes.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <enet/enet.h>
#ifndef _WIN32
#include <fcntl.h>
#endif

namespace meshmaze {

// La red se enciende al empezar a usarla y se apaga al terminar. Puede haber varios a la vez: Windows lleva la cuenta.
struct EnetLibrary {
	EnetLibrary() { enet_initialize(); }
	~EnetLibrary() { enet_deinitialize(); }
	EnetLibrary(const EnetLibrary&) = delete;
	EnetLibrary& operator=(const EnetLibrary&) = delete;
};

// Que no lo herede el editor cuando lo abre el juego: si no, al cerrar el juego su puerto seguiría ocupado hasta que se cerrara el editor.
inline void keepPrivate(ENetSocket socket) {
#ifdef _WIN32
	SetHandleInformation(reinterpret_cast<HANDLE>(socket), HANDLE_FLAG_INHERIT, 0);
#else
	fcntl(socket, F_SETFD, FD_CLOEXEC);
#endif
}

} // namespace meshmaze
