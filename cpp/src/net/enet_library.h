#pragma once

// Solo para los .cpp de esta carpeta: arrastra las cabeceras de Windows, que definen media docena de nombres corrientes.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <enet/enet.h>

namespace meshmaze {

// La red se enciende al empezar a usarla y se apaga al terminar. Puede haber varios a la vez: Windows lleva la cuenta.
struct EnetLibrary {
	EnetLibrary() { enet_initialize(); }
	~EnetLibrary() { enet_deinitialize(); }
	EnetLibrary(const EnetLibrary&) = delete;
	EnetLibrary& operator=(const EnetLibrary&) = delete;
};

} // namespace meshmaze
